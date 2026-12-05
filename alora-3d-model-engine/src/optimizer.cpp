#include "alora/optimizer.h"

#include <array>
#include <cstring>
#include <set>
#include <unordered_map>

namespace alora {
namespace {

uint64_t hashVertex(const Vertex& v) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
  uint64_t h = 1469598103934665603ull;
  for (size_t i = 0; i < sizeof(Vertex); ++i) { h ^= p[i]; h *= 1099511628211ull; }
  return h;
}

void filterInvalid(Mesh& m) {
  std::vector<uint32_t> out;
  size_t n = m.vertices.size();
  out.reserve(m.indices.size());
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
    if (m.indices[i] >= n || m.indices[i + 1] >= n || m.indices[i + 2] >= n) continue;
    out.insert(out.end(), m.indices.begin() + i, m.indices.begin() + i + 3);
  }
  m.indices.swap(out);
}

void dedupeVertices(Mesh& m) {
  std::unordered_map<uint64_t, std::vector<uint32_t>> buckets;
  buckets.reserve(m.vertices.size());
  std::vector<uint32_t> remap(m.vertices.size());
  std::vector<Vertex> out;
  out.reserve(m.vertices.size());
  for (size_t i = 0; i < m.vertices.size(); ++i) {
    auto& b = buckets[hashVertex(m.vertices[i])];
    int64_t found = -1;
    for (uint32_t idx : b)
      if (std::memcmp(&out[idx], &m.vertices[i], sizeof(Vertex)) == 0) { found = idx; break; }
    if (found < 0) { found = static_cast<int64_t>(out.size()); out.push_back(m.vertices[i]); b.push_back(static_cast<uint32_t>(found)); }
    remap[i] = static_cast<uint32_t>(found);
  }
  for (auto& ix : m.indices) ix = remap[ix];
  m.vertices.swap(out);
}

void removeDegenerateAndDuplicateTris(Mesh& m) {
  std::vector<uint32_t> out;
  std::set<std::array<uint32_t, 3>> seen;
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
    uint32_t a = m.indices[i], b = m.indices[i + 1], c = m.indices[i + 2];
    if (a == b || b == c || a == c) continue;
    Vec3 cr = cross(m.vertices[b].pos - m.vertices[a].pos, m.vertices[c].pos - m.vertices[a].pos);
    if (dot(cr, cr) < 1e-20f) continue;
    std::array<uint32_t, 3> key{a, b, c};  // rotação canônica preserva winding
    if (b < a && b < c) key = {b, c, a};
    else if (c < a && c < b) key = {c, a, b};
    if (!seen.insert(key).second) continue;
    out.push_back(a); out.push_back(b); out.push_back(c);
  }
  m.indices.swap(out);
}

float cacheScore(int pos, int cs) {
  if (pos < 0) return 0.f;
  if (pos < 3) return 0.75f;
  float s = 1.f - float(pos - 3) / float(cs - 3);
  return std::pow(s, 1.5f);
}

void vertexCacheOptimize(Mesh& m, int cs) {
  size_t V = m.vertices.size(), T = m.indices.size() / 3;
  if (T == 0) return;
  std::vector<uint32_t> start(V + 1, 0), adj(m.indices.size());
  for (uint32_t ix : m.indices) start[ix + 1]++;
  for (size_t v = 0; v < V; ++v) start[v + 1] += start[v];
  {
    std::vector<uint32_t> fill(start.begin(), start.end() - 1);
    for (size_t t = 0; t < T; ++t)
      for (int k = 0; k < 3; ++k) adj[fill[m.indices[3 * t + k]]++] = static_cast<uint32_t>(t);
  }
  std::vector<int> live(V), pos(V, -1);
  for (size_t v = 0; v < V; ++v) live[v] = static_cast<int>(start[v + 1] - start[v]);
  std::vector<char> added(T, 0);
  std::vector<uint32_t> out, cache;
  out.reserve(m.indices.size());
  size_t cursor = 0;
  auto vscore = [&](uint32_t v) {
    return live[v] <= 0 ? -1.f : cacheScore(pos[v], cs) + 2.f * std::pow(float(live[v]), -0.5f);
  };
  for (size_t emitted = 0; emitted < T; ++emitted) {
    int64_t best = -1;
    float bs = -1e9f;
    for (uint32_t v : cache)
      for (uint32_t k = start[v]; k < start[v + 1]; ++k) {
        uint32_t t = adj[k];
        if (added[t]) continue;
        float s = vscore(m.indices[3 * t]) + vscore(m.indices[3 * t + 1]) + vscore(m.indices[3 * t + 2]);
        if (s > bs) { bs = s; best = t; }
      }
    if (best < 0) {
      while (added[cursor]) ++cursor;
      best = static_cast<int64_t>(cursor);
    }
    added[best] = 1;
    uint32_t tri[3] = {m.indices[3 * best], m.indices[3 * best + 1], m.indices[3 * best + 2]};
    out.insert(out.end(), tri, tri + 3);
    for (uint32_t v : tri) live[v]--;
    std::vector<uint32_t> nc;
    for (uint32_t v : tri) if (std::find(nc.begin(), nc.end(), v) == nc.end()) nc.push_back(v);
    for (uint32_t v : cache) { pos[v] = -1; if (std::find(tri, tri + 3, v) == tri + 3) nc.push_back(v); }
    if (nc.size() > static_cast<size_t>(cs)) nc.resize(cs);
    for (size_t i = 0; i < nc.size(); ++i) pos[nc[i]] = static_cast<int>(i);
    cache.swap(nc);
  }
  m.indices.swap(out);
}

void fetchReorder(Mesh& m) {
  std::vector<uint32_t> remap(m.vertices.size(), ~0u);
  std::vector<Vertex> out;
  out.reserve(m.vertices.size());
  for (auto& ix : m.indices) {
    if (remap[ix] == ~0u) { remap[ix] = static_cast<uint32_t>(out.size()); out.push_back(m.vertices[ix]); }
    ix = remap[ix];
  }
  m.vertices.swap(out);
}

}  // namespace

float computeACMR(const Mesh& m, uint32_t cs) {
  size_t T = m.indices.size() / 3;
  if (T == 0) return 0.f;
  std::vector<uint32_t> ring(cs, ~0u);
  size_t head = 0, misses = 0;
  for (uint32_t ix : m.indices) {
    bool hit = false;
    for (uint32_t r : ring) if (r == ix) { hit = true; break; }
    if (!hit) { ++misses; ring[head] = ix; head = (head + 1) % cs; }
  }
  return float(misses) / float(T);
}

OptimizeStats optimizeMesh(Mesh& m, uint32_t cacheSize) {
  OptimizeStats s;
  s.vertsBefore = m.vertices.size();
  s.trisBefore = m.triCount();
  filterInvalid(m);
  s.acmrBefore = computeACMR(m, cacheSize);
  dedupeVertices(m);
  removeDegenerateAndDuplicateTris(m);
  vertexCacheOptimize(m, static_cast<int>(std::max<uint32_t>(cacheSize, 8)));
  fetchReorder(m);
  s.vertsAfter = m.vertices.size();
  s.trisAfter = m.triCount();
  s.acmrAfter = computeACMR(m, cacheSize);
  return s;
}

}  // namespace alora
