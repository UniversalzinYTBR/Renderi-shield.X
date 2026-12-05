#include <chrono>
#include <cstdio>
#include <thread>

#include "alora/animation.h"
#include "alora/batching.h"
#include "alora/cache.h"
#include "alora/config.h"
#include "alora/lod.h"
#include "alora/optimizer.h"

using namespace alora;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU: %s (linha %d)\n", #c, __LINE__); ++fails; } } while (0)

int main() {
  { // otimizador: dedupe + cache
    Mesh m = makeGrid(64, true, true);
    OptimizeStats s = optimizeMesh(m);
    CHECK(s.vertsAfter == 64 * 64);
    CHECK(s.trisAfter == s.trisBefore);
    CHECK(s.acmrAfter < 1.0f);
    CHECK(s.acmrAfter < s.acmrBefore);
    Mesh d; d.vertices = makeGrid(2, false, false).vertices; d.indices = {0, 0, 1, 0, 1, 3, 0, 1, 3};
    optimizeMesh(d);
    CHECK(d.triCount() == 1);  // degenerado e duplicado removidos
  }
  { // LOD
    Model mo; mo.meshes.push_back(makeUVSphere(64, 48, 4));
    LodModel l = buildLods(mo, LodConfig{});
    CHECK(l.levels.size() == 3);
    CHECK(l.levels[1].triCount() < l.levels[0].triCount());
    CHECK(l.levels[2].triCount() < l.levels[1].triCount());
    CHECK(l.maxErrorRel[2] < 0.25f);
    LodSelection a = selectLod(l.cfg, 3, 5.f), b = selectLod(l.cfg, 3, 24.f), c = selectLod(l.cfg, 3, 200.f);
    CHECK(a.level == 0 && a.blend == 0);
    CHECK(b.level == 0 && b.next == 1 && b.blend > 0.3f && b.blend < 0.7f);
    CHECK(c.level == 2);
  }
  { // animação / skinning
    Skeleton sk;
    sk.parent = {-1, 0}; sk.bindLocal = {Transform{}, Transform{{0, 1, 0}, {}, {1, 1, 1}}};
    sk.computeInvBind();
    CHECK(sk.valid());
    Clip clip; clip.loop = false; clip.tracks.resize(2);
    Key k; k.time = 0; k.xf.r = {0, 0, 0.70710678f, 0.70710678f};  // 90 graus em Z no osso 0
    clip.tracks[0].keys = {k};
    Mat4 skin[2];
    evaluatePose(sk, clip, 0.f, skin);
    Mesh m; Vertex v; v.pos = {1, 0, 0}; v.nrm = {1, 0, 0}; m.vertices = {v};
    std::vector<Vec3> p, n;
    skinMesh(m, skin, 2, p, &n);
    CHECK(std::fabs(p[0].x) < 1e-4f && std::fabs(p[0].y - 1.f) < 1e-4f);
    clip.tracks.clear();
    evaluatePose(sk, clip, 0.f, skin);  // pose de bind => identidade
    skinMesh(m, skin, 2, p, &n);
    CHECK(std::fabs(p[0].x - 1.f) < 1e-4f);
    AnimLodSettings s; EntityAnimState st; float dt = 0;
    int near = 0, far = 0;
    for (uint64_t f = 0; f < 64; ++f) { near += shouldUpdateAnimation(s, st, f, 1, 5, true, .016f, false, &dt);
                                        far += shouldUpdateAnimation(s, st, f, 1, 90, true, .016f, false, &dt); }
    CHECK(near == 64 && far == 16);
  }
  { // frustum + batching
    float vp[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};  // clip = mundo: cubo [-1,1]
    Frustum fr = Frustum::fromViewProj(vp);
    AABB in; in.expand({-.5f, -.5f, -.5f}); in.expand({.5f, .5f, .5f});
    AABB out; out.expand({3, 3, 3}); out.expand({4, 4, 4});
    CHECK(fr.intersects(in) && !fr.intersects(out));
    std::vector<DrawItem> items;
    for (int i = 0; i < 10; ++i) { DrawItem d; d.entityId = i; d.model = 1; d.material = 1; d.bounds = in; d.dist = float(i); items.push_back(d); }
    DrawItem t = items[0]; t.transparent = true; t.entityId = 50; items.push_back(t);
    DrawItem u = items[0]; u.uniqueEffects = true; u.entityId = 51; items.push_back(u);
    DrawItem o = items[0]; o.bounds = out; o.entityId = 52; items.push_back(o);
    BatchResult r = buildBatches(items, fr, 100.f);
    CHECK(r.culled == 1 && r.visible == 12);
    CHECK(r.batches.size() == 3 && r.batches[0].count == 10 && r.batches[0].instanced);
    CHECK(r.ordered.back().transparent);
  }
  { // cache
    ThreadPool pool(2);
    auto mk = [] { auto m = std::make_shared<Model>(); m->meshes.push_back(makeGrid(20, false, false)); return m; };
    size_t one = mk()->bytes();
    ModelCache c(one * 2 + 10, &pool);
    auto f1 = c.loadAsync("a", mk), f1b = c.loadAsync("a", mk);
    CHECK(f1.get() != nullptr); f1b.get();
    c.loadAsync("b", mk).get(); c.loadAsync("c", mk).get();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));  // a thread do pool ainda pode segurar a ultima carga
    c.setBudget(one * 2 + 10);                                    // refaz a expulsao adiada
    CHECK(c.count() == 2 && c.bytes() <= one * 2 + 10);
    CHECK(c.get("b") == nullptr && c.get("c") != nullptr);  // "a" segue em uso (future), nao e expulso
  }
  { // config
    Config c = Config::parse("shadows=1\nlodBias=99\nthreads=4\nlixo=1\n");
    CHECK(c.shadows && c.lodBias == 4.0f && c.threads == 4);
    CHECK(Config::parse(c.serialize()).threads == 4);
    CHECK(Config::parse("vulkanProbe=0").vulkanProbe == false && Config::parse("").vulkanProbe == true);
  }
  std::printf(fails ? "%d teste(s) falharam\n" : "todos os testes passaram\n", fails);
  return fails ? 1 : 0;
}
