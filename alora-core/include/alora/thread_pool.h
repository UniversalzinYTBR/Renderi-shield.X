// ALORA CORE — pool de threads simples com parallelFor. Não chame parallelFor de dentro de uma tarefa do próprio pool.
#pragma once
#include <algorithm>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace alora {

class ThreadPool {
 public:
  explicit ThreadPool(unsigned n = 0) {
    if (n == 0) n = std::max(1u, std::thread::hardware_concurrency());
    for (unsigned i = 0; i < n; ++i) workers_.emplace_back([this] { run(); });
  }
  ~ThreadPool() {
    { std::lock_guard<std::mutex> l(m_); stop_ = true; }
    cv_.notify_all();
    for (auto& t : workers_) t.join();
  }
  ThreadPool(const ThreadPool&) = delete;
  ThreadPool& operator=(const ThreadPool&) = delete;

  unsigned size() const { return static_cast<unsigned>(workers_.size()); }

  template <class F>
  auto submit(F f) -> std::future<decltype(f())> {
    using R = decltype(f());
    auto task = std::make_shared<std::packaged_task<R()>>(std::move(f));
    auto fut = task->get_future();
    { std::lock_guard<std::mutex> l(m_); q_.emplace([task] { (*task)(); }); }
    cv_.notify_one();
    return fut;
  }

  void parallelFor(size_t n, size_t grain, const std::function<void(size_t, size_t)>& fn) {
    if (n == 0) return;
    if (grain == 0) grain = 1;
    if (n <= grain || workers_.size() <= 1) { fn(0, n); return; }
    std::vector<std::future<void>> fs;
    for (size_t b = 0; b < n; b += grain) {
      size_t e = std::min(n, b + grain);
      fs.push_back(submit([&fn, b, e] { fn(b, e); }));
    }
    for (auto& f : fs) f.get();
  }

 private:
  void run() {
    for (;;) {
      std::function<void()> job;
      {
        std::unique_lock<std::mutex> l(m_);
        cv_.wait(l, [this] { return stop_ || !q_.empty(); });
        if (stop_ && q_.empty()) return;
        job = std::move(q_.front());
        q_.pop();
      }
      job();
    }
  }
  std::vector<std::thread> workers_;
  std::queue<std::function<void()>> q_;
  std::mutex m_;
  std::condition_variable cv_;
  bool stop_ = false;
};

}  // namespace alora
