# Compile against the Ubuntu 22.04 ABI so older desktops can play the build.
FROM ubuntu:22.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates build-essential ninja-build cmake pkg-config \
    libgl1-mesa-dev libglu1-mesa-dev libx11-dev libxcursor-dev \
    libxrandr-dev libxinerama-dev libxi-dev libxkbcommon-dev \
    libasound2-dev libpulse-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /work
