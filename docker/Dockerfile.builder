# Clean-room SE64 Android ARM64 builder image.
# Contains ONLY open-source build toolchains and fetched upstream libraries
# (Android NDK r27c, Android SDK 34, OpenJDK 17, Rust, Python/Capstone/Unicorn/pefile,
# FFmpeg 6.1.2 tarball, SDL3 3.4.22 tarball, and DXVK-Native Android sources with se64 patch).
# Zero copyrighted game files are inside this image.
FROM debian:bookworm-slim

ENV DEBIAN_FRONTEND=noninteractive
ENV ANDROID_HOME=/opt/android-sdk
ENV ANDROID_SDK_ROOT=/opt/android-sdk
ENV ANDROID_NDK_HOME=/opt/android-ndk
ENV SE64_VENV=/opt/se64-venv
ENV CARGO_HOME=/opt/cargo
ENV RUSTUP_HOME=/opt/rustup
ENV PATH="${SE64_VENV}/bin:${CARGO_HOME}/bin:${ANDROID_HOME}/cmdline-tools/latest/bin:${ANDROID_HOME}/build-tools/34.0.0:${PATH}"

RUN apt-get update && apt-get install -y --no-install-recommends \
    bash \
    build-essential \
    ca-certificates \
    cabextract \
    cmake \
    curl \
    git \
    glslang-tools \
    musl-tools \
    ninja-build \
    openjdk-17-jdk-headless \
    patch \
    pkg-config \
    python3 \
    python3-dev \
    python3-pip \
    python3-venv \
    unzip \
    xz-utils \
    zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

# Python static-recompiler toolchain (pefile + capstone + unicorn)
RUN python3 -m venv "${SE64_VENV}" \
    && "${SE64_VENV}/bin/pip" install --no-cache-dir --upgrade pip \
    && "${SE64_VENV}/bin/pip" install --no-cache-dir \
       pefile==2024.8.26 \
       capstone==5.0.3 \
       unicorn==2.1.1

# Android SDK (platform 34 + build-tools 34.0.0)
ARG CMDLINE_TOOLS_URL=https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip
RUN mkdir -p "${ANDROID_HOME}/cmdline-tools" \
    && curl -fsSL "${CMDLINE_TOOLS_URL}" -o /tmp/cmdline-tools.zip \
    && unzip -q /tmp/cmdline-tools.zip -d "${ANDROID_HOME}/cmdline-tools" \
    && mv "${ANDROID_HOME}/cmdline-tools/cmdline-tools" "${ANDROID_HOME}/cmdline-tools/latest" \
    && rm -f /tmp/cmdline-tools.zip \
    && yes | sdkmanager --sdk_root="${ANDROID_HOME}" --licenses >/dev/null \
    && sdkmanager --sdk_root="${ANDROID_HOME}" \
       "platforms;android-34" \
       "build-tools;34.0.0"

# Android NDK r27c (27.2.12479018)
ARG NDK_URL=https://dl.google.com/android/repository/android-ndk-r27c-linux.zip
RUN curl -fsSL "${NDK_URL}" -o /tmp/ndk.zip \
    && unzip -q /tmp/ndk.zip -d /opt \
    && mv /opt/android-ndk-r27c "${ANDROID_NDK_HOME}" \
    && rm -f /tmp/ndk.zip

# Rust toolchain for Android ARM64 Co-op client sidecar (pre-fetch crates so offline --network=none build works)
RUN curl -fsSL https://sh.rustup.rs | sh -s -- -y --profile minimal --default-toolchain stable \
    && rustup target add aarch64-unknown-linux-musl aarch64-linux-android x86_64-unknown-linux-musl

COPY coop-server/Cargo.toml coop-server/Cargo.lock /tmp/coop-fetch/
COPY coop-server/crates /tmp/coop-fetch/crates
RUN cargo fetch --locked --manifest-path /tmp/coop-fetch/Cargo.toml \
    && rm -rf /tmp/coop-fetch

# Pre-fetch crates for the clean-room Lazy APK Cranelift JIT (engine/jit)
COPY engine/jit/Cargo.toml engine/jit/Cargo.lock /tmp/jit-fetch/
RUN mkdir -p /tmp/jit-fetch/src && printf 'pub fn _stub() {}\n' > /tmp/jit-fetch/src/lib.rs \
    && cargo fetch --locked --manifest-path /tmp/jit-fetch/Cargo.toml \
    && rm -rf /tmp/jit-fetch

# Pre-fetch verified FFmpeg 6.1.2 source tarball (compiled for ARM64 inside build-inside-docker.sh)
ARG FFMPEG_SHA256=3b624649725ecdc565c903ca6643d41f33bd49239922e45c9b1442c63dca4e38
RUN mkdir -p /opt/upstream/ffmpeg \
    && curl -fsSL https://ffmpeg.org/releases/ffmpeg-6.1.2.tar.xz -o /opt/upstream/ffmpeg/ffmpeg-6.1.2.tar.xz \
    && echo "${FFMPEG_SHA256}  ffmpeg-6.1.2.tar.xz" > /opt/upstream/ffmpeg/ffmpeg-6.1.2.tar.xz.sha256 \
    && (cd /opt/upstream/ffmpeg && sha256sum -c ffmpeg-6.1.2.tar.xz.sha256)

# Pre-fetch verified SDL3 3.4.22 source tarball (vendored under third_party/); it
# replaces the donor's bundled SDL2 so the engine builds against the SDL3 API.
ARG SDL3_SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
COPY third_party/SDL3-3.4.22.tar.gz /opt/upstream/SDL3-3.4.22.tar.gz
RUN cd /opt/upstream \
    && echo "${SDL3_SHA256}  SDL3-3.4.22.tar.gz" > SDL3-3.4.22.tar.gz.sha256 \
    && sha256sum -c SDL3-3.4.22.tar.gz.sha256

# Pre-fetch upstream DXVK-Native Android base (ttom795/Skyrim_Android @ 0819237),
# apply the SE64 patch, then swap the donor's SDL2 tree for the vendored SDL3.
# Strip CR (\r) defensively so Windows Git CRLF checkouts never break git apply.
COPY patches/dxvk-android-se64.patch /opt/upstream/dxvk-android-se64.patch
RUN sed -i 's/\r$//' /opt/upstream/dxvk-android-se64.patch \
    && git clone --depth 1 https://github.com/ttom795/Skyrim_Android.git /opt/upstream/dxvk-android \
    && cd /opt/upstream/dxvk-android \
    && git fetch --depth 1 origin 0819237bac51dc6f68c1a299c30359376ba0331d \
    && git checkout 0819237bac51dc6f68c1a299c30359376ba0331d \
    && git apply /opt/upstream/dxvk-android-se64.patch \
    && rm -rf .git \
    && rm -rf android/app/jni/SDL2 android/app/jni/sdlinc \
    && tar xzf /opt/upstream/SDL3-3.4.22.tar.gz -C /opt/upstream \
    && mv /opt/upstream/SDL3-3.4.22 /opt/upstream/dxvk-android/android/app/jni/SDL3

WORKDIR /repo
ENTRYPOINT ["/bin/bash"]
