#include "alora/lod.h"

#include <array>
#include <set>
#include <unordered_map>

#include "alora/optimizer.h"

namespace alora {
namespace {

struct CellKey {
  int32_t x, y, z;
  uint16_t b;
  bool operator==(const CellKey& o) const { return x == o.x && y == o.y && z == o.z && b == o.b; }
};
struct CellHash {
  size_t operator()(const CellKey& k) const {
    uint64_t h = (uint64_t)(uint32_t)k.x * 73856093ull ^ (uint64_t)(uint32_t)k.y * 19349663ull ^
                 (uint64_t)(uint32_t)k.z * 83492791ull ^ (uint64_t)k.b * 2654435761ull;
    return static_cast<size_t>(h);
  }
};

uint16_t dominantBone(const Vertex& v) {
  int bi = 0;
  for (int i = 1; i < 4; ++i) if (v.weight[i] > v.weight[bi]) bi = i;
  return v.bone[bi];
}

struct ClusterOut { Mesh mesh; float maxErr = 0; size_t tris = 0; };

ClusterOut cluster(const Mesh& in, const AABB& bb, float cell) {
  struct Acc { Vec3 p, n; uint32_t count = 0, owner = 0; float ownerD = 1e30f; };
  std::unordered_map<CellKey, uint32_t, CellHash> ids;
  std::vector<Acc> acc;
  std::vector<uint32_t> cid(in.vertices.size());
  float inv = 1.f / cell;
  for (size_t i = 0; i < in.vertices.size(); ++i) {
    const Vertex& v = in.vertices[i];
    CellKey k{(int32_t)std::floor((v.pos.x - bb.min.x) * inv), (int32_t)std::floor((v.pos.y - bb.min.y) * inv),
              (int32_t)std::floor((v.pos.z - bb.min.z) * inv), dominantBone(v)};
    auto it = ids.find(k);
    if (it == ids.end()) { it = ids.emplace(k, (uint32_t)acc.size()).first; acc.emplace_back(); }
    Acc& a = acc[it->second];
    a.p = a.p + v.pos; a.n = a.n + v.nrm; a.count++;
    cid[i] = it->second;
  }
  ClusterOut out;
  for (size_t i = 0; i < in.vertices.size(); ++i) {
    Acc& a = acc[cid[i]];
    Vec3 avg = a.p * (1.f / float(a.count));
    Vec3 d = in.vertices[i].pos - avg;
    float dd = dot(d, d);
    out.maxErr = std::max(out.maxErr, std::sqrt(dd));
    if (dd < a.ownerD) { a.ownerD = dd; a.owner = (uint32_t)i; }
  }
  out.mesh.material = in.material;
  out.mesh.transparent = in.transparent;
  out.mesh.vertices.reserve(acc.size());
  for (auto& a : acc) {
    Vertex v = in.vertices[a.owner];
    v.pos = a.p * (1.f / float(a.count));
    Vec3 n = normalize(a.n);
    if (dot(n, n) > 0.5f) v.nrm = n;
    out.mesh.vertices.push_back(v);
  }
  std::set<std::array<uint32_t, 3>> seen;
  for (size_t i = 0; i + 2 < in.indices.size(); i += 3) {
    uint32_t a = cid[in.indices[i]], b = cid[in.indices[i + 1]], c = cid[in.indices[i + 2]];
    if (a == b || b == c || a == c) continue;
    std::array<uint32_t, 3> key{a, b, c};
    if (b < a && b < c) key = {b, c, a};
    else if (c < a && c < b) key = {c, a, b};
    if (!seen.insert(key).second) continue;
    out.mesh.indices.push_back(a); out.mesh.indices.push_back(b); out.mesh.indices.push_back(c);
  }
  out.tris = out.mesh.indices.size() / 3;
  return out;
}

}  // namespace

SimplifyResult simplifyCluster(const Mesh& in, float targetRatio, size_t minTris) {
  SimplifyResult r;
  AABB bb = in.bounds();
  size_t T = in.triCount();
  float diag = length(bb.size());
  size_t target = std::max<size_t>(minTris, static_cast<size_t>(float(T) * targetRatio));
  if (T <= minTris || targetRatio >= 0.999f || diag <= 0.f) { r.mesh = in; return r; }
  float lo = diag / 2048.f, hi = diag;
  for (int it = 0; it < 24; ++it) {
    float mid = 0.5f * (lo + hi);
    if (cluster(in, bb, mid).tris >= target) lo = mid; else hi = mid;
  }
  ClusterOut c = cluster(in, bb, lo);
  optimizeMesh(c.mesh);
  r.mesh = std::move(c.mesh);
  r.maxErrorRel = c.maxErr / diag;
  return r;
}

LodModel buildLods(const Model& m, const LodConfig& cfg) {
  LodModel out;
  out.cfg = cfg;
  for (size_t l = 0; l < cfg.ratios.size(); ++l) {
    Model lm;
    lm.name = m.name + "#lod" + std::to_string(l);
    float err = 0;
    for (const Mesh& mesh : m.meshes) {
      if (cfg.ratios[l] >= 0.999f) {
        Mesh copy = mesh;
        optimizeMesh(copy);
        lm.meshes.push_back(std::move(copy));
      } else {
        SimplifyResult s = simplifyCluster(mesh, cfg.ratios[l], cfg.minTris);
        err = std::max(err, s.maxErrorRel);
        lm.meshes.push_back(std::move(s.mesh));
      }
    }
    out.levels.push_back(std::move(lm));
    out.maxErrorRel.push_back(err);
  }
  return out;
}

LodSelection selectLod(const LodConfig& cfg, size_t levelCount, float distance, float bias) {
  if (levelCount == 0) return {};
  float d = distance / std::max(0.05f, bias);
  for (size_t i = 1; i < levelCount && i < cfg.switchDist.size(); ++i) {
    float t = cfg.switchDist[i], lo = t * (1.f - cfg.blendWidth), hi = t * (1.f + cfg.blendWidth);
    if (d < lo) return {int(i - 1), int(i - 1), 0.f};
    if (d < hi) return {int(i - 1), int(i), (d - lo) / (hi - lo)};
  }
  int last = int(std::min(levelCount, cfg.switchDist.size())) - 1;
  return {std::max(0, last), std::max(0, last), 0.f};
}

}  // namespace alora
