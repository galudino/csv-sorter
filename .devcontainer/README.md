# `.devcontainer/`: Codespaces and Dev Containers

A container with everything the project uses, for GitHub Codespaces or VS
Code's Dev Containers extension: **Code → Codespaces → Create codespace**, or
**Dev Containers: Reopen in Container** locally.

| File | Contents |
|------|----------|
| [`Dockerfile`](Dockerfile) | Ubuntu 24.04 with GCC, Clang 18 and its sanitizer runtimes, clang-format, clang-tidy, CMake, Ninja, gdb, Doxygen, Graphviz, Python, and `gh` |
| [`devcontainer.json`](devcontainer.json) | The extensions, clang tool paths, a first build on creation, and port 8000 forwarded for **Docs: Serve** |

When the container is created, it configures and builds the `debug` preset,
so IntelliSense, the test explorer, and the run and debug buttons work as soon
as the editor opens.
