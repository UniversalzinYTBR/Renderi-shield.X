#include <cstdio>
#include <mutex>

#include "alora/animation.h"
#include "alora/chunk_manager.h"
#include "alora/compress.h"
#include "alora/pixelmon.h"

using namespace alora;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU: %s (linha %d)\n", #c, __LINE__); ++fails; } } while (0)

static BlockRegistry makeReg() {
  BlockRegistry reg;
  for (uint16_t id = 1; id <= 3; ++id) { BlockInfo b; for (auto& t : b.tile) t = id; reg.set(id, b); }
  BlockInfo w; w.opaque = false; w.transparent = true; reg.set(4, w);
  return reg;
}
static Neighborhood nbOf(std::shared_ptr<ChunkData> c) { Neighborhood n; n.c[1][1] = c; return n; }

int main() {
  BlockRegistry reg = makeReg();
  { // mesher
    auto c = std::make_shared<ChunkData>(); c->set(5, 10, 5, 1);
    ChunkMesh m = meshChunk(nbOf(c), reg);
    CHECK(m.faces == 6 && m.opaqueV.size() == 24 && m.opaqueI.size() == 36);
    for (auto& v : m.opaqueV) CHECK(v.ao == 3);
    c->set(6, 10, 5, 1);
    CHECK(meshChunk(nbOf(c), reg).faces == 10);
    c->set(6, 10, 5, 0); c->set(6, 11, 5, 1);
    bool dark = false;
    for (auto& v : meshChunk(nbOf(c), reg).opaqueV) if (v.face == 2 && v.y == 11 && v.x <= 5 + 1 && v.ao < 3) dark = true;
    CHECK(dark);
    // borda entre chunks
    auto a = std::make_shared<ChunkData>(), b = std::make_shared<ChunkData>();
    a->set(15, 5, 5, 1); b->set(0, 5, 5, 1);
    Neighborhood n = nbOf(a); n.c[2][1] = b;
    CHECK(meshChunk(n, reg).faces == 5);
    // transparente
    auto w = std::make_shared<ChunkData>(); w->set(1, 1, 1, 4); w->set(2, 1, 1, 4);
    ChunkMesh wm = meshChunk(nbOf(w), reg);
    CHECK(wm.faces == 10 && wm.opaqueV.empty() && wm.transV.size() == 40);
  }
  { // manager
    ThreadPool pool(2);
    ChunkManager cm(reg, &pool, 256u << 20);
    std::mutex gm; std::vector<ChunkCoord> order;
    cm.setGenerator([&](ChunkCoord c) { { std::lock_guard<std::mutex> l(gm); order.push_back(c); } return generateTestTerrain(c); });
    cm.setRenderDistance(3); cm.setMaxInflight(1);
    for (int i = 0; i < 300; ++i) { cm.update({8, 80, 8}); cm.waitInflight(); auto s = cm.stats(); if (s.loaded > 20 && s.meshed == s.loaded && !(i < 5)) { cm.update({8,80,8}); cm.waitInflight(); if (cm.stats().meshed == cm.stats().loaded) break; } }
    auto s = cm.stats();
    CHECK(!order.empty() && order[0].x == 0 && order[0].z == 0);  // prioridade: chunk mais proximo primeiro
    CHECK(s.loaded >= 24 && s.meshed == s.loaded && s.faces > 1000);
    uint64_t f0 = s.faces;
    int top = 0; while (cm.getBlock(8, top + 1, 8) != 0 && top < 250) ++top;
    cm.setBlock(8, 100, 8, 1);
    CHECK(cm.getBlock(8, 100, 8) == 1);
    for (int i = 0; i < 20; ++i) { cm.update({8, 80, 8}); cm.waitInflight(); }
    CHECK(cm.stats().faces == f0 + 6);
    float vp[16] = {1.f/200,0,0,0, 0,1.f/200,0,0, 0,0,-1.f/200,0, 0,0,0,1};  // ortho cobrindo ~±200 em torno da origem
    std::vector<ChunkManager::Visible> op, tr;
    cm.collectVisible(Frustum::fromViewProj(vp), {8, 80, 8}, op, tr);
    CHECK(op.size() >= 20 && !tr.empty());
    for (size_t i = 1; i < op.size(); ++i) CHECK(op[i - 1].dist <= op[i].dist);
    for (int i = 0; i < 40; ++i) { cm.update({8 + 16 * 100, 80, 8}); cm.waitInflight(); }
    CHECK(cm.getBlock(8, 100, 8) == 0);  // chunk original foi descartado
  }
  { // compressão
    Mesh m = makeUVSphere(32, 24, 4);
    PackedMesh p; CHECK(packMesh(m, p));
    Mesh u = unpackMesh(p);
    CHECK(u.vertices.size() == m.vertices.size() && u.indices == m.indices);
    float maxPos = 0, minDot = 1, maxUv = 0;
    for (size_t i = 0; i < m.vertices.size(); ++i) {
      maxPos = std::max(maxPos, length(m.vertices[i].pos - u.vertices[i].pos));
      minDot = std::min(minDot, dot(m.vertices[i].nrm, u.vertices[i].nrm));
      maxUv = std::max(maxUv, std::fabs(m.vertices[i].u - u.vertices[i].u));
      CHECK(u.vertices[i].bone[0] == m.vertices[i].bone[0]);
    }
    CHECK(maxPos < 1e-4f && minDot > 0.995f && maxUv < 2e-3f);
    CHECK(p.bytes() < m.bytes() * 6 / 10);
  }
  { // Pixelmon / SMD
    const char* smd =
        "version 1\nnodes\n0 \"root\" -1\n1 \"arm\" 0\nend\nskeleton\ntime 0\n0 0 0 0 0 0 0\n1 1 0 0 0 0 0\n"
        "time 1\n0 0 0 0 0 0 0\n1 1 0 0 0 0 1.5707963\nend\ntriangles\nbody\n"
        "1 2 0 0 0 0 1 0 0 1 1 1.0\n1 3 0 0 0 0 1 1 0 1 1 1.0\n1 2 1 0 0 0 1 0 1 1 1 1.0\n"
        "eye\n0 0 0 0 0 0 1 0 0\n0 0 1 0 0 0 1 1 0\n0 0 0 1 0 0 1 0 1\nend\n";
    SmdResult r = parseSmd(smd);
    CHECK(r.ok);
    CHECK(r.skeleton.size() == 2 && r.skeleton.valid() && r.model.meshes.size() == 2);
    CHECK(r.model.meshes[0].triCount() == 1 && r.model.meshes[1].triCount() == 1);
    CHECK(std::fabs(r.clip.duration - 1.f / 30.f) < 1e-5f);
    Mat4 skin[2];
    r.clip.loop = false;  // em loop, t == duration volta ao frame 0
    evaluatePose(r.skeleton, r.clip, 1.f / 30.f, skin);
    std::vector<Vec3> pos;
    skinMesh(r.model.meshes[0], skin, 2, pos, nullptr);
    CHECK(std::fabs(pos[0].x - 1.f) < 1e-3f && std::fabs(pos[0].y - 1.f) < 1e-3f);  // (2,0,0) gira 90 graus em torno do osso em (1,0,0)
    std::string err;
    auto asset = buildPixelmonAsset("teste", smd, LodConfig{}, SmdOptions{}, &err);
    CHECK(asset && asset->lods.levels.size() == 3);
    CHECK(!parseSmd("lixo").ok);
    CHECK(poseKey(1, 0.5f) == poseKey(1, 0.5f) && poseKey(1, 0.5f) != poseKey(2, 0.5f));
    Clip anim; CHECK(parseSmdAnimation(smd, r.skeleton, anim, 30.f, &err) && anim.tracks.size() == 2);
  }
  std::printf(fails ? "%d teste(s) falharam\n" : "chunk/pixelmon/compress: todos passaram\n", fails);
  return fails ? 1 : 0;
}
