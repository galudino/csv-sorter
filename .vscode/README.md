# `.vscode/`: editor setup

Open the folder in VS Code (or a Codespace) and install the recommended
extensions when asked. CMake Tools configures with the `debug` preset on open.

| File | Contents |
|------|----------|
| [`settings.json`](settings.json) | CMake presets; `.c` and `.h` as C; clangd for diagnostics, clang-tidy, and clang-format on save; Doxygen comment generation in the repository's `///` style |
| [`extensions.json`](extensions.json) | clangd, CodeLLDB, CMake Tools, Doxygen Documentation Generator, Live Preview, GitHub-style Markdown preview |
| [`tasks.json`](tasks.json) | Build, test, run, data, docs, and lint tasks, each a script in [`scripts/`](../scripts/) |
| [`launch.json`](launch.json) | Debugging the program, the tests, and the examples with CodeLLDB |

## Language server: clangd

[clangd](https://clangd.llvm.org/) reads each file's real compile command
from `build/debug/compile_commands.json` (see [`../.clangd`](../.clangd)), so
it knows the include paths, `-std=c17`, and `_POSIX_C_SOURCE`. Until the
`debug` preset is configured, it can't find the project's headers and marks
types such as `status_code` as unknown: run **Build** once, or
`scripts/build.sh`, then **clangd: Restart language server** if the marks
stay.

Microsoft's C/C++ extension (`ms-vscode.cpptools`) is not recommended: with
both installed you get two sets of squigglies that disagree. If you have it,
`settings.json` turns its IntelliSense off for this folder.

## Tasks

Run with **Terminal → Run Task**, **Ctrl+Shift+B** (build), or **Test** from
the command palette. Tasks use the preset chosen in CMake Tools' status bar.

| Task | Runs |
|------|------|
| **Build** · **Build: Clean Rebuild** | `scripts/build.sh [--clean] <preset>` |
| **Test** · **Test: ASan + UBSan** | `scripts/test.sh <preset>` · `scripts/test.sh asan-ubsan` |
| **Run App: Sort a CSV** | `scripts/sort.sh`: saves `data/sorted/simpleCSVsorter/<file>__<column>__<timestamp>.csv` |
| **Run App: Sort a CSV to the Terminal** | `scripts/sort.sh --stdout` |
| **Run App: Benchmark** | `scripts/benchmark.sh`: the release build on every data set in `data/benchmark/` |
| **Run Example: Read Records / Custom Dialect / Sort File / Text Buffer Basics** | `scripts/example.sh <example>` |
| **Data: Download Large Benchmark CSVs** | `scripts/fetch_data.sh` |
| **Data: Copy Benchmark CSVs from a Folder** | `scripts/fetch_data.sh --from <folder>` |
| **Docs: Build / Open / Serve** | `scripts/docs.sh [--open\|--serve]`; in a Codespace, open the forwarded port 8000 |
| **Clang: Format Check / Format All / Tidy** | `scripts/format.sh [--check]`, `scripts/tidy.sh`: what CI's lint job checks |

## Debugging

With [CodeLLDB](https://github.com/vadimcn/codelldb), on macOS and Linux
alike.

| Configuration | Runs |
|---------------|------|
| **Debug simpleCSVsorter** | The program with `-c <column>`, and the chosen file on standard input |
| **Debug csv_reader_tests** · **Debug csv_table_tests** | The unit tests whose names contain the text you give (empty for all) |
| **Debug read_records (1-byte chunks)** | Watch a field cross chunk boundaries one byte at a time |
| **Debug sort_file** | The load, sort, write sequence; writes `data/sorted/sort_file/debug-session.csv` |

## Writing docs

With Doxygen Documentation Generator installed, type `///` above a function
and press Enter for a comment block in this repository's style.
