#include "alora/selftest.h"

#include <cstdio>

#include "alora/animation.h"
#include "alora/lod.h"
#include "alora/optimizer.h"

namespace alora {

std::string runSelfTest(ThreadPool* pool) {
  char buf[256];
  std::string r;
  Mesh sphere = makeUVSphere(96, 64, 4);
  Mesh soup = makeGrid(96, true, true);
  double t0 = nowMs();
  OptimizeStats os = optimizeMesh(soup);
  double tOpt = nowMs() - t0;
  std::snprintf(buf, sizeof buf, "optimize: verts %zu->%zu tris %zu->%zu ACMR %.2f->%.2f (%.1f ms)\n", os.vertsBefore,
                os.vertsAfter, os.trisBefore, os.trisAfter, os.acmrBefore, os.acmrAfter, tOpt);
  r += buf;

  Model model;
  model.name = "sphere";
  model.meshes.push_back(sphere);
  t0 = nowMs();
  LodModel lods = buildLods(model, LodConfig{});
  double tLod = nowMs() - t0;
  for (size_t i = 0; i < lods.levels.size(); ++i) {
    std::snprintf(buf, sizeof buf, "lod%zu: tris=%zu maxErr=%.2f%% of diagonal\n", i, lods.levels[i].triCount(),
                  lods.maxErrorRel[i] * 100.f);
    r += buf;
  }
  std::snprintf(buf, sizeof buf, "lod build: %.1f ms\n", tLod);
  r += buf;

  Skeleton sk;
  for (int i = 0; i < 4; ++i) {
    sk.parent.push_back(i - 1);
    Transform t;
    t.t = {0, i == 0 ? 0.f : 0.25f, 0};
    sk.bindLocal.push_back(t);
  }
  sk.computeInvBind();
  Clip clip;
  clip.duration = 1;
  std::vector<Mat4> skin(4);
  std::vector<Vec3> pos, nrm;
  const Mesh& m0 = model.meshes[0];
  t0 = nowMs();
  for (int i = 0; i < 100; ++i) {
    evaluatePose(sk, clip, float(i) * 0.01f, skin.data());
    skinMesh(m0, skin.data(), 4, pos, &nrm, pool);
  }
  std::snprintf(buf, sizeof buf, "skinning: %.3f ms/pose (%zu verts, %s)\n", (nowMs() - t0) / 100.0, m0.vertices.size(),
#if defined(__ARM_NEON)
                "NEON"
#else
                "scalar"
#endif
  );
  r += buf;
  return r;
}

}  // namespace alora
