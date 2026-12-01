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

# Add-ins à compiler : dossier sous apps/ et préfixe du fichier .g3a.
APPS=("hello:HelloMP" "sdkdemo:SDKDemo")

# Taille maximale d'un add-in de test (octets). Le budget de PlusOS.g3a
# (1,5 Mo) sera vérifié par tools/size_report.py avec le lanceur (phase 4).
MAX_TEST_G3A=$((256 * 1024))

mkdir -p "$ROOT/dist"

for p in "${PLATFORMS[@]}"; do
  case "$p" in cw|cg) ;; *) echo "Plateforme inconnue : $p (cw ou cg)" >&2; exit 2 ;; esac
  for entry in "${APPS[@]}"; do
    app="${entry%%:*}"
    prefix="${entry##*:}"
    echo "==> $app ($p)"
    build="$ROOT/build/$app-$p"
    cmake -B "$build" -S "$ROOT/apps/$app" \
      -DCMAKE_MODULE_PATH="$FXSDK_CMAKE" \
      -DFXSDK_CMAKE_MODULE_PATH="$FXSDK_CMAKE" \
      -DCMAKE_TOOLCHAIN_FILE="$FXSDK_CMAKE/FXCG50.cmake" \
      -DPLATFORM="$p"
    cmake --build "$build" -j"$(nproc 2>/dev/null || echo 2)"

    # generate_g3a() écrit le fichier à côté des sources (comme Prizoop).
    name="${prefix}_$p.g3a"
    g3a="$ROOT/apps/$app/$name"
    [ -f "$g3a" ] || g3a="$build/$name"
    [ -f "$g3a" ] || { echo "$name introuvable" >&2; exit 1; }
    mv -f "$g3a" "$ROOT/dist/"

    size=$(stat -c %s "$ROOT/dist/$name")
    echo "    $name : $size octets"
    if [ "$size" -gt "$MAX_TEST_G3A" ]; then
      echo "Trop gros (> $MAX_TEST_G3A octets)" >&2
      exit 1
    fi
  done
done

ls -l "$ROOT/dist"
