#include "alora/chunk_manager.h"

#include <cstdio>

namespace alora {
namespace {
int floorDiv(int a, int b) { int q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
}  // namespace

ChunkManager::ChunkManager(const BlockRegistry& reg, ThreadPool* pool, size_t budget) : reg_(reg), pool_(pool), budget_(budget) {
  if (!pool_) { own_ = std::make_unique<ThreadPool>(1); pool_ = own_.get(); }
}
ChunkManager::~ChunkManager() { waitInflight(); }
void ChunkManager::setGenerator(Generator g) { std::lock_guard<std::mutex> l(m_); gen_ = std::move(g); }
void ChunkManager::setRenderDistance(int c) { std::lock_guard<std::mutex> l(m_); rd_ = std::max(1, c); eff_ = rd_; }
void ChunkManager::setMaxInflight(int n) { std::lock_guard<std::mutex> l(m_); maxInflight_ = std::max(1, n); }
void ChunkManager::waitInflight() { std::unique_lock<std::mutex> l(m_); cv_.wait(l, [&] { return inflight_ == 0; }); }

void ChunkManager::markDirtyLocked(ChunkCoord c) {
  auto it = map_.find(c);
  if (it != map_.end()) { it->second.dirty = true; it->second.version++; }
}
void ChunkManager::insertLocked(ChunkCoord c, std::shared_ptr<ChunkData> d) {
  Entry e; e.data = std::move(d);
  map_[c] = std::move(e);
  for (int dz = -1; dz <= 1; ++dz) for (int dx = -1; dx <= 1; ++dx) if (dx || dz) markDirtyLocked({c.x + dx, c.z + dz});
}
void ChunkManager::setChunk(ChunkCoord c, std::shared_ptr<ChunkData> d) { std::lock_guard<std::mutex> l(m_); insertLocked(c, std::move(d)); }

void ChunkManager::update(Vec3 cam) {
  std::lock_guard<std::mutex> l(m_);
  int ccx = floorDiv(int(std::floor(cam.x)), CHUNK_W), ccz = floorDiv(int(std::floor(cam.z)), CHUNK_W);
  auto distTo = [&](ChunkCoord c) { float dx = float(c.x - ccx), dz = float(c.z - ccz); return std::sqrt(dx * dx + dz * dz); };
  // orçamento: ajusta distância efetiva
  size_t total = 0;
  for (auto& kv : map_) if (kv.second.mesh) total += kv.second.mesh->bytes();
  if (total > budget_ && eff_ > 2) --eff_;
  else if (total < budget_ * 7 / 10 && eff_ < rd_) ++eff_;
  for (auto it = map_.begin(); it != map_.end();) {
    if (distTo(it->first) > float(eff_) + 1.5f) it = map_.erase(it); else ++it;
  }
  struct Cand { float d; ChunkCoord c; bool gen; };
  std::vector<Cand> cands;
  for (int dz = -eff_; dz <= eff_; ++dz)
    for (int dx = -eff_; dx <= eff_; ++dx) {
      ChunkCoord c{ccx + dx, ccz + dz};
      float d = distTo(c);
      if (d > float(eff_)) continue;
      auto it = map_.find(c);
      if (it == map_.end()) { if (gen_ && !generating_.count(c)) cands.push_back({d, c, true}); }
      else if (it->second.dirty && !it->second.meshing) cands.push_back({d, c, false});
    }
  std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.d < b.d; });
  for (const Cand& cd : cands) {
    if (inflight_ >= size_t(maxInflight_)) break;
    if (cd.gen) {
      generating_.insert(cd.c); ++inflight_; ++genJobs_;
      Generator g = gen_; ChunkCoord c = cd.c;
      pool_->submit([this, g, c] {
        auto data = g(c);
        std::lock_guard<std::mutex> lk(m_);
        --inflight_; generating_.erase(c);
        if (data) insertLocked(c, data);
        cv_.notify_all();
      });
    } else {
      Entry& e = map_[cd.c];
      Neighborhood nb;
      for (int dz = -1; dz <= 1; ++dz) for (int dx = -1; dx <= 1; ++dx) {
        auto it = map_.find({cd.c.x + dx, cd.c.z + dz});
        if (it != map_.end()) nb.c[dx + 1][dz + 1] = it->second.data;
      }
      e.meshing = true; ++inflight_; ++meshJobs_;
      uint64_t ver = e.version; ChunkCoord c = cd.c;
      pool_->submit([this, nb, ver, c] {
        auto mesh = std::make_shared<ChunkMesh>(meshChunk(nb, reg_));
        std::lock_guard<std::mutex> lk(m_);
        --inflight_;
        auto it = map_.find(c);
        if (it != map_.end()) { it->second.meshing = false; it->second.mesh = mesh; it->second.dirty = (it->second.version != ver); }
        cv_.notify_all();
      });
    }
  }
}

void ChunkManager::setBlock(int wx, int y, int wz, uint16_t id) {
  if (y < 0 || y >= CHUNK_H) return;
  std::lock_guard<std::mutex> l(m_);
  ChunkCoord c{floorDiv(wx, CHUNK_W), floorDiv(wz, CHUNK_W)};
  auto it = map_.find(c);
  if (it == map_.end()) return;
  Entry& e = it->second;
  if (e.data.use_count() > 1) e.data = std::make_shared<ChunkData>(*e.data);  // copy-on-write (jobs usam o snapshot)
  int lx = wx - c.x * CHUNK_W, lz = wz - c.z * CHUNK_W;
  e.data->set(lx, y, lz, id);
  e.dirty = true; e.version++;
  int ex = lx == 0 ? -1 : lx == CHUNK_W - 1 ? 1 : 0, ez = lz == 0 ? -1 : lz == CHUNK_W - 1 ? 1 : 0;
  if (ex) markDirtyLocked({c.x + ex, c.z});
  if (ez) markDirtyLocked({c.x, c.z + ez});
  if (ex && ez) markDirtyLocked({c.x + ex, c.z + ez});
}

uint16_t ChunkManager::getBlock(int wx, int y, int wz) const {
  if (y < 0 || y >= CHUNK_H) return 0;
  std::lock_guard<std::mutex> l(m_);
  ChunkCoord c{floorDiv(wx, CHUNK_W), floorDiv(wz, CHUNK_W)};
  auto it = map_.find(c);
  return it == map_.end() ? 0 : it->second.data->get(wx - c.x * CHUNK_W, y, wz - c.z * CHUNK_W);
}

void ChunkManager::collectVisible(const Frustum& fr, Vec3 cam, std::vector<Visible>& op, std::vector<Visible>& tr) const {
  op.clear(); tr.clear();
  std::lock_guard<std::mutex> l(m_);
  for (const auto& kv : map_) {
    const Entry& e = kv.second;
    if (!e.mesh || e.mesh->empty()) continue;
    AABB b;
    b.expand({float(kv.first.x * CHUNK_W), 0, float(kv.first.z * CHUNK_W)});
    b.expand({float((kv.first.x + 1) * CHUNK_W), float(std::max(1, e.mesh->topY)), float((kv.first.z + 1) * CHUNK_W)});
    if (!fr.intersects(b)) continue;
    Vec3 ctr{(b.min.x + b.max.x) * .5f, (b.min.y + b.max.y) * .5f, (b.min.z + b.max.z) * .5f};
    float d = length(ctr - cam);
    if (!e.mesh->opaqueI.empty()) op.push_back({kv.first, e.mesh, d});
    if (!e.mesh->transI.empty()) tr.push_back({kv.first, e.mesh, d});
  }
  std::sort(op.begin(), op.end(), [](const Visible& a, const Visible& b) { return a.dist < b.dist; });
  std::sort(tr.begin(), tr.end(), [](const Visible& a, const Visible& b) { return a.dist > b.dist; });
}

ChunkManager::Stats ChunkManager::stats() const {
  std::lock_guard<std::mutex> l(m_);
  Stats s;
  s.loaded = map_.size(); s.inflight = inflight_; s.meshJobs = meshJobs_; s.genJobs = genJobs_; s.effectiveDistance = eff_;
  for (const auto& kv : map_) if (kv.second.mesh) { ++s.meshed; s.meshBytes += kv.second.mesh->bytes(); s.faces += kv.second.mesh->faces; }
  return s;
}

std::shared_ptr<ChunkData> generateTestTerrain(ChunkCoord c) {
  auto d = std::make_shared<ChunkData>();
  for (int z = 0; z < CHUNK_W; ++z)
    for (int x = 0; x < CHUNK_W; ++x) {
      float wx = float(c.x * CHUNK_W + x), wz = float(c.z * CHUNK_W + z);
      int top = int(60 + 10 * std::sin(wx * 0.08f) + 8 * std::cos(wz * 0.11f) + 4 * std::sin((wx + wz) * 0.2f));
      for (int y = 0; y <= top; ++y) d->set(x, y, z, y == top ? 3 : (y > top - 4 ? 2 : 1));
      for (int y = top + 1; y <= 62; ++y) d->set(x, y, z, 4);
    }
  return d;
}

std::string runChunkSelfTest(ThreadPool* pool) {
  BlockRegistry reg;
  for (uint16_t id = 1; id <= 3; ++id) { BlockInfo b; for (auto& t : b.tile) t = id; reg.set(id, b); }
  BlockInfo w; w.opaque = false; w.transparent = true; for (auto& t : w.tile) t = 4; reg.set(4, w);
  ChunkManager cm(reg, pool, 256u << 20);
  cm.setGenerator(generateTestTerrain);
  cm.setRenderDistance(8);
  cm.setMaxInflight(16);
  double t0 = nowMs();
  for (int i = 0; i < 400; ++i) {
    cm.update({8, 80, 8});
    cm.waitInflight();
    auto s = cm.stats();
    if (s.meshed == s.loaded && s.loaded > 0 && i > 2) { cm.update({8, 80, 8}); cm.waitInflight(); s = cm.stats(); if (s.meshed == s.loaded) break; }
  }
  double ms = nowMs() - t0;
  auto s = cm.stats();
  char buf[256];
  std::snprintf(buf, sizeof buf, "chunks: %zu carregados, %zu com mesh, %llu faces, %.1f MB de mesh, %.0f ms (gen+mesh, dist %d)\n", s.loaded, s.meshed,
                (unsigned long long)s.faces, double(s.meshBytes) / 1048576.0, ms, s.effectiveDistance);
  return buf;
}
}  // namespace alora
