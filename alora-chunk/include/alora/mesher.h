#pragma once
#include "alora/chunk.h"

namespace alora {
struct ChunkVertex { uint16_t x, y, z; uint8_t ao, face; uint16_t tile; };  // 10 bytes; x,y,z em unidades de bloco
static_assert(sizeof(ChunkVertex) == 10, "ChunkVertex deve ter 10 bytes");

struct ChunkMesh {
  std::vector<ChunkVertex> opaqueV, transV;
  std::vector<uint32_t> opaqueI, transI;
  uint32_t faces = 0;
  int topY = 0;
  size_t bytes() const { return (opaqueV.size() + transV.size()) * sizeof(ChunkVertex) + (opaqueI.size() + transI.size()) * 4; }
  bool empty() const { return opaqueI.empty() && transI.empty(); }
};

struct Neighborhood { ChunkPtr c[3][3]; };  // [dx+1][dz+1]; c[1][1] = chunk central; ausentes = ar

// Mesh com culling de faces (inclui bordas entre chunks) e oclusão ambiente por vértice (0..3, 3 = claro).
ChunkMesh meshChunk(const Neighborhood& nb, const BlockRegistry& reg);
}  // namespace alora
