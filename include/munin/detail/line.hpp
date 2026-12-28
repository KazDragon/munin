#pragma once
#include "munin/export.hpp"

#include <terminalpp/string.hpp>

#include <string>

namespace munin::detail {

// Source coordinates for the original scrolling_lines extension contract.
struct source_position
{
    std::size_t item = 0;
    std::size_t first = 0;
    std::size_t second = std::string::npos;

    MUNIN_EXPORT bool at_or_before(source_position const &anchor) const;
};

struct line
{
    source_position offset;
    terminalpp::string cells;
};

}  // namespace munin::detail
