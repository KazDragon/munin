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

// Row boundaries are local to the allocation. Cells stay in the document.
class text_layout
{
    struct row
    {
        coordinate start = 0, length = 0;
    };
    std::vector<row> rows_{row{}};

public:
    multiline_document const *source_ = nullptr;
    std::shared_ptr<text_state const> fallback_;
    auto const &read(coordinate index) const
    {
        return source_ ? source_->cells_[index] : fallback_->content_[index];
    }
    template <class Read>
    void rebuild(coordinate size, coordinate width, Read read_cell)
    {
        rows_.assign(1, row{});
        splice(0, 0, size, size, width, read_cell);
    }
    template <class Read>
    void splice(
        coordinate start,
        coordinate removed,
        coordinate inserted,
        coordinate size,
        coordinate width,
        Read read_cell)
    {
        auto delta = inserted - removed;
        auto first = location_of(start, 0).y_;
        // Resume at the edit point, including an exact-width insertion row.
        auto current = rows_[first];
        current.length = start - current.start;
        bool wrapped = first > 0 && width > 0 && !current.length
                    && rows_[first - 1].length == width
                    && rows_[first - 1].start + width == start;
        std::vector<row> replacement;
        if (width > 0 && current.length == width)
        {
            replacement.push_back(current);
            current = {start, 0};
            wrapped = true;
        }
        coordinate end = start;
        for (; end < size;)
        {
            auto newline = read_cell(end++).glyph_.character_ == '\n';
            if (newline)
            {
                if (!wrapped) replacement.push_back(current);
                current = {end, 0};
                wrapped = false;
                // The next unchanged hard line starts a reusable suffix.
                if (end > start + inserted) break;
            }
            else
            {
                wrapped = ++current.length == width;
                if (wrapped)
                {
                    replacement.push_back(current);
                    current = {end, 0};
                }
            }
        }
        auto last = rows_.end();
        if (end < size)
        {
            last = std::lower_bound(
                rows_.begin() + first,
                rows_.end(),
                end - delta,
                [](row const &line, coordinate p) { return line.start < p; });
            for (auto it = last; it != rows_.end(); ++it) it->start += delta;
        }
        else
            replacement.push_back(current);
        auto where = rows_.erase(rows_.begin() + first, last);
        rows_.insert(where, replacement.begin(), replacement.end());
    }
    coordinate height() const
    {
        return static_cast<coordinate>(rows_.size());
    }
    terminalpp::element cell(coordinate x, coordinate y) const
    {
        if (y >= height() || x >= rows_[y].length)
            return terminalpp::element{' '};
        return read(rows_[y].start + x);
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
        auto last = std::min(std::max(0, width - 1), line.length);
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
    auto active_edit() const
    {
        return document_->current_change();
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
