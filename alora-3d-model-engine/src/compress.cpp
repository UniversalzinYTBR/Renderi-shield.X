#include "alora/compress.h"

#include <cstring>

namespace alora {
namespace {
uint16_t f2h(float f) {
  uint32_t x; std::memcpy(&x, &f, 4);
  uint32_t sign = (x >> 16) & 0x8000u;
  int32_t e = int32_t((x >> 23) & 0xff) - 127 + 15;
  uint32_t m = x & 0x7fffffu;
  if (e <= 0) return static_cast<uint16_t>(sign);
  if (e >= 31) return static_cast<uint16_t>(sign | 0x7bffu);
  uint32_t h = sign | (uint32_t(e) << 10) | (m >> 13);
  if (m & 0x1000u) ++h;
  if ((h & 0x7fffu) >= 0x7c00u) h = sign | 0x7bffu;
  return static_cast<uint16_t>(h);
}
float h2f(uint16_t h) {
  uint32_t sign = uint32_t(h & 0x8000u) << 16, e = (h >> 10) & 0x1f, m = h & 0x3ff;
  uint32_t x = e == 0 ? sign : (sign | ((e - 15 + 127) << 23) | (m << 13));
  float f; std::memcpy(&f, &x, 4);
  return f;
}
float sgn(float v) { return v >= 0 ? 1.f : -1.f; }
int8_t q8(float v) { return static_cast<int8_t>(std::lround(std::clamp(v, -1.f, 1.f) * 127.f)); }
}  // namespace

bool packMesh(const Mesh& m, PackedMesh& o) {
  AABB b = m.bounds();
  o = PackedMesh{};
  o.material = m.material; o.transparent = m.transparent;
  if (!b.valid()) return true;
  o.origin = b.min;
  o.extent = {std::max(b.max.x - b.min.x, 1e-6f), std::max(b.max.y - b.min.y, 1e-6f), std::max(b.max.z - b.min.z, 1e-6f)};
  o.vertices.reserve(m.vertices.size());
  for (const Vertex& v : m.vertices) {
    PackedVertex p{};
    const float* c = &v.pos.x; const float* mn = &o.origin.x; const float* ex = &o.extent.x;
    for (int i = 0; i < 3; ++i) p.p[i] = static_cast<int16_t>(std::lround((c[i] - mn[i]) / ex[i] * 65535.f - 32768.f));
    float l1 = std::fabs(v.nrm.x) + std::fabs(v.nrm.y) + std::fabs(v.nrm.z);
    float nx = l1 > 0 ? v.nrm.x / l1 : 0, ny = l1 > 0 ? v.nrm.y / l1 : 0, nz = l1 > 0 ? v.nrm.z / l1 : 1;
    if (nz < 0) { float ox = nx; nx = (1 - std::fabs(ny)) * sgn(nx); ny = (1 - std::fabs(ox)) * sgn(ny); }
    p.n[0] = q8(nx); p.n[1] = q8(ny);
    p.uv[0] = f2h(v.u); p.uv[1] = f2h(v.v);
    for (int k = 0; k < 4; ++k) {
      if (v.bone[k] >= 256) return false;
      p.bone[k] = static_cast<uint8_t>(v.bone[k]);
      p.w[k] = static_cast<uint8_t>(std::lround(std::clamp(v.weight[k], 0.f, 1.f) * 255.f));
    }
    o.vertices.push_back(p);
  }
  if (m.vertices.size() <= 65535) for (uint32_t i : m.indices) o.idx16.push_back(static_cast<uint16_t>(i));
  else o.idx32 = m.indices;
  return true;
}

Mesh unpackMesh(const PackedMesh& p) {
  Mesh m;
  m.material = p.material; m.transparent = p.transparent;
  for (const PackedVertex& q : p.vertices) {
    Vertex v;
    v.pos = {p.origin.x + (q.p[0] + 32768.f) / 65535.f * p.extent.x, p.origin.y + (q.p[1] + 32768.f) / 65535.f * p.extent.y,
             p.origin.z + (q.p[2] + 32768.f) / 65535.f * p.extent.z};
    float nx = q.n[0] / 127.f, ny = q.n[1] / 127.f, nz = 1.f - std::fabs(nx) - std::fabs(ny);
    if (nz < 0) { float ox = nx; nx = (1 - std::fabs(ny)) * sgn(nx); ny = (1 - std::fabs(ox)) * sgn(ny); }
    v.nrm = normalize({nx, ny, nz});
    v.u = h2f(q.uv[0]); v.v = h2f(q.uv[1]);
    for (int k = 0; k < 4; ++k) { v.bone[k] = q.bone[k]; v.weight[k] = q.w[k] / 255.f; }
    m.vertices.push_back(v);
  }
  if (!p.idx16.empty()) for (uint16_t i : p.idx16) m.indices.push_back(i);
  else m.indices = p.idx32;
  return m;
}
}  // namespace alora
