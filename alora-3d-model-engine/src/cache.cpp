#include "alora/cache.h"

namespace alora {

ModelPtr ModelCache::get(const std::string& id) {
  std::lock_guard<std::mutex> l(m_);
  auto it = map_.find(id);
  if (it == map_.end()) { ++misses_; return nullptr; }
  ++hits_;
  lru_.splice(lru_.begin(), lru_, it->second.lru);
  ModelPtr r = it->second.model;
  evictLocked();  // refaz a expulsao que foi adiada porque o modelo ainda estava em uso
  return r;
}

void ModelCache::insertLocked(const std::string& id, ModelPtr m) {
  auto it = map_.find(id);
  if (it != map_.end()) { bytes_ -= it->second.model->bytes(); lru_.erase(it->second.lru); map_.erase(it); }
  lru_.push_front(id);
  bytes_ += m->bytes();
  map_[id] = {std::move(m), lru_.begin()};
  evictLocked();
}

void ModelCache::evictLocked() {
  for (auto it = lru_.end(); bytes_ > budget_ && it != lru_.begin();) {
    --it;
    auto e = map_.find(*it);
    if (e->second.model.use_count() > 1) continue;  // em uso pelo renderizador
    bytes_ -= e->second.model->bytes();
    map_.erase(e);
    it = lru_.erase(it);
  }
}

std::shared_future<ModelPtr> ModelCache::loadAsync(const std::string& id, ModelLoader loader) {
  std::unique_lock<std::mutex> l(m_);
  auto c = map_.find(id);
  if (c != map_.end()) {
    ++hits_;
    lru_.splice(lru_.begin(), lru_, c->second.lru);
    std::promise<ModelPtr> p;
    p.set_value(c->second.model);
    return p.get_future().share();
  }
  auto f = inflight_.find(id);
  if (f != inflight_.end()) return f->second;
  ++misses_;
  auto job = [this, id, loader]() -> ModelPtr {
    std::shared_ptr<Model> m = loader();
    ModelPtr cm = m;
    std::lock_guard<std::mutex> g(m_);
    if (cm) insertLocked(id, cm);
    inflight_.erase(id);
    return cm;
  };
  if (!pool_) {
    l.unlock();
    std::promise<ModelPtr> p;
    p.set_value(job());
    return p.get_future().share();
  }
  auto fut = pool_->submit(job).share();
  inflight_[id] = fut;
  return fut;
}

void ModelCache::setBudget(size_t b) { std::lock_guard<std::mutex> l(m_); budget_ = b; evictLocked(); }
void ModelCache::clear() {
  std::lock_guard<std::mutex> l(m_);
  for (auto it = lru_.begin(); it != lru_.end();) {
    auto e = map_.find(*it);
    if (e->second.model.use_count() > 1) { ++it; continue; }
    bytes_ -= e->second.model->bytes();
    map_.erase(e);
    it = lru_.erase(it);
  }
}
size_t ModelCache::bytes() const { std::lock_guard<std::mutex> l(m_); return bytes_; }
size_t ModelCache::count() const { std::lock_guard<std::mutex> l(m_); return map_.size(); }

}  // namespace alora
