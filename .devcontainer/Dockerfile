FROM mcr.microsoft.com/devcontainers/cpp:1-ubuntu-24.04

# clang and libclang-rt: the second compiler CI uses, with the sanitizer
# runtimes the asan-ubsan preset needs under Clang.
# clang-format, clang-tidy: the formatter and linter VS Code and CI run.
# doxygen, graphviz: the API reference and its diagrams.
# gh (GitHub CLI) is in the default Codespaces image but not this base image.
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        clang \
        libclang-rt-18-dev \
        clang-format \
        clang-tidy \
        cmake \
        ninja-build \
        gdb \
        gh \
        doxygen \
        graphviz \
        python3 \
    && rm -rf /var/lib/apt/lists/*
