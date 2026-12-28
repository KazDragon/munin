#pragma once

#include <algorithm>
#include <string>

namespace munin::detail {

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

}  // namespace munin::detail
