# syntax=docker/dockerfile:1.7
# Commit image for openFrameworks: the core library + addons, built with
# upstream's CMake, ASan+UBSan instrumented, plus upstream's unit tests.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# System -dev packages the openFrameworks Linux CMake build links against
# (needed to compile/link the core; nothing needs a display at runtime).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -yq --no-install-recommends \
      cmake ninja-build pkg-config bzip2 \
      nlohmann-json3-dev libcurl4-openssl-dev libssl-dev libcairo2-dev libfreetype-dev libfontconfig1-dev zlib1g-dev \
      libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev libudev-dev libsndfile1-dev libopenal-dev libpulse-dev libasound2-dev \
      libgl1-mesa-dev libglu1-mesa-dev libglew-dev librtaudio-dev libgtk-3-dev libmpg123-dev libx11-dev libxrandr-dev \
      libxxf86vm-dev libxi-dev libxcursor-dev libxinerama-dev libpugixml-dev liburiparser-dev libglm-dev libutfcpp-dev \
 && rm -rf /var/lib/apt/lists/*

# The prebuilt libraries upstream's scripts/linux/download_libs.sh fetches
# (apothecary release, unpinned "latest" there), pinned here to the v12.2.0
# release by sha256 and cached in-image so build.sh unpacks them offline
# (SPEC §6.2 item 19).
ARG OFLIBS_VER=v12.2.0
ARG OFLIBS_SHA256=6b8f7ea86291e46cbdb6ad1d7a6ba4ac0e7b9ef49a3cfa8e4c145e34bbab2c79
RUN d=/opt/toolchains/deps/oflibs-${OFLIBS_VER} && mkdir -p "$d" \
 && curl -fsSL -o "$d/openFrameworksLibs_linux_64_gcc10.tar.bz2" \
      https://github.com/openframeworks/apothecary/releases/download/${OFLIBS_VER}/openFrameworksLibs_${OFLIBS_VER}_linux_64_gcc10.tar.bz2 \
 && echo "${OFLIBS_SHA256}  $d/openFrameworksLibs_linux_64_gcc10.tar.bz2" | sha256sum -c - \
 && chmod -R a+rX "$d"
ENV OF_LIBS_TARBALL=/opt/toolchains/deps/oflibs-v12.2.0/openFrameworksLibs_linux_64_gcc10.tar.bz2

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
