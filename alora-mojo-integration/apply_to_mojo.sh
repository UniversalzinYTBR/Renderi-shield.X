#!/usr/bin/env bash
# Uso: ./apply_to_mojo.sh [pasta-do-MojoLauncher] [pasta-com-artefatos-baixados-do-Actions]
# Copia as .so/Java para o fork do Mojo e lista onde os renderizadores sao registrados.
set -euo pipefail
MOJO="${1:-MojoLauncher}"; ART="${2:-artifacts}"
[ -d "$MOJO" ] || git clone --depth 1 https://github.com/MojoLauncher/MojoLauncher "$MOJO"
JNI="$(find "$MOJO" -type d -name jniLibs | head -1 || true)"
[ -n "$JNI" ] || { echo "jniLibs nao encontrado; crie em <modulo-app>/src/main/jniLibs"; exit 1; }
for abi in arm64-v8a armeabi-v7a; do
  f="$(find "$ART" -path "*$abi*" -name libalora_render.so | head -1 || true)"
  [ -n "$f" ] && mkdir -p "$JNI/$abi" && cp "$f" "$JNI/$abi/" && echo "copiado $abi"
done
JAVA="$(find "$MOJO" -type d -path '*src/main/java' | head -1)"
mkdir -p "$JAVA/com/alora/render" && cp "$(dirname "$0")/../alora-android/java/com/alora/render/AloraRender.java" "$JAVA/com/alora/render/"
echo "== Locais provaveis do registro de renderizadores (ligue ALORA RENDER manualmente, veja README) =="
grep -rIn --include=*.java --include=*.kt --include=*.xml -iE "gl4es|zink|renderer_values|RENDERER" "$MOJO" | head -40
