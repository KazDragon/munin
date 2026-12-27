#pragma once
#include "munin/render_surface.hpp"

#include <terminalpp/algorithm/for_each_in_region.hpp>
namespace munin::detail {
// Every presentation owns its layout. Only the logical content is shared.
template <class Layout>
struct document_view
{
    Layout layout_;
    void draw(
        render_surface &surface, terminalpp::rectangle const &region) const
    {
        terminalpp::for_each_in_region(
            surface,
            region,
            [this](
                terminalpp::element &cell,
                terminalpp::coordinate_type x,
                terminalpp::coordinate_type y) { cell = layout_.cell(x, y); });
    }
};

}  // namespace munin::detail
