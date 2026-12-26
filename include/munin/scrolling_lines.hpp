#pragma once
#include "munin/basic_component.hpp"
#include "munin/bounded_range.hpp"

#include <terminalpp/string.hpp>

#include <string>
#include <utility>
#include <vector>
namespace munin {
class MUNIN_EXPORT scrolling_lines : public basic_component
{
public:
    /// Body lines only. Use set_offset to navigate, leaving geometry to the
    /// reader.
    [[nodiscard]] std::shared_ptr<bounded_range> get_vertical_range() const;
    [[nodiscard]] bool scrollable() const;
    boost::signals2::signal<void(bool)> on_scrollable_changed;

protected:
    struct source_position
    {
        std::size_t item = 0;
        std::size_t first = 0;
        std::size_t second = std::string::npos;

        // Prefer the first cell unless only the second continues on this line.
        bool at_or_before(source_position const &anchor) const
        {
            if (item != anchor.item) return item < anchor.item;
            return anchor.first != std::string::npos ? first <= anchor.first
                                                     : second <= anchor.second;
        }
    };
    struct line
    {
        source_position offset;
        terminalpp::string cells;
    };
    virtual void layout_lines(std::size_t width) = 0;
    virtual bool focus_when_fitting() const
    {
        return false;
    }
    std::vector<line> lines_;
    terminalpp::string header_;
    void reset_content();
    void refresh_content(bool appended);

private:
    // The first visible line can move when more content fits. Only reader
    // input or replacement content changes the requested position.
    source_position anchor_;
    void reflow();
    std::size_t body_height() const;
    void range_changed();
    bool do_can_receive_focus() const override;
    terminalpp::extent do_get_preferred_size() const override;
    void do_set_size(terminalpp::extent const &size) override;
    void do_draw(render_surface &surface, terminalpp::rectangle const &region)
        const override;
    void do_event(std::any const &event, event_context &context) override;
    std::shared_ptr<bounded_range> range_ = make_bounded_range();
    boost::signals2::scoped_connection navigation_ =
        range_->observe([this] { range_changed(); });
};
}  // namespace munin
