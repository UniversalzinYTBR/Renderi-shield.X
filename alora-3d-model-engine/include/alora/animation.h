#pragma once
#include <vector>

#include "alora/mesh.h"
#include "alora/thread_pool.h"

namespace alora {

struct Transform { Vec3 t; Quat r; Vec3 s{1, 1, 1}; };
struct Key { float time = 0; Transform xf; };
struct Track { std::vector<Key> keys; };  // vazio = usa pose de bind
struct Clip { float duration = 1; bool loop = true; std::vector<Track> tracks; };

struct Skeleton {
  std::vector<int> parent;           // parent[i] < i (ou -1)
  std::vector<Transform> bindLocal;
  std::vector<Mat4> invBind;
  size_t size() const { return parent.size(); }
  bool valid() const;
  void computeInvBind();
};

// Calcula as matrizes de skinning (mundo * invBind) de cada osso em 'time'.
void evaluatePose(const Skeleton& sk, const Clip& clip, float time, Mat4* outSkin);

// Skinning em CPU (NEON quando disponível). outNrm opcional. pool opcional para paralelizar.
void skinMesh(const Mesh& m, const Mat4* skin, size_t boneCount, std::vector<Vec3>& outPos,
              std::vector<Vec3>* outNrm, ThreadPool* pool = nullptr);

// Reduz trabalho de animação por distância/visibilidade, escalonando entidades entre frames.
struct AnimLodSettings { float nearDist = 24, midDist = 48; int offscreenInterval = 8; };
struct EntityAnimState { float accumDt = 0; };
// Retorna true se a pose deve ser recalculada neste frame; *outDt = tempo acumulado a avançar.
// forceFull = true (ataque/animação especial) sempre atualiza todo frame.
bool shouldUpdateAnimation(const AnimLodSettings& s, EntityAnimState& st, uint64_t frame, uint32_t entityId,
                           float dist, bool visible, float dt, bool forceFull, float* outDt);

}  // namespace alora
