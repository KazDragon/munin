#pragma once

#include "munin/aligned_layout.hpp"
#include "munin/container.hpp"
#include "munin/filled_box.hpp"
#include "munin/horizontal_strip_layout.hpp"
#include "munin/layout.hpp"
#include "munin/vertical_strip_layout.hpp"

#include <algorithm>
#include <any>
#include <memory>
#include <type_traits>
#include <utility>

namespace munin {
namespace detail {

// Overload where the next argument is convertible to a component.
template <class... Args>
void view_helper(
    std::shared_ptr<container> const &content,
    std::shared_ptr<component> const &prev,
    std::shared_ptr<component> const &comp,
    Args &&...args);

// Overload where the next argument is not convertible to a component.
// In this case, the argument is automatically wrapped in a Boost.Any
// object and passed as the layout hint.
template <
    class Hint,
    class = std::enable_if_t<
        !std::is_convertible_v<Hint, std::shared_ptr<component>>>,
    class... Args>
void view_helper(
    std::shared_ptr<container> const &content,
    std::shared_ptr<component> const &prev,
    Hint &&hint,
    Args &&...args);

// Overload where there is no next argument.  This is the terminal case.
inline void view_helper(
    std::shared_ptr<container> const &content,
    std::shared_ptr<component> const &prev)
{
    if (prev)
    {
        content->add_component(prev);
    }
}

}  // namespace detail

//* =========================================================================
/// \brief Constructs a container with a given layout and components.
/// \par Usage
/// Simply call, passing a layout and a series of components and/or
/// layout hints.
/// \par Example #1
/// \code
///     auto v = munin::view(
///         munin::make_compass_layout(),
///         // Note: passing both components and layout hints.
///         munin::make_image("Name: "),
///         munin::compass_layout::heading::west,
///         munin::make_fill(' '),
///         munin::compass_layout::heading::centre);
/// \endcode
/// \par Example #2
/// \code
///     auto y = munin::view(
///         munin::make_vertical_strip_layout(),
///         // Note: passing components only; no hints.
///         munin::make_button("OK"),
///         munin::make_button("Cancel"));
/// \endcode
//* =========================================================================
template <class... Args>
std::shared_ptr<container> view(std::unique_ptr<layout> lyt, Args &&...args)
{
    auto comp = munin::make_container();
    comp->set_layout(std::move(lyt));
    detail::view_helper(
        comp, std::shared_ptr<component>{}, std::forward<Args>(args)...);

    return comp;
}

namespace detail {

template <class... Args>
void view_helper(
    std::shared_ptr<container> const &content,
    std::shared_ptr<component> const &prev,
    std::shared_ptr<component> const &comp,
    Args &&...args)
{
    if (prev)
    {
        content->add_component(prev);
    }

    view_helper(content, comp, std::forward<Args>(args)...);
}

template <class Hint, class, class... Args>
void view_helper(
    std::shared_ptr<container> const &content,
    std::shared_ptr<component> const &prev,
    Hint &&hint,
    Args &&...args)
{
    if (prev)
    {
        content->add_component(prev, std::any(std::forward<Hint>(hint)));
    }

    view_helper(content, {}, std::forward<Args>(args)...);
}

}  // namespace detail

template <class... Children>
auto rows(Children &&...children)
{
    return view(
        make_horizontal_strip_layout(), std::forward<Children>(children)...);
}
template <class... Children>
auto columns(Children &&...children)
{
    return view(
        make_vertical_strip_layout(), std::forward<Children>(children)...);
}
inline auto centred(std::shared_ptr<component> const &child)
{
    return view(make_aligned_layout(), child);
}
inline auto spacer(terminalpp::extent size)
{
    auto box = make_fill(' ');
    box->set_preferred_size(size);
    return box;
}

namespace detail {
class padding_layout final : public layout
{
public:
    explicit padding_layout(terminalpp::extent margin)
      : margin_{std::max(0, margin.width_), std::max(0, margin.height_)}
    {
    }

private:
    using children = std::vector<std::shared_ptr<component>>;
    terminalpp::extent do_get_preferred_size(
        children const &items, std::vector<std::any> const &) const override
    {
        if (items.empty()) return {};
        auto size = items.front()->get_preferred_size();
        return {
            size.width_ + 2 * margin_.width_,
            size.height_ + 2 * margin_.height_};
    }
    void do_layout(
        children const &items,
        std::vector<std::any> const &,
        terminalpp::extent size) const override
    {
        if (items.empty()) return;
        auto &child = *items.front();
        auto preferred = child.get_preferred_size();
        auto x =
            std::clamp((size.width_ - preferred.width_) / 2, 0, margin_.width_);
        auto y = std::clamp(
            (size.height_ - preferred.height_) / 2, 0, margin_.height_);
        child.set_position({x, y});
        child.set_size({size.width_ - 2 * x, size.height_ - 2 * y});
    }
    nlohmann::json do_to_json() const override
    {
        return {
            {"type",       "padding_layout"},
            {"horizontal", margin_.width_  },
            {"vertical",   margin_.height_ }
        };
    }
    terminalpp::extent margin_;
};
}  // namespace detail
// Symmetric padding yields before the child is clipped.
inline auto padded(
    std::shared_ptr<component> const &child, terminalpp::extent margin)
{
    return view(std::make_unique<detail::padding_layout>(margin), child);
}
}  // namespace munin
