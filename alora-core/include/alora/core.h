// ALORA CORE — tipos básicos (header-only): vetores, matrizes (column-major), AABB, frustum, timer.
#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace alora {

struct Vec3 { float x = 0, y = 0, z = 0; };
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(Vec3 a) { float l = length(a); return l > 1e-20f ? a * (1.f / l) : Vec3{}; }
inline Vec3 lerp(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }

struct Quat { float x = 0, y = 0, z = 0, w = 1; };
inline Quat nlerp(Quat a, Quat b, float t) {
  float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  if (d < 0) { b = {-b.x, -b.y, -b.z, -b.w}; }
  Quat r{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t};
  float l = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
  if (l < 1e-20f) return Quat{};
  float il = 1.f / l;
  return {r.x * il, r.y * il, r.z * il, r.w * il};
}

// Matriz 4x4 column-major: m[col*4 + row] (mesmo layout do OpenGL/Vulkan com GLSL).
struct Mat4 {
  float m[16];
  static Mat4 identity() {
    Mat4 r{};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.f;
    return r;
  }
};
inline Mat4 operator*(const Mat4& a, const Mat4& b) {
  Mat4 r;
  for (int c = 0; c < 4; ++c)
    for (int row = 0; row < 4; ++row) {
      float s = 0;
      for (int k = 0; k < 4; ++k) s += a.m[k * 4 + row] * b.m[c * 4 + k];
      r.m[c * 4 + row] = s;
    }
  return r;
}
inline Mat4 compose(Vec3 t, Quat q, Vec3 s) {
  float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
  float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
  float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
  Mat4 r = Mat4::identity();
  r.m[0] = (1 - 2 * (yy + zz)) * s.x; r.m[1] = 2 * (xy + wz) * s.x;       r.m[2] = 2 * (xz - wy) * s.x;
  r.m[4] = 2 * (xy - wz) * s.y;       r.m[5] = (1 - 2 * (xx + zz)) * s.y; r.m[6] = 2 * (yz + wx) * s.y;
  r.m[8] = 2 * (xz + wy) * s.z;       r.m[9] = 2 * (yz - wx) * s.z;       r.m[10] = (1 - 2 * (xx + yy)) * s.z;
  r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
  return r;
}
// Inversa de matriz afim (3x3 + translação).
inline Mat4 affineInverse(const Mat4& a) {
  const float* m = a.m;
  float a00 = m[0], a10 = m[1], a20 = m[2], a01 = m[4], a11 = m[5], a21 = m[6], a02 = m[8], a12 = m[9], a22 = m[10];
  float i00 = a11 * a22 - a12 * a21, i01 = a02 * a21 - a01 * a22, i02 = a01 * a12 - a02 * a11;
  float i10 = a12 * a20 - a10 * a22, i11 = a00 * a22 - a02 * a20, i12 = a02 * a10 - a00 * a12;
  float i20 = a10 * a21 - a11 * a20, i21 = a01 * a20 - a00 * a21, i22 = a00 * a11 - a01 * a10;
  float det = a00 * i00 + a01 * i10 + a02 * i20;
  float id = std::fabs(det) > 1e-20f ? 1.f / det : 0.f;
  Mat4 r = Mat4::identity();
  r.m[0] = i00 * id; r.m[4] = i01 * id; r.m[8] = i02 * id;
  r.m[1] = i10 * id; r.m[5] = i11 * id; r.m[9] = i12 * id;
  r.m[2] = i20 * id; r.m[6] = i21 * id; r.m[10] = i22 * id;
  float tx = m[12], ty = m[13], tz = m[14];
  r.m[12] = -(r.m[0] * tx + r.m[4] * ty + r.m[8] * tz);
  r.m[13] = -(r.m[1] * tx + r.m[5] * ty + r.m[9] * tz);
  r.m[14] = -(r.m[2] * tx + r.m[6] * ty + r.m[10] * tz);
  return r;
}

struct AABB {
  Vec3 min{1e30f, 1e30f, 1e30f}, max{-1e30f, -1e30f, -1e30f};
  void expand(Vec3 p) {
    min = {std::min(min.x, p.x), std::min(min.y, p.y), std::min(min.z, p.z)};
    max = {std::max(max.x, p.x), std::max(max.y, p.y), std::max(max.z, p.z)};
  }
  bool valid() const { return min.x <= max.x; }
  Vec3 size() const { return valid() ? max - min : Vec3{}; }
};

// Planos do frustum extraídos de uma matriz view*proj column-major (clip-space estilo OpenGL, z em [-w,w]).
struct Frustum {
  float p[6][4];
  static Frustum fromViewProj(const float* m) {
    Frustum f;
    auto row = [&](int i, float* o) { o[0] = m[i]; o[1] = m[4 + i]; o[2] = m[8 + i]; o[3] = m[12 + i]; };
    float r0[4], r1[4], r2[4], r3[4];
    row(0, r0); row(1, r1); row(2, r2); row(3, r3);
    for (int i = 0; i < 4; ++i) {
      f.p[0][i] = r3[i] + r0[i]; f.p[1][i] = r3[i] - r0[i];
      f.p[2][i] = r3[i] + r1[i]; f.p[3][i] = r3[i] - r1[i];
      f.p[4][i] = r3[i] + r2[i]; f.p[5][i] = r3[i] - r2[i];
    }
    for (auto& pl : f.p) {
      float l = std::sqrt(pl[0] * pl[0] + pl[1] * pl[1] + pl[2] * pl[2]);
      if (l > 1e-20f) for (float& v : pl) v /= l;
    }
    return f;
  }
  bool intersects(const AABB& b) const {
    for (const auto& pl : p) {
      float px = pl[0] >= 0 ? b.max.x : b.min.x;
      float py = pl[1] >= 0 ? b.max.y : b.min.y;
      float pz = pl[2] >= 0 ? b.max.z : b.min.z;
      if (pl[0] * px + pl[1] * py + pl[2] * pz + pl[3] < 0) return false;
    }
    return true;
  }
};

inline double nowMs() {
  using namespace std::chrono;
  return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

}  // namespace alora
