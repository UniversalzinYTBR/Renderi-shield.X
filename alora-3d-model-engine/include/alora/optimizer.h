#pragma once
#include "alora/mesh.h"

namespace alora {

struct OptimizeStats {
  size_t vertsBefore = 0, vertsAfter = 0, trisBefore = 0, trisAfter = 0;
  float acmrBefore = 0, acmrAfter = 0;  // misses de cache de vértices por triângulo (FIFO 32)
};

// Remove índices inválidos, vértices duplicados, triângulos degenerados/duplicados;
// reordena triângulos (Forsyth) e vértices (fetch order). Preserva winding e todos os atributos.
OptimizeStats optimizeMesh(Mesh& m, uint32_t cacheSize = 32);
float computeACMR(const Mesh& m, uint32_t cacheSize = 32);

}  // namespace alora
