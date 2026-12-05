package com.alora;

import com.alora.jni.NativeLoader;
import com.alora.render.AloraRender;
import net.minecraftforge.fml.common.Mod;
import net.minecraftforge.fml.common.Mod.EventHandler;
import net.minecraftforge.fml.common.event.FMLInitializationEvent;
import net.minecraftforge.fml.common.event.FMLPreInitializationEvent;
import org.apache.logging.log4j.LogManager;
import org.apache.logging.log4j.Logger;

@Mod(modid = Reference.MODID, name = Reference.NAME, version = Reference.VERSION,
        acceptedMinecraftVersions = "[1.12.2]")
public class AloraMod {
    private static final Logger LOG = LogManager.getLogger(Reference.MODID);

    @EventHandler
    public void preInit(FMLPreInitializationEvent event) {
        NativeLoader.load();  // nunca lança: sem a lib o jogo segue normal
    }

    @EventHandler
    public void init(FMLInitializationEvent event) {
        if (!NativeLoader.isLoaded()) {
            LOG.info("ALORA: núcleo nativo indisponível ({}); nada foi alterado", NativeLoader.status());
            return;
        }
        boolean android = NativeLoader.isAndroid();
        int cpus = Runtime.getRuntime().availableProcessors();
        int threads = Integer.getInteger("alora.threads", Math.max(1, Math.min(android ? 2 : 4, cpus - 1)));
        int cacheMb = Integer.getInteger("alora.modelCacheMb", android ? 32 : 128);
        boolean ok = AloraRender.init("threads=" + threads + "\nmodelCacheMB=" + cacheMb + "\n");
        LOG.info("ALORA: núcleo {} (threads={}, cacheMb={}, android={})", ok ? "ativo" : "falhou: " + AloraRender.lastError(),
                threads, cacheMb, android);
        if (ok) {
            LOG.info("ALORA: {}", AloraRender.caps().trim());
            if (!"false".equals(System.getProperty("alora.selftest"))) {
                // Auto-teste em segundo plano: mede o motor de modelos e de chunks neste aparelho. Desligue com -Dalora.selftest=false
                Thread t = new Thread(new Runnable() {
                    @Override public void run() {
                        long t0 = System.currentTimeMillis();
                        String report = AloraRender.selfTest();
                        LOG.info("ALORA auto-teste ({} ms):\n{}", System.currentTimeMillis() - t0, report);
                    }
                }, "alora-selftest");
                t.setDaemon(true);
                t.setPriority(Thread.MIN_PRIORITY);
                t.start();
            }
        }
    }
}
