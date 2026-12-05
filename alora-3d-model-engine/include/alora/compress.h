#pragma once
#include "alora/mesh.h"

namespace alora {
// Vértice compactado: 20 bytes (vs 56). pos int16 quantizado no AABB, normal octaédrica int8, UV half, ossos/pesos uint8.
struct PackedVertex { int16_t p[3]; int8_t n[2]; uint16_t uv[2]; uint8_t bone[4]; uint8_t w[4]; };
static_assert(sizeof(PackedVertex) == 20, "PackedVertex deve ter 20 bytes");

struct PackedMesh {
  Vec3 origin, extent;
  std::vector<PackedVertex> vertices;
  std::vector<uint16_t> idx16;  // usado se vertices <= 65535
  std::vector<uint32_t> idx32;
  uint32_t material = 0;
  bool transparent = false;
  size_t bytes() const { return vertices.size() * sizeof(PackedVertex) + idx16.size() * 2 + idx32.size() * 4; }
};
// Falha (false) se algum osso >= 256.
bool packMesh(const Mesh& m, PackedMesh& out);
Mesh unpackMesh(const PackedMesh& p);
}  // namespace alora
