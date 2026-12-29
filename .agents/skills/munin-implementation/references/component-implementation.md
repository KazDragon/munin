# Component implementation

## Find the smallest extension point

Look for an existing operation, then an existing component or layout that can do the work. In `src/button.cpp`, an image, grid layout and framed component supply presentation while the button handles activation. In `src/framed_component.cpp`, a layout specific to that composition stays private to the file.

For a new extensible operation follow `include/munin/component.hpp` and `src/component.cpp`. Keep the public operation non-virtual. Validate shared invariants there and delegate to a protected virtual `do_*` hook. For instance, `set_size` checks both dimensions before calling `do_set_size`. Call the public operation from clients.

- Override the narrowest applicable hook and mark it `override`. Match constness and use `[[nodiscard]]` on queries following neighbouring declarations.
- Before adding a pure virtual hook, inspect every implementer, including test doubles. Put shared default behaviour at the level that owns it, as in `basic_component`.
- Store simple state directly as in `grid_layout`. For substantial hidden state see `image::impl` and `container` with `pimpl_`.

## Construct and configure

Match the nearest factory's ownership and return type. Component factories such as `make_button` return a concrete `std::shared_ptr<button>`. Layout factories such as `make_grid_layout` return `std::unique_ptr<layout>`. Borrow by reference where lifetime permits. Move transferred values into their destination.

For pipeline configuration, inspect `with_id` in `include/munin/component.hpp`. Keep the setter authoritative. A small configuration object carries the argument. Its templated hidden friend `operator|` calls the setter and returns the same shared pointer with its concrete type intact. Check chaining and pointer identity. Account for move-only arguments before copying that signature.

## Trace observable consequences

- **Events.** Inspect `do_event` in `src/button.cpp`. Use pointer-form `std::any_cast` to recognise payloads. Respect `event_context` and the existing routing rules. Check whether a click will be delivered later before firing an action immediately.
- **Signals.** Reuse Boost.Signals2 `on_*` notifications. Check connection lifetimes, repeated assignments and the state observers see when a signal fires.
- **Geometry.** Use Terminal++ points, extents and rectangles. Keep preferred size and actual placement consistent when space is constrained. Account for empty inputs.
- **Rendering.** Draw terminal elements through `render_surface` within the requested region. Check coordinate offsets and clipping. Follow `src/image.cpp` when content changes. Repaint affected old and new bounds so shrinking content leaves no stale cells. Notify preferred-size changes when appropriate.
- **Introspection.** Inspect the base `do_to_json` and existing JSON tests. Preserve applicable inherited attributes, set the concrete type and expose meaningful state. Reuse `detail::to_json` for geometry. A composite control can present one accessible name while keeping internal children private, as in `button`.
