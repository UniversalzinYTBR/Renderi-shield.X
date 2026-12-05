#include "alora/batching.h"

#include <tuple>

namespace alora {

BatchResult buildBatches(const std::vector<DrawItem>& items, const Frustum& fr, float maxDist, bool allowInstancing) {
  BatchResult r;
  std::vector<DrawItem> A, U, T;
  for (const auto& it : items) {
    if (it.dist > maxDist || !fr.intersects(it.bounds)) { r.culled++; continue; }
    r.visible++;
    (it.transparent ? T : (it.uniqueEffects || !allowInstancing) ? U : A).push_back(it);
  }
  auto key = [](const DrawItem& d) { return std::make_tuple(d.model, d.lod, d.material, d.animKey); };
  std::sort(A.begin(), A.end(), [&](const DrawItem& a, const DrawItem& b) {
    auto ka = key(a), kb = key(b);
    return ka != kb ? ka < kb : a.dist < b.dist;
  });
  std::sort(U.begin(), U.end(), [&](const DrawItem& a, const DrawItem& b) {
    auto ka = std::make_tuple(a.model, a.lod, a.material), kb = std::make_tuple(b.model, b.lod, b.material);
    return ka != kb ? ka < kb : a.dist < b.dist;
  });
  std::sort(T.begin(), T.end(), [](const DrawItem& a, const DrawItem& b) { return a.dist > b.dist; });

  for (size_t i = 0; i < A.size();) {
    size_t j = i + 1;
    while (j < A.size() && key(A[j]) == key(A[i])) ++j;
    r.batches.push_back({A[i].model, A[i].material, uint32_t(r.ordered.size()), uint32_t(j - i), A[i].lod, j - i > 1});
    r.ordered.insert(r.ordered.end(), A.begin() + i, A.begin() + j);
    i = j;
  }
  for (const auto* list : {&U, &T})
    for (const auto& d : *list) {
      r.batches.push_back({d.model, d.material, uint32_t(r.ordered.size()), 1, d.lod, false});
      r.ordered.push_back(d);
    }
  return r;
}

}  // namespace alora
