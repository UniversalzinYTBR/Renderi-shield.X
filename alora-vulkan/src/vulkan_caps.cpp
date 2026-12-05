#include "alora/vulkan_caps.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <sstream>

namespace alora {

std::string VulkanCaps::toString() const {
  std::ostringstream o;
  if (!supported) { o << "Vulkan: indisponivel (" << reason << ")\n"; return o.str(); }
  o << "GPU: " << deviceName << "\nVulkan API: " << VK_VERSION_MAJOR(apiVersion) << "." << VK_VERSION_MINOR(apiVersion)
    << "\nVRAM(device-local): " << (deviceLocalBytes >> 20) << " MB\nmaxImageDim2D: " << maxImageDim2D
    << "\nmaxComputeInvocations: " << maxComputeInvocations << "\nswapchain: " << swapchain
    << " androidSurface: " << androidSurface << " compute: " << computeQueue << "\nASTC: " << astc << " ETC2: " << etc2
    << " anisotropy: " << samplerAnisotropy << "\n";
  return o.str();
}

VulkanCaps detectVulkanCaps() {
  VulkanCaps c;
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "ALORA RENDER";
  app.apiVersion = VK_API_VERSION_1_0;  // baseline 1.0: roda em GPUs limitadas
  VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ici.pApplicationInfo = &app;
  VkInstance inst = VK_NULL_HANDLE;
  if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) { c.reason = "vkCreateInstance falhou"; return c; }
  uint32_t n = 0;
  vkEnumeratePhysicalDevices(inst, &n, nullptr);
  if (n == 0) { c.reason = "nenhuma GPU Vulkan"; vkDestroyInstance(inst, nullptr); return c; }
  std::vector<VkPhysicalDevice> devs(n);
  vkEnumeratePhysicalDevices(inst, &n, devs.data());
  VkPhysicalDevice best = devs[0];
  int bestScore = -1;
  for (auto d : devs) {
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(d, &p);
    int s = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 1 : 0;
    if (s > bestScore) { bestScore = s; best = d; }
  }
  VkPhysicalDeviceProperties p;
  VkPhysicalDeviceFeatures f;
  VkPhysicalDeviceMemoryProperties mp;
  vkGetPhysicalDeviceProperties(best, &p);
  vkGetPhysicalDeviceFeatures(best, &f);
  vkGetPhysicalDeviceMemoryProperties(best, &mp);
  c.deviceName = p.deviceName;
  c.apiVersion = p.apiVersion; c.vendorId = p.vendorID; c.driverVersion = p.driverVersion;
  c.maxImageDim2D = p.limits.maxImageDimension2D;
  c.maxComputeInvocations = p.limits.maxComputeWorkGroupInvocations;
  c.maxPushConstants = p.limits.maxPushConstantsSize;
  c.samplerAnisotropy = f.samplerAnisotropy;
  c.astc = f.textureCompressionASTC_LDR; c.etc2 = f.textureCompressionETC2; c.bc = f.textureCompressionBC;
  for (uint32_t i = 0; i < mp.memoryHeapCount; ++i)
    if (mp.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) c.deviceLocalBytes = std::max<uint64_t>(c.deviceLocalBytes, mp.memoryHeaps[i].size);
  uint32_t ne = 0;
  vkEnumerateDeviceExtensionProperties(best, nullptr, &ne, nullptr);
  std::vector<VkExtensionProperties> ext(ne);
  vkEnumerateDeviceExtensionProperties(best, nullptr, &ne, ext.data());
  for (auto& e : ext) {
    c.extensions.push_back(e.extensionName);
    if (std::string(e.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME) c.swapchain = true;
  }
  uint32_t nie = 0;
  vkEnumerateInstanceExtensionProperties(nullptr, &nie, nullptr);
  std::vector<VkExtensionProperties> ie(nie);
  vkEnumerateInstanceExtensionProperties(nullptr, &nie, ie.data());
  for (auto& e : ie)
    if (std::string(e.extensionName) == "VK_KHR_android_surface") c.androidSurface = true;
  uint32_t nq = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(best, &nq, nullptr);
  std::vector<VkQueueFamilyProperties> qs(nq);
  vkGetPhysicalDeviceQueueFamilyProperties(best, &nq, qs.data());
  for (auto& q : qs) {
    if (q.queueFlags & VK_QUEUE_GRAPHICS_BIT) c.graphicsQueue = true;
    if (q.queueFlags & VK_QUEUE_COMPUTE_BIT) c.computeQueue = true;
  }
  vkDestroyInstance(inst, nullptr);
  if (!c.graphicsQueue) { c.reason = "sem fila de graficos"; return c; }
  if (!c.swapchain) { c.reason = "VK_KHR_swapchain ausente"; return c; }
  c.supported = true;
  return c;
}

}  // namespace alora
