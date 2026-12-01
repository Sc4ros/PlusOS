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

# Add-ins à compiler : dossier (depuis la racine), préfixe du fichier .g3a et
# taille maximale en octets :
#  - add-ins de test : 256 Kio ;
#  - PlusOS.g3a : 1,5 Mio (il faut laisser de la place sur les 4,5 Mo de
#    stockage, et le binaire est copié en RAM).
APPS=(
  "apps/hello:HelloMP:$((256 * 1024))"
  "apps/sdkdemo:SDKDemo:$((256 * 1024))"
  "launcher:PlusOS:$((1536 * 1024))"
)

mkdir -p "$ROOT/dist"

for p in "${PLATFORMS[@]}"; do
  case "$p" in cw|cg) ;; *) echo "Plateforme inconnue : $p (cw ou cg)" >&2; exit 2 ;; esac
  for entry in "${APPS[@]}"; do
    IFS=: read -r dir prefix max_size <<< "$entry"
    app="$(basename "$dir")"
    echo "==> $app ($p)"
    build="$ROOT/build/$app-$p"
    cmake -B "$build" -S "$ROOT/$dir" \
      -DCMAKE_MODULE_PATH="$FXSDK_CMAKE" \
      -DFXSDK_CMAKE_MODULE_PATH="$FXSDK_CMAKE" \
      -DCMAKE_TOOLCHAIN_FILE="$FXSDK_CMAKE/FXCG50.cmake" \
      -DPLATFORM="$p"
    cmake --build "$build" -j"$(nproc 2>/dev/null || echo 2)"

    # generate_g3a() écrit le fichier à côté des sources (comme Prizoop).
    name="${prefix}_$p.g3a"
    g3a="$ROOT/$dir/$name"
    [ -f "$g3a" ] || g3a="$build/$name"
    [ -f "$g3a" ] || { echo "$name introuvable" >&2; exit 1; }
    mv -f "$g3a" "$ROOT/dist/"

    size=$(stat -c %s "$ROOT/dist/$name")
    echo "    $name : $size octets (budget $max_size)"
    if [ "$size" -gt "$max_size" ]; then
      echo "Trop gros (> $max_size octets)" >&2
      exit 1
    fi
  done
done

ls -l "$ROOT/dist"
