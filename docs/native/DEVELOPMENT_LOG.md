# Inkstill Native development log

This is an append-only engineering journal. Each entry records the reason for a
change, the files affected, verification performed, known gaps, and the next action.
Corrections are added as new entries instead of rewriting prior history.

## 2026-07-30 — Native rewrite kickoff

### Objective

Establish a parallel C++20 and Qt 6.11 foundation without destabilizing the current
Electron release.

### Decisions

- Work begins on the `native-rewrite` branch.
- Existing Electron code remains the behavioral and fixture reference.
- Qt Quick/QML is used for the application shell and Ink UI.
- File handling, indexing, parsing, and other expensive work stay in C++.
- The initial core preserves UTF-8 BOM and LF/CRLF format and uses atomic saves.
- Qt WebEngine is excluded from the default architecture pending measurement.

### Added

- Native rewrite roadmap and performance budgets.
- Architecture decision records.
- CMake/Qt application skeleton.
- Ink UI theme tokens and accessible button component.
- `DocumentFile` UTF-8 loading and atomic saving foundation.
- Qt Test coverage for UTF-8 BOM, CRLF preservation, normalization, and missing
  file errors.

### Verification

- Repository was clean before the branch was created.
- Source structure and configuration were reviewed manually.
- Existing TypeScript type checking passes.
- Existing Electron tests pass: 12 files and 86 tests.
- Existing unit tests exposed a stale hard-coded `1.1.2` update-manifest
  expectation. The assertion now follows `package.json` so release metadata cannot
  silently drift after future version updates.
- Build verification is pending because CMake and Qt are not installed on the
  current Windows workstation.

### Known gaps

- The QML editor surface is a visual scaffold, not the production editor.
- Markdown parser and preview renderer are not selected yet.
- No native packaging or CI job exists yet.

### Next

Install the pinned build toolchain, compile the skeleton, run the core tests, and
record baseline startup and memory measurements.
