#pragma once
#include "munin/export.hpp"
#include "munin/model.hpp"

#include <terminalpp/core.hpp>

namespace munin {

/// \brief A description of the visible portion of some content, along a single axis.
/// 
/// Content
/// ┌──────────────────────────┐
/// │ Line 0                   │ ─┐
/// │ Line 1                   │  │ offset = 4
/// │ Line 2                   │  │
/// │ Line 3                   │ ─┘
/// ╔══════════════════════════╗
/// ║ Line 4                   ║ ─┐
/// ║ Line 5                   ║  │
/// ║ Line 6                   ║  │ visible_span = 6
/// ║ Line 7                   ║  │
/// ║ Line 8                   ║  │
/// ║ Line 9                   ║ ─┘
/// ╚══════════════════════════╝
/// │ Line 10                  │
/// │ Line 11                  │
/// │ ...                      │
/// │ Line 18                  │
/// │ Line 19                  │
/// └──────────────────────────┘
/// Total extent = 20 
struct MUNIN_EXPORT range_state
{
    /// The offset of the first visible element in the content.
    terminalpp::coordinate_type offset = 0;

    /// The number of visible elements in the content.
    terminalpp::coordinate_type visible_span = 0;

    /// The total number of elements in the content.
    terminalpp::coordinate_type extent = 0;

    [[nodiscard]] constexpr terminalpp::coordinate_type maximum_offset() const
    {
        return std::max(0, extent - visible_span);
    }

    [[nodiscard]] constexpr friend bool operator==(range_state const &, range_state const &) = default;
};

/// Writable scrolling geometry on the serial UI context.
/// Give each viewport axis its own range. The viewport supplies the extent
/// and visible span. Other writers use set_offset() to scroll that view.
/// A zero visible span forces the offset to zero.
/// Observers read the installed state and must not write back during delivery.
class MUNIN_EXPORT bounded_range : public model<range_state>
{
public:
    /// Replace the geometry and clamp the offset. Negative sizes are invalid.
    void set(range_state state);
    /// Scroll without changing geometry.
    void set_offset(terminalpp::coordinate_type offset);

protected:
    /// Install without notifying. The viewport installs both axes before
    /// delivery.
    virtual void do_install(snapshot_type state) = 0;
    /// Notify subscribers synchronously after installation.
    virtual void do_notify() = 0;

private:
    friend class viewport;
    bool install(range_state state);
};

/// Create an independent range with a clamped initial position.
[[nodiscard]] MUNIN_EXPORT std::shared_ptr<bounded_range> make_bounded_range(
    range_state initial = {});

/// Bind a scrollbar without changing its concrete type.
struct with_range
{
    template <class Bar>
    friend std::shared_ptr<Bar> operator|(
        std::shared_ptr<Bar> const &bar, with_range const &binding)
    {
        bar->set_range(binding.range_);
        return bar;
    }
    std::shared_ptr<bounded_range> range_;
};

/// Bind the horizontal axis of a viewport, pane or frame.
struct with_horizontal_range
{
    template <class View>
    friend std::shared_ptr<View> operator|(
        std::shared_ptr<View> const &view, with_horizontal_range const &binding)
    {
        view->set_horizontal_range(binding.range_);
        return view;
    }
    std::shared_ptr<bounded_range> range_;
};

/// Bind the vertical axis of a viewport, pane or frame.
struct with_vertical_range
{
    template <class View>
    friend std::shared_ptr<View> operator|(
        std::shared_ptr<View> const &view, with_vertical_range const &binding)
    {
        view->set_vertical_range(binding.range_);
        return view;
    }
    std::shared_ptr<bounded_range> range_;
};
}  // namespace munin
