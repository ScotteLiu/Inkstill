# Inkstill Native rewrite plan

Status: active  
Started: 2026-07-30  
Working branch: `native-rewrite`

## Product intent

Rebuild Inkstill as a fast, calm, local-first desktop product using C++20 and
Qt 6.8.3. The rewrite must preserve ordinary Markdown files, keep user work safe,
and establish an original Inkstill interface language rather than copying another
product's visual assets or component shapes.

## Non-negotiable principles

1. User files remain the source of truth.
2. Keystrokes, file I/O, parsing, indexing, and export must never block the GUI
   thread long enough to produce visible input lag.
3. The existing Electron application remains usable until native parity is proven.
4. File safety is implemented before advanced presentation features.
5. Ink UI follows content-first, accessible design principles while using original
   colors, icons, components, and motion.
6. Every milestone records its decisions, tests, measurements, and known gaps.

## Target architecture

| Layer | Responsibility | Primary technology |
| --- | --- | --- |
| Application | startup, windows, platform integration | C++20, Qt Core/Gui |
| Document core | load, encoding, EOL, atomic save, recovery, conflicts | C++20 |
| Editor | text input, selection, undo, syntax highlighting | QTextDocument, Qt Quick |
| Markdown | incremental parse, AST, links, metadata | C++ library selected by benchmark |
| Preview | native incremental layout and cached rich blocks | Qt Quick, QTextDocument |
| Workspace | scanning, watching, tags, backlinks | C++ workers |
| Search | incremental full-text index | SQLite FTS5 |
| Export | HTML, PDF, print | native renderer |
| Ink UI | tokens, components, themes, motion, accessibility | QML, Qt Quick Controls |

Qt WebEngine is not a default dependency. A WebEngine-based fallback may only be
accepted for an isolated feature after package-size, memory, licensing, and runtime
costs are measured.

## Feature milestones

### Milestone 0 — foundation

- CMake and Qt project
- development record and architecture decision records
- atomic UTF-8 document loading and saving
- LF/CRLF and BOM preservation
- Ink UI tokens and first accessible component
- automated core tests

### Milestone 1 — safe editor

- tabs and session restoration
- source editor with Markdown highlighting
- open, save, save as, and operating-system Open With
- recovery journal and external-change conflict review
- find/replace, zoom, undo/redo, and large-file mode

### Milestone 2 — native Markdown

- CommonMark and GFM blocks
- tables, tasks, footnotes, YAML metadata, alerts, and TOC
- fenced-code language detection and highlighting
- images, math, and diagram renderer strategy
- Edit, Split, and Read views

### Milestone 3 — workspace

- file tree and quick open
- SQLite FTS5 search
- outline, Wiki links, backlinks, and unlinked mentions
- tags, properties, safe link refactoring, and local history

### Milestone 4 — product experience

- command palette
- Focus, Typewriter, and Hemingway modes
- project/chapters mode and citation workflow
- HTML/PDF export and print
- updater and signed cross-platform packages

## Performance budgets

Measurements are taken on documented reference hardware with release builds.

| Metric | Gate |
| --- | ---: |
| Cold start to interactive | <= 900 ms |
| Warm start to interactive | <= 500 ms |
| Idle working set | <= 90 MB |
| Idle CPU after settling | <= 0.5% |
| Keystroke-to-paint median | <= 16 ms |
| Keystroke-to-paint p99 | <= 32 ms |
| Main UI animation | stable 60 FPS |
| Open a 1 MB Markdown file | <= 100 ms |
| Open a 10 MB Markdown file | <= 500 ms |
| Indexed workspace query | <= 200 ms |
| Installed size without WebEngine | <= 80 MB target |

## Ink UI direction

- Brand accent: Ink Green with warm paper and neutral ink surfaces.
- Spacing: 4 px base grid; primary values 8, 12, 16, 24, and 32.
- Radius: 6, 10, and 14; pill shapes are reserved for appropriate controls.
- Motion: 120 ms feedback, 180 ms state changes, 240 ms spatial transitions.
- Motion is interruptible and disabled or reduced when the system requests reduced
  motion.
- Platform typography and keyboard conventions remain native.
- Icons are original SVG assets; third-party platform icon sets are not copied.
- Every interactive component exposes an accessible role, name, focus state, and
  keyboard action.

## Migration and release gate

The native application replaces the Electron application only when:

1. Golden Markdown fixtures render acceptably.
2. File-safety and recovery tests pass on all supported platforms.
3. Required user workflows achieve feature parity.
4. Accessibility checks pass with keyboard and screen-reader navigation.
5. Performance budgets pass in release builds.
6. Signed installers pass native installation and update tests.

No Electron source is deleted during the parallel rewrite.

## Nine-step execution record

| Step | Scope | Current state |
| ---: | --- | --- |
| 1 | Pin CMake, Qt, and MSVC toolchain | complete |
| 2 | Build, test, smoke test, and Windows CI | complete |
| 3 | Safe UTF-8 file core, atomic save, recovery | foundation complete |
| 4 | Native editor, direct document binding, highlighting | foundation complete |
| 5 | Native Edit/Split/Read preview | basic GFM complete; advanced renderers pending |
| 6 | Async workspace scan and file filtering | foundation complete; FTS5 and graph pending |
| 7 | Ink UI tokens, accessible controls, zoom, collapsible sidebar | foundation complete |
| 8 | Self-contained Windows portable packaging | complete; signing/updater pending |
| 9 | Tests, lint, privacy scan, package smoke, performance gates | initial gate complete |

“Foundation complete” means the architectural path is implemented and verified,
not that the native application has reached Electron feature parity. The migration
and release gate above remains authoritative.
