# ADR 0003: Prefer a native preview pipeline

Date: 2026-07-30  
Status: accepted

## Context

A bundled browser engine provides convenient HTML, math, and diagram rendering, but
adds substantial package size, process count, memory use, licensing inventory, and
startup work. Those costs conflict with the primary goal of the rewrite.

## Decision

Benchmark native Markdown parsing and Qt rendering first. Treat math and diagram
renderers as isolated, cacheable services. Consider Qt WebEngine only if a required
feature cannot be implemented with acceptable compatibility and the measured cost is
approved.

## Acceptance evidence

- Parser compatibility against the existing golden fixture set.
- Keystroke-to-preview latency for 1 MB and 10 MB documents.
- Idle and active memory with Edit, Split, and Read views.
- Package-size comparison with and without any browser engine.

## Consequences

- Common Markdown can remain lightweight and fast.
- Full diagram compatibility may arrive later than basic Markdown preview.
- The renderer interface must permit an optional fallback without coupling the
  document core to a browser engine.

## Initial implementation

The first slice uses `QTextDocument::MarkdownDialectGitHub` and native rich-text
layout with a 180 ms debounce. Preview work pauses above a 2,000,000-character
safety threshold. This validates the no-WebEngine architecture; CommonMark edge
cases, code token coloring, math, images, and diagrams remain separate renderer
milestones.
