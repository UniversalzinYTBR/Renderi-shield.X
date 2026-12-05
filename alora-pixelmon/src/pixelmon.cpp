#include "alora/pixelmon.h"

#include <algorithm>
#include <map>
#include <sstream>

#include "alora/optimizer.h"

namespace alora {
namespace {
Quat qmul(Quat a, Quat b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat eulerSource(float rx, float ry, float rz) {  // R = Rz * Ry * Rx
  Quat qx{std::sin(rx / 2), 0, 0, std::cos(rx / 2)}, qy{0, std::sin(ry / 2), 0, std::cos(ry / 2)}, qz{0, 0, std::sin(rz / 2), std::cos(rz / 2)};
  return qmul(qz, qmul(qy, qx));
}
std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n"), e = s.find_last_not_of(" \t\r\n");
  return b == std::string::npos ? "" : s.substr(b, e - b + 1);
}
std::vector<std::string> lines(const std::string& t) {
  std::vector<std::string> v; std::istringstream in(t); std::string l;
  while (std::getline(in, l)) { l = trim(l); if (!l.empty()) v.push_back(l); }
  return v;
}
struct Frame { float time; std::vector<std::pair<int, Transform>> bones; };

bool parseSkeletonBlock(const std::vector<std::string>& L, size_t& i, std::vector<Frame>& frames, std::string& err, float scale) {
  for (++i; i < L.size() && L[i] != "end"; ++i) {
    std::istringstream in(L[i]);
    std::string w; in >> w;
    if (w == "time") { Frame f; in >> f.time; frames.push_back(f); continue; }
    if (frames.empty()) { err = "bone antes de 'time'"; return false; }
    std::istringstream bl(L[i]);
    int id; float px, py, pz, rx, ry, rz;
    if (!(bl >> id >> px >> py >> pz >> rx >> ry >> rz)) { err = "linha de osso invalida: " + L[i]; return false; }
    Transform t; t.t = {px * scale, py * scale, pz * scale}; t.r = eulerSource(rx, ry, rz);
    frames.back().bones.push_back({id, t});
  }
  return true;
}
void framesToClip(const std::vector<Frame>& fr, size_t nb, float fps, Clip& clip) {
  clip.tracks.assign(nb, Track{});
  float tmax = 0;
  for (const Frame& f : fr) {
    float t = f.time / fps; tmax = std::max(tmax, t);
    for (auto& [id, xf] : f.bones) if (id >= 0 && size_t(id) < nb) { Key k; k.time = t; k.xf = xf; clip.tracks[id].keys.push_back(k); }
  }
  clip.duration = std::max(tmax, 1.f / fps);
}
}  // namespace

SmdResult parseSmd(const std::string& text, const SmdOptions& opt) {
  SmdResult r;
  auto L = lines(text);
  std::vector<std::pair<int, int>> nodes;  // id,parent
  std::vector<Frame> frames;
  std::map<std::string, int> matIdx;
  for (size_t i = 0; i < L.size(); ++i) {
    if (L[i] == "nodes") {
      for (++i; i < L.size() && L[i] != "end"; ++i) {
        size_t q1 = L[i].find('"'), q2 = L[i].rfind('"');
        if (q1 == std::string::npos || q2 <= q1) { r.error = "no invalido: " + L[i]; return r; }
        int id = std::stoi(L[i].substr(0, q1)), parent = std::stoi(trim(L[i].substr(q2 + 1)));
        nodes.push_back({id, parent});
        r.boneNames.push_back(L[i].substr(q1 + 1, q2 - q1 - 1));
      }
    } else if (L[i] == "skeleton") {
      if (!parseSkeletonBlock(L, i, frames, r.error, opt.scale)) return r;
    } else if (L[i] == "triangles") {
      for (++i; i + 3 < L.size() + 0 && L[i] != "end"; i += 4) {
        const std::string& mat = L[i];
        if (!matIdx.count(mat)) { matIdx[mat] = int(r.model.meshes.size()); r.materials.push_back(mat); Mesh m; m.material = uint32_t(r.model.meshes.size()); r.model.meshes.push_back(m); }
        Mesh& mesh = r.model.meshes[matIdx[mat]];
        Vertex tri[3];
        for (int k = 0; k < 3; ++k) {
          std::istringstream in(L[i + 1 + k]);
          int parent; float px, py, pz, nx, ny, nz, u, v;
          if (!(in >> parent >> px >> py >> pz >> nx >> ny >> nz >> u >> v)) { r.error = "vertice invalido: " + L[i + 1 + k]; return r; }
          Vertex& vx = tri[k];
          vx.pos = {px * opt.scale, py * opt.scale, pz * opt.scale}; vx.nrm = {nx, ny, nz}; vx.u = u; vx.v = v;
          std::vector<std::pair<float, int>> links;
          int n = 0;
          if (in >> n) for (int j = 0; j < n; ++j) { int b; float w; if (in >> b >> w) links.push_back({w, b}); }
          if (links.empty()) links.push_back({1.f, parent});
          std::sort(links.begin(), links.end(), [](auto& a, auto& b) { return a.first > b.first; });
          if (links.size() > 4) links.resize(4);
          float sum = 0; for (auto& l : links) sum += l.first;
          for (int j = 0; j < 4; ++j) { vx.bone[j] = j < int(links.size()) ? uint16_t(links[j].second) : 0; vx.weight[j] = j < int(links.size()) && sum > 0 ? links[j].first / sum : 0.f; }
        }
        if (opt.flipWinding) std::swap(tri[1], tri[2]);
        for (int k = 0; k < 3; ++k) { mesh.indices.push_back(uint32_t(mesh.vertices.size())); mesh.vertices.push_back(tri[k]); }
      }
    }
  }
  if (nodes.empty()) { r.error = "SMD sem 'nodes'"; return r; }
  if (frames.empty()) { r.error = "SMD sem 'skeleton'"; return r; }
  size_t nb = nodes.size();
  std::sort(nodes.begin(), nodes.end());  // ids densos 0..N-1 esperados
  for (size_t i = 0; i < nb; ++i) if (nodes[i].first != int(i)) { r.error = "ids de ossos nao sao densos"; return r; }
  r.skeleton.parent.resize(nb); r.skeleton.bindLocal.assign(nb, Transform{});
  for (size_t i = 0; i < nb; ++i) r.skeleton.parent[i] = nodes[i].second;
  for (auto& [id, xf] : frames[0].bones) if (id >= 0 && size_t(id) < nb) r.skeleton.bindLocal[id] = xf;
  if (!r.skeleton.valid() && r.skeleton.invBind.empty()) { r.skeleton.invBind.assign(nb, Mat4::identity()); }
  for (size_t i = 0; i < nb; ++i) if (r.skeleton.parent[i] >= int(i)) { r.error = "osso pai depois do filho (nao suportado)"; return r; }
  r.skeleton.computeInvBind();
  framesToClip(frames, nb, 30.f, r.clip);
  r.ok = true;
  return r;
}

bool parseSmdAnimation(const std::string& text, const Skeleton& sk, Clip& out, float fps, std::string* err) {
  auto L = lines(text);
  std::vector<Frame> frames;
  std::string e;
  for (size_t i = 0; i < L.size(); ++i)
    if (L[i] == "skeleton" && !parseSkeletonBlock(L, i, frames, e, 1.f)) { if (err) *err = e; return false; }
  if (frames.empty()) { if (err) *err = "sem bloco skeleton"; return false; }
  framesToClip(frames, sk.size(), fps, out);
  return true;
}

size_t PixelmonAsset::bytes() const {
  size_t s = base.bytes();
  for (auto& l : lods.levels) s += l.bytes();
  return s;
}

std::shared_ptr<PixelmonAsset> buildPixelmonAsset(const std::string& name, const std::string& smdText, const LodConfig& lod,
                                                  const SmdOptions& opt, std::string* err) {
  SmdResult r = parseSmd(smdText, opt);
  if (!r.ok) { if (err) *err = r.error; return nullptr; }
  auto a = std::make_shared<PixelmonAsset>();
  a->name = name; a->materials = r.materials; a->skeleton = r.skeleton;
  a->base = r.model; a->base.name = name;
  for (Mesh& m : a->base.meshes) optimizeMesh(m);
  a->lods = buildLods(a->base, lod);
  return a;
}

uint32_t poseKey(uint32_t clipId, float time, float q) {
  uint32_t t = static_cast<uint32_t>(std::max(0.f, time) / std::max(q, 1e-4f));
  return (clipId + 1u) * 0x9E3779B1u ^ (t * 0x85EBCA6Bu);
}
}  // namespace alora
