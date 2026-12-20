FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential cmake ca-certificates wget libreadline-dev \
      pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
      libxfixes-dev libxi-dev libxss-dev libxtst-dev \
      libwayland-dev libxkbcommon-dev \
    && rm -rf /var/lib/apt/lists/*

# Lua 5.5.1 — библиотека и заголовки в /usr/local
RUN wget -q https://www.lua.org/ftp/lua-5.5.1.tar.gz \
 && tar -xzf lua-5.5.1.tar.gz \
 && make -C lua-5.5.1 linux -j"$(nproc)" \
 && make -C lua-5.5.1 install INSTALL_TOP=/usr/local \
 && rm -rf lua-5.5.1 lua-5.5.1.tar.gz

# SDL3 3.4.22 — собираем из исходников, ставим в /usr/local
RUN wget -q https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz \
 && tar -xzf SDL3-3.4.22.tar.gz \
 && cmake -S SDL3-3.4.22 -B sdl-build -DCMAKE_BUILD_TYPE=Release \
      -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_STATIC=OFF \
 && cmake --build sdl-build -j"$(nproc)" \
 && cmake --install sdl-build \
 && ldconfig \
 && rm -rf sdl-build SDL3-3.4.22 SDL3-3.4.22.tar.gz

 
# Runtime-библиотеки для вывода графики через XWayland (WSLg)
RUN apt-get update && apt-get install -y --no-install-recommends \
      libgl1 libegl1 libopengl0 \
    && rm -rf /var/lib/apt/lists/*
