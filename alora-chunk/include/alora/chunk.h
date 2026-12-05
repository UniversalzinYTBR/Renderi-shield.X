// ALORA CPU ENGINE — dados de chunk (16x256x16) e registro de blocos.
#pragma once
#include <cstdint>
#include <memory>
#include <vector>

namespace alora {
constexpr int CHUNK_W = 16, CHUNK_H = 256;

struct ChunkCoord {
  int x = 0, z = 0;
  bool operator==(const ChunkCoord& o) const { return x == o.x && z == o.z; }
};
struct ChunkCoordHash {
  size_t operator()(const ChunkCoord& c) const {
    return static_cast<size_t>((uint64_t)(uint32_t)c.x * 0x9E3779B185EBCA87ull ^ ((uint64_t)(uint32_t)c.z + 0x7F4A7C15ull) * 0xC2B2AE3D27D4EB4Full);
  }
};

struct BlockInfo {
  bool visible = true;       // false = ar
  bool opaque = true;        // esconde faces vizinhas
  bool transparent = false;  // desenhado no passe transparente (água, vidro)
  uint16_t tile[6] = {0, 0, 0, 0, 0, 0};  // textura por face: +X -X +Y -Y +Z -Z
};

class BlockRegistry {
 public:
  BlockRegistry() { info_.resize(1); info_[0].visible = false; info_[0].opaque = false; }
  void set(uint16_t id, const BlockInfo& b) { if (id >= info_.size()) info_.resize(id + 1); info_[id] = b; }
  const BlockInfo& get(uint16_t id) const { return id < info_.size() ? info_[id] : info_[0]; }
 private:
  std::vector<BlockInfo> info_;
};

struct ChunkData {
  std::vector<uint16_t> blocks = std::vector<uint16_t>(size_t(CHUNK_W) * CHUNK_W * CHUNK_H, 0);
  int topY = 0;  // 1 + maior y já preenchido (acelera o mesher)
  static size_t idx(int x, int y, int z) { return (size_t(y) * CHUNK_W + z) * CHUNK_W + x; }
  uint16_t get(int x, int y, int z) const { return blocks[idx(x, y, z)]; }
  void set(int x, int y, int z, uint16_t id) { blocks[idx(x, y, z)] = id; if (id && y + 1 > topY) topY = y + 1; }
};
using ChunkPtr = std::shared_ptr<const ChunkData>;
}  // namespace alora
