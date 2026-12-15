# `.vscode/`: editor setup

Open the folder in VS Code (or a Codespace) and install the recommended
extensions when asked. CMake Tools configures with the `debug` preset on open.

| File | Contents |
|------|----------|
| [`settings.json`](settings.json) | CMake presets; clang-format on save from `.clang-format`; clang-tidy from `.clang-tidy`; Doxygen comment generation in the repository's `///` style |
| [`extensions.json`](extensions.json) | C/C++, CMake Tools, Doxygen Documentation Generator, Live Preview, GitHub-style Markdown preview |
| [`tasks.json`](tasks.json) | Build, test, run, docs, data, and lint tasks |
| [`launch.json`](launch.json) | Debugging the program, the tests, and the examples |

## Tasks

Run with **Terminal → Run Task**, or **Ctrl+Shift+B** to build.

| Task | Does |
|------|------|
| **CMake: Configure / Build / Clean / Clean Rebuild / Test** | The basics, with the active preset |
| **Test: ASan + UBSan** | Builds and tests with the sanitizer preset |
| **Run: Sort a CSV** | `simpleCSVsorter -c <column> < <file>`, printed to the terminal |
| **Run: Sort a CSV to a File** | The same, into `<build dir>/sorted.csv` |
| **Run: Example: ...** | Each program in `examples/` |
| **Data: Generate Movies CSV** | `scripts/generate_movies.py` into `data/generated/` |
| **Docs: Build** | The Doxygen HTML |
| **Docs: Serve** | Builds, then serves it on port 8000; in a Codespace, open the forwarded port |
| **Clang: Format Check / Format All / Tidy** | What CI's lint job runs |

## Debugging

| Configuration | Runs |
|---------------|------|
| **Debug simpleCSVsorter** | The program with `-c <column> < <file>`; gdb's shell does the redirect |
| **Debug csv_sorter_tests** | The unit tests, filtered by a doctest wildcard |
| **Debug read_records (1-byte chunks)** | Watch a field cross chunk boundaries one byte at a time |
| **Debug sort_file** | The load, sort, write sequence on a file |

## Writing docs

With Doxygen Documentation Generator installed, type `///` above a function
and press Enter for a comment block in this repository's style.
