// ALORA CONFIG — configurações independentes (formato texto chave=valor).
#pragma once
#include <string>

namespace alora {

struct Config {
  int modelQuality = 2;      // 0..3
  bool pokemonLod = true;
  float lodBias = 1.0f;      // >1 mantém detalhe por mais distância
  int animQuality = 2;       // 0..3 (0 = atualiza menos)
  float entityDistance = 64; // blocos
  int textureQuality = 2;    // 0..3
  int lighting = 2;          // 0..3
  bool shadows = false;
  int particles = 1;         // 0..2
  int water = 1;             // 0..2
  int renderDistance = 8;    // chunks
  int threads = 0;           // 0 = automático
  bool gpuCompute = false;
  int modelCacheMB = 128;
  int fpsLimit = 0;          // 0 = sem limite
  bool vulkanProbe = true;   // testa se o aparelho tem Vulkan real (so diagnostico)

  void clamp();
  std::string serialize() const;
  static Config parse(const std::string& text);
  static Config preset(const std::string& name);  // "low", "balanced", "high"
};

}  // namespace alora
