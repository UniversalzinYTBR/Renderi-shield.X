#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

#include "alora/core.h"
#include "alora/mesher.h"
#include "alora/thread_pool.h"

namespace alora {

// Gerencia chunks: geração/mesh assíncronos priorizados por distância, remesh de vizinhos,
// descarte por distância, orçamento de memória (reduz distância efetiva) e seleção de visíveis.
class ChunkManager {
 public:
  using Generator = std::function<std::shared_ptr<ChunkData>(ChunkCoord)>;
  struct Stats { size_t loaded = 0, meshed = 0, inflight = 0, meshBytes = 0; uint64_t meshJobs = 0, genJobs = 0, faces = 0; int effectiveDistance = 0; };
  struct Visible { ChunkCoord c; std::shared_ptr<const ChunkMesh> mesh; float dist; };

  ChunkManager(const BlockRegistry& reg, ThreadPool* pool, size_t meshBudgetBytes = 64u << 20);
  ~ChunkManager();
  void setGenerator(Generator g);
  void setRenderDistance(int chunks);
  void setMaxInflight(int n);
  void setChunk(ChunkCoord c, std::shared_ptr<ChunkData> d);  // para chunks vindos do jogo
  void update(Vec3 camera);
  void setBlock(int wx, int y, int wz, uint16_t id);
  uint16_t getBlock(int wx, int y, int wz) const;
  void collectVisible(const Frustum& fr, Vec3 camera, std::vector<Visible>& opaqueFrontToBack, std::vector<Visible>& transparentBackToFront) const;
  Stats stats() const;
  void waitInflight();

 private:
  struct Entry { std::shared_ptr<ChunkData> data; std::shared_ptr<const ChunkMesh> mesh; bool dirty = true, meshing = false; uint64_t version = 1; };
  void markDirtyLocked(ChunkCoord c);
  void insertLocked(ChunkCoord c, std::shared_ptr<ChunkData> d);
  const BlockRegistry& reg_;
  std::unique_ptr<ThreadPool> own_;
  ThreadPool* pool_;
  size_t budget_;
  int rd_ = 8, eff_ = 8, maxInflight_ = 8;
  Generator gen_;
  mutable std::mutex m_;
  std::condition_variable cv_;
  std::unordered_map<ChunkCoord, Entry, ChunkCoordHash> map_;
  std::unordered_set<ChunkCoord, ChunkCoordHash> generating_;
  size_t inflight_ = 0;
  uint64_t meshJobs_ = 0, genJobs_ = 0;
};

std::shared_ptr<ChunkData> generateTestTerrain(ChunkCoord c);  // terreno de teste (ids 1 pedra, 2 terra, 3 grama, 4 água)
std::string runChunkSelfTest(ThreadPool* pool);
}  // namespace alora
