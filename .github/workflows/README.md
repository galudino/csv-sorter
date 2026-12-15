# `.github/workflows/`: CI

| Workflow | Runs | Does |
|----------|------|------|
| [`ci.yml`](ci.yml) | Every push to `main` and pull request | Builds and tests with GCC 14 and Clang 18 under the `debug`, `release`, and `asan-ubsan` presets, warnings as errors; checks clang-format and clang-tidy |
| [`docs.yml`](docs.yml) | The same | Builds the Doxygen reference, failing on any warning, and uploads it as the `api-reference` artifact; optionally publishes it to GitHub Pages |

## Publishing the docs

The HTML is always downloadable from a run's summary page. To publish it to
GitHub Pages instead (on a private repository, that needs a paid plan):

1. **Settings → Pages → Build and deployment → Source:** GitHub Actions.
2. **Settings → Secrets and variables → Actions → Variables:** add
   `PUBLISH_DOCS` = `true`.

`.github/` itself has no README on purpose: GitHub would show
`.github/README.md` on the repository's front page instead of the root one.
