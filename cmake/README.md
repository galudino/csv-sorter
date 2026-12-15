# `cmake/`: CMake modules

| File | Contents |
|------|----------|
| [`CompilerWarnings.cmake`](CompilerWarnings.cmake) | `csv_sorter_set_warnings(target)`: `-Wall -Wextra -Wpedantic -Wconversion` and friends, for every target |

Every target calls `csv_sorter_set_warnings()`. To make warnings fail the
build, as CI does, configure with `-DCMAKE_COMPILE_WARNING_AS_ERROR=ON`.

## See also

- [`../CMakeLists.txt`](../CMakeLists.txt): the root build, its options, and the `docs` target.
- [`../CMakePresets.json`](../CMakePresets.json): the `debug`, `release`, and `asan-ubsan` presets.
