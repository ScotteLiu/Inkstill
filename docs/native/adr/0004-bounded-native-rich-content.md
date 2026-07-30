# ADR 0004: Bound rich content inside the native renderer

Date: 2026-07-30
Status: accepted

## Context

Code coloring, mathematical notation, and local images are expected in a modern
Markdown editor. Loading a browser engine or accepting arbitrary HTML and remote
resources would increase memory, package size, attack surface, and privacy risk.
Displaying images at their intrinsic dimensions can also break the reading layout.

## Decision

Keep rich-content rendering in the Qt text stack:

- Recognize fenced-code languages through a small alias table and apply deterministic
  native token formats.
- Render a documented, escaped subset of LaTeX into native rich text.
- Resolve images locally, reject network URLs and paths outside the document folder,
  validate format, file size, and decoded dimensions, and report blocked images.
- Cap oversized preview images at 680 pixels while preserving aspect ratio. Never
  upscale small images, and preserve an author's explicit HTML width.
- Keep all three services independent of the document controller so they can be
  tested and replaced without coupling file I/O to presentation.

## Consequences

- Common code, formula, and image workflows remain single-process and lightweight.
- Unsupported LaTeX commands remain readable text rather than executing or loading
  external content.
- Documents that intentionally reference assets above their own folder need a future
  explicit workspace-root policy; they are blocked by default today.
- Full language-server highlighting, TeX layout, SVG, remote images, and diagrams are
  deliberately outside this milestone.

## Acceptance evidence

- Renderer tests cover aliases, strings, YAML spans, code labels, token colors,
  common math, legacy bracket math, code/math separation, local image acceptance,
  path and network rejection, and proportional image sizing.
- QML lint and native CTest must remain release gates.
- Visual review must confirm that a large Markdown image no longer overflows the
  reading column.
