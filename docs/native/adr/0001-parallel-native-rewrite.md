# ADR 0001: Develop the native application in parallel

Date: 2026-07-30  
Status: accepted

## Context

Inkstill already has a working Electron application, published binaries, recovery
behavior, and regression tests. Replacing it in place would remove the only stable
reference while high-risk editor and file-safety code is being rebuilt.

## Decision

Develop the C++/Qt application under `native/` on the `native-rewrite` branch.
Keep the Electron implementation and tests intact until the native release gates
pass.

## Consequences

- Existing users retain a usable release during development.
- Golden fixtures and workflows can compare native behavior with the current app.
- Some features temporarily exist twice.
- Cleanup happens only after an explicit native cutover decision.
