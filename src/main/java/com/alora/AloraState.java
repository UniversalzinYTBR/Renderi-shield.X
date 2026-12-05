package com.alora;

/** Estado de execução mostrado no menu. Escrito uma vez no init (thread principal). */
public final class AloraState {
    public static volatile boolean nativeActive = false;
    public static volatile boolean vulkanAvailable = false;
    public static volatile String vulkanInfo = "não verificado";
    /** Backend que realmente desenha. Hoje é sempre OpenGL: o backend de desenho Vulkan não existe. */
    public static volatile String activeBackend = "OpenGL";
    public static volatile String backendNote = "";

    private AloraState() {}

    public static void resolveBackend(String preference) {
        activeBackend = "OpenGL";
        if ("vulkan".equals(preference)) {
            backendNote = "Vulkan escolhido, mas o desenho Vulkan ainda não existe: usando OpenGL";
        } else if ("auto".equals(preference) && vulkanAvailable) {
            backendNote = "Vulkan detectado, mas o desenho Vulkan ainda não existe: usando OpenGL";
        } else {
            backendNote = "";
        }
    }
}
