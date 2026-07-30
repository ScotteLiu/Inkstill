# ADR 0002: Use C++20, Qt Quick, and an original Ink UI system

Date: 2026-07-30  
Status: accepted

## Context

The product needs native performance, cross-platform support, refined motion, and a
consistent identity. A widget-only interface is mature but makes a custom animated
design system harder to evolve. An interface implemented primarily in scripting
would weaken the performance objective.

## Decision

- Use C++20 for application services and performance-sensitive work.
- Pin the initial product baseline to the installed Qt 6.8.3 toolchain. Upgrade
  only after the newer line passes the same compatibility and performance gates.
- Use Qt Quick/QML for the application shell and reusable Ink UI components.
- Use Qt Quick Controls as behavioral foundations, then apply original Inkstill
  tokens, visuals, and motion.
- Keep animations short, purposeful, interruptible, and compatible with reduced
  motion.
- Preserve native platform menus, window behavior, keyboard conventions, and
  accessibility semantics.

## Consequences

- Designers and engineers can iterate on QML components independently of core logic.
- QML bindings, delegates, effects, and hidden elements require profiling discipline.
- The project must test keyboard and screen-reader behavior for every custom control.
- Apple design principles may inform hierarchy and motion, but Apple assets and
  distinctive component copies are not part of Ink UI.
