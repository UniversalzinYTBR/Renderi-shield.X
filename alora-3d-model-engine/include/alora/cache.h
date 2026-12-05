#pragma once
#include <functional>
#include <future>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "alora/mesh.h"
#include "alora/thread_pool.h"

namespace alora {

using ModelPtr = std::shared_ptr<const Model>;
using ModelLoader = std::function<std::shared_ptr<Model>()>;

// Cache LRU com orçamento de bytes. Modelos em uso (shared_ptr compartilhado) nunca são expulsos.
class ModelCache {
 public:
  ModelCache(size_t budgetBytes, ThreadPool* pool) : budget_(budgetBytes), pool_(pool) {}
  ModelPtr get(const std::string& id);
  std::shared_future<ModelPtr> loadAsync(const std::string& id, ModelLoader loader);  // deduplica cargas simultâneas
  void setBudget(size_t b);
  void clear();
  size_t bytes() const;
  size_t count() const;
  uint64_t hits() const { return hits_; }
  uint64_t misses() const { return misses_; }

 private:
  struct Entry { ModelPtr model; std::list<std::string>::iterator lru; };
  void insertLocked(const std::string& id, ModelPtr m);
  void evictLocked();
  mutable std::mutex m_;
  size_t budget_, bytes_ = 0;
  ThreadPool* pool_;
  std::unordered_map<std::string, Entry> map_;
  std::list<std::string> lru_;  // front = mais recente
  std::unordered_map<std::string, std::shared_future<ModelPtr>> inflight_;
  uint64_t hits_ = 0, misses_ = 0;
};

}  // namespace alora
