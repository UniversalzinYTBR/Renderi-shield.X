package com.alora;

import com.alora.client.AloraGuiHandler;
import com.alora.client.FpsHud;
import com.alora.config.AloraConfig;
import com.alora.jni.NativeLoader;
import com.alora.render.AloraRender;
import net.minecraftforge.common.MinecraftForge;
import net.minecraftforge.fml.common.Mod;
import net.minecraftforge.fml.common.Mod.EventHandler;
import net.minecraftforge.fml.common.event.FMLInitializationEvent;
import net.minecraftforge.fml.common.event.FMLPreInitializationEvent;
import org.apache.logging.log4j.LogManager;
import org.apache.logging.log4j.Logger;

@Mod(modid = Reference.MODID, name = Reference.NAME, version = Reference.VERSION,
        acceptedMinecraftVersions = "[1.12.2]", clientSideOnly = true)
public class AloraMod {
    private static final Logger LOG = LogManager.getLogger(Reference.MODID);

    @EventHandler
    public void preInit(FMLPreInitializationEvent event) {
        AloraConfig.load(event.getSuggestedConfigurationFile());
        NativeLoader.load();  // nunca lança: sem a lib o jogo segue normal
    }

    @EventHandler
    public void init(FMLInitializationEvent event) {
        MinecraftForge.EVENT_BUS.register(new FpsHud());
        MinecraftForge.EVENT_BUS.register(new AloraGuiHandler());

        if (!NativeLoader.isLoaded()) {
            AloraState.vulkanInfo = "núcleo nativo indisponível";
            AloraState.resolveBackend(AloraConfig.backend);
            LOG.info("ALORA: núcleo nativo indisponível ({}); só menu e HUD de FPS estão ativos", NativeLoader.status());
            return;
        }
        boolean ok = AloraRender.init(AloraConfig.nativeText());
        AloraState.nativeActive = ok;
        if (ok) {
            AloraState.vulkanAvailable = AloraRender.vulkanAvailable();
            AloraState.vulkanInfo = AloraRender.caps().trim();
        } else {
            AloraState.vulkanInfo = "núcleo falhou: " + AloraRender.lastError();
        }
        AloraState.resolveBackend(AloraConfig.backend);
        LOG.info("ALORA {}: núcleo {} (threads={}, cacheMb={}, backend de desenho={})", Reference.VERSION,
                ok ? "ativo" : "falhou", AloraConfig.threads, AloraConfig.cacheMb, AloraState.activeBackend);
        LOG.info("ALORA: {}", AloraState.vulkanInfo);
        if (!AloraState.backendNote.isEmpty()) LOG.info("ALORA: {}", AloraState.backendNote);

        if (ok && !"false".equals(System.getProperty("alora.selftest"))) {
            // Auto-teste em segundo plano (modelos e chunks) neste aparelho. Desligue com -Dalora.selftest=false
            Thread t = new Thread(new Runnable() {
                @Override
                public void run() {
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
