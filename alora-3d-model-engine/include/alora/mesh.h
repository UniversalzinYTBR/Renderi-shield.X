// ALORA 3D MODEL ENGINE — estruturas de malha.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "alora/core.h"

namespace alora {

struct Vertex {
  Vec3 pos, nrm;
  float u = 0, v = 0;
  uint16_t bone[4] = {0, 0, 0, 0};
  float weight[4] = {1, 0, 0, 0};
};
static_assert(sizeof(Vertex) == 56, "Vertex deve ser compacto (sem padding) para hash/memcmp");

struct Mesh {
  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;  // triângulos
  uint32_t material = 0;
  bool transparent = false;
  size_t triCount() const { return indices.size() / 3; }
  AABB bounds() const {
    AABB b;
    for (const auto& v : vertices) b.expand(v.pos);
    return b;
  }
  size_t bytes() const { return vertices.size() * sizeof(Vertex) + indices.size() * sizeof(uint32_t); }
};

struct Model {
  std::string name;
  std::vector<Mesh> meshes;
  size_t bytes() const { size_t s = 0; for (auto& m : meshes) s += m.bytes(); return s; }
  size_t triCount() const { size_t s = 0; for (auto& m : meshes) s += m.triCount(); return s; }
};

// Geradores procedurais (testes, benchmark e auto-teste no aparelho).
Mesh makeUVSphere(int segments, int rings, int bones);
Mesh makeGrid(int n, bool shuffleTriangles, bool unindexed);

}  // namespace alora
