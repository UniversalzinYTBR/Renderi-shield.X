package com.alora.render;

/** Ponte Java -> libalora_render.so. Se init() retornar false, use o renderizador padrao (fallback). */
public final class AloraRender {
    private static boolean loaded;

    private AloraRender() {}

    public static synchronized boolean load() {
        if (loaded) return true;
        try { System.loadLibrary("alora_render"); loaded = true; } catch (UnsatisfiedLinkError e) { return false; }
        return true;
    }
    public static boolean init(String configText) { return load() && nativeInit(configText == null ? "" : configText); }
    public static void shutdown() { if (loaded) nativeShutdown(); }
    public static boolean isReady() { return loaded && nativeIsReady(); }
    public static String caps() { return loaded ? nativeGetCaps() : "lib nao carregada"; }
    public static String lastError() { return loaded ? nativeGetLastError() : "lib nao carregada"; }
    public static String selfTest() { return loaded ? nativeSelfTest() : "lib nao carregada"; }
    public static String stats() { return loaded ? nativeGetStats() : ""; }

    public static String loadPixelmonSmd(String name, String smdText) { return loaded ? nativeLoadSmd(name, smdText) : "lib nao carregada"; }

    private static native String nativeLoadSmd(String name, String smd);
    private static native boolean nativeInit(String config);
    private static native void nativeShutdown();
    private static native boolean nativeIsReady();
    private static native String nativeGetCaps();
    private static native String nativeGetLastError();
    private static native String nativeSelfTest();
    private static native String nativeGetStats();
}
