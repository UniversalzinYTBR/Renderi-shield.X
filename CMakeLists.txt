cmake_minimum_required(VERSION 3.18)
project(alora_render LANGUAGES CXX VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
find_package(Threads REQUIRED)

add_library(alora_core INTERFACE)
target_include_directories(alora_core INTERFACE alora-core/include)
target_link_libraries(alora_core INTERFACE Threads::Threads)

add_library(alora_config STATIC alora-config/src/config.cpp)
target_include_directories(alora_config PUBLIC alora-config/include)

add_library(alora_model_engine STATIC
  alora-3d-model-engine/src/procedural.cpp alora-3d-model-engine/src/optimizer.cpp
  alora-3d-model-engine/src/lod.cpp alora-3d-model-engine/src/animation.cpp
  alora-3d-model-engine/src/batching.cpp alora-3d-model-engine/src/cache.cpp
  alora-3d-model-engine/src/selftest.cpp alora-3d-model-engine/src/compress.cpp)
target_include_directories(alora_model_engine PUBLIC alora-3d-model-engine/include)
target_link_libraries(alora_model_engine PUBLIC alora_core)

add_library(alora_chunk STATIC alora-chunk/src/mesher.cpp alora-chunk/src/chunk_manager.cpp)
target_include_directories(alora_chunk PUBLIC alora-chunk/include)
target_link_libraries(alora_chunk PUBLIC alora_core)

add_library(alora_pixelmon STATIC alora-pixelmon/src/pixelmon.cpp)
target_include_directories(alora_pixelmon PUBLIC alora-pixelmon/include)
target_link_libraries(alora_pixelmon PUBLIC alora_model_engine)

if(ANDROID)
  add_library(alora_vulkan STATIC alora-vulkan/src/vulkan_caps.cpp)
  target_include_directories(alora_vulkan PUBLIC alora-vulkan/include)
  target_compile_definitions(alora_vulkan PUBLIC VK_USE_PLATFORM_ANDROID_KHR)
  target_link_libraries(alora_vulkan PUBLIC vulkan)
  add_library(alora_render SHARED alora-jni/src/jni_bridge.cpp)
  target_link_libraries(alora_render PRIVATE alora_config alora_model_engine alora_chunk alora_pixelmon alora_vulkan log android)
else()
  enable_testing()
  add_executable(alora_tests tests/test_main.cpp)
  target_link_libraries(alora_tests alora_model_engine alora_config)
  add_test(NAME alora_tests COMMAND alora_tests)
  add_executable(alora_tests2 tests/test_chunk_pixelmon.cpp)
  target_link_libraries(alora_tests2 alora_chunk alora_pixelmon)
  add_test(NAME alora_tests2 COMMAND alora_tests2)
  add_executable(alora_benchmark alora-benchmark/bench.cpp)
  target_link_libraries(alora_benchmark alora_model_engine alora_chunk)
endif()
