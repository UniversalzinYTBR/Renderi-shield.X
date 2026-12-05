#include <cstdio>

#include "alora/chunk_manager.h"
#include "alora/selftest.h"
#include "alora/thread_pool.h"

int main() {
  alora::ThreadPool pool;
  std::printf("threads: %u\n%s", pool.size(), alora::runSelfTest(&pool).c_str());
  std::printf("%s", alora::runChunkSelfTest(&pool).c_str());
  return 0;
}
