#include "alora/animation.h"

#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace alora {

bool Skeleton::valid() const {
  if (parent.size() != bindLocal.size() || parent.size() != invBind.size()) return false;
  for (size_t i = 0; i < parent.size(); ++i)
    if (parent[i] >= static_cast<int>(i)) return false;
  return true;
}

void Skeleton::computeInvBind() {
  std::vector<Mat4> world(size());
  invBind.resize(size());
  for (size_t i = 0; i < size(); ++i) {
    Mat4 l = compose(bindLocal[i].t, bindLocal[i].r, bindLocal[i].s);
    world[i] = parent[i] < 0 ? l : world[parent[i]] * l;
    invBind[i] = affineInverse(world[i]);
  }
}

namespace {
Transform sample(const Track& tr, const Transform& bind, float time) {
  const auto& k = tr.keys;
  if (k.empty()) return bind;
  if (k.size() == 1 || time <= k.front().time) return k.front().xf;
  if (time >= k.back().time) return k.back().xf;
  auto it = std::upper_bound(k.begin(), k.end(), time, [](float t, const Key& a) { return t < a.time; });
  const Key& b = *it;
  const Key& a = *(it - 1);
  float span = b.time - a.time;
  float f = span > 1e-9f ? (time - a.time) / span : 0.f;
  return {lerp(a.xf.t, b.xf.t, f), nlerp(a.xf.r, b.xf.r, f), lerp(a.xf.s, b.xf.s, f)};
}
}  // namespace

void evaluatePose(const Skeleton& sk, const Clip& clip, float time, Mat4* outSkin) {
  size_t n = sk.size();
  if (clip.loop && clip.duration > 1e-6f) time = std::fmod(std::fmod(time, clip.duration) + clip.duration, clip.duration);
  else time = std::clamp(time, 0.f, clip.duration);
  std::vector<Mat4> world(n);
  for (size_t i = 0; i < n; ++i) {
    Transform x = i < clip.tracks.size() ? sample(clip.tracks[i], sk.bindLocal[i], time) : sk.bindLocal[i];
    Mat4 l = compose(x.t, x.r, x.s);
    world[i] = sk.parent[i] < 0 ? l : world[sk.parent[i]] * l;
    outSkin[i] = world[i] * sk.invBind[i];
  }
}

namespace {
// acc += w * (M * (p, pw))
inline void xform(const float* m, Vec3 p, float pw, float w, float* acc) {
#if defined(__ARM_NEON)
  float32x4_t c0 = vld1q_f32(m), c1 = vld1q_f32(m + 4), c2 = vld1q_f32(m + 8), c3 = vld1q_f32(m + 12);
  float32x4_t r = vmulq_n_f32(c3, pw);
  r = vmlaq_n_f32(r, c0, p.x);
  r = vmlaq_n_f32(r, c1, p.y);
  r = vmlaq_n_f32(r, c2, p.z);
  vst1q_f32(acc, vmlaq_n_f32(vld1q_f32(acc), r, w));
#else
  acc[0] += w * (m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12] * pw);
  acc[1] += w * (m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13] * pw);
  acc[2] += w * (m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14] * pw);
#endif
}
}  // namespace

void skinMesh(const Mesh& m, const Mat4* skin, size_t boneCount, std::vector<Vec3>& outPos,
              std::vector<Vec3>* outNrm, ThreadPool* pool) {
  size_t N = m.vertices.size();
  outPos.resize(N);
  if (outNrm) outNrm->resize(N);
  auto work = [&](size_t b, size_t e) {
    for (size_t i = b; i < e; ++i) {
      const Vertex& v = m.vertices[i];
      float ap[4] = {0, 0, 0, 0}, an[4] = {0, 0, 0, 0}, wsum = 0;
      for (int k = 0; k < 4; ++k) {
        float w = v.weight[k];
        if (w <= 0.f || v.bone[k] >= boneCount) continue;
        xform(skin[v.bone[k]].m, v.pos, 1.f, w, ap);
        if (outNrm) xform(skin[v.bone[k]].m, v.nrm, 0.f, w, an);
        wsum += w;
      }
      if (wsum <= 0.f) { outPos[i] = v.pos; if (outNrm) (*outNrm)[i] = v.nrm; continue; }
      outPos[i] = {ap[0], ap[1], ap[2]};
      if (outNrm) (*outNrm)[i] = normalize(Vec3{an[0], an[1], an[2]});
    }
  };
  if (pool && N > 4096) pool->parallelFor(N, 2048, work); else work(0, N);
}

bool shouldUpdateAnimation(const AnimLodSettings& s, EntityAnimState& st, uint64_t frame, uint32_t entityId,
                           float dist, bool visible, float dt, bool forceFull, float* outDt) {
  st.accumDt += dt;
  int interval = !visible ? s.offscreenInterval : dist < s.nearDist ? 1 : dist < s.midDist ? 2 : 4;
  if (forceFull) interval = 1;
  if ((frame + entityId) % static_cast<uint64_t>(interval) != 0) return false;
  *outDt = st.accumDt;
  st.accumDt = 0;
  return true;
}

}  // namespace alora
