#include "munin/viewport.hpp"

#include "munin/detail/json_adaptors.hpp"
#include "munin/render_surface.hpp"

#include <boost/range/adaptor/filtered.hpp>
#include <boost/range/adaptor/transformed.hpp>
#include <boost/scope_exit.hpp>
#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace munin {

// ==========================================================================
// VIEWPORT::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct viewport::impl
{
    // ======================================================================
    // CONSTRUCTOR
    // ======================================================================
    impl(
        viewport &self,
        std::shared_ptr<component> tracked_component,
        std::unique_ptr<viewport::resize_strategy> strategy)
      : self_(self),
        resize_strategy_(std::move(strategy)),
        tracked_component_(std::move(tracked_component))
    {
        subscribe(horizontal_, make_bounded_range());
        subscribe(vertical_, make_bounded_range());
        subscriptions_[0] =
            tracked_component_->on_preferred_size_changed.connect(
                [this] { on_tracked_component_preferred_size_changed(); });
        subscriptions_[1] = tracked_component_->on_cursor_state_changed.connect(
            self_.on_cursor_state_changed);
        subscriptions_[2] =
            tracked_component_->on_cursor_position_changed.connect(
                [this] { on_tracked_component_cursor_position_changed(); });
        subscriptions_[3] =
            tracked_component_->on_redraw.connect([this](auto const &regions) {
                this->on_tracked_component_redraw(regions);
            });
        subscriptions_[4] =
            tracked_component_->on_focus_set.connect(self_.on_focus_set);
        subscriptions_[5] =
            tracked_component_->on_focus_lost.connect(self_.on_focus_lost);
    }

    // ======================================================================
    // GET_ANCHOR_BOUNDS
    // ======================================================================
    [[nodiscard]] auto get_anchor_bounds() const
    {
        return anchor_bounds_;
    }

    // ======================================================================
    // GET_PREFERRED_SIZE
    // ======================================================================
    [[nodiscard]] auto get_preferred_size() const
    {
        return tracked_component_->get_preferred_size();
    }

    // ======================================================================
    // HAS_FOCUS
    // ======================================================================
    [[nodiscard]] auto has_focus() const
    {
        return tracked_component_->has_focus();
    }

    // ======================================================================
    // SET_FOCUS
    // ======================================================================
    void set_focus()
    {
        tracked_component_->set_focus();
    }

    // ======================================================================
    // LOSE_FOCUS
    // ======================================================================
    void lose_focus()
    {
        tracked_component_->lose_focus();
    }

    // ======================================================================
    // FOCUS_NEXT
    // ======================================================================
    void focus_next()
    {
        tracked_component_->focus_next();
    }

    // ======================================================================
    // FOCUS_PREVIOUS
    // ======================================================================
    void focus_previous()
    {
        tracked_component_->focus_previous();
    }

    // ======================================================================
    // GET_CURSOR_STATE
    // ======================================================================
    [[nodiscard]] auto get_cursor_state() const
    {
        return !cursor_clipped_ && tracked_component_->get_cursor_state();
    }

    // ======================================================================
    // GET_CURSOR_POSITION
    // ======================================================================
    [[nodiscard]] auto get_cursor_position() const
    {
        return cursor_position_;
    }

    // ======================================================================
    // GET_TRACKED_COMPONENT_JSON
    // ======================================================================
    [[nodiscard]] auto get_tracked_component_json() const
    {
        return tracked_component_->to_json();
    }

    // ======================================================================
    // DRAW
    // ======================================================================
    void draw(render_surface &surface, terminalpp::rectangle const &region)
    {
        auto const offset_region = terminalpp::rectangle{
            region.origin_ + anchor_bounds_.origin_, region.size_};

        // The tracked component doesn't know it's in a viewport.  So, when
        // drawing some subset of its viewable space, we adjust the surface
        // so that it is aligned with the viewport.
        //
        // As an example, consider that the viewport is offset by (2, 2).
        // This means that (2, 2) in the tracked component is (0, 0) in the
        // viewport.  By offsetting by (-2, -2) (the negative of the anchor
        // position), the tracked component draws in the correct space.
        surface.offset_by(
            {-anchor_bounds_.origin_.x_, -anchor_bounds_.origin_.y_});

        // Ensure that the offset is unapplied before exit of this
        // function.
        BOOST_SCOPE_EXIT_ALL(&surface, this)
        {
            surface.offset_by(
                {anchor_bounds_.origin_.x_, anchor_bounds_.origin_.y_});
        };

        tracked_component_->draw(surface, offset_region);
    }

    // ======================================================================
    // EVENT
    // ======================================================================
    auto event(std::any const &ev, event_context &ctx)
    {
        if (auto const *mouse_event =
                std::any_cast<terminalpp::mouse::event>(&ev);
            mouse_event)
        {
            auto const translated_event = terminalpp::mouse::event{
                .action_ = mouse_event->action_,
                .position_ = mouse_event->position_ + anchor_bounds_.origin_,
                .button_ = mouse_event->button_,
                .button_code_ = mouse_event->button_code_,
                .modifiers_ = mouse_event->modifiers_,
                .is_motion_ = mouse_event->is_motion_,
                .is_release_ = mouse_event->is_release_};

            return tracked_component_->event(translated_event, ctx);
        }
        else if (
            auto const *keypress_event =
                std::any_cast<terminalpp::virtual_key>(&ev);
            keypress_event)
        {
            if (keypress_event->key == terminalpp::vk::pgup)
            {
                auto const viewport_height = self_.get_size().height_;
                auto const cursor_position =
                    tracked_component_->get_cursor_position();

                tracked_component_->set_cursor_position(
                    {cursor_position.x_, cursor_position.y_ - viewport_height});
            }
            else if (keypress_event->key == terminalpp::vk::pgdn)
            {
                auto const viewport_height = self_.get_size().height_;
                auto const cursor_position =
                    tracked_component_->get_cursor_position();

                tracked_component_->set_cursor_position(
                    {cursor_position.x_, cursor_position.y_ + viewport_height});
            }
            else
            {
                tracked_component_->event(ev, ctx);
            }
        }
        else
        {
            return tracked_component_->event(ev, ctx);
        }
    }

    // ======================================================================
    // UPDATE_TRACKED_COMPONENT_SIZE
    // ======================================================================
    void update_tracked_component_size()
    {
        tracked_component_->set_size(
            resize_strategy_->calculate_tracked_component_size(
                tracked_component_->get_preferred_size(), self_.get_size()));
    }

    // ======================================================================
    // AXIS_BINDING
    // ======================================================================
    struct axis_binding
    {
        std::shared_ptr<bounded_range> range;
        boost::signals2::scoped_connection connection;
        // Explicit scrolling survives layout until the next cursor move.
        bool manual = false;

        range_state geometry(
            terminalpp::coordinate_type extent,
            terminalpp::coordinate_type span,
            terminalpp::coordinate_type cursor) const
        {
            auto offset = range->snapshot()->offset;
            if (!manual && span > 0)
                offset = std::clamp(offset, cursor - span + 1, cursor);
            return {offset, span, extent};
        }
    };
    axis_binding horizontal_;
    axis_binding vertical_;
    std::unique_ptr<vertical_anchor> anchor_;
    void set_anchor(std::unique_ptr<vertical_anchor> anchor)
    {
        anchor_ = std::move(anchor);
        if (allocated_) update_anchor_position();
    }

    void subscribe(axis_binding &axis, std::shared_ptr<bounded_range> range)
    {
        auto next = range->observe([this, &axis] {
            if (publishing_) return;
            axis.manual = true;
            if (anchor_ && &axis == &vertical_)
                anchor_->remember(axis.range->snapshot()->offset);
            refresh();
        });
        axis.connection = std::move(next);
        axis.range = std::move(range);
    }

    void bind(axis_binding &axis, std::shared_ptr<bounded_range> range)
    {
        auto const &other = &axis == &horizontal_ ? vertical_ : horizontal_;
        if (!range || range == other.range)
            throw std::invalid_argument(
                "Each viewport axis needs a distinct range");
        subscribe(axis, std::move(range));
        axis.manual = true;
        if (allocated_)
            update_anchor_position();
        else
            refresh();
    }

    void update_anchor_position()
    {
        allocated_ = true;
        auto const cursor = tracked_component_->get_cursor_position();
        auto const content = tracked_component_->get_size();
        auto const size = self_.get_size();
        assert(
            content.width_ >= size.width_ && content.height_ >= size.height_);
        // Publish only after both axes and the local projection agree.
        auto x = horizontal_.range;
        auto y = vertical_.range;
        bool const changed_x = x->install(
            horizontal_.geometry(content.width_, size.width_, cursor.x_));
        auto vertical =
            vertical_.geometry(content.height_, size.height_, cursor.y_);
        if (anchor_)
        {
            vertical.extent = tracked_component_->get_preferred_size().height_;
            vertical.offset = anchor_->resolve();
        }
        bool const changed_y = y->install(vertical);
        refresh();
        publishing_ = true;
        BOOST_SCOPE_EXIT_ALL(this)
        {
            publishing_ = false;
        };
        if (changed_x) x->do_notify();
        if (changed_y) y->do_notify();
    }

    void refresh()
    {
        auto const x = horizontal_.range->snapshot();
        auto const y = vertical_.range->snapshot();
        auto const old_anchor = anchor_bounds_;
        auto const old_cursor = cursor_position_;
        auto const was_clipped = cursor_clipped_;
        anchor_bounds_ = {
            {x->offset,           y->offset          },
            {x->maximum_offset(), y->maximum_offset()}
        };
        cursor_position_ =
            tracked_component_->get_cursor_position() - anchor_bounds_.origin_;
        cursor_clipped_ = (horizontal_.manual
                           && (cursor_position_.x_ < 0
                               || cursor_position_.x_ >= x->visible_span))
                       || ((vertical_.manual || anchor_)
                           && (cursor_position_.y_ < 0
                               || cursor_position_.y_ >= y->visible_span));
        if (old_anchor != anchor_bounds_)
        {
            self_.on_anchor_bounds_changed();
            self_.on_redraw({
                terminalpp::rectangle{{}, self_.get_size()}
            });
        }
        if (old_cursor != cursor_position_) self_.on_cursor_position_changed();
        if (was_clipped != cursor_clipped_) self_.on_cursor_state_changed();
    }

private:
    bool publishing_ = false;
    bool allocated_ = false;
    bool cursor_clipped_ = false;
    // ======================================================================
    // ON_TRACKED_COMPONENT_CURSOR_POSITION_CHANGED
    // ======================================================================
    void on_tracked_component_cursor_position_changed()
    {
        horizontal_.manual = vertical_.manual = false;
        update_anchor_position();
    }

    // ======================================================================
    // ON_TRACKED_COMPONENT_PREFERRED_SIZE_CHANGED
    // ======================================================================
    void on_tracked_component_preferred_size_changed()
    {
        update_tracked_component_size();
        update_anchor_position();

        self_.on_preferred_size_changed();
    }

    // ======================================================================
    // ON_TRACKED_COMPONENT_REDRAW
    // ======================================================================
    void on_tracked_component_redraw(
        std::vector<terminalpp::rectangle> const &regions)
    {
        auto const viewport_size = self_.get_size();

        auto const translate_region =
            [this](terminalpp::rectangle const &region) {
                return terminalpp::rectangle{
                    {region.origin_.x_ - anchor_bounds_.origin_.x_,
                     region.origin_.y_ - anchor_bounds_.origin_.y_},
                    region.size_
                };
            };

        auto const clip_region =
            [viewport_size](terminalpp::rectangle const &region) {
                return terminalpp::rectangle{
                    {region.origin_.x_, region.origin_.y_},
                    {std::min(
                         region.size_.width_,
                     viewport_size.width_ - region.origin_.x_),
                     std::min(
                         region.size_.height_,
                     viewport_size.height_ - region.origin_.y_)}
                };
            };

        auto const region_is_in_viewable_area =
            [viewport_size](terminalpp::rectangle const &region) {
                return region.origin_.x_ < viewport_size.width_
                    && region.origin_.y_ < viewport_size.height_;
            };

        using boost::adaptors::filtered;
        using boost::adaptors::transformed;

        self_.on_redraw(
            boost::copy_range<std::vector<terminalpp::rectangle>>(
                regions | transformed(translate_region)
                | transformed(clip_region)
                | filtered(region_is_in_viewable_area)));
    }

    viewport &self_;
    std::unique_ptr<viewport::resize_strategy> resize_strategy_;
    std::shared_ptr<component> tracked_component_;
    boost::signals2::scoped_connection subscriptions_[6];
    terminalpp::rectangle anchor_bounds_;
    terminalpp::point cursor_position_;
};

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
viewport::viewport(std::shared_ptr<component> tracked_component)
  : viewport(
        std::move(tracked_component), make_default_viewport_resize_strategy())
{
}

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
viewport::viewport(
    std::shared_ptr<component> tracked_component,
    std::unique_ptr<resize_strategy> strategy)
  : pimpl_(
        std::make_unique<impl>(
            *this, std::move(tracked_component), std::move(strategy)))
{
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
viewport::~viewport() = default;

void viewport::set_vertical_anchor(std::unique_ptr<vertical_anchor> anchor)
{
    pimpl_->set_anchor(std::move(anchor));
}

// ==========================================================================
// GET_ANCHOR_BOUNDS
// ==========================================================================
terminalpp::rectangle viewport::get_anchor_bounds() const
{
    return pimpl_->get_anchor_bounds();
}

// ==========================================================================
// DO_SET_SIZE
// ==========================================================================
void viewport::do_set_size(terminalpp::extent const &size)
{
    basic_component::do_set_size(size);
    pimpl_->update_tracked_component_size();
    pimpl_->update_anchor_position();
}

// ==========================================================================
// DO_GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent viewport::do_get_preferred_size() const
{
    return pimpl_->get_preferred_size();
}

// ==========================================================================
// DO_HAS_FOCUS
// ==========================================================================
bool viewport::do_has_focus() const
{
    return pimpl_->has_focus();
}

// ==========================================================================
// DO_SET_FOCUS
// ==========================================================================
void viewport::do_set_focus()
{
    pimpl_->set_focus();
}

// ==========================================================================
// DO_LOSE_FOCUS
// ==========================================================================
void viewport::do_lose_focus()
{
    pimpl_->lose_focus();
}

// ==========================================================================
// DO_FOCUS_NEXT
// ==========================================================================
void viewport::do_focus_next()
{
    pimpl_->focus_next();
}

// ==========================================================================
// DO_HAS_FOCUS
// ==========================================================================
void viewport::do_focus_previous()
{
    pimpl_->focus_previous();
}

// ==========================================================================
// DO_GET_CURSOR_STATE
// ==========================================================================
bool viewport::do_get_cursor_state() const
{
    return pimpl_->get_cursor_state();
}

// ==========================================================================
// DO_GET_CURSOR_POSITION
// ==========================================================================
terminalpp::point viewport::do_get_cursor_position() const
{
    return pimpl_->get_cursor_position();
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void viewport::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    pimpl_->draw(surface, region);
}

// ==========================================================================
// DO_EVENT
// ==========================================================================
void viewport::do_event(std::any const &event, event_context &context)
{
    pimpl_->event(event, context);
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json viewport::do_to_json() const
{
    nlohmann::json patch = R"([
        { "op": "replace", "path": "/type", "value": "viewport" }
    ])"_json;

    auto json = basic_component::do_to_json().patch(patch);
    auto const anchor_bounds = get_anchor_bounds();
    auto const component_json = pimpl_->get_tracked_component_json();

    json["anchor_bounds"]["origin"] = detail::to_json(anchor_bounds.origin_);
    json["anchor_bounds"]["size"] = detail::to_json(anchor_bounds.size_);
    json["component"] = component_json;
    json["subcomponents"][0] = component_json;

    return json;
}

// ==========================================================================
// MAKE_VIEWPORT
// ==========================================================================
std::shared_ptr<viewport> make_viewport(
    std::shared_ptr<component> tracked_component)
{
    return std::make_shared<viewport>(std::move(tracked_component));
}

// ==========================================================================
// MAKE_VIEWPORT
// ==========================================================================
std::shared_ptr<viewport> make_viewport(
    std::shared_ptr<component> tracked_component,
    std::unique_ptr<viewport::resize_strategy> strategy)
{
    return std::make_shared<viewport>(
        std::move(tracked_component), std::move(strategy));
}

namespace {

class default_viewport_resize_strategy : public viewport::resize_strategy
{
    // ======================================================================
    // CALCULATE_TRACKED_COMPONENT_SIZE
    // ======================================================================
    [[nodiscard]] terminalpp::extent calculate_tracked_component_size(
        terminalpp::extent tracked_preferred_size,
        terminalpp::extent viewport_size) const override
    {
        return {
            std::max(tracked_preferred_size.width_, viewport_size.width_),
            std::max(tracked_preferred_size.height_, viewport_size.height_)};
    }
};

// ==========================================================================
// VERTICAL_VIEWPORT_RESIZE_STRATEGY
// ==========================================================================
class vertical_viewport_resize_strategy : public viewport::resize_strategy
{
    // ======================================================================
    // CALCULATE_TRACKED_COMPONENT_SIZE
    // ======================================================================
    [[nodiscard]] terminalpp::extent calculate_tracked_component_size(
        terminalpp::extent tracked_preferred_size,
        terminalpp::extent viewport_size) const override
    {
        return {
            viewport_size.width_,
            std::max(tracked_preferred_size.height_, viewport_size.height_)};
    }
};

// ==========================================================================
// HORIZONTAL_VIEWPORT_RESIZE_STRATEGY
// ==========================================================================
class horizontal_viewport_resize_strategy : public viewport::resize_strategy
{
    // ======================================================================
    // CALCULATE_TRACKED_COMPONENT_SIZE
    // ======================================================================
    [[nodiscard]] terminalpp::extent calculate_tracked_component_size(
        terminalpp::extent tracked_preferred_size,
        terminalpp::extent viewport_size) const override
    {
        return {
            std::max(tracked_preferred_size.width_, viewport_size.width_),
            viewport_size.height_};
    }
};

}  // namespace

// ==========================================================================
// MAKE_DEFAULT_VIEWPORT_RESIZE_STRATEGY
// ==========================================================================
std::unique_ptr<viewport::resize_strategy>
make_default_viewport_resize_strategy()
{
    return std::make_unique<default_viewport_resize_strategy>();
}

// ==========================================================================
// MAKE_VERTICAL_VIEWPORT_RESIZE_STRATEGY
// ==========================================================================
std::unique_ptr<viewport::resize_strategy>
make_vertical_viewport_resize_strategy()
{
    return std::make_unique<vertical_viewport_resize_strategy>();
}

// ==========================================================================
// MAKE_HORIZONTAL_VIEWPORT_RESIZE_STRATEGY
// ==========================================================================
std::unique_ptr<viewport::resize_strategy>
make_horizontal_viewport_resize_strategy()
{
    return std::make_unique<horizontal_viewport_resize_strategy>();
}

std::shared_ptr<bounded_range> viewport::get_horizontal_range() const
{
    return pimpl_->horizontal_.range;
}

void viewport::set_horizontal_range(std::shared_ptr<bounded_range> range)
{
    pimpl_->bind(pimpl_->horizontal_, std::move(range));
}
std::shared_ptr<bounded_range> viewport::get_vertical_range() const
{
    return pimpl_->vertical_.range;
}

void viewport::set_vertical_range(std::shared_ptr<bounded_range> range)
{
    pimpl_->bind(pimpl_->vertical_, std::move(range));
}
std::shared_ptr<viewport> make_viewport_with_ranges(
    std::shared_ptr<component> content,
    std::shared_ptr<bounded_range> horizontal,
    std::shared_ptr<bounded_range> vertical)
{
    return make_viewport(std::move(content))
         | with_horizontal_range{std::move(horizontal)}
         | with_vertical_range{std::move(vertical)};
}
}  // namespace munin
