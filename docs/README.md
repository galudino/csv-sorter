# `docs/`: the Doxygen reference

The sources of the HTML API reference. Build it with

```bash
cmake --build --preset debug --target docs
```

and open `build/debug/docs/html/index.html`, or run the **Docs: Serve** task
in VS Code. The [Docs workflow](../.github/workflows/docs.yml) builds it on
every push, too: download the `api-reference` artifact from the run.

| File | Becomes |
|------|---------|
| [`Doxyfile.in`](Doxyfile.in) | The Doxygen configuration; CMake fills in the paths |
| [`mainpage.md`](mainpage.md) | The front page: where to start, the components, how a run goes |
| [`usage.md`](usage.md) | Using `simpleCSVsorter`: flags, ordering, errors |
| [`tokenizer.md`](tokenizer.md) | The tokenizer: chunks, the state diagram, end of input, dialects, trimming |
| [`sorting.md`](sorting.md) | Keys and sorting: storage, the 8-byte prefix, the mergesort, timings |
| [`developing.md`](developing.md) | Building and developing: presets, options, tests, style |
| [`groups.dox`](groups.dox) | The Topics: one per component |
| [`examples.dox`](examples.dox) | The Examples pages, with sample output |

These pages read fine on GitHub too, apart from Doxygen commands such as
`@ref` and `\dot` diagrams, which only the HTML renders. The `README.md` in each
directory is for GitHub and is left out of the reference.
