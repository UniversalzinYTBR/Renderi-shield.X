package com.alora.client;

import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.GuiButton;
import net.minecraft.client.gui.GuiIngameMenu;
import net.minecraft.client.gui.GuiMainMenu;
import net.minecraft.client.gui.GuiOptions;
import net.minecraft.client.gui.GuiScreen;
import net.minecraftforge.client.event.GuiScreenEvent;
import net.minecraftforge.fml.common.eventhandler.SubscribeEvent;
import net.minecraftforge.fml.relauncher.Side;
import net.minecraftforge.fml.relauncher.SideOnly;

/** Põe um botão "ALORA" (canto superior esquerdo) no menu principal, no menu de pausa e em Opções. Funciona por toque. */
@SideOnly(Side.CLIENT)
public class AloraGuiHandler {
    private static final int BUTTON_ID = 7621;

    private static boolean isHost(GuiScreen gui) {
        return gui instanceof GuiMainMenu || gui instanceof GuiIngameMenu || gui instanceof GuiOptions;
    }

    @SubscribeEvent
    public void onInit(GuiScreenEvent.InitGuiEvent.Post event) {
        if (isHost(event.getGui())) {
            event.getButtonList().add(new GuiButton(BUTTON_ID, 4, 4, 54, 20, "ALORA"));
        }
    }

    @SubscribeEvent
    public void onAction(GuiScreenEvent.ActionPerformedEvent.Post event) {
        if (event.getButton().id == BUTTON_ID && isHost(event.getGui())) {
            Minecraft.getMinecraft().displayGuiScreen(new GuiAloraConfig(event.getGui()));
        }
    }
}
