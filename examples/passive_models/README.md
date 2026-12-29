# Passive models

Build the `passive_models` target with `MUNIN_WITH_EXAMPLES=ON`. Run it in a mouse-enabled terminal. Click **Work** for a two-line image and a solid rule of equals signs. Click **Done** to shrink the image and change the rule to dashes. Click **OK** to exit.

The frame title and status bar share one message. Wait five seconds for the status message to scroll away. The title stays in place. Click the same button again to restart the marquee.

## Binding through a component

`component::set_model()` accepts a shared source for the component's primary role. The component retains it and synchronises immediately. A null source, an incompatible value type or a component without a primary role raises `std::invalid_argument` and leaves the existing binding intact.

| Component | Model value | Construction helper |
| --- | --- | --- |
| Brush | `brush_pattern` | `make_brush_from_model` |
| Image | `image_content` | `make_image_from_model` |
| Filled box | `terminalpp::element` | `make_fill_from_model` |
| Status bar | `terminalpp::string` | `make_status_bar_from_model` (animator first) |
| Titled frame | `terminalpp::string` | `make_titled_frame_from_model` |

Both `image_content` and `brush_pattern` are vectors of terminal strings. An image centres the rows, while a brush tiles them. An empty vector or a single empty string clears an image. Setting raw content or a message detaches that view from its previous source, including for equal values.

The image's background fill, the box's preferred size, the status bar's animation clock and the frame's focus styling are local. A filled box created with a surface function evaluates it at draw time until a model replaces it.

Use the fluent helper on a configured component to retain its local settings.

```cpp
auto rows = munin::make_model(munin::image_content{"Ready"});
auto picture = munin::make_image('.') | munin::with_model(rows);
std::shared_ptr<munin::component> view = picture;
view->set_model(munin::make_constant_model(munin::image_content{"Done"}));
```
