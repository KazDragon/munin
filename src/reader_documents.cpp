#include "munin/detail/reader_documents.hpp"

#include <algorithm>
namespace munin::detail {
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
void paragraph_document::layout(
    std::size_t width, std::vector<line> &lines) const
{
    for (std::size_t i = 0; i < get().size(); ++i)
    {
        if (i)
            lines.push_back({
                {i, 0},
                {}
            });
        wrap(get()[i], width, [&](auto offset, auto text) {
            lines.push_back({
                {i, offset + 1},
                terminalpp::string{text}
            });
        });
    }
}

void table_document::layout(
    std::size_t width,
    std::vector<line> &lines,
    terminalpp::string &heading) const
{
    auto preferred = headings_.second.size();
    for (auto const &r : get())
        preferred = std::max(preferred, r.second.size());
    auto right = std::max(std::size_t{1}, std::min(preferred, width / 2));
    auto left = width > 2 ? width - 1 - right : 1;
    auto combine = [&](std::string a, std::string const &b) {
        a.resize(left, ' ');
        return terminalpp::string{a + " " + b};
    };
    heading = combine(headings_.first, headings_.second);
    for (std::size_t i = 0; i < get().size(); ++i)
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
        auto a = cells(get()[i].first, left);
        auto b = cells(get()[i].second, right);
        auto height = std::max(a.size(), b.size());
        a.resize(height);
        b.resize(height);
        for (std::size_t y = 0; y < height; ++y)
            lines.push_back({
                {i, a[y].offset, b[y].offset},
                combine(a[y].text, b[y].text)
            });
    }
}

}  // namespace munin::detail
