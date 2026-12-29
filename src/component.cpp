#include "munin/component.hpp"

#include "munin/event_context.hpp"
#include "munin/render_surface.hpp"

#include <stdexcept>
#include <utility>
#include <cassert>

namespace munin {

// ==========================================================================
// SET_MODEL
// ==========================================================================
void component::set_model(std::shared_ptr<model_base const> source)
{
    if (!source) throw std::invalid_argument("Cannot bind a null model");
    do_set_model(std::move(source));
}

// ==========================================================================
// DO_SET_MODEL
// ==========================================================================
void component::do_set_model(std::shared_ptr<model_base const>)
{
    throw std::invalid_argument("Component has no primary model role");
}

// ==========================================================================
// SET_POSITION
// ==========================================================================
void component::set_position(terminalpp::point const &position)
{
    do_set_position(position);
}

// ==========================================================================
// GET_POSITION
// ==========================================================================
terminalpp::point component::get_position() const
{
    return do_get_position();
}

// ==========================================================================
// SET_SIZE
// ==========================================================================
void component::set_size(terminalpp::extent const &size)
{
    assert(size.width_ >= 0);
    assert(size.height_ >= 0);
    do_set_size(size);
}

// ==========================================================================
// GET_SIZE
// ==========================================================================
terminalpp::extent component::get_size() const
{
    return do_get_size();
}

// ==========================================================================
// GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent component::get_preferred_size() const
{
    return do_get_preferred_size();
}

// ==========================================================================
// HAS_FOCUS
// ==========================================================================
bool component::has_focus() const
{
    return do_has_focus();
}

// ==========================================================================
// SET_FOCUS
// ==========================================================================
void component::set_focus()
{
    do_set_focus();
}

// ==========================================================================
// LOSE_FOCUS
// ==========================================================================
void component::lose_focus()
{
    do_lose_focus();
}

// ==========================================================================
// FOCUS_NEXT
// ==========================================================================
void component::focus_next()
{
    do_focus_next();
}

// ==========================================================================
// FOCUS_PREVIOUS
// ==========================================================================
void component::focus_previous()
{
    do_focus_previous();
}

// ==========================================================================
// GET_CURSOR_STATE
// ==========================================================================
bool component::get_cursor_state() const
{
    return do_get_cursor_state();
}

// ==========================================================================
// GET_CURSOR_POSITION
// ==========================================================================
terminalpp::point component::get_cursor_position() const
{
    return do_get_cursor_position();
}

// ==========================================================================
// SET_CURSOR_POSITION
// ==========================================================================
void component::set_cursor_position(terminalpp::point const &position)
{
    do_set_cursor_position(position);
}

// ==========================================================================
// SET_ID
// ==========================================================================
void component::set_id(std::string const &id)
{
    do_set_id(id);
}

// ==========================================================================
// GET_ID
// ==========================================================================
std::string component::get_id() const
{
    return do_get_id();
}

// ==========================================================================
// DRAW
// ==========================================================================
void component::draw(render_surface &surface) const
{
    draw(surface, {{}, get_size()});
}

// ==========================================================================
// DRAW
// ==========================================================================
void component::draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    do_draw(surface, region);
}

// ==========================================================================
// EVENT
// ==========================================================================
void component::event(std::any const &ev, event_context &ctx)
{
    do_event(ev, ctx);
}

// ==========================================================================
// TO_JSON
// ==========================================================================
nlohmann::json component::to_json() const
{
    return do_to_json();
}

}  // namespace munin
