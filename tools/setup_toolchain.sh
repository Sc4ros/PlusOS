#!/usr/bin/env bash
# Installe la chaîne de compilation PlusOS sur Linux (Ubuntu/Debian), WSL2 ou Docker.
#
#   tools/setup_toolchain.sh           # tout : dépendances, SDK SuperH, gint, SDL2
#   tools/setup_toolchain.sh --no-apt  # sans apt (dépendances déjà là, ex. cache CI)
#   tools/setup_toolchain.sh --gint    # seulement (re)compiler gint épinglé
#
# Tout est installé dans ~/.local (préfixe GiteaPC). Rien n'est envoyé sur la
# calculatrice : ce script ne touche qu'au PC.
#
# Sous Windows sans WSL2 : utiliser la CI GitHub (.github/workflows/build.yml)
# ou Docker (voir Dockerfile).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck source=toolchain.env
source "$ROOT/tools/toolchain.env"

PREFIX="${HOME}/.local"
export PATH="${PREFIX}/bin:${PATH}"
WORK="${PLUSOS_TOOLCHAIN_WORK:-${HOME}/.cache/plusos-toolchain}"
mkdir -p "$WORK"

do_apt=1
only_gint=0
for arg in "$@"; do
  case "$arg" in
    --no-apt) do_apt=0 ;;
    --gint)   only_gint=1; do_apt=0 ;;
    *) echo "Option inconnue : $arg" >&2; exit 2 ;;
  esac
done

log() { printf '\n==> %s\n' "$*"; }

install_apt() {
  log "Dépendances système (apt)"
  local SUDO=""
  [ "$(id -u)" -ne 0 ] && SUDO="sudo"
  $SUDO apt-get update
  DEBIAN_FRONTEND=noninteractive $SUDO apt-get install -y --no-install-recommends \
    build-essential cmake git python3 python3-pil pkg-config curl ca-certificates \
    libpng-dev libusb-1.0-0-dev libudisks2-dev libglib2.0-dev libncurses-dev \
    zlib1g-dev libmpfr-dev libmpc-dev libgmp-dev texinfo flex bison \
    libsdl2-dev
}

install_giteapc_packages() {
  log "GiteaPC"
  if [ ! -d "$WORK/giteapc" ]; then
    git clone --depth 1 "$GITEAPC_REPO" "$WORK/giteapc"
  fi
  local G="python3 $WORK/giteapc/giteapc.py"

  # Ordre imposé par sh-elf-gcc : fxSDK (sysroot), binutils, GCC (passe 1),
  # libm, libc, puis GCC à nouveau pour libstdc++ (voir README de sh-elf-gcc).
  for pkg in "$PKG_FXSDK" "$PKG_BINUTILS" "$PKG_GCC" "$PKG_OPENLIBM" "$PKG_FXLIBC" "$PKG_GCC"; do
    log "giteapc install $pkg"
    # -y : pas de question ; « yes | » échoue avec pipefail (SIGPIPE)
    $G install -y "$pkg"
  done
}

install_gint() {
  log "gint (fork CG100) @ ${GINT_COMMIT:0:7}"
  local dir="$WORK/gint"
  if [ ! -d "$dir/.git" ]; then
    git clone "$GINT_REPO" "$dir"
  fi
  git -C "$dir" fetch --quiet origin
  git -C "$dir" checkout --quiet --detach "$GINT_COMMIT"

  # FORK.md : passer GINT_GIT_HASH et GINT_GIT_VERSION pour des métadonnées justes.
  (cd "$dir" && rm -rf build-cg \
    && fxsdk build-cg -c -DGINT_GIT_HASH="${GINT_COMMIT:0:7}" -DGINT_GIT_VERSION="$GINT_VERSION" \
    && fxsdk build-cg \
    && fxsdk build-cg install)
}

report() {
  log "Versions installées"
  fxsdk --version || true
  sh-elf-gcc --version | head -1 || true
  # GiteaPC garde ses clones dans ~/.local/share/giteapc/<auteur>/<dépôt>.
  for d in "$PREFIX"/share/giteapc/*/*/; do
    [ -d "$d.git" ] || continue
    printf '%-40s %s\n' "$(basename "$(dirname "$d")")/$(basename "$d")" "$(git -C "$d" rev-parse --short HEAD)"
  done
  echo "gint (fork CG100)                        ${GINT_COMMIT:0:7}"
}

if [ "$only_gint" -eq 1 ]; then
  install_gint
  report
  exit 0
fi

[ "$do_apt" -eq 1 ] && install_apt
install_giteapc_packages
install_gint
report
log "Terminé. Ajoute ${PREFIX}/bin à ton PATH si ce n'est pas déjà fait."
