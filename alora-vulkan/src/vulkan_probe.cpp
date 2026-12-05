#include "alora/vulkan_probe.h"

#include <dlfcn.h>

#include <cstring>
#include <sstream>
#include <vector>

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

namespace alora {

std::string VulkanProbe::text() const {
  std::ostringstream o;
  if (!deviceOk) {
    o << "Vulkan: indisponivel (" << (reason.empty() ? "motivo desconhecido" : reason) << ")";
    return o.str();
  }
  o << "Vulkan: dispositivo de teste criado em " << deviceName << " (API " << VK_VERSION_MAJOR(apiVersion) << "."
    << VK_VERSION_MINOR(apiVersion) << ", " << deviceLocalMB << " MB, swapchain=" << swapchain << ", android_surface="
    << androidSurface << ", compute=" << computeQueue << "). Backend de desenho Vulkan ainda nao implementado";
  return o.str();
}

VulkanProbe probeVulkan() {
  VulkanProbe r;
  void* lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
  if (!lib) { r.reason = "libvulkan.so nao encontrada neste aparelho"; return r; }
  r.loaderFound = true;
  PFN_vkGetInstanceProcAddr gipa = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(lib, "vkGetInstanceProcAddr"));
  if (!gipa) { r.reason = "vkGetInstanceProcAddr ausente"; return r; }
  PFN_vkCreateInstance createInstance = reinterpret_cast<PFN_vkCreateInstance>(gipa(nullptr, "vkCreateInstance"));
  PFN_vkEnumerateInstanceExtensionProperties enumInstExt =
      reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(gipa(nullptr, "vkEnumerateInstanceExtensionProperties"));
  if (!createInstance) { r.reason = "vkCreateInstance ausente"; return r; }
  if (enumInstExt) {
    uint32_t n = 0;
    enumInstExt(nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> ext(n);
    if (n && enumInstExt(nullptr, &n, ext.data()) == VK_SUCCESS)
      for (uint32_t i = 0; i < n; ++i)
        if (std::strcmp(ext[i].extensionName, "VK_KHR_android_surface") == 0) r.androidSurface = true;
  }
  VkApplicationInfo app{};
  app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app.pApplicationName = "ALORA";
  app.apiVersion = VK_API_VERSION_1_0;
  VkInstanceCreateInfo ici{};
  ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  ici.pApplicationInfo = &app;
  VkInstance inst = VK_NULL_HANDLE;
  VkResult res = createInstance(&ici, nullptr, &inst);
  if (res != VK_SUCCESS || inst == VK_NULL_HANDLE) {
    r.reason = "vkCreateInstance falhou (codigo " + std::to_string(static_cast<int>(res)) + ")";
    return r;
  }
  r.instanceOk = true;
#define LOADI(name) PFN_##name name = reinterpret_cast<PFN_##name>(gipa(inst, #name))
  LOADI(vkDestroyInstance);
  LOADI(vkEnumeratePhysicalDevices);
  LOADI(vkGetPhysicalDeviceProperties);
  LOADI(vkGetPhysicalDeviceMemoryProperties);
  LOADI(vkGetPhysicalDeviceQueueFamilyProperties);
  LOADI(vkEnumerateDeviceExtensionProperties);
  LOADI(vkCreateDevice);
  LOADI(vkGetDeviceProcAddr);
#undef LOADI
  if (!vkDestroyInstance) { r.reason = "vkDestroyInstance ausente"; return r; }
  if (!vkEnumeratePhysicalDevices || !vkGetPhysicalDeviceProperties || !vkGetPhysicalDeviceMemoryProperties ||
      !vkGetPhysicalDeviceQueueFamilyProperties || !vkEnumerateDeviceExtensionProperties || !vkCreateDevice || !vkGetDeviceProcAddr) {
    r.reason = "funcoes do loader ausentes";
    vkDestroyInstance(inst, nullptr);
    return r;
  }
  uint32_t count = 0;
  vkEnumeratePhysicalDevices(inst, &count, nullptr);
  if (count == 0) { r.reason = "nenhuma GPU com driver Vulkan"; vkDestroyInstance(inst, nullptr); return r; }
  std::vector<VkPhysicalDevice> devs(count);
  vkEnumeratePhysicalDevices(inst, &count, devs.data());
  VkPhysicalDevice pd = devs[0];
  VkPhysicalDeviceProperties props;
  vkGetPhysicalDeviceProperties(pd, &props);
  r.deviceName = props.deviceName;
  r.apiVersion = props.apiVersion;
  VkPhysicalDeviceMemoryProperties mem;
  vkGetPhysicalDeviceMemoryProperties(pd, &mem);
  for (uint32_t i = 0; i < mem.memoryHeapCount; ++i)
    if (mem.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
      r.deviceLocalMB = std::max<uint64_t>(r.deviceLocalMB, mem.memoryHeaps[i].size >> 20);
  uint32_t ne = 0;
  vkEnumerateDeviceExtensionProperties(pd, nullptr, &ne, nullptr);
  std::vector<VkExtensionProperties> dext(ne);
  if (ne && vkEnumerateDeviceExtensionProperties(pd, nullptr, &ne, dext.data()) == VK_SUCCESS)
    for (uint32_t i = 0; i < ne; ++i)
      if (std::strcmp(dext[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) r.swapchain = true;
  uint32_t nq = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, nullptr);
  std::vector<VkQueueFamilyProperties> qf(nq);
  vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qf.data());
  int gfx = -1;
  for (uint32_t i = 0; i < nq; ++i) {
    if ((qf[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && gfx < 0) gfx = static_cast<int>(i);
    if (qf[i].queueFlags & VK_QUEUE_COMPUTE_BIT) r.computeQueue = true;
  }
  r.graphicsQueue = gfx >= 0;
  if (gfx < 0) { r.reason = "sem fila grafica"; vkDestroyInstance(inst, nullptr); return r; }
  float prio = 1.0f;
  VkDeviceQueueCreateInfo qci{};
  qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  qci.queueFamilyIndex = static_cast<uint32_t>(gfx);
  qci.queueCount = 1;
  qci.pQueuePriorities = &prio;
  const char* exts[1] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  VkDeviceCreateInfo dci{};
  dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  dci.queueCreateInfoCount = 1;
  dci.pQueueCreateInfos = &qci;
  if (r.swapchain) { dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = exts; }
  VkDevice dev = VK_NULL_HANDLE;
  res = vkCreateDevice(pd, &dci, nullptr, &dev);
  if (res != VK_SUCCESS || dev == VK_NULL_HANDLE) {
    r.reason = "vkCreateDevice falhou (codigo " + std::to_string(static_cast<int>(res)) + ")";
  } else {
    r.deviceOk = true;
    PFN_vkDestroyDevice destroyDev = reinterpret_cast<PFN_vkDestroyDevice>(vkGetDeviceProcAddr(dev, "vkDestroyDevice"));
    if (destroyDev) destroyDev(dev, nullptr);
  }
  vkDestroyInstance(inst, nullptr);
  return r;  // libvulkan.so permanece carregada de propósito (drivers podem manter threads internas)
}

}  // namespace alora
