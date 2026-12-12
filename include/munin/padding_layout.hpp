#pragma once
#include "munin/layout.hpp"
namespace munin {
/// Apply symmetric margins to the first child. Additional children are
/// untouched. Negative margins become zero. Each axis gives up pairs of margin
/// cells before clipping the child. An odd spare cell goes to the child.
class MUNIN_EXPORT padding_layout final : public layout
{
public:
    explicit padding_layout(terminalpp::extent margin);

private:
    using children = std::vector<std::shared_ptr<component>>;
    [[nodiscard]] terminalpp::extent do_get_preferred_size(
        children const &, std::vector<std::any> const &) const override;
    void do_layout(
        children const &,
        std::vector<std::any> const &,
        terminalpp::extent size) const override;
    [[nodiscard]] nlohmann::json do_to_json() const override;
    terminalpp::extent margin_;
};
/// Create a layout with horizontal and vertical margins on each side.
MUNIN_EXPORT std::unique_ptr<layout> make_padding_layout(
    terminalpp::extent margin);
}  // namespace munin
