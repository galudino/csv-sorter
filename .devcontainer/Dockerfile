FROM mcr.microsoft.com/devcontainers/cpp:1-ubuntu-24.04

# clang and libclang-rt: the second compiler CI uses, with the sanitizer
# runtimes the asan-ubsan preset needs under Clang.
# clang-format, clang-tidy: the formatter and linter VS Code and CI run.
# clangd: the editor's language server (diagnostics, completion, navigation).
# doxygen, graphviz: the API reference and its diagrams.
# curl, unzip: scripts/fetch_data.sh. CodeLLDB brings its own debugger.
# gh (GitHub CLI) is in the default Codespaces image but not this base image.
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        clang \
        libclang-rt-18-dev \
        clang-format \
        clang-tidy \
        clangd \
        cmake \
        ninja-build \
        gh \
        doxygen \
        graphviz \
        python3 \
        curl \
        unzip \
    && rm -rf /var/lib/apt/lists/*
