#pragma once
#include <terminalpp/string.hpp>

#include <string>
#include <vector>

namespace munin::detail {
// Source coordinates for the original scrolling_lines extension contract.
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
}  // namespace munin::detail
