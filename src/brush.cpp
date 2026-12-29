#include "munin/brush.hpp"

#include "munin/constant_model.hpp"
#include "munin/render_surface.hpp"

#include <boost/range/adaptor/transformed.hpp>
#include <boost/range/algorithm/max_element.hpp>
#include <terminalpp/algorithm/for_each_in_region.hpp>

#include <utility>

using namespace terminalpp::literals;  // NOLINT

namespace munin {

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
brush::brush() : brush(" "_ts)
{
}

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
brush::brush(terminalpp::string pattern)
  : brush(std::vector<terminalpp::string>{std::move(pattern)})
{
}

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
brush::brush(std::vector<terminalpp::string> pattern)
  : pattern_(
        make_constant_model(std::move(pattern)), [this] { pattern_changed(); })
{
}

// ==========================================================================
// SET_PATTERN
// ==========================================================================
void brush::set_pattern()
{
    set_pattern(" ");
}

// ==========================================================================
// SET_PATTERN
// ==========================================================================
void brush::set_pattern(terminalpp::string const &pattern)
{
    set_pattern(std::vector<terminalpp::string>{pattern});
}

// ==========================================================================
// SET_PATTERN
// ==========================================================================
void brush::set_pattern(std::vector<terminalpp::string> const &pattern)
{
    set_model(make_constant_model(pattern));
}

// ==========================================================================
// DO_SET_MODEL
// ==========================================================================
void brush::do_set_model(std::shared_ptr<model_base const> source)
{
    pattern_.bind(std::move(source));
}

// ==========================================================================
// PATTERN_CHANGED
// ==========================================================================
void brush::pattern_changed()
{
    on_preferred_size_changed();
    on_redraw({
        {{}, get_size()}
    });
}

// ==========================================================================
// DO_CAN_RECEIVE_FOCUS
// ==========================================================================
bool brush::do_can_receive_focus() const
{
    return false;
}

// ==========================================================================
// DO_GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent brush::do_get_preferred_size() const
{
    auto snapshot = pattern_.snapshot();
    auto const &pattern = *snapshot;
    auto const &size = [](auto const &val) { return val.size(); };

    using boost::adaptors::transformed;

    return pattern.empty()
             ? terminalpp::extent(1, 1)
             : terminalpp::extent(
                   terminalpp::coordinate_type(
                       *boost::max_element(pattern | transformed(size))),
                   static_cast<terminalpp::coordinate_type>(pattern.size()));
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void brush::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    auto snapshot = pattern_.snapshot();
    auto const &pattern = *snapshot;
    terminalpp::for_each_in_region(
        surface,
        region,
        [&pattern](
            terminalpp::element &elem,
            terminalpp::coordinate_type column,  // NOLINT
            terminalpp::coordinate_type row) {
            if (pattern.empty() || pattern[row % pattern.size()].empty())
            {
                elem = terminalpp::element{' '};
                return;
            }
            auto const fill_row = row % pattern.size();
            auto const fill_column = column % pattern[fill_row].size();

            elem = pattern[fill_row][fill_column];
        });
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json brush::do_to_json() const
{
    auto snapshot = pattern_.snapshot();
    auto const &pattern = *snapshot;
    nlohmann::json patch = R"([
        { "op": "replace", "path": "/type", "value": "brush" }
    ])"_json;

    auto json = basic_component::do_to_json().patch(patch);

    json["pattern"]["size"] = pattern.size();

    for (size_t index = 0; index < pattern.size(); ++index)
    {
        json["pattern"]["content"][index] =
            terminalpp::to_string(pattern[index]);
    }

    return json;
}

// ==========================================================================
// MAKE_BRUSH
// ==========================================================================
std::shared_ptr<brush> make_brush()
{
    return std::make_shared<brush>();
}

// ==========================================================================
// MAKE_BRUSH
// ==========================================================================
std::shared_ptr<brush> make_brush(terminalpp::string pattern)
{
    return std::make_shared<brush>(std::move(pattern));
}

// ==========================================================================
// MAKE_BRUSH
// ==========================================================================
std::shared_ptr<brush> make_brush(std::vector<terminalpp::string> pattern)
{
    return std::make_shared<brush>(std::move(pattern));
}

// ==========================================================================
// MAKE_BRUSH_FROM_MODEL
// ==========================================================================
std::shared_ptr<brush> make_brush_from_model(
    std::shared_ptr<model<brush_pattern> const> source)
{
    return make_brush() | with_model(std::move(source));
}
}  // namespace munin
