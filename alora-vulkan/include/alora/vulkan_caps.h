// ALORA VULKAN — detecção de capacidades e fallback seguro. Pipeline de desenho completo: ver docs/STATUS.md.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace alora {
struct VulkanCaps {
  bool supported = false;
  std::string reason;  // motivo quando supported=false (usado para fallback)
  std::string deviceName;
  uint32_t apiVersion = 0, vendorId = 0, driverVersion = 0;
  uint64_t deviceLocalBytes = 0;
  uint32_t maxImageDim2D = 0, maxComputeInvocations = 0, maxPushConstants = 0;
  bool samplerAnisotropy = false, astc = false, etc2 = false, bc = false;
  bool swapchain = false, androidSurface = false, graphicsQueue = false, computeQueue = false;
  std::vector<std::string> extensions;
  std::string toString() const;
};
VulkanCaps detectVulkanCaps();
}  // namespace alora
