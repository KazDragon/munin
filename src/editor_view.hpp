#pragma once
#include "document_view.hpp"
#include "text_change.hpp"

#include <boost/signals2/connection.hpp>
#include <terminalpp/string.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace munin::detail {
using coordinate = terminalpp::coordinate_type;

struct document_cursor
{
    std::int32_t caret_position_ = 0;
    terminalpp::point cursor_position_{};
    void seek(std::int32_t index, std::int32_t length)
    {
        caret_position_ = std::clamp(index, 0, length);
    }
};

// Line starts and cells are built together. An exact-width line reserves
// a following insertion point, which an immediate newline also occupies.
class text_layout
{
    struct row
    {
        coordinate start;
        terminalpp::string cells;
    };
    std::vector<row> rows_{
        {0, {}}
    };

public:
    void reflow(terminalpp::string const &text, coordinate width)
    {
        rows_.assign(1, row{0, {}});
        coordinate index = 0;
        bool wrapped = false;
        for (auto const &cell : text)
        {
            ++index;
            if (cell.glyph_.character_ == '\n')
            {
                if (wrapped)
                    rows_.back().start = index;
                else
                    rows_.push_back({index, {}});
                wrapped = false;
                continue;
            }
            rows_.back().cells += cell;
            wrapped =
                width > 0
                && rows_.back().cells.size() == static_cast<std::size_t>(width);
            if (wrapped) rows_.push_back({index, {}});
        }
    }
    coordinate height() const
    {
        return static_cast<coordinate>(rows_.size());
    }
    terminalpp::element cell(coordinate x, coordinate y) const
    {
        if (y >= height()
            || x >= static_cast<coordinate>(rows_[y].cells.size()))
            return terminalpp::element{' '};
        return rows_[y].cells[x];
    }
    terminalpp::point location_of(coordinate index, coordinate width) const
    {
        auto it = std::upper_bound(
            rows_.begin(),
            rows_.end(),
            index,
            [](coordinate offset, row const &line) {
                return offset < line.start;
            });
        auto y = static_cast<coordinate>(it - rows_.begin() - 1);
        auto x = index - rows_[y].start;
        if (width > 0 && x == width) return {0, y + 1};
        return {x, y};
    }
    coordinate position_at(terminalpp::point point, coordinate width) const
    {
        auto const &line = rows_[std::clamp(point.y_, 0, height() - 1)];
        auto last = std::min(
            std::max(0, width - 1), static_cast<coordinate>(line.cells.size()));
        return line.start + std::clamp(point.x_, 0, last);
    }
};

// A single row exposes either retained elements or just a mask length.
struct single_line_layout
{
    std::shared_ptr<text_state const> snapshot_;
    coordinate length_ = 0;
    coordinate offset_ = 0;
    terminalpp::element cell(coordinate column, coordinate) const
    {
        auto index = column + offset_;
        if (index >= length_) return terminalpp::element{' '};
        return snapshot_ ? snapshot_->content_[index]
                         : terminalpp::element{'*'};
    }
    coordinate position_at(coordinate column) const
    {
        return column + offset_;
    }
    terminalpp::point location_of(
        coordinate index, coordinate width, bool scrolling)
    {
        auto last = std::max(0, width - 1);
        auto maximum = std::max(0, length_ - last);
        offset_ = scrolling ? std::clamp(
                                  offset_,
                                  std::max(0, index - last),
                                  std::min(index, maximum))
                            : 0;
        return {std::min(index - offset_, last), 0};
    }
};

template <class Layout>
struct editor_view : document_view<Layout>, document_cursor
{
    template <class Refresh>
    void bind(
        std::shared_ptr<text_document> document,
        bool multiline,
        Refresh refresh)
    {
        if (!document || document->multiline() != multiline)
            throw std::invalid_argument(
                "Document input mode does not match the editor");
        auto token = std::make_shared<detail::edit_origin>();
        auto next = document->observe(
            [this, refresh] { refresh(document_->current_change()); });
        connection_ = std::move(next);
        document_ = std::move(document);
        origin_ = std::move(token);
    }

    void submit(text_change change)
    {
        // An observer can detach its own editor during publication.
        auto document = document_;
        change.origin_ = origin_;
        document->apply(std::move(change));
    }
    auto get_caret_position() const
    {
        return caret_position_;
    }
    auto get_cursor_position() const
    {
        return cursor_position_;
    }
    auto position_after(text_change const *change) const
    {
        return change && change->origin_ == origin_ ? change->position_
                                                    : caret_position_;
    }
    std::shared_ptr<text_document> document_;
    std::shared_ptr<edit_origin const> origin_;
    boost::signals2::scoped_connection connection_;
};
}  // namespace munin::detail
