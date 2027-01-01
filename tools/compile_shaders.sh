#!/usr/bin/env bash
# ============================================================================
#  SwampU — kompilacja shaderow GLSL do prekompilowanych plikow GX2 .gsh.
#  Wymaga kompilatora hostowego CafeGLSL (bin/glslcompiler), np.:
#    GLSLCOMPILER=/sciezka/do/cafeglsl/bin/glslcompiler ./tools/compile_shaders.sh
#  Wyniki w content/shaders/ sa czescia projektu — zwykle `make` ich nie
#  rekompiluje i nie wymaga CafeGLSL.
# ============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GLSL="${GLSLCOMPILER:-}"
if [[ -z "$GLSL" ]]; then
   if command -v glslcompiler >/dev/null 2>&1; then
      GLSL="$(command -v glslcompiler)"
   else
      echo "BLAD: nie znaleziono glslcompiler. Ustaw GLSLCOMPILER=/sciezka/bin/glslcompiler." >&2
      exit 1
   fi
fi
OUT="$ROOT/content/shaders"
mkdir -p "$OUT"

compile_pair() {
   local name="$1" mode="$2"
   echo "[shader] $name ($mode)"
   "$GLSL" -vs "$ROOT/shaders/$name.vert" -ps "$ROOT/shaders/$name.frag" \
      --uniform-mode "$mode" -o "$OUT/$name.gsh"
}

compile_pair scene block
compile_pair sky block
compile_pair ui register
compile_pair beam block
echo "OK: content/shaders/{scene,sky,ui,beam}.gsh"
