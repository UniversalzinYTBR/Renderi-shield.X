package com.alora.client;

import com.alora.AloraState;
import com.alora.config.AloraConfig;
import java.io.IOException;
import net.minecraft.client.gui.GuiButton;
import net.minecraft.client.gui.GuiScreen;
import net.minecraftforge.fml.relauncher.Side;
import net.minecraftforge.fml.relauncher.SideOnly;

/** Menu de configurações do ALORA: aba Geral e aba HUD de FPS. Salva ao fechar. */
@SideOnly(Side.CLIENT)
public class GuiAloraConfig extends GuiScreen {
    private static final int TAB_GENERAL = 100, TAB_HUD = 101, RESET = 200, DONE = 201;
    private static final int B_BACKEND = 1, B_MODELOPT = 4, B_LOD = 5, B_QUALITY = 6;
    private static final int H_ENABLED = 10, H_COLOR = 12, H_MINMAX = 16, H_FRAMETIME = 17;

    private final GuiScreen parent;
    private int page = 0;

    public GuiAloraConfig(GuiScreen parent) {
        this.parent = parent;
    }

    private static String onOff(boolean v) {
        return v ? "Ligado" : "Desligado";
    }

    private static int indexOf(String[] a, String v) {
        for (int i = 0; i < a.length; i++) if (a[i].equals(v)) return i;
        return 0;
    }

    private int col(int i, int lx, int rx) {
        return i % 2 == 0 ? lx : rx;
    }

    @Override
    public void initGui() {
        this.buttonList.clear();
        int lx = this.width / 2 - 155, rx = this.width / 2 + 5, w = 150, y0 = 44, dy = 24;
        this.buttonList.add(new GuiButton(TAB_GENERAL, this.width / 2 - 102, 8, 100, 20, (page == 0 ? "> " : "") + "Geral"));
        this.buttonList.add(new GuiButton(TAB_HUD, this.width / 2 + 2, 8, 100, 20, (page == 1 ? "> " : "") + "HUD de FPS"));
        if (page == 0) {
            int i = 0;
            this.buttonList.add(new GuiButton(B_BACKEND, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, backendText())); i++;
            this.buttonList.add(new AloraSlider(2, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Threads", 1, 4, 1, 0, "", AloraConfig.threads,
                    new AloraSlider.Listener() { public void onChange(double v) { AloraConfig.threads = (int) Math.round(v); } })); i++;
            this.buttonList.add(new AloraSlider(3, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Cache", 8, 128, 8, 0, " MB", AloraConfig.cacheMb,
                    new AloraSlider.Listener() { public void onChange(double v) { AloraConfig.cacheMb = (int) Math.round(v); } })); i++;
            this.buttonList.add(new GuiButton(B_MODELOPT, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Otimizar modelos: " + onOff(AloraConfig.modelOpt))); i++;
            this.buttonList.add(new GuiButton(B_LOD, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "LOD: " + AloraConfig.LOD_NAMES[AloraConfig.lod])); i++;
            this.buttonList.add(new GuiButton(B_QUALITY, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Qualidade: " + AloraConfig.QUALITY_NAMES[AloraConfig.quality]));
        } else {
            int i = 0;
            this.buttonList.add(new GuiButton(H_ENABLED, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "HUD de FPS: " + onOff(AloraConfig.hudEnabled))); i++;
            this.buttonList.add(new AloraSlider(11, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Tamanho", 0.5, 2.0, 0.1, 1, "x", AloraConfig.hudScale,
                    new AloraSlider.Listener() { public void onChange(double v) { AloraConfig.hudScale = (float) v; } })); i++;
            this.buttonList.add(new GuiButton(H_COLOR, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Cor: " + AloraConfig.COLOR_NAMES[AloraConfig.hudColor])); i++;
            this.buttonList.add(new AloraSlider(13, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Opacidade", 20, 100, 5, 0, "%", AloraConfig.hudAlpha * 100.0,
                    new AloraSlider.Listener() { public void onChange(double v) { AloraConfig.hudAlpha = (float) (v / 100.0); } })); i++;
            this.buttonList.add(new AloraSlider(14, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Posição vertical", 0, 100, 1, 0, "%", AloraConfig.hudPosY * 100.0,
                    new AloraSlider.Listener() { public void onChange(double v) { AloraConfig.hudPosY = (float) (v / 100.0); } })); i++;
            this.buttonList.add(new AloraSlider(15, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Margem direita", 0, 100, 1, 0, " px", AloraConfig.hudMargin,
                    new AloraSlider.Listener() { public void onChange(double v) { AloraConfig.hudMargin = (int) Math.round(v); } })); i++;
            this.buttonList.add(new GuiButton(H_MINMAX, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "FPS mín/máx: " + onOff(AloraConfig.hudMinMax))); i++;
            this.buttonList.add(new GuiButton(H_FRAMETIME, col(i, lx, rx), y0 + (i / 2) * dy, w, 20, "Frametime: " + onOff(AloraConfig.hudFrametime)));
        }
        this.buttonList.add(new GuiButton(RESET, this.width / 2 - 155, this.height - 26, 100, 20, "Restaurar padrão"));
        this.buttonList.add(new GuiButton(DONE, this.width / 2 + 55, this.height - 26, 100, 20, "Concluído"));
    }

    private static String backendText() {
        return "Backend: " + AloraConfig.BACKEND_NAMES[indexOf(AloraConfig.BACKENDS, AloraConfig.backend)];
    }

    @Override
    protected void actionPerformed(GuiButton b) throws IOException {
        switch (b.id) {
            case TAB_GENERAL: page = 0; initGui(); break;
            case TAB_HUD: page = 1; initGui(); break;
            case B_BACKEND:
                AloraConfig.backend = AloraConfig.BACKENDS[(indexOf(AloraConfig.BACKENDS, AloraConfig.backend) + 1) % AloraConfig.BACKENDS.length];
                AloraState.resolveBackend(AloraConfig.backend);
                b.displayString = backendText();
                break;
            case B_MODELOPT: AloraConfig.modelOpt = !AloraConfig.modelOpt; b.displayString = "Otimizar modelos: " + onOff(AloraConfig.modelOpt); break;
            case B_LOD: AloraConfig.lod = (AloraConfig.lod + 1) % AloraConfig.LOD_NAMES.length; b.displayString = "LOD: " + AloraConfig.LOD_NAMES[AloraConfig.lod]; break;
            case B_QUALITY: AloraConfig.quality = (AloraConfig.quality + 1) % AloraConfig.QUALITY_NAMES.length; b.displayString = "Qualidade: " + AloraConfig.QUALITY_NAMES[AloraConfig.quality]; break;
            case H_ENABLED: AloraConfig.hudEnabled = !AloraConfig.hudEnabled; b.displayString = "HUD de FPS: " + onOff(AloraConfig.hudEnabled); break;
            case H_COLOR: AloraConfig.hudColor = (AloraConfig.hudColor + 1) % AloraConfig.COLORS.length; b.displayString = "Cor: " + AloraConfig.COLOR_NAMES[AloraConfig.hudColor]; break;
            case H_MINMAX: AloraConfig.hudMinMax = !AloraConfig.hudMinMax; b.displayString = "FPS mín/máx: " + onOff(AloraConfig.hudMinMax); break;
            case H_FRAMETIME: AloraConfig.hudFrametime = !AloraConfig.hudFrametime; b.displayString = "Frametime: " + onOff(AloraConfig.hudFrametime); break;
            case RESET: AloraConfig.resetDefaults(); AloraState.resolveBackend(AloraConfig.backend); initGui(); break;
            case DONE: this.mc.displayGuiScreen(parent); break;
            default: break;
        }
    }

    @Override
    public void onGuiClosed() {
        AloraConfig.save();
    }

    @Override
    public void drawScreen(int mouseX, int mouseY, float partialTicks) {
        this.drawDefaultBackground();
        super.drawScreen(mouseX, mouseY, partialTicks);
        String status = "Desenho: " + AloraState.activeBackend + " | " + AloraState.vulkanInfo;
        this.drawCenteredString(this.fontRenderer, this.fontRenderer.trimStringToWidth(status, this.width - 20), this.width / 2, 31, 0xAAAAAA);
        if (page == 0) {
            String note = AloraState.backendNote.isEmpty() ? "Threads e cache aplicam ao reiniciar o jogo." : AloraState.backendNote;
            this.drawCenteredString(this.fontRenderer, this.fontRenderer.trimStringToWidth(note, this.width - 20), this.width / 2, this.height - 40, 0xFFDD55);
        }
    }
}
