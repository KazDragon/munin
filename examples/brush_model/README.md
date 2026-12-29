# Brush model

Build the `brush_model` target with `MUNIN_WITH_EXAMPLES=ON` and run it in a mouse-enabled terminal. Click **Red X** or **Green Y** to tile the centre with that character and colour. Resize the terminal to see the brush fill its new bounds. Click **OK** to exit.

[The content](content.hpp) uses one `munin::view` call. Both buttons keep a writable `value_model<brush_pattern>`. The brush retains a read-only source through `with_model`. No button needs a reference to the brush.

## Binding a pattern

```cpp
auto source = munin::make_model(munin::brush_pattern{"AB", "C"});
auto first = munin::make_brush_from_model(source);
auto second = munin::make_brush() | munin::with_model(source);

source->set({"XY"});
first->set_pattern("XY");
source->set({"#"}); // Only second follows.
first->set_model(source); // Immediately displays # again.
```

Every raw setter replaces the receiving brush's binding with a constant, even for equal data. Calling `set_pattern()` restores a single space. Empty patterns and empty rows draw whitespace.

## Implementing a source

Derive from `munin::model<T>` and implement `do_snapshot()` and `do_observe()`. Always supply a non-null immutable snapshot that remains valid while a reader holds it. Binding does not probe the snapshot. Returning null violates the source contract and causes `snapshot()` to throw `std::logic_error` when read.

Subscribe without firing an initial callback. If subscription fails, throw without retaining the callback. Publish synchronously on the host's serial UI context, install the snapshot before notifying observers and honour disconnection. Never queue a callback for later delivery.

## Replacing a binding

A null or incompatible source throws `std::invalid_argument`. The binding subscribes to the new source before disconnecting the old one. If subscription throws, the old source and subscription remain active. The initial refresh runs after the switch. An exception from that refresh does not roll back the binding.

Keep the component alive and its binding unchanged throughout each refresh, including the initial refresh and any layout or redraw observers it invokes. Defer destruction or rebinding (including raw setters such as `set_pattern()`) until notification returns.

`value_model<T>::set` publishes every assignment without requiring equality comparison. Writes made during notification wait until that publication completes.
