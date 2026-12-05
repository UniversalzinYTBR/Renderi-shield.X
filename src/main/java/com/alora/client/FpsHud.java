package com.alora.client;

import com.alora.config.AloraConfig;
import java.util.Locale;
import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.FontRenderer;
import net.minecraft.client.gui.ScaledResolution;
import net.minecraft.client.renderer.GlStateManager;
import net.minecraftforge.client.event.RenderGameOverlayEvent;
import net.minecraftforge.fml.common.eventhandler.SubscribeEvent;
import net.minecraftforge.fml.relauncher.Side;
import net.minecraftforge.fml.relauncher.SideOnly;

/**
 * Contador de FPS na lateral direita. Por quadro só soma tempos (sem alocar); o texto é refeito a cada 500 ms.
 */
@SideOnly(Side.CLIENT)
public class FpsHud {
    private static final long WINDOW_NANOS = 500000000L;

    private long lastNanos = 0L, windowStart = 0L, minDt = Long.MAX_VALUE, maxDt = 0L;
    private int frames = 0;
    private String[] lines = new String[0];
    private int[] widths = new int[0];
    private int cachedFontWidthKey = -1;

    @SubscribeEvent
    public void onOverlay(RenderGameOverlayEvent.Post event) {
        if (event.getType() != RenderGameOverlayEvent.ElementType.ALL || !AloraConfig.hudEnabled) return;
        Minecraft mc = Minecraft.getMinecraft();
        if (mc.gameSettings.showDebugInfo) return;

        long now = System.nanoTime();
        if (lastNanos != 0L) {
            long dt = now - lastNanos;
            frames++;
            if (dt < minDt) minDt = dt;
            if (dt > maxDt) maxDt = dt;
        } else {
            windowStart = now;
        }
        lastNanos = now;
        FontRenderer fr = mc.fontRenderer;
        if (now - windowStart >= WINDOW_NANOS && frames > 0) {
            rebuild(fr, now - windowStart);
            windowStart = now;
            frames = 0;
            minDt = Long.MAX_VALUE;
            maxDt = 0L;
        }
        if (lines.length == 0) return;

        ScaledResolution sr = event.getResolution();
        float s = AloraConfig.hudScale;
        int lineH = 10;
        float totalH = lines.length * lineH * s;
        float y0 = Math.max(0f, (sr.getScaledHeight() - totalH) * AloraConfig.hudPosY) / s;
        float right = (sr.getScaledWidth() - AloraConfig.hudMargin) / s;
        int alpha = Math.max(51, Math.min(255, (int) (AloraConfig.hudAlpha * 255f)));
        int color = (alpha << 24) | AloraConfig.COLORS[AloraConfig.hudColor];

        GlStateManager.pushMatrix();
        GlStateManager.scale(s, s, 1.0f);
        GlStateManager.enableBlend();
        for (int i = 0; i < lines.length; i++) {
            fr.drawStringWithShadow(lines[i], right - widths[i], y0 + i * lineH, color);
        }
        GlStateManager.color(1.0f, 1.0f, 1.0f, 1.0f);
        GlStateManager.popMatrix();
    }

    private void rebuild(FontRenderer fr, long windowNanos) {
        double fps = frames * 1.0e9 / windowNanos;
        int count = 1 + (AloraConfig.hudMinMax ? 1 : 0) + (AloraConfig.hudFrametime ? 1 : 0);
        String[] l = new String[count];
        int n = 0;
        l[n++] = String.format(Locale.ROOT, "FPS %d", Math.round(fps));
        if (AloraConfig.hudMinMax) {
            l[n++] = String.format(Locale.ROOT, "min %d  max %d", Math.round(1.0e9 / maxDt), Math.round(1.0e9 / minDt));
        }
        if (AloraConfig.hudFrametime) {
            l[n++] = String.format(Locale.ROOT, "%.1f ms", windowNanos / 1.0e6 / frames);
        }
        int[] w = new int[count];
        for (int i = 0; i < count; i++) w[i] = fr.getStringWidth(l[i]);
        lines = l;
        widths = w;
    }
}
