#!/usr/bin/env bash
# Uso: scripts/build-native.sh <linux64|armeabi-v7a|arm64-v8a>
# linux64: compila e roda os testes. Android: compila libalora_render.so (precisa do NDK) e copia para src/main/resources/natives/<abi>/.
set -euo pipefail
PLATFORM="${1:-linux64}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build-native/$PLATFORM"
DEST="$ROOT/src/main/resources/natives/$PLATFORM"
LIB="libalora_render.so"
die() { echo "ERRO: $*" >&2; exit 1; }
ARGS=(-DCMAKE_BUILD_TYPE=Release)
NDK=""
case "$PLATFORM" in
  linux64) ;;
  armeabi-v7a|arm64-v8a)
    NDK="${ANDROID_NDK_HOME:-${ANDROID_NDK_LATEST_HOME:-}}"
    [ -f "$NDK/build/cmake/android.toolchain.cmake" ] || die "Android NDK nao encontrado (ANDROID_NDK_HOME)."
    ARGS+=(-DCMAKE_TOOLCHAIN_FILE="$ROOT/toolchains/android-$PLATFORM.cmake")
    ;;
  *) die "plataforma desconhecida: $PLATFORM" ;;
esac
build() {
  rm -rf "$BUILD"
  cmake -S "$ROOT" -B "$BUILD" "${ARGS[@]}" "$@" && cmake --build "$BUILD" --parallel
}
if [ "$PLATFORM" = "linux64" ]; then
  build
else
  # Android: a sonda Vulkan (dlopen) é compilada por padrão. Se ela quebrar a compilação, refaz sem Vulkan e AVISA.
  if ! build -DALORA_ENABLE_VULKAN=ON; then
    [ "${ALORA_REQUIRE_VULKAN:-0}" = "1" ] && die "compilacao com Vulkan falhou"
    echo "::warning::A sonda Vulkan nao compilou; refazendo SEM Vulkan (veja o erro acima)"
    build -DALORA_ENABLE_VULKAN=OFF
  fi
fi
if [ "$PLATFORM" = "linux64" ]; then
  "$BUILD/alora_tests"; "$BUILD/alora_tests2"; "$BUILD/alora_benchmark"
  exit 0
fi
LIB_PATH="$(find "$BUILD" -type f -name "$LIB" -print -quit)"
[ -n "$LIB_PATH" ] || die "$LIB nao foi gerada."
READELF="$(find "$NDK/toolchains/llvm/prebuilt" \( -type f -o -type l \) -name llvm-readelf -print -quit 2>/dev/null || true)"
[ -n "$READELF" ] || READELF="$(command -v readelf || true)"
[ -n "$READELF" ] || die "readelf nao encontrado."
NEEDED="$("$READELF" -d "$LIB_PATH" | sed -n 's/.*Shared library: \[\(.*\)\].*/\1/p')"
echo "Dependencias: $NEEDED"
while IFS= read -r dep; do
  [ -z "$dep" ] && continue
  case "$dep" in libc.so|libm.so|libdl.so|liblog.so|ld-android.so) ;; *) die "dependencia nao permitida: $dep" ;; esac
done <<< "$NEEDED"
mkdir -p "$DEST" && cp -f "$LIB_PATH" "$DEST/$LIB" && echo "OK: $DEST/$LIB"
