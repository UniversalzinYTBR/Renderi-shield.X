#include "alora/mesh.h"

namespace alora {

Mesh makeUVSphere(int segments, int rings, int bones) {
  Mesh m;
  const float PI = 3.14159265358979f;
  bones = std::max(1, bones);
  for (int r = 0; r <= rings; ++r) {
    float phi = PI * float(r) / float(rings);
    for (int s = 0; s <= segments; ++s) {
      float th = 2 * PI * float(s) / float(segments);
      Vertex v;
      v.nrm = {std::sin(phi) * std::cos(th), std::cos(phi), std::sin(phi) * std::sin(th)};
      v.pos = v.nrm * 0.5f;
      v.u = float(s) / float(segments);
      v.v = float(r) / float(rings);
      v.bone[0] = static_cast<uint16_t>(std::min(bones - 1, r * bones / (rings + 1)));
      m.vertices.push_back(v);
    }
  }
  for (int r = 0; r < rings; ++r)
    for (int s = 0; s < segments; ++s) {
      uint32_t a = r * (segments + 1) + s, b = a + segments + 1;
      if (r != 0) { m.indices.push_back(a); m.indices.push_back(b); m.indices.push_back(a + 1); }
      if (r != rings - 1) { m.indices.push_back(a + 1); m.indices.push_back(b); m.indices.push_back(b + 1); }
    }
  return m;
}

Mesh makeGrid(int n, bool shuffleTriangles, bool unindexed) {
  Mesh base;
  for (int y = 0; y < n; ++y)
    for (int x = 0; x < n; ++x) {
      Vertex v;
      v.pos = {float(x), float(y), 0};
      v.nrm = {0, 0, 1};
      v.u = float(x) / float(n - 1);
      v.v = float(y) / float(n - 1);
      base.vertices.push_back(v);
    }
  std::vector<uint32_t> tris;
  for (int y = 0; y + 1 < n; ++y)
    for (int x = 0; x + 1 < n; ++x) {
      uint32_t a = y * n + x, b = a + 1, c = a + n, d = c + 1;
      uint32_t t[6] = {a, b, c, b, d, c};
      tris.insert(tris.end(), t, t + 6);
    }
  if (shuffleTriangles) {
    uint32_t seed = 12345;
    size_t T = tris.size() / 3;
    for (size_t i = T; i > 1; --i) {
      seed = seed * 1664525u + 1013904223u;
      size_t j = (seed >> 8) % i;
      for (int k = 0; k < 3; ++k) std::swap(tris[3 * (i - 1) + k], tris[3 * j + k]);
    }
  }
  if (!unindexed) { base.indices = tris; return base; }
  Mesh out;
  for (uint32_t idx : tris) { out.indices.push_back(uint32_t(out.vertices.size())); out.vertices.push_back(base.vertices[idx]); }
  return out;
}

}  // namespace alora
