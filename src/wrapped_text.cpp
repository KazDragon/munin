#include "munin/wrapped_text.hpp"

#include "munin/render_surface.hpp"
#include "munin/table.hpp"

#include <boost/numeric/conversion/cast.hpp>
#include <boost/signals2/shared_connection_block.hpp>
#include <terminalpp/virtual_key.hpp>

#include <algorithm>
namespace munin {
namespace {
template <class Emit>
void wrap(std::string const &text, std::size_t width, Emit emit)
{
    std::size_t start = 0;
    do
    {
        auto end = std::min(start + width, text.size());
        if (end < text.size())
        {
            auto const space = text.rfind(' ', end);
            if (space != std::string::npos && space > start) end = space;
        }
        emit(start, text.substr(start, end - start));
        start = text.find_first_not_of(' ', end);
    } while (start != std::string::npos);
}
}  // namespace
void wrapped_text::set_content(std::vector<std::string> paragraphs)
{
    set_model(make_constant_model(std::move(paragraphs)));
}
void wrapped_text::do_set_model(std::shared_ptr<model_base const> source)
{
    paragraphs_.bind(std::move(source));
}
std::shared_ptr<wrapped_text> make_wrapped_text_from_model(
    std::shared_ptr<model<std::vector<std::string>> const> source)
{
    return std::make_shared<wrapped_text>() | with_model(std::move(source));
}
void wrapped_text::layout_lines(std::size_t width)
{
    for (std::size_t i = 0; i < paragraphs_.get().size(); ++i)
    {
        if (i)
            lines_.push_back({
                {i, 0},
                {}
            });
        wrap(paragraphs_.get()[i], width, [&](auto offset, auto text) {
            lines_.push_back({
                {i, offset + 1},
                terminalpp::string{text}
            });
        });
    }
}
table::table(std::string first, std::string second)
  : headings_{std::move(first), std::move(second)}
{
}
void table::set_rows(std::vector<row> rows)
{
    set_model(make_constant_model(std::move(rows)));
}
void table::do_set_model(std::shared_ptr<model_base const> source)
{
    rows_.bind(std::move(source));
}
std::shared_ptr<table> make_table_from_model(
    std::string first,
    std::string second,
    std::shared_ptr<model<std::vector<table::row>> const> source)
{
    return std::make_shared<table>(std::move(first), std::move(second))
         | with_model(std::move(source));
}
void table::layout_lines(std::size_t width)
{
    auto preferred = headings_.second.size();
    for (auto const &r : rows_.get())
        preferred = std::max(preferred, r.second.size());
    auto right = std::max(std::size_t{1}, std::min(preferred, width / 2));
    auto left = width > 2 ? width - 1 - right : 1;
    auto combine = [&](std::string a, std::string const &b) {
        a.resize(left, ' ');
        return terminalpp::string{a + " " + b};
    };
    header_ = combine(headings_.first, headings_.second);
    for (std::size_t i = 0; i < rows_.get().size(); ++i)
    {
        auto cells = [](auto const &text, auto size) {
            struct fragment
            {
                std::size_t offset = std::string::npos;
                std::string text;
            };
            std::vector<fragment> result;
            wrap(text, size, [&](auto offset, auto part) {
                result.push_back({offset, std::move(part)});
            });
            return result;
        };
        auto a = cells(rows_.get()[i].first, left);
        auto b = cells(rows_.get()[i].second, right);
        auto height = std::max(a.size(), b.size());
        a.resize(height);
        b.resize(height);
        for (std::size_t y = 0; y < height; ++y)
            lines_.push_back({
                {i, a[y].offset, b[y].offset},
                combine(a[y].text, b[y].text)
            });
    }
}
void scrolling_lines::reset_content()
{
    refresh_content(false);
}
void scrolling_lines::refresh_content(bool appended)
{
    auto was = scrollable();
    if (!appended) anchor_ = {};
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
    if (size.width_ <= 0 || size.height_ <= 0)
    {
        boost::signals2::shared_connection_block block(navigation_);
        range_->set({});
        return;
    }
    layout_lines(static_cast<std::size_t>(size.width_));
    std::size_t top = 0;
    while (top + 1 < lines_.size()
           && lines_[top + 1].offset.at_or_before(anchor_))
        ++top;
    {
        // Clamping during layout must not move the remembered source passage.
        boost::signals2::shared_connection_block block(navigation_);
        range_->set(
            {boost::numeric_cast<terminalpp::coordinate_type>(lines_.size()),
             boost::numeric_cast<terminalpp::coordinate_type>(body_height()),
             boost::numeric_cast<terminalpp::coordinate_type>(top)});
    }
    on_redraw({
        {{}, get_size()}
    });
}

std::size_t scrolling_lines::body_height() const
{
    return static_cast<std::size_t>(
        std::max(0, get_size().height_ - (header_.empty() ? 0 : 1)));
}
std::shared_ptr<bounded_range> scrolling_lines::get_vertical_range() const
{
    return range_;
}
void scrolling_lines::range_changed()
{
    anchor_ = lines_.at(range_->snapshot()->offset).offset;
    on_redraw({
        {{}, get_size()}
    });
}
bool scrolling_lines::scrollable() const
{
    auto state = range_->snapshot();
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
    auto state = range_->snapshot();
    auto top = state->offset;
    auto const last = state->maximum_offset();
    using terminalpp::vk;
    switch (key->key)
    {
        case vk::home:
            anchor_ = {};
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
    range_->set_offset(top);
}
void scrolling_lines::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    auto const top = static_cast<std::size_t>(range_->snapshot()->offset);
    for (auto y = region.origin_.y_;
         y < region.origin_.y_ + region.size_.height_;
         ++y)
    {
        bool heading = !header_.empty() && y == 0;
        auto row = top + y - (!header_.empty() && !heading ? 1 : 0);
        auto cells = heading             ? &header_
                   : row < lines_.size() ? &lines_[row].cells
                                         : nullptr;
        for (auto x = region.origin_.x_;
             x < region.origin_.x_ + region.size_.width_;
             ++x)
        {
            surface[x][y] = cells && static_cast<std::size_t>(x) < cells->size()
                              ? (*cells)[x]
                              : terminalpp::element{' '};
        }
    }
}
}  // namespace munin
