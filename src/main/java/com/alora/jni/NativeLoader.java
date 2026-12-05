package com.alora.jni;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import org.apache.logging.log4j.LogManager;
import org.apache.logging.log4j.Logger;

/**
 * Carrega a biblioteca nativa do ALORA para a plataforma atual.
 *
 * Nunca lança exceção para quem chama. Se nada puder ser carregado, {@link #isLoaded()}
 * retorna false e o mod usa o caminho original do Minecraft.
 *
 * Plataforma detectada a partir de os.name e os.arch (ou forçada com -Dalora.platform):
 *   win64 / win32 / linux64 / linux32 / armeabi-v7a (Android ARMv7a) / arm64-v8a (Android ARMv8)
 *
 * Propriedades úteis:
 *   -Dalora.disable=true           desativa o núcleo nativo
 *   -Dalora.library=CAMINHO        carrega uma biblioteca específica do disco
 *   -Dalora.platform=PLATAFORMA    força a plataforma (ex.: arm64-v8a)
 *   -Dalora.nativeDir=PASTA        pasta onde a biblioteca será extraída (ver nota de Android)
 *
 * Nota de Android: se a pasta temporária estiver montada sem permissão de execução
 * (ex.: cartão SD), System.load falha. O carregador tenta, em ordem, nativeDir,
 * java.io.tmpdir, ~/.alora e a pasta atual, até uma funcionar.
 */
public final class NativeLoader {
    private static final Logger LOG = LogManager.getLogger("alora");

    private static volatile boolean loaded = false;
    private static boolean attempted = false;
    private static String status = "não tentado";

    private NativeLoader() {}

    /** Plataformas suportadas. O nome do diretório dentro do jar é o nome da plataforma. */
    public enum Target {
        WIN64("win64", "alora_render.dll"),
        WIN32("win32", "alora_render.dll"),
        LINUX64("linux64", "libalora_render.so"),
        LINUX32("linux32", "libalora_render.so"),
        ANDROID_ARMV7("armeabi-v7a", "libalora_render.so"),
        ANDROID_ARM64("arm64-v8a", "libalora_render.so");

        private final String dir;
        private final String file;

        Target(String dir, String file) {
            this.dir = dir;
            this.file = file;
        }

        public String dir() {
            return dir;
        }

        public String file() {
            return file;
        }
    }

    /**
     * Carrega a biblioteca uma única vez. Chamadas seguintes retornam o mesmo resultado,
     * sem extrair o arquivo de novo nem repetir o log.
     */
    public static synchronized boolean load() {
        if (loaded || attempted) return loaded;
        attempted = true;
        if (Boolean.getBoolean("alora.disable")) {
            status = "desativado por -Dalora.disable=true";
            return false;
        }
        try {
            String override = System.getProperty("alora.library");
            if (override != null && !override.isEmpty()) {
                System.load(override);
                status = "carregado de " + override;
            } else {
                status = loadFromJar();
            }
            loaded = true;
        } catch (Exception | LinkageError e) {
            status = e.toString();
        }
        LOG.info("Núcleo nativo ALORA: {}", status);
        return loaded;
    }

    public static boolean isLoaded() {
        return loaded;
    }

    public static String status() {
        return status;
    }

    /**
     * Verdadeiro em Android (ou em qualquer JVM ARM). Usado só para escolher valores
     * padrão mais leves de memória e threads; não afeta qual biblioteca é carregada.
     */
    public static boolean isAndroid() {
        if (System.getenv("ANDROID_ROOT") != null || System.getenv("ANDROID_DATA") != null) return true;
        String vm = lower(System.getProperty("java.vm.name"));
        String vendor = lower(System.getProperty("java.vendor"));
        if (vm.contains("dalvik") || vm.contains("android") || vendor.contains("android")) return true;
        return isArm(System.getProperty("os.arch"));
    }

    /**
     * Escolhe a plataforma a partir do sistema e da arquitetura. Retorna null se não houver
     * biblioteca para essa combinação. Visível no pacote para testes.
     */
    static Target resolve(String osName, String osArch) {
        String os = lower(osName);
        String arch = lower(osArch);

        if (isArm(arch)) {
            if (os.contains("win") || os.contains("mac")) return null;
            // JVM de 64 bits: aarch64/arm64. JVM de 32 bits (arm, armv7l, armv8l): armeabi-v7a.
            boolean arm64 = arch.startsWith("aarch64") || arch.startsWith("arm64");
            return arm64 ? Target.ANDROID_ARM64 : Target.ANDROID_ARMV7;
        }

        boolean is64 = arch.equals("amd64") || arch.equals("x86_64") || arch.equals("x86-64");
        boolean is32 = arch.equals("x86") || arch.matches("i[3-6]86");

        if (os.contains("win")) {
            if (is64) return Target.WIN64;
            if (is32) return Target.WIN32;
            return null;
        }
        if (os.contains("linux")) {
            if (is64) return Target.LINUX64;
            if (is32) return Target.LINUX32;
            return null;
        }
        return null;
    }

    private static String loadFromJar() throws IOException {
        Target target = targetFromProperty();
        if (target == null) {
            String osName = System.getProperty("os.name");
            String osArch = System.getProperty("os.arch");
            target = resolve(osName, osArch);
            if (target == null) {
                throw new IOException("sem biblioteca nativa para os=" + osName + " arch=" + osArch);
            }
        }

        String resource = "/natives/" + target.dir() + "/" + target.file();
        byte[] bytes = readResource(resource);

        // Tenta cada pasta e guarda todas as falhas, para o diagnóstico mostrar o caminho completo.
        StringBuilder problems = new StringBuilder();
        for (File dir : extractionDirs()) {
            try {
                File lib = writeTemp(dir, target, bytes);
                System.load(lib.getAbsolutePath());
                return target.dir() + " (extraído em " + dir.getAbsolutePath() + ")";
            } catch (IOException | LinkageError e) {
                if (problems.length() > 0) problems.append("; ");
                problems.append(dir.getAbsolutePath()).append(" -> ").append(e);
            }
        }
        throw new IOException("nenhuma pasta de extração funcionou: " + problems);
    }

    private static Target targetFromProperty() throws IOException {
        String name = System.getProperty("alora.platform");
        if (name == null || name.isEmpty()) return null;
        for (Target t : Target.values()) {
            if (t.dir().equals(name)) return t;
        }
        throw new IOException("alora.platform desconhecido: " + name);
    }

    private static byte[] readResource(String resource) throws IOException {
        try (InputStream in = NativeLoader.class.getResourceAsStream(resource)) {
            if (in == null) {
                throw new IOException("biblioteca ausente no jar: " + resource);
            }
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[8192];
            int n;
            while ((n = in.read(buffer)) != -1) {
                out.write(buffer, 0, n);
            }
            return out.toByteArray();
        }
    }

    private static List<File> extractionDirs() {
        List<File> dirs = new ArrayList<>();
        addDir(dirs, System.getProperty("alora.nativeDir"));
        addDir(dirs, System.getProperty("java.io.tmpdir"));
        String home = System.getProperty("user.home");
        if (home != null) addDir(dirs, new File(home, ".alora").getPath());
        addDir(dirs, System.getProperty("user.dir"));
        return dirs;
    }

    private static void addDir(List<File> dirs, String path) {
        if (path == null || path.isEmpty()) return;
        File dir = new File(path);
        if (!dir.isDirectory() && !dir.mkdirs()) return;
        if (!dirs.contains(dir)) dirs.add(dir);
    }

    private static File writeTemp(File dir, Target target, byte[] bytes) throws IOException {
        String file = target.file();
        String suffix = file.substring(file.lastIndexOf('.'));
        File lib = File.createTempFile("alora-", suffix, dir);
        lib.deleteOnExit();
        try (FileOutputStream out = new FileOutputStream(lib)) {
            out.write(bytes);
        }
        return lib;
    }

    private static boolean isArm(String arch) {
        String a = lower(arch);
        return a.startsWith("arm") || a.startsWith("aarch64");
    }

    private static String lower(String s) {
        return s == null ? "" : s.toLowerCase(Locale.ROOT);
    }
}
