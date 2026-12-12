#include "munin/padding_layout.hpp"

#include "munin/component.hpp"

#include <algorithm>
namespace munin {
padding_layout::padding_layout(terminalpp::extent margin)
  : margin_{std::max(0, margin.width_), std::max(0, margin.height_)}
{
}
terminalpp::extent padding_layout::do_get_preferred_size(
    children const &items, std::vector<std::any> const &) const
{
    if (items.empty()) return {};
    auto size = items.front()->get_preferred_size();
    return {
        size.width_ + 2 * margin_.width_, size.height_ + 2 * margin_.height_};
}
void padding_layout::do_layout(
    children const &items,
    std::vector<std::any> const &,
    terminalpp::extent size) const
{
    if (items.empty()) return;
    auto &child = *items.front();
    auto preferred = child.get_preferred_size();
    auto x =
        std::clamp((size.width_ - preferred.width_) / 2, 0, margin_.width_);
    auto y =
        std::clamp((size.height_ - preferred.height_) / 2, 0, margin_.height_);
    child.set_position({x, y});
    child.set_size({size.width_ - 2 * x, size.height_ - 2 * y});
}
nlohmann::json padding_layout::do_to_json() const
{
    return {
        {"type",       "padding_layout"},
        {"horizontal", margin_.width_  },
        {"vertical",   margin_.height_ }
    };
}

std::unique_ptr<layout> make_padding_layout(terminalpp::extent margin)
{
    return std::make_unique<padding_layout>(margin);
}
}  // namespace munin
