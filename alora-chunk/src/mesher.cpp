#include "alora/mesher.h"

namespace alora {
namespace {
struct FaceDef { int n[3], u[3], v[3], o[3]; };
// U x V = N (CCW visto de fora)
const FaceDef FACES[6] = {
    {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 0, 0}},   {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0, 0, 0}},
    {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 1, 0}},   {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {0, 0, 0}},
    {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}},   {{0, 0, -1}, {0, 1, 0}, {1, 0, 0}, {0, 0, 0}}};

struct Ctx {
  const Neighborhood& nb;
  const BlockRegistry& reg;
  uint16_t at(int x, int y, int z) const {
    if (y < 0 || y >= CHUNK_H) return 0;
    int cx = x < 0 ? -1 : (x >= CHUNK_W ? 1 : 0), cz = z < 0 ? -1 : (z >= CHUNK_W ? 1 : 0);
    const ChunkPtr& p = nb.c[cx + 1][cz + 1];
    return p ? p->get(x - cx * CHUNK_W, y, z - cz * CHUNK_W) : 0;
  }
  int solid(int x, int y, int z) const { return reg.get(at(x, y, z)).opaque ? 1 : 0; }
};
}  // namespace

ChunkMesh meshChunk(const Neighborhood& nb, const BlockRegistry& reg) {
  ChunkMesh out;
  const ChunkPtr& center = nb.c[1][1];
  if (!center) return out;
  out.topY = center->topY;
  Ctx cx{nb, reg};
  for (int y = 0; y < center->topY; ++y)
    for (int z = 0; z < CHUNK_W; ++z)
      for (int x = 0; x < CHUNK_W; ++x) {
        uint16_t id = center->get(x, y, z);
        if (!id) continue;
        const BlockInfo& bi = reg.get(id);
        if (!bi.visible) continue;
        for (int f = 0; f < 6; ++f) {
          const FaceDef& d = FACES[f];
          int nx = x + d.n[0], ny = y + d.n[1], nz = z + d.n[2];
          uint16_t nid = cx.at(nx, ny, nz);
          const BlockInfo& ni = reg.get(nid);
          bool show = bi.opaque ? !ni.opaque : (nid != id && !ni.opaque);
          if (!show) continue;
          ChunkVertex q[4];
          int ao[4];
          for (int i = 0; i < 4; ++i) {
            int su = (i == 1 || i == 2) ? 1 : 0, sv = i >= 2 ? 1 : 0;
            int du = su ? 1 : -1, dv = sv ? 1 : -1;
            int s1 = cx.solid(nx + du * d.u[0], ny + du * d.u[1], nz + du * d.u[2]);
            int s2 = cx.solid(nx + dv * d.v[0], ny + dv * d.v[1], nz + dv * d.v[2]);
            int c = cx.solid(nx + du * d.u[0] + dv * d.v[0], ny + du * d.u[1] + dv * d.v[1], nz + du * d.u[2] + dv * d.v[2]);
            ao[i] = (s1 && s2) ? 0 : 3 - (s1 + s2 + c);
            q[i] = {uint16_t(x + d.o[0] + su * d.u[0] + sv * d.v[0]), uint16_t(y + d.o[1] + su * d.u[1] + sv * d.v[1]),
                    uint16_t(z + d.o[2] + su * d.u[2] + sv * d.v[2]), uint8_t(ao[i]), uint8_t(f), bi.tile[f]};
          }
          auto& V = bi.transparent ? out.transV : out.opaqueV;
          auto& I = bi.transparent ? out.transI : out.opaqueI;
          uint32_t b = uint32_t(V.size());
          V.insert(V.end(), q, q + 4);
          static const uint32_t A[6] = {0, 1, 2, 0, 2, 3}, B[6] = {1, 2, 3, 1, 3, 0};
          const uint32_t* t = (ao[0] + ao[2] >= ao[1] + ao[3]) ? A : B;
          for (int k = 0; k < 6; ++k) I.push_back(b + t[k]);
          out.faces++;
        }
      }
  return out;
}
}  // namespace alora
