package com.alora.config;

import com.alora.jni.NativeLoader;
import java.io.File;
import net.minecraftforge.common.config.Configuration;

/** Configurações do ALORA, salvas em config/alora.cfg e carregadas ao iniciar o jogo. */
public final class AloraConfig {
    public static final String[] BACKENDS = {"auto", "opengl", "vulkan"};
    public static final String[] BACKEND_NAMES = {"Automático", "OpenGL", "Vulkan"};
    public static final String[] LOD_NAMES = {"Desligado", "Baixo", "Médio", "Alto"};
    public static final String[] QUALITY_NAMES = {"Baixa", "Média", "Alta"};
    public static final int[] COLORS = {0xFFFFFF, 0x55FF55, 0xFFFF55, 0x55FFFF, 0xFF5555, 0xFFAA00};
    public static final String[] COLOR_NAMES = {"Branco", "Verde", "Amarelo", "Ciano", "Vermelho", "Laranja"};

    private static final String GEN = "general";
    private static final String HUD = "fpshud";

    public static String backend = "auto";
    public static int threads = 2;
    public static int cacheMb = 32;
    public static boolean modelOpt = true;
    public static int lod = 2;
    public static int quality = 1;
    public static boolean vulkanProbe = true;

    public static boolean hudEnabled = true;
    public static float hudScale = 1.0f;
    public static int hudColor = 0;
    public static float hudAlpha = 0.9f;
    public static float hudPosY = 0.02f;
    public static int hudMargin = 4;
    public static boolean hudMinMax = false;
    public static boolean hudFrametime = false;

    private static Configuration cfg;

    private AloraConfig() {}

    public static int defaultThreads() {
        int cpus = Runtime.getRuntime().availableProcessors();
        return Math.max(1, Math.min(NativeLoader.isAndroid() ? 2 : 4, cpus - 1));
    }

    public static void load(File file) {
        cfg = new Configuration(file);
        backend = cfg.getString("backend", GEN, "auto", "auto, opengl ou vulkan", BACKENDS);
        threads = cfg.getInt("threads", GEN, defaultThreads(), 1, 4, "Threads do núcleo (aplica ao reiniciar)");
        cacheMb = cfg.getInt("cacheMb", GEN, NativeLoader.isAndroid() ? 32 : 64, 8, 128, "Cache de chunks/modelos em MB (aplica ao reiniciar)");
        modelOpt = cfg.getBoolean("modelOptimization", GEN, true, "Otimização de modelos");
        lod = cfg.getInt("lod", GEN, 2, 0, 3, "0 desligado, 1 baixo, 2 médio, 3 alto");
        quality = cfg.getInt("quality", GEN, 1, 0, 2, "0 baixa, 1 média, 2 alta");
        vulkanProbe = cfg.getBoolean("vulkanProbe", GEN, !"false".equals(System.getProperty("alora.vulkan")), "Testar suporte Vulkan ao iniciar (aplica ao reiniciar)");
        hudEnabled = cfg.getBoolean("enabled", HUD, true, "Mostrar o contador de FPS");
        hudScale = cfg.getFloat("scale", HUD, 1.0f, 0.5f, 2.0f, "Tamanho");
        hudColor = cfg.getInt("color", HUD, 0, 0, COLORS.length - 1, "Cor (0 branco, 1 verde, 2 amarelo, 3 ciano, 4 vermelho, 5 laranja)");
        hudAlpha = cfg.getFloat("alpha", HUD, 0.9f, 0.2f, 1.0f, "Opacidade");
        hudPosY = cfg.getFloat("posY", HUD, 0.02f, 0.0f, 1.0f, "Posição vertical (0 topo, 1 base)");
        hudMargin = cfg.getInt("marginRight", HUD, 4, 0, 100, "Margem da borda direita em pixels");
        hudMinMax = cfg.getBoolean("showMinMax", HUD, false, "Mostrar FPS mínimo e máximo");
        hudFrametime = cfg.getBoolean("showFrametime", HUD, false, "Mostrar frametime em ms");
        if (cfg.hasChanged()) cfg.save();
    }

    public static void save() {
        if (cfg == null) return;
        cfg.get(GEN, "backend", "auto").set(backend);
        cfg.get(GEN, "threads", 2).set(threads);
        cfg.get(GEN, "cacheMb", 32).set(cacheMb);
        cfg.get(GEN, "modelOptimization", true).set(modelOpt);
        cfg.get(GEN, "lod", 2).set(lod);
        cfg.get(GEN, "quality", 1).set(quality);
        cfg.get(GEN, "vulkanProbe", true).set(vulkanProbe);
        cfg.get(HUD, "enabled", true).set(hudEnabled);
        cfg.get(HUD, "scale", 1.0).set((double) hudScale);
        cfg.get(HUD, "color", 0).set(hudColor);
        cfg.get(HUD, "alpha", 0.9).set((double) hudAlpha);
        cfg.get(HUD, "posY", 0.02).set((double) hudPosY);
        cfg.get(HUD, "marginRight", 4).set(hudMargin);
        cfg.get(HUD, "showMinMax", false).set(hudMinMax);
        cfg.get(HUD, "showFrametime", false).set(hudFrametime);
        cfg.save();
    }

    public static void resetDefaults() {
        backend = "auto";
        threads = defaultThreads();
        cacheMb = NativeLoader.isAndroid() ? 32 : 64;
        modelOpt = true;
        lod = 2;
        quality = 1;
        vulkanProbe = true;
        hudEnabled = true;
        hudScale = 1.0f;
        hudColor = 0;
        hudAlpha = 0.9f;
        hudPosY = 0.02f;
        hudMargin = 4;
        hudMinMax = false;
        hudFrametime = false;
        save();
    }

    /** Texto chave=valor lido pelo núcleo C++ (alora-config). */
    public static String nativeText() {
        float[] bias = {1.0f, 0.6f, 1.0f, 1.5f};
        return "threads=" + threads + "\nmodelCacheMB=" + cacheMb + "\npokemonLod=" + (lod > 0 && modelOpt) + "\nlodBias=" + bias[lod]
                + "\nmodelQuality=" + (quality + 1) + "\nvulkanProbe=" + vulkanProbe + "\n";
    }
}
