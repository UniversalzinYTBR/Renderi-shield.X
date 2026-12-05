#pragma once
#include <vector>

#include "alora/core.h"

namespace alora {

struct DrawItem {
  uint32_t entityId = 0;
  uint32_t model = 0;
  uint8_t lod = 0;
  uint32_t material = 0;
  uint32_t animKey = 0;       // mesma pose/animação (0 = sem esqueleto) => pode compartilhar instância
  bool transparent = false;
  bool uniqueEffects = false; // efeito individual (brilho, dano, shiny...) => nunca agrupa
  float dist = 0;
  AABB bounds;                // em espaço de mundo
};

struct DrawBatch { uint32_t model, material, first, count; uint8_t lod; bool instanced; };

struct BatchResult {
  std::vector<DrawItem> ordered;   // ordem final de desenho
  std::vector<DrawBatch> batches;
  size_t culled = 0, visible = 0;
};

// Frustum + distância; opacos compatíveis viram instâncias; transparentes ordenados trás->frente, sem agrupar.
// Occlusion culling NÃO está implementado.
BatchResult buildBatches(const std::vector<DrawItem>& items, const Frustum& fr, float maxDist,
                         bool allowInstancing = true);

}  // namespace alora
