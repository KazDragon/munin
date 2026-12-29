#pragma once
#include "munin/bounded_range.hpp"

#include <optional>
#include <cstdint>

namespace munin::detail {
/// Preserve distinct endpoint cells and distribute interior positions evenly.
inline std::optional<terminalpp::coordinate_type> slider_position(
    range_state const &state, terminalpp::coordinate_type length)
{
    auto const maximum = state.maximum_offset();
    if (!maximum || !length) return std::nullopt;
    if (!state.offset || length == 1) return 0;
    if (state.offset == maximum) return length - 1;
    auto const interior = static_cast<std::int64_t>(state.offset) - 1;
    return static_cast<terminalpp::coordinate_type>(
        1 + interior * (length - 2) / (maximum - 1));
}
}  // namespace munin::detail
