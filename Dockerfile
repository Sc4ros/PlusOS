# Image de compilation PlusOS : fxSDK + sh-elf-gcc + fxlibc + gint (fork CG100 épinglé) + SDL2.
#
#   docker build -t plusos-sdk .
#   docker run --rm -v "$PWD:/src" -w /src plusos-sdk tools/build_g3a.sh
#
# Les versions sont dans tools/toolchain.env. La première construction compile
# GCC depuis les sources (compter 30 à 60 minutes).
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive \
    HOME=/root \
    PATH=/root/.local/bin:$PATH

COPY tools/toolchain.env tools/setup_toolchain.sh /opt/plusos/tools/
RUN chmod +x /opt/plusos/tools/setup_toolchain.sh \
 && /opt/plusos/tools/setup_toolchain.sh \
 && rm -rf /root/.cache/plusos-toolchain/giteapc /var/lib/apt/lists/*

WORKDIR /src
