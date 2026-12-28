#include "munin/scrolling_lines.hpp"

#include "document_view.hpp"
#include "munin/compass_layout.hpp"
#include "munin/view.hpp"
#include "munin/viewport.hpp"

#include <boost/numeric/conversion/cast.hpp>
#include <boost/signals2/shared_connection_block.hpp>
#include <terminalpp/virtual_key.hpp>

namespace munin {
// Prefer the first cell unless only the second continues on this line.
bool scrolling_lines::source_position::at_or_before(
    source_position const &anchor) const
{
    if (item != anchor.item) return item < anchor.item;
    return anchor.first != std::string::npos ? first <= anchor.first
                                             : second <= anchor.second;
}

namespace {
template <class Line>
class document_layout
{
public:
    explicit document_layout(std::vector<Line> const &lines) : lines_(lines)
    {
    }

    auto position_at(std::size_t row) const
    {
        return lines_.at(row).offset;
    }

    std::size_t location_of(decltype(Line::offset) const &position) const
    {
        std::size_t top = 0;
        while (top + 1 < lines_.size()
               && lines_[top + 1].offset.at_or_before(position))
            ++top;
        return top;
    }

    std::size_t height() const
    {
        return lines_.size();
    }

    terminalpp::element cell(std::size_t x, std::size_t y) const
    {
        if (y >= lines_.size() || x >= lines_[y].cells.size())
            return terminalpp::element{' '};
        return lines_[y].cells[x];
    }

private:
    std::vector<Line> const &lines_;
};

template <class Layout>
class document_component final : public basic_component
{
public:
    explicit document_component(Layout const &layout) : view_{layout}
    {
    }

private:
    terminalpp::extent do_get_preferred_size() const override
    {
        return {
            get_size().width_,
            boost::numeric_cast<terminalpp::coordinate_type>(
                view_.layout_.height())};
    }
    void do_draw(render_surface &surface, terminalpp::rectangle const &region)
        const override
    {
        view_.draw(surface, region);
    }
    detail::document_view<Layout const &> view_;
};

struct heading_layout
{
    terminalpp::string const &cells_;
    int height() const
    {
        return cells_.empty() ? 0 : 1;
    }
    terminalpp::element cell(std::size_t x, int) const
    {
        return x < cells_.size() ? cells_[x] : terminalpp::element{' '};
    }
};

template <class Layout, class Position>
struct passage_anchor final : viewport::vertical_anchor
{
    passage_anchor(Layout const &layout, Position &position)
      : layout_(layout), position_(position)
    {
    }
    void remember(terminalpp::coordinate_type offset) override
    {
        position_ = layout_.position_at(offset);
    }
    terminalpp::coordinate_type resolve() const override
    {
        return boost::numeric_cast<terminalpp::coordinate_type>(
            layout_.location_of(position_));
    }
    Layout const &layout_;
    Position &position_;
};
}  // namespace

struct scrolling_lines::impl
{
    using layout = document_layout<line>;
    explicit impl(scrolling_lines &self)
      : layout_(self.lines_),
        heading_{self.header_},
        body_(make_viewport(
            std::make_shared<document_component<layout>>(layout_),
            make_vertical_viewport_resize_strategy())),
        content_(view(
            make_compass_layout(),
            std::make_shared<document_component<heading_layout>>(heading_),
            compass_layout::heading::north,
            body_))
    {
        body_->set_vertical_anchor(
            std::make_unique<passage_anchor<layout, source_position>>(
                layout_, requested_));
        redraw_ = body_->on_redraw.connect([&self](auto const &) {
            self.on_redraw({
                {{}, self.get_size()}
            });
        });
    }
    layout layout_;
    heading_layout heading_;
    source_position requested_;
    std::shared_ptr<viewport> body_;
    std::shared_ptr<container> content_;
    boost::signals2::scoped_connection redraw_;
};

scrolling_lines::scrolling_lines() : pimpl_(std::make_unique<impl>(*this))
{
}
scrolling_lines::~scrolling_lines() = default;
void scrolling_lines::reset_content()
{
    refresh_content(false);
}
void scrolling_lines::refresh_content(bool appended)
{
    auto was = scrollable();
    if (!appended) pimpl_->requested_ = {};
    reflow();
    if (was != scrollable()) on_scrollable_changed(scrollable());
}
void scrolling_lines::do_set_size(terminalpp::extent const &size)
{
    if (size == get_size()) return;
    auto const was = scrollable();
    basic_component::do_set_size(size);
    reflow();
    if (was != scrollable()) on_scrollable_changed(scrollable());
}

void scrolling_lines::reflow()
{
    lines_.clear();
    auto const size = get_size();
    auto body = size;
    if (size.width_ > 0 && size.height_ > 0)
    {
        layout_lines(static_cast<std::size_t>(size.width_));
    }
    else
        body = {};
    {
        // The complete reflow below already invalidates heading and body.
        boost::signals2::shared_connection_block block(pimpl_->redraw_);
        pimpl_->content_->set_size(body);
    }
    on_redraw({
        {{}, size}
    });
}
std::shared_ptr<bounded_range> scrolling_lines::get_vertical_range() const
{
    return pimpl_->body_->get_vertical_range();
}
bool scrolling_lines::scrollable() const
{
    auto state = get_vertical_range()->snapshot();
    return state->visible_span > 0 && state->maximum_offset() > 0;
}
bool scrolling_lines::do_can_receive_focus() const
{
    // Traversal also checks eligibility before releasing existing focus.
    return has_focus() || scrollable() || focus_when_fitting();
}
terminalpp::extent scrolling_lines::do_get_preferred_size() const
{
    return {1, 1};
}

void scrolling_lines::do_event(std::any const &event, event_context &context)
{
    auto key = std::any_cast<terminalpp::virtual_key>(&event);
    if (!key || !has_focus()) return basic_component::do_event(event, context);
    auto state = get_vertical_range()->snapshot();
    auto top = state->offset;
    auto const last = state->maximum_offset();
    using terminalpp::vk;
    switch (key->key)
    {
        case vk::home:
            pimpl_->requested_ = {};
            top = 0;
            break;
        case vk::end:
            top = last;
            break;
        case vk::cursor_up:
            --top;
            break;
        case vk::cursor_down:
            top += std::min(1, last - top);
            break;
        case vk::pgup:
            top -= state->visible_span;
            break;
        case vk::pgdn:
            top += std::min(state->visible_span, last - top);
            break;
        default:
            return basic_component::do_event(event, context);
    }
    get_vertical_range()->set_offset(top);
}

void scrolling_lines::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    pimpl_->content_->draw(surface, region);
}
}  // namespace munin
