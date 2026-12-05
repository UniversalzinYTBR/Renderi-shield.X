package com.alora.render;

import com.alora.jni.NativeLoader;

/** Ponte JNI para libalora_render.so (implementada em alora-jni/src/jni_bridge.cpp). */
public final class AloraRender {
    private AloraRender() {}

    public static boolean init(String configText) {
        return NativeLoader.load() && nativeInit(configText == null ? "" : configText);
    }
    public static void shutdown() { if (NativeLoader.isLoaded()) nativeShutdown(); }
    public static boolean isReady() { return NativeLoader.isLoaded() && nativeIsReady(); }
    public static String caps() { return NativeLoader.isLoaded() ? nativeGetCaps() : "lib nao carregada"; }
    public static String lastError() { return NativeLoader.isLoaded() ? nativeGetLastError() : "lib nao carregada"; }
    public static String selfTest() { return NativeLoader.isLoaded() ? nativeSelfTest() : "lib nao carregada"; }
    public static String stats() { return NativeLoader.isLoaded() ? nativeGetStats() : ""; }
    public static boolean vulkanAvailable() { return NativeLoader.isLoaded() && nativeVulkanAvailable(); }
    public static String loadPixelmonSmd(String name, String smdText) {
        return NativeLoader.isLoaded() ? nativeLoadSmd(name, smdText) : "lib nao carregada";
    }

    private static native String nativeLoadSmd(String name, String smd);
    private static native boolean nativeInit(String config);
    private static native void nativeShutdown();
    private static native boolean nativeIsReady();
    private static native boolean nativeVulkanAvailable();
    private static native String nativeGetCaps();
    private static native String nativeGetLastError();
    private static native String nativeSelfTest();
    private static native String nativeGetStats();
}
