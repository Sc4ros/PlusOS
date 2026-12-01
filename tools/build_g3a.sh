#!/usr/bin/env bash
# Compile les add-ins PlusOS en .g3a pour la Graph Math+ (cw) et la Graph 90+E (cg).
#
#   tools/build_g3a.sh            # les deux plateformes
#   tools/build_g3a.sh cw         # seulement Graph Math+
#
# Prérequis : tools/setup_toolchain.sh (ou l'image Docker). Résultat dans dist/.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PREFIX="${HOME}/.local"
export PATH="${PREFIX}/bin:${PATH}"
FXSDK_CMAKE="${PREFIX}/lib/cmake/fxsdk"
[ "$#" -eq 0 ] && set -- cw cg
PLATFORMS=("$@")

# Taille maximale d'un .g3a de test (octets). Le budget PlusOS complet
# (1,5 Mo) sera vérifié par tools/size_report.py à partir de la phase 3.
MAX_HELLO=$((256 * 1024))

mkdir -p "$ROOT/dist"

for p in "${PLATFORMS[@]}"; do
  case "$p" in cw|cg) ;; *) echo "Plateforme inconnue : $p (cw ou cg)" >&2; exit 2 ;; esac
  echo "==> Hello Math+ ($p)"
  build="$ROOT/build/hello-$p"
  cmake -B "$build" -S "$ROOT/apps/hello" \
    -DCMAKE_MODULE_PATH="$FXSDK_CMAKE" \
    -DFXSDK_CMAKE_MODULE_PATH="$FXSDK_CMAKE" \
    -DCMAKE_TOOLCHAIN_FILE="$FXSDK_CMAKE/FXCG50.cmake" \
    -DPLATFORM="$p"
  cmake --build "$build" -j"$(nproc 2>/dev/null || echo 2)"

  # generate_g3a() écrit le fichier à côté des sources (comme Prizoop).
  g3a="$ROOT/apps/hello/HelloMP_$p.g3a"
  [ -f "$g3a" ] || g3a="$build/HelloMP_$p.g3a"
  [ -f "$g3a" ] || { echo "HelloMP_$p.g3a introuvable" >&2; exit 1; }
  mv -f "$g3a" "$ROOT/dist/"

  size=$(stat -c %s "$ROOT/dist/HelloMP_$p.g3a")
  echo "    HelloMP_$p.g3a : $size octets"
  if [ "$size" -gt "$MAX_HELLO" ]; then
    echo "Trop gros (> $MAX_HELLO octets)" >&2
    exit 1
  fi
done

ls -l "$ROOT/dist"
