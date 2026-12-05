#pragma once
#include <string>

#include "alora/thread_pool.h"

namespace alora {
// Executa otimização + LOD + skinning num modelo sintético e devolve um relatório (usado no aparelho via JNI).
std::string runSelfTest(ThreadPool* pool);
}  // namespace alora
