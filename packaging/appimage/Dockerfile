# Build environment for the Ninja Gaiden Black AppImage (packaging/appimage/build.sh):
# Ubuntu 22.04, so the program needs no glibc newer than 2.35 and runs on
# SteamOS, Ubuntu 22.04+, Debian 12, Fedora 36+ and other current systems.
# The first RUN matches the Wind Waker AppImage's environment layer for layer,
# so the two share Docker's cache.
FROM ubuntu:22.04

ARG LLVM_VERSION=22
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates wget gnupg lsb-release software-properties-common git file \
        python3 python3-pip pkg-config \
    && add-apt-repository -y ppa:ubuntu-toolchain-r/test \
    && apt-get update && apt-get install -y --no-install-recommends \
        g++-13 libstdc++-13-dev \
        libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev \
        libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev libegl1-mesa-dev libgl-dev \
        libgbm-dev libdrm-dev libvulkan-dev libpulse-dev libpipewire-0.3-dev libasound2-dev libdbus-1-dev \
        libudev-dev \
    && wget -qO /tmp/llvm.sh https://apt.llvm.org/llvm.sh \
    && bash /tmp/llvm.sh ${LLVM_VERSION} \
    && apt-get install -y --no-install-recommends clang-${LLVM_VERSION} lld-${LLVM_VERSION} llvm-${LLVM_VERSION} \
    && for tool in clang clang++ ld.lld llvm-strip llvm-profdata; do \
           ln -sf /usr/bin/${tool}-${LLVM_VERSION} /usr/local/bin/${tool}; done \
    && python3 -m pip install --no-cache-dir "cmake>=3.25,<4" ninja patchelf \
    && rm -rf /var/lib/apt/lists/* /tmp/llvm.sh

# The runtime's own: glib (the xemu GPU model's QEMU shim), libepoxy (the
# toolkit's OpenGL D3D backend, linked though unused here).
RUN apt-get update && apt-get install -y --no-install-recommends \
        libglib2.0-dev libepoxy-dev \
    && rm -rf /var/lib/apt/lists/*

# SDL3 with sdl2-compat as the SDL2 the game links: SDL3's drivers know newer
# pads SDL2's lack (the 2026 Steam Controller, #310). Every video/audio backend
# is loaded at run time from the player's system. sdl2-compat loads
# libSDL3.so.0 itself (dlopen), from beside it: build.sh copies both.
ARG SDL3_VERSION=3.4.20
ARG SDL2_COMPAT_VERSION=2.32.74
RUN wget -qO /tmp/sdl3.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VERSION}/SDL3-${SDL3_VERSION}.tar.gz \
    && tar -xzf /tmp/sdl3.tar.gz -C /tmp \
    && cmake -S /tmp/SDL3-${SDL3_VERSION} -B /tmp/sdl3-build -G Ninja \
         -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_INSTALL_PREFIX=/usr/local \
         -DSDL_STATIC=OFF -DSDL_SHARED=ON -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF \
    && cmake --build /tmp/sdl3-build && cmake --install /tmp/sdl3-build \
    && wget -qO /tmp/sdl2c.tar.gz https://github.com/libsdl-org/sdl2-compat/releases/download/release-${SDL2_COMPAT_VERSION}/sdl2-compat-${SDL2_COMPAT_VERSION}.tar.gz \
    && tar -xzf /tmp/sdl2c.tar.gz -C /tmp \
    && cmake -S /tmp/sdl2-compat-${SDL2_COMPAT_VERSION} -B /tmp/sdl2c-build -G Ninja \
         -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_INSTALL_PREFIX=/usr/local \
         -DCMAKE_PREFIX_PATH=/usr/local -DSDL2COMPAT_TESTS=OFF \
    && cmake --build /tmp/sdl2c-build && cmake --install /tmp/sdl2c-build \
    && rm -rf /tmp/sdl3.tar.gz /tmp/SDL3-${SDL3_VERSION} /tmp/sdl3-build \
              /tmp/sdl2c.tar.gz /tmp/sdl2-compat-${SDL2_COMPAT_VERSION} /tmp/sdl2c-build

# glslang with its C interface, static, without the optimizer (and so
# without SPIRV-Tools): the renderer compiles its shaders at run time.
ARG GLSLANG_VERSION=16.6.0
RUN git clone --depth 1 -b ${GLSLANG_VERSION} https://github.com/KhronosGroup/glslang /tmp/glslang \
    && cmake -S /tmp/glslang -B /tmp/glslang-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_INSTALL_PREFIX=/usr/local \
         -DBUILD_SHARED_LIBS=OFF -DENABLE_OPT=OFF -DGLSLANG_TESTS=OFF -DENABLE_GLSLANG_BINARIES=OFF \
         -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    && cmake --build /tmp/glslang-build && cmake --install /tmp/glslang-build \
    && rm -rf /tmp/glslang /tmp/glslang-build

# Qt 6 Widgets for the first-run setup window (ngb-setup), bundled with its
# xcb and Wayland platform plugins.
RUN apt-get update && apt-get install -y --no-install-recommends \
        qt6-base-dev qt6-qpa-plugins qt6-wayland libgl1-mesa-dev \
    && rm -rf /var/lib/apt/lists/*
