---
name: munin-implementation
description: Use when implementing or changing Munin C++ components, layouts, rendering, events, public APIs or their tests. Follow the repository's design, file organisation, visual style and behavioural testing conventions.
---

# Implement a Munin change

Start with the behaviour a caller should observe. Find the closest working analogue and read its declaration, definition and representative tests together. Check its callers and the relevant source lists in `CMakeLists.txt`. For a bug, identify the smallest case that reproduces it.

## Check the wider epic

When analysing an issue that belongs to an epic, read the parent and skim the follow-up issues before settling on a design. Check whether a choice about APIs, ownership or data representation would force substantial rework when a later requirement arrives. Prefer the simplest design that meets the current acceptance criteria and leaves those requirements achievable. Keep implementation and tests scoped to the current issue. Leave future features and speculative abstractions for the issues that need them.

## Choose a precedent

| If the change concerns | Start with |
| --- | --- |
| Public operation and default behaviour | `component` and `basic_component` |
| Composite control or input handling | `button` and `framed_component` |
| Sizing and child placement | `layout` and `grid_layout` |
| Drawing and invalidation | `image` and `render_surface` |
| Child ownership and event routing | `container` |

Read only the references relevant to the change.

- [Code layout](references/code-layout.md) covers file placement, banners, names, includes and formatting.
- [Component implementation](references/component-implementation.md) covers extension points, ownership, events, rendering and introspection.
- [Testing](references/testing.md) covers behavioural cases, canvas comparisons and test execution.

## Apply conventions in order

1. **Required.** Respect existing API contracts, ownership, export visibility, C++20, build integration and the repository's `.clang-format`.
2. **Strong defaults.** Follow the established declaration and definition layout, documented public interfaces, non-virtual interface pattern, factories and behavioural test names. Use `grid_layout` as a layout exemplar when neighbouring files disagree about banners.
3. **Contextual choices.** Introduce private implementation structures, fluent helpers, JSON patches or specialised layouts only when the feature needs them. Preserve existing behaviour outside the change.

## Review before handing off

- Exercise the changed behaviour through the public interface. Run focused tests and the wider suite when available. Report checks performed and any gaps.
- Format changed C++ ranges with the repository configuration. Check the diff for unrelated edits and missing CMake entries.
- Compare the diff side by side with the analogue. Check ownership, declaration order, section headings, documentation, notifications and test vocabulary. Correct copied names and stale comments.
