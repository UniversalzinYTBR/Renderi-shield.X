# Toolchain Android ARMv8 (64 bits, AArch64), ABI "arm64-v8a".
#
# Usado por: scripts/build-native.sh arm64-v8a
# Requer o Android NDK em ANDROID_NDK_HOME (ou ANDROID_NDK_LATEST_HOME).

if(NOT ANDROID_NDK)
  if(DEFINED ENV{ANDROID_NDK_HOME})
    set(ANDROID_NDK "$ENV{ANDROID_NDK_HOME}")
  elseif(DEFINED ENV{ANDROID_NDK_LATEST_HOME})
    set(ANDROID_NDK "$ENV{ANDROID_NDK_LATEST_HOME}")
  endif()
endif()
if(NOT ANDROID_NDK OR NOT EXISTS "${ANDROID_NDK}/build/cmake/android.toolchain.cmake")
  message(FATAL_ERROR "Android NDK não encontrado. Defina ANDROID_NDK_HOME.")
endif()

set(ANDROID_ABI "arm64-v8a")
set(ANDROID_PLATFORM "android-21")   # 64 bits exige API 21 ou superior
set(ANDROID_STL "c++_static")        # libc++ estática: não depende de libc++_shared.so
set(ANDROID_CPP_FEATURES "rtti exceptions")

include("${ANDROID_NDK}/build/cmake/android.toolchain.cmake")
