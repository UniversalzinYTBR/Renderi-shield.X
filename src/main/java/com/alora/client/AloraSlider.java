package com.alora.client;

import java.util.Locale;
import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.GuiButton;
import net.minecraft.client.renderer.GlStateManager;

/** Slider simples para o menu (arrasta com mouse ou toque). */
public class AloraSlider extends GuiButton {
    public interface Listener { void onChange(double value); }

    private final String label, suffix;
    private final double min, max, step;
    private final int decimals;
    private final Listener listener;
    private double value;
    private boolean dragging;

    public AloraSlider(int id, int x, int y, int w, int h, String label, double min, double max, double step, int decimals,
                       String suffix, double current, Listener listener) {
        super(id, x, y, w, h, "");
        this.label = label;
        this.min = min;
        this.max = max;
        this.step = step;
        this.decimals = decimals;
        this.suffix = suffix;
        this.listener = listener;
        this.value = Math.max(min, Math.min(max, current));
        this.displayString = format();
    }

    private String format() {
        String v = decimals == 0 ? Long.toString(Math.round(value)) : String.format(Locale.ROOT, "%." + decimals + "f", value);
        return label + ": " + v + suffix;
    }

    private void setFromMouse(int mouseX) {
        double f = (mouseX - (this.x + 4)) / (double) (this.width - 8);
        f = Math.max(0.0, Math.min(1.0, f));
        double v = min + (max - min) * f;
        if (step > 0) v = min + Math.round((v - min) / step) * step;
        value = Math.max(min, Math.min(max, v));
        displayString = format();
        listener.onChange(value);
    }

    @Override
    protected int getHoverState(boolean mouseOver) {
        return 0;
    }

    @Override
    protected void mouseDragged(Minecraft mc, int mouseX, int mouseY) {
        if (!this.visible) return;
        if (dragging) setFromMouse(mouseX);
        mc.getTextureManager().bindTexture(BUTTON_TEXTURES);
        GlStateManager.color(1.0f, 1.0f, 1.0f, 1.0f);
        int pos = (int) ((value - min) / (max - min) * (this.width - 8));
        this.drawTexturedModalRect(this.x + pos, this.y, 0, 66, 4, 20);
        this.drawTexturedModalRect(this.x + pos + 4, this.y, 196, 66, 4, 20);
    }

    @Override
    public boolean mousePressed(Minecraft mc, int mouseX, int mouseY) {
        if (super.mousePressed(mc, mouseX, mouseY)) {
            dragging = true;
            setFromMouse(mouseX);
            return true;
        }
        return false;
    }

    @Override
    public void mouseReleased(int mouseX, int mouseY) {
        dragging = false;
    }
}
