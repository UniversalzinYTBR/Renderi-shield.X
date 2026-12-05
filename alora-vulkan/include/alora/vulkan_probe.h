// ALORA VULKAN — sonda de suporte real: carrega libvulkan.so em tempo de execução, cria instância e dispositivo
// lógico de teste e os destrói. NÃO desenha nem apresenta quadros (backend de desenho Vulkan não implementado).
#pragma once
#include <cstdint>
#include <string>

namespace alora {
struct VulkanProbe {
  bool loaderFound = false, instanceOk = false, deviceOk = false;
  uint32_t apiVersion = 0;
  std::string deviceName, reason;
  uint64_t deviceLocalMB = 0;
  bool swapchain = false, androidSurface = false, graphicsQueue = false, computeQueue = false;
  std::string text() const;
};
VulkanProbe probeVulkan();
}  // namespace alora
