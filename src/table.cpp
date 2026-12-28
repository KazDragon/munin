#include "munin/table.hpp"

#include "wrap.hpp"

namespace munin {

table::table(std::string first, std::string second)
  : rows_([this](bool appended) { refresh_content(appended); }),
    headings_{std::move(first), std::move(second)}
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
            detail::wrap(text, size, [&](auto offset, auto part) {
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

}  // namespace munin
