# syntax=docker/dockerfile:1.7
#
# Commit-image Dockerfile (SMALL form, PREFERRED) — builds ON TOP of the org C/C++ base
# image (ghcr.io/savantenvs/base). The base already provides debian + clang/llvm +
# libFuzzer/afl++ + the identities + the build-contract ENV, so this only adds the
# per-commit build (built on top of the prebuilt base, rather than building the toolchain in-image).
#
# Build (from the repo root):
#   DOCKER_BUILDKIT=1 docker build -f mayhem/Dockerfile \
#       --build-arg COMMIT=$(git rev-parse HEAD) \
#       [--build-arg SOURCE_DATE_EPOCH=$(date +%s)] \
#       -t mytag .

# The org base, pinned to a fixed DATE-tagged base (YYYYMMDD; shared by all integrations
# minted against it). Use the current dated tag; pin by digest in production: ...base@sha256:<digest>.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
# SOURCE_DATE_EPOCH stays an ARG (available to build.sh); do NOT bake it as an ENV — an
# empty value breaks clang ("must be a non-negative decimal integer") both here and for
# any in-image rebuild. build.sh unsets it when empty.
ARG SOURCE_DATE_EPOCH

# Sanitizer override: the base exports SANITIZER_FLAGS (ASan+UBSan, halting) as the default.
# To change it for a build (e.g. ASan-only, or add MSan): --build-arg SANITIZER_FLAGS="...".
# Declare it WITHOUT a default (no '='): an undefaulted ARG lets the base ENV flow through to
# build.sh when not passed, and an explicit --build-arg overrides it. (An empty default — `=` —
# would instead shadow the base ENV and silently wipe the sanitizers.)
ARG SANITIZER_FLAGS
# Coverage (optional, off by default): instrument the TEST build to measure how much of the project
# the suite exercises — --build-arg COVERAGE_FLAGS="-fprofile-instr-generate -fcoverage-mapping".
# Empty by default (no effect on the normal oracle build); build.sh appends it to the test build only.
ARG COVERAGE_FLAGS=
# Build parallelism (optional). build.sh falls back to nproc when unset: --build-arg MAYHEM_JOBS=8
ARG MAYHEM_JOBS=

# System libraries Fields2Cover links (as upstream's own Dockerfile installs them). gnuplot is
# required by upstream's CMake to enable its unit tests (the test oracle).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
      libgdal-dev libgeos-dev libtinyxml2-dev libeigen3-dev libboost-dev libgtest-dev \
      gnuplot-nox git ca-certificates curl \
 && rm -rf /var/lib/apt/lists/*

# Sources upstream's CMake FetchContent clones at configure time (cmake/F2CUtils.cmake), pinned to
# the same commits; build.sh points FETCHCONTENT_SOURCE_DIR_<NAME> at them and runs disconnected.
RUN set -e; fetch() { d=/opt/toolchains/deps/$1/src; mkdir -p "$d"; cd "$d"; git init -q; \
      git remote add origin "$2"; git fetch -q --depth 1 origin "$3"; git checkout -q FETCH_HEAD; \
      test "$(git rev-parse HEAD)" = "$3"; rm -rf .git; }; \
    fetch steering_functions-13e3f56 https://github.com/Fields2Cover/steering_functions.git 13e3f5658144b3832fb1eb31a0e2f5a3cbf57db9; \
    fetch matplotplusplus-5d01eb3 https://github.com/alandefreitas/matplotplusplus.git 5d01eb3695b07634a2b6642fd423740dea9b026c; \
    fetch json-4424a0f https://github.com/nlohmann/json.git 4424a0fcc1c7fa640b5c87d26776d99150dacd10; \
    chmod -R a+rX /opt/toolchains/deps

# or-tools: upstream's build downloads this exact release tarball (same URL + sha256 as
# cmake/F2CUtils.cmake). It is a prebuilt binary distribution (shared libs + bundled absl/protobuf),
# so it is installed as a system library under /usr/local/ortools-9.9 the way upstream's Dockerfile
# installs it (not under /opt/toolchains, whose locked tiers could not load its .so files).
ARG ORTOOLS_SHA256=a611133f4e9b75661c637347ebadff79539807cf8966eb9c176c2c560aad0a84
RUN curl -fsSL -o /tmp/ortools.tgz \
      https://github.com/google/or-tools/releases/download/v9.9/or-tools_amd64_ubuntu-22.04_cpp_v9.9.3963.tar.gz \
 && echo "${ORTOOLS_SHA256}  /tmp/ortools.tgz" | sha256sum -c - \
 && mkdir -p /usr/local/ortools-9.9 && tar -xzf /tmp/ortools.tgz --strip-components=1 -C /usr/local/ortools-9.9 \
 && rm -f /tmp/ortools.tgz && chmod -R a+rX /usr/local/ortools-9.9 \
 && echo /usr/local/ortools-9.9/lib > /etc/ld.so.conf.d/ortools.conf && ldconfig
USER mayhem

# Source enters from the build CONTEXT (the CI checkout): the FULL repo (incl. .git
# history) is copied to /mayhem as `mayhem`; build.sh builds in place.
USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

# Anything a Dockerfile step materializes into the tree (downloaded fixtures, generated headers,
# vendored deps) MUST be committed or (re)created by build.sh: rlenv's patch grader runs
# `git clean -ffdX` before every graded build, so a gitignored, untracked file is gone by then and
# every honest patch scores zero (SPEC §6.2 item 16; verify-repo.sh checks it).
#
# OPTIONAL compile-cache pre-fill (SPEC §6.2 item 18). Bases minted with /opt/mayhem/ccache/prefill
# run the build under rlenv's pinned ccache, so the patch grader's first (otherwise cold) rebuild is
# warm — this is what keeps large C/C++ targets inside the build time limit. Older bases fall back to
# the plain build; a missing or stale pre-fill only costs a cold cache. Never enable ccache in
# build.sh or via ENV/PATH, and keep the compiler resolving by name (CC=clang) or nothing is cached.
RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

# Run the project's functional tests at build time IF the repo ships them (mayhem/test.sh is
# optional — omit it only when the repo has no tests meaningful for RL). A failing suite fails the
# image build, so the commit image is guaranteed to build AND pass its own tests.
RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
