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
- The installed Qt 6.8.3 MSVC 2022 toolchain is pinned as the initial native
  baseline. A newer Qt line is adopted only after compatibility and performance
  measurements justify the migration.
- File handling, indexing, parsing, and other expensive work stay in C++.
- The initial core preserves UTF-8 BOM and LF/CRLF format and uses atomic saves.
- Qt WebEngine is excluded from the default architecture pending measurement.

### Added

- Native rewrite roadmap and performance budgets.
- Architecture decision records.
- CMake/Qt application skeleton.
- Repeatable Windows build and test scripts.
- A least-privilege Windows native CI workflow with immutable action revisions.
- Ink UI theme tokens and accessible button component.
- `DocumentFile` UTF-8 loading and atomic saving foundation.
- Qt Test coverage for UTF-8 BOM, CRLF preservation, normalization, and missing
  file errors.

### Verification

- Repository was clean before the branch was created.
- Source structure and configuration were reviewed manually.
- Existing TypeScript type checking passes.
- Existing Electron tests pass: 12 files and 86 tests.
- The Qt 6.8.3 release application compiles with MSVC 19.44.
- The native application remains alive during a three-second offscreen smoke test
  without QML runtime errors.
- Native core tests pass under CTest.
- Existing unit tests exposed a stale hard-coded `1.1.2` update-manifest
  expectation. The assertion now follows `package.json` so release metadata cannot
  silently drift after future version updates.
- Visual Studio 2022 Build Tools, CMake, and Qt 6.8.3 were found on the current
  Windows workstation outside PATH; native build verification now uses their
  absolute tool paths.

### Known gaps

- The QML editor surface is a visual scaffold, not the production editor.
- Markdown parser and preview renderer are not selected yet.
- No native packaging or CI job exists yet.

### Next

Install the pinned build toolchain, compile the skeleton, run the core tests, and
record baseline startup and memory measurements.

## 2026-07-30 — Steps 1–9 native foundation pass

### Objective

Turn the Qt skeleton into a verifiable vertical slice: safe documents, responsive
editing, native preview, asynchronous workspace discovery, original Ink UI
interactions, portable packaging, and measurable release gates.

### Added

- Direct `QQuickTextDocument` attachment so typing does not copy the full document
  through QML on each keystroke.
- Debounced Markdown syntax highlighting, word statistics, recovery writes, and
  native GFM preview.
- Edit, Split, and Read modes with a large-document preview safety threshold.
- Recovery journals with UUID validation, atomic writes, listing, reading, and
  cleanup after a successful save.
- Asynchronous workspace scanning, generated-folder and symlink exclusions, a
  25,000-file safety ceiling, file-list filtering, and workspace tests.
- Collapsible Ink sidebar with keyboard access, purposeful motion, and reliable
  `Ctrl++`, `Ctrl+=`, `Ctrl+-`, and `Ctrl+0` zoom handling.
- Command-line Markdown path handling for operating-system Open With workflows.
- A discard confirmation before opening another file over unsaved work.
- CMake installation deployment, a self-contained Windows x64 portable ZIP, and a
  repeatable Release performance script.
- QML type registration and singleton metadata that are visible to `qmllint`.
- Native CI gates for build, three test executables, QML lint, portable staging,
  and staged-application smoke testing.

### Defects found by verification

- A rich-text `Text` item used an unsupported selection property. Compilation
  succeeded but QML root creation failed. The property was removed, QML metadata
  was corrected, and `qmllint` became a required gate.
- The first portable layout placed `Inkstill.exe` outside the Qt DLL directory,
  causing clean machines to report a missing DLL. The executable now installs to
  `bin` alongside runtime libraries and passes a clean-PATH smoke test.
- The first C++ startup-file bridge invoked a QML method indirectly and did not
  open the file. It now resolves the native `DocumentController` and queues the
  local URL after component construction. A real README path changed the window
  title to `README.md — Inkstill`.

### Verification

- MSVC Release build passes with Qt 6.8.3.
- Three native CTest executables pass: document file, recovery store, and workspace
  scanner.
- `inkstill_native_qmllint` completes without warnings.
- Source privacy scan found no private keys, access tokens, credential assignments,
  or user-profile absolute paths.
- `git diff --check` passes.
- The portable application starts for three seconds with Qt removed from `PATH`.
- Windows portable ZIP: approximately 32.25 MB compressed and 83.04 MB extracted.
- First rendered frame: 277 ms on the current workstation.
- Rendered idle working set: 88.94 MB.
- Two-second idle CPU sample: 0%.

### Known gaps

- The 88.94 MB working set passes the 90 MB budget narrowly and requires continued
  profiling.
- The extracted package exceeds the 80 MB target by about 3 MB. The largest item
  is the software OpenGL fallback, retained for compatibility until GPU fallback
  coverage proves it can be removed safely.
- Native preview does not yet provide full CommonMark compatibility, per-language
  code tokens, math, image policy, or diagram rendering.
- Tabs, external-change conflict review, find/replace, FTS5, backlinks, tags,
  export, updater, signed installers, macOS, and Linux packaging remain parity
  milestones.

### Next

Benchmark and select the incremental Markdown parser; implement fenced-code language
detection and token coloring, then add image and math renderers behind safe,
cacheable interfaces. In parallel, replace the workspace filter with persistent
SQLite FTS5 indexing and link-graph extraction.

## 2026-07-30 — Windows CI staging correction

The first remote native run built successfully, passed all three CTest executables,
and passed QML lint, but Qt rejected the relative portable staging prefix while
generating `qt.conf`. The workflow now constructs an absolute staging path from
`GITHUB_WORKSPACE`, matching the already successful local packaging script. This
was a CI portability defect, not a compiler, test, or application-runtime failure.

## 2026-07-30 — Native rich-content renderer

### Objective

Close the most visible preview gaps without introducing Qt WebEngine: fenced-code
language feedback, token coloring, common mathematical notation, and safe local
images.

### Added

- A shared code-language alias table and native token scanner used by both source
  highlighting and rendered fenced code.
- Sixteen recognized language families with visible fence labels.
- An escaped, recursive native math subset for Greek symbols, operators, fractions,
  roots, named operators, styles, subscripts, and superscripts.
- Inline, display, parenthesized, bracketed, and legacy standalone bracket formula
  recognition outside code regions.
- A local-image policy that blocks network sources, missing files, traversal outside
  the document folder, files above 20 MB, unsupported raster formats, invalid
  dimensions, and decoded images above 100 million pixels.
- Proportional 680-pixel preview caps for oversized images without upscaling small
  images or overriding an author's explicit HTML width.
- A compact preview notice for blocked images and direct Edit/Split/Read shortcuts.

### Defects found by verification

- `QSyntaxHighlighter` formats did not survive `QTextDocument::toHtml()`. Rendered
  code now receives formats through `QTextCursor`, while the editor keeps the
  incremental highlighter.
- The first image-size rewrite inserted attributes after the self-closing slash and
  selected a field-width overload of `QString::arg`. Chained substitutions and an
  insertion point before `/>` now produce valid dimensions.
- The first YAML key expression could request an unmatched capture for quoted
  values. JSON and YAML key rules are now separate and every emitted span is
  range-validated by a regression test.

### Verification

- Four native CTest executables pass, including the new renderer suite.
- `inkstill_native_qmllint` completes without warnings.
- Large preview images preserve their aspect ratio and small images retain their
  intrinsic size.
- Remote and escaping image URLs do not survive into rendered HTML.
- DPI-aware visual inspection confirms a centered 760-pixel reading column with no
  horizontal preview scrolling; a 680-pixel logical image cap remains inside it.
- A clean-`PATH` packaged executable smoke test passes.
- Current Windows package: 32.32 MB compressed and 83.21 MB extracted.
- First rendered frame: 279 ms; rendered idle working set: 86.97 MB; two-second
  idle CPU sample: 0%.
- The repository privacy scan passes for all 149 tracked and unignored files.

### Known gaps

- The native math subset is intentionally not a complete TeX engine.
- Image access is document-folder scoped until a workspace-root permission model is
  implemented.
- Diagram rendering and incremental parsing of very large documents remain future
  milestones.

### Next

Add persistent SQLite FTS5 workspace indexing and link-graph extraction, then
measure active typing and preview latency against the published performance budgets.
