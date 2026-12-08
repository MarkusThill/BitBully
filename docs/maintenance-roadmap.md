# Maintenance Roadmap

This roadmap breaks dependency, tooling, and CI maintenance into small pull
requests. Keep each change independently reviewable and run the relevant GitHub
Actions checks before merging the next update. Do not create a release tag for
maintenance-only PRs; version tags trigger wheel builds and package publishing.

## Recommended order

### Completed: CI-safety PR #3

- Added wheel build/test runs for pull requests to `master`.
- Restricted publishing to pushes of version tags; pull-request and manual
  runs do not publish.
- The PR wheel artifacts are cleaned up after each run.

### Completed: C++ and wheel build infrastructure PR #4

- Raised the CMake minimum to 3.16, matching GoogleTest v1.18.0.
- Updated the GoogleTest submodule to v1.18.0.
- Updated cibuildwheel to 4.3.5 in the wheel workflow and `dev` extra. It is
  intentionally not duplicated in a separate requirements file.
- Updated checkout/setup-python/artifact actions in the CMake and wheel
  workflows.
- Documented the PR build versus tag publish behavior and CMake minimum.

### Completed: Documentation pipeline PR #5

- Build documentation with Zensical on pull requests without deployment; build
  and deploy only for stable version tags.
- Update the docs workflow actions, Doxygen to 1.18.0, and the
  doxygen-awesome-css submodule to v2.5.0.
- Zensical 0.1.6 is pinned in the dev extra. Its local build was verified with
  the current API docs and mkdocstrings configuration.
- Keep the existing `mkdocs.yml` filename for Zensical's supported compatible
  configuration format; MkDocs itself is removed from project dependencies and
  CI.
- PR runs skip the GitHub Pages deployment.

The previous Doxygen workflow trigger did not match its `workflow_run` and
version-tag job condition, so its documentation job was effectively skipped.

### Completed: ty and prek PR #6

- Replaced Pyrefly with ty and pre-commit with prek, and included the binding
  stub in type checks.
- Fixed `BoardCore` comparisons with unrelated types.
- Tagged as v0.0.81, the first release through the updated wheel and
  documentation workflows.

### Current: uv PR

Branch: `build/adopt-uv`

- Manage the development environment with uv and a committed `uv.lock`.
- Move the `dev` and `ci` extras to dependency groups, so they are no longer
  part of the published package metadata. Keep the user-facing `gui` extra.
- Remove `twine`, `build`, `readme_renderer`, and `keyrings.alt`. The release
  workflow uploads with trusted publishing, and `uvx twine check` covers
  occasional metadata checks.
- Let Commitizen update `uv.lock` when it bumps the version.
- Run the prek hooks, including ty, in CI.
- Use uv in the wheel and documentation workflows, so their tool versions come
  from `uv.lock`. Keep the setuptools backend and the PyPI upload job unchanged.
- Build all configured wheels when the wheel workflow is started manually on a
  branch with a hyphen in its name.

### Later: Hook revision update

- Update the pinned hook revisions with `prek update`. The Ruff (0.13.0) and
  pydoclint (0.7.3) hooks are older than the versions in `uv.lock`.
- Resolve the four findings the newer Ruff reports (three RUF065, one D421).

### Later: Repository TODO review

- Inventory project-owned TODO/FIXME notes across source, tests, configuration,
  and documentation. Exclude generated output and vendored/submodule content
  unless a note concerns a change maintained by this repository.
- Re-read each note in context, confirm whether it is still relevant, and
  distinguish actionable work from obsolete, vague, or intentionally deferred
  notes.
- Start with stale notes, then handle engine notes in `src/BitBully.h` and
  `src/Board.cpp` one at a time, with benchmarks against v0.0.81.
- Address useful items in focused changes with appropriate tests; remove or
  clarify stale notes. Split unrelated work into separate PRs rather than
  turning the audit into a broad cleanup.

## PR grouping to reduce runner cycles

The wheel matrix takes around 15 minutes. Prefer cohesive PRs that share the
same runner checks. Keep independent
behavior changes separable when combining them would make failures hard to
diagnose. Use separate commits within a PR when that improves review or
reversibility.

For each batch, run local checks first, then use one PR's GitHub runner results
to validate all its related updates. Do not tag or publish between maintenance
PRs. Revisit upstream versions when preparing each batch rather than treating
this roadmap's version observations as permanent.

## No update currently indicated

- **pybind11:** the submodule points to v3.1.0. Defer updates until there is a
  specific fix or feature to adopt.
- **connect4:** the pinned submodule commit matches its upstream `master`.
  Revisit if upstream advances or a specific change is needed.

## Release discipline

For each maintenance PR, merge after its relevant checks pass and proceed to
the next item. Do not run `cz bump` or push a version tag unless intentionally
making a release. When a release is intended, review `cz bump --dry-run`, apply
the chosen increment, then push the release commit and its tag together as
documented in [develop.md](./develop.md#merging-and-releasing).
