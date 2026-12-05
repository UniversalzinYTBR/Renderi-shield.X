#pragma once
#include <vector>

#include "alora/mesh.h"

namespace alora {

struct LodConfig {
  std::vector<float> ratios{1.0f, 0.5f, 0.2f};       // fração de triângulos por nível
  std::vector<float> switchDist{0.f, 24.f, 64.f};    // distância (blocos) onde cada nível começa
  float blendWidth = 0.15f;                          // zona de transição (±15%)
  size_t minTris = 24;
};

struct SimplifyResult { Mesh mesh; float maxErrorRel = 0; };

// Simplificação por clusterização de vértices em grade. Clusters não cruzam ossos dominantes
// (preserva partes móveis); UV/ossos/pesos vêm de um vértice real (skinning continua válido).
SimplifyResult simplifyCluster(const Mesh& in, float targetRatio, size_t minTris = 24);

struct LodModel {
  LodConfig cfg;
  std::vector<Model> levels;
  std::vector<float> maxErrorRel;  // erro máximo de posição / diagonal do modelo, por nível
};
LodModel buildLods(const Model& m, const LodConfig& cfg);

struct LodSelection { int level = 0; int next = 0; float blend = 0; };  // blend 0..1 entre level e next
LodSelection selectLod(const LodConfig& cfg, size_t levelCount, float distance, float bias = 1.f);

}  // namespace alora
