# Toolchain Android ARMv7a (32 bits), ABI "armeabi-v7a".
#
# Usado por: scripts/build-native.sh armeabi-v7a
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

set(ANDROID_ABI "armeabi-v7a")
set(ANDROID_PLATFORM "android-21")   # Android 5.0 em diante
set(ANDROID_STL "c++_static")        # libc++ estática: não depende de libc++_shared.so
set(ANDROID_CPP_FEATURES "rtti exceptions")
# NDKs atuais não permitem desativar NEON para armeabi-v7a.
# Deixe o NDK selecionar as opções padrão compatíveis com essa ABI.

include("${ANDROID_NDK}/build/cmake/android.toolchain.cmake")
