#include <jni.h>

#include <memory>
#include <mutex>
#include <string>

#include "alora/cache.h"
#include <map>
#include "alora/chunk_manager.h"
#include "alora/config.h"
#include "alora/pixelmon.h"
#include "alora/selftest.h"
#ifdef ALORA_ENABLE_VULKAN
#include "alora/vulkan_probe.h"
#endif

#ifdef __ANDROID__
#include <android/log.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "ALORA", __VA_ARGS__)
#else
#define LOGI(...)
#endif

namespace {
struct Runtime {
  std::mutex m;
  alora::Config cfg;
  std::string capsText;
  bool vkAvailable = false;
  std::unique_ptr<alora::ThreadPool> pool;
  std::unique_ptr<alora::ModelCache> cache;
  std::map<std::string, std::shared_ptr<alora::PixelmonAsset>> assets;
  bool ready = false;
  std::string lastError;
};
Runtime& rt() { static Runtime r; return r; }
std::string str(JNIEnv* e, jstring s) {
  if (!s) return {};
  const char* c = e->GetStringUTFChars(s, nullptr);
  std::string r = c ? c : "";
  if (c) e->ReleaseStringUTFChars(s, c);
  return r;
}
}  // namespace

extern "C" {

JNIEXPORT jboolean JNICALL Java_com_alora_render_AloraRender_nativeInit(JNIEnv* e, jclass, jstring cfg) {
  Runtime& r = rt();
  std::lock_guard<std::mutex> l(r.m);
  r.cfg = alora::Config::parse(str(e, cfg));
#ifdef ALORA_ENABLE_VULKAN
  if (r.cfg.vulkanProbe) {
    alora::VulkanProbe p = alora::probeVulkan();
    r.capsText = p.text();
    r.vkAvailable = p.deviceOk;
  } else {
    r.capsText = "Vulkan: verificacao desligada (-Dalora.vulkan=false)";
  }
#else
  r.capsText = "Vulkan: nao compilado nesta build (o jogo usa OpenGL via GL4ES)\n";
#endif
  r.pool = std::make_unique<alora::ThreadPool>(r.cfg.threads);
  r.cache = std::make_unique<alora::ModelCache>(size_t(r.cfg.modelCacheMB) << 20, r.pool.get());
  r.ready = true;
  r.lastError.clear();
  LOGI("init ok");
  return JNI_TRUE;
}
JNIEXPORT void JNICALL Java_com_alora_render_AloraRender_nativeShutdown(JNIEnv*, jclass) {
  Runtime& r = rt();
  std::lock_guard<std::mutex> l(r.m);
  r.cache.reset();
  r.pool.reset();
  r.ready = false;
}
JNIEXPORT jboolean JNICALL Java_com_alora_render_AloraRender_nativeIsReady(JNIEnv*, jclass) { return rt().ready; }
JNIEXPORT jboolean JNICALL Java_com_alora_render_AloraRender_nativeVulkanAvailable(JNIEnv*, jclass) { return rt().vkAvailable; }
JNIEXPORT jstring JNICALL Java_com_alora_render_AloraRender_nativeGetCaps(JNIEnv* e, jclass) {
  std::lock_guard<std::mutex> l(rt().m);
  return e->NewStringUTF(rt().capsText.c_str());
}
JNIEXPORT jstring JNICALL Java_com_alora_render_AloraRender_nativeGetLastError(JNIEnv* e, jclass) {
  std::lock_guard<std::mutex> l(rt().m);
  return e->NewStringUTF(rt().lastError.c_str());
}
JNIEXPORT jstring JNICALL Java_com_alora_render_AloraRender_nativeSelfTest(JNIEnv* e, jclass) {
  Runtime& r = rt();
  std::lock_guard<std::mutex> l(r.m);
  std::string out = alora::runSelfTest(r.pool.get()) + alora::runChunkSelfTest(r.pool.get());
  return e->NewStringUTF(out.c_str());
}
JNIEXPORT jstring JNICALL Java_com_alora_render_AloraRender_nativeLoadSmd(JNIEnv* e, jclass, jstring name, jstring smd) {
  Runtime& r = rt();
  std::lock_guard<std::mutex> l(r.m);
  std::string err, n = str(e, name);
  auto a = alora::buildPixelmonAsset(n, str(e, smd), alora::LodConfig{}, alora::SmdOptions{}, &err);
  if (!a) return e->NewStringUTF(("erro: " + err).c_str());
  r.assets[n] = a;
  std::string s = n + ": ossos=" + std::to_string(a->skeleton.size()) + " materiais=" + std::to_string(a->materials.size());
  for (size_t i = 0; i < a->lods.levels.size(); ++i) s += " lod" + std::to_string(i) + "=" + std::to_string(a->lods.levels[i].triCount()) + "tris";
  return e->NewStringUTF(s.c_str());
}
JNIEXPORT jstring JNICALL Java_com_alora_render_AloraRender_nativeGetStats(JNIEnv* e, jclass) {
  Runtime& r = rt();
  std::lock_guard<std::mutex> l(r.m);
  std::string s = "cache: ";
  if (r.cache) s += std::to_string(r.cache->count()) + " modelos, " + std::to_string(r.cache->bytes() >> 10) + " KB, hits " +
                    std::to_string(r.cache->hits()) + " misses " + std::to_string(r.cache->misses());
  return e->NewStringUTF(s.c_str());
}
}
