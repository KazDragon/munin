#include "munin/text_area.hpp"

#include "editor_view.hpp"
#include "text_change.hpp"
#include "munin/scroll_pane.hpp"

#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

using namespace terminalpp::literals;  // NOLINT

namespace munin {

// ==========================================================================
// TEXT_AREA::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct text_area::impl : detail::editor_view<detail::text_layout>
{
    // An absent position means follow the tail. Range clamping during
    // resize must never overwrite the requested passage.
    struct reading_position
    {
        impl &view_;
        std::weak_ptr<scroll_pane> pane_;
        std::optional<text_index> passage_;
        reading_position(impl &view, std::shared_ptr<scroll_pane> const &pane)
          : view_(view), pane_(pane)
        {
        }
        void remember(terminalpp::coordinate_type offset)
        {
            auto pane = pane_.lock();
            if (!pane) return;
            if (offset
                == pane->get_vertical_range()->snapshot()->maximum_offset())
                passage_.reset();
            else
                passage_ = view_.layout_.position_at({0, offset}, view_.width_);
        }
        terminalpp::coordinate_type resolve() const
        {
            return passage_
                     ? view_.layout_.location_of(*passage_, view_.width_).y_
                     : view_.layout_.height();
        }
        void reconcile(detail::text_change const *change)
        {
            if (!passage_) return;
            if (!change || change->action_ == detail::text_change::replace)
            {
                passage_ = 0;
            }
            // Appending to an empty document has no existing cell to move.
            else if (
                *passage_ >= change->start_
                && change->start_ < view_.get_length() - change->inserted_
                                        + change->removed_)
            {
                *passage_ =
                    std::max(change->start_, *passage_ - change->removed_)
                    + change->inserted_;
            }
        }
        void reveal(terminalpp::coordinate_type row)
        {
            auto pane = pane_.lock();
            if (!pane) return;
            auto range = pane->get_vertical_range()->snapshot();
            if (range->visible_span <= 0) return;
            auto top = std::min(
                resolve(),
                std::max(0, view_.layout_.height() - range->visible_span));
            auto offset = std::clamp(top, row - range->visible_span + 1, row);
            if (offset != top)
                passage_ = view_.layout_.position_at({0, offset}, view_.width_);
        }
    };
    std::weak_ptr<reading_position> reading_;
    struct anchor final : viewport::vertical_anchor
    {
        std::shared_ptr<reading_position> position_;
        explicit anchor(std::shared_ptr<reading_position> position)
          : position_(std::move(position))
        {
        }
        void remember(terminalpp::coordinate_type offset) override
        {
            position_->remember(offset);
        }
        terminalpp::coordinate_type resolve() const override
        {
            return position_->resolve();
        }
    };
    impl(text_area &self, std::shared_ptr<text_document> document) : self_(self)
    {
        subscribe(std::move(document));
        layout_text();
    }
    void subscribe(std::shared_ptr<text_document> document)
    {
        bind(std::move(document), true, [this](auto change) {
            refresh(change);
        });
    }
    void rebind(std::shared_ptr<text_document> document)
    {
        subscribe(std::move(document));
        layout_.source_ = nullptr;
        refresh(nullptr);
    }
    auto get_preferred_size() const
    {
        return terminalpp::extent{width_, layout_.height()};
    }
    text_index get_length() const
    {
        return static_cast<text_index>(
            layout_.source_ ? layout_.source_->cells_.size()
                            : layout_.fallback_->content_.size());
    }
    void set_caret_position(text_index index)
    {
        seek(index, get_length());
        if (auto reading = reading_.lock())
            reading->reveal(layout_.location_of(caret_position_, width_).y_);
        update_cursor_position();
    }
    void set_cursor_position(terminalpp::point position)
    {
        set_caret_position(layout_.position_at(position, width_));
    }
    void insert_text(terminalpp::string const &text)
    {
        insert_at(text, caret_position_);
    }
    void insert_text(terminalpp::string const &text, text_index position)
    {
        document_->insert(position, text);
    }
    auto get_text() const
    {
        return document_->snapshot()->content_;
    }
    void event(std::any const &ev, event_context & /*context*/)
    {
        if (auto const *mouse_event =
                std::any_cast<terminalpp::mouse::event>(&ev);
            mouse_event != nullptr)
        {
            handle_mouse_event(*mouse_event);
            return;
        }

        if (auto const *keypress_event =
                std::any_cast<terminalpp::virtual_key>(&ev);
            keypress_event != nullptr)
        {
            handle_keypress_event(*keypress_event);
            return;
        }
    }

    // ======================================================================
    // SYNCHRONISE
    // ======================================================================
    // A sibling can trigger synchronous painting before this binding's slot.
    // Bring row boundaries forward once, leaving notifications to the slot.
    void synchronise()
    {
        auto source = layout_.source_;
        if (!source || revision_ == source->revision_) return;
        auto change = active_edit();
        if (source->revision_ != revision_ + 1) change = nullptr;
        if (change && change->action_ != detail::text_change::replace)
        {
            layout_.splice(
                change->start_,
                change->removed_,
                change->inserted_,
                get_length(),
                width_,
                [this](auto index) { return layout_.read(index); });
            revision_ = source->revision_;
        }
        else
            layout_text();
        if (auto reading = reading_.lock()) reading->reconcile(change);
    }

    void resize(terminalpp::extent size)
    {
        synchronise();
        if (std::exchange(width_, size.width_) != size.width_) layout_text();
        update_cursor_position();
    }

private:
    // ======================================================================
    // LAYOUT_TEXT
    // ======================================================================
    void layout_text()
    {
        layout_.source_ =
            dynamic_cast<detail::multiline_document const *>(document_.get());
        revision_ = layout_.source_ ? layout_.source_->revision_ : 0;
        layout_.fallback_ = layout_.source_ ? nullptr : document_->snapshot();
        layout_.rebuild(get_length(), width_, [this](auto index) {
            return layout_.read(index);
        });
    }
    void update_cursor_position()
    {
        cursor_position_ = layout_.location_of(caret_position_, width_);
        self_.on_cursor_position_changed();
    }
    void refresh(detail::text_change const *change)
    {
        if (layout_.source_)
            synchronise();
        else
        {
            layout_text();
            if (auto reading = reading_.lock()) reading->reconcile(nullptr);
        }
        seek(position_after(change), get_length());
        auto next = layout_.location_of(caret_position_, width_);
        if (auto reading = reading_.lock())
        {
            if (change && change->origin_ == origin_) reading->reveal(next.y_);
        }
        if (std::exchange(cursor_position_, next) != next)
            self_.on_cursor_position_changed();
        self_.on_preferred_size_changed();
        self_.on_redraw({
            {{}, self_.get_size()}
        });
    }
    void insert_at(terminalpp::string const &text, text_index position)
    {
        submit({detail::text_change::insert, position, text});
    }
    void handle_mouse_event(terminalpp::mouse::event const &ev)
    {
        self_.set_focus();
        self_.set_cursor_position(ev.position_);
    }

    // ======================================================================
    // HANDLE_CURSOR_LEFT
    // ======================================================================
    void handle_cursor_left(int repeat_count)
    {
        set_caret_position(caret_position_ - repeat_count);
    }

    // ======================================================================
    // HANDLE_CURSOR_RIGHT
    // ======================================================================
    void handle_cursor_right(int repeat_count)
    {
        set_caret_position(caret_position_ + repeat_count);
    }

    // ======================================================================
    // HANDLE_CURSOR_UP
    // ======================================================================
    void handle_cursor_up(int repeat_count)
    {
        set_cursor_position(
            {cursor_position_.x_,
             std::max(cursor_position_.y_ - repeat_count, 0)});
    }

    // ======================================================================
    // HANDLE_CURSOR_DOWN
    // ======================================================================
    void handle_cursor_down(int repeat_count)
    {
        set_cursor_position(
            {cursor_position_.x_,
             std::max(cursor_position_.y_ + repeat_count, 0)});
    }

    // ======================================================================
    // HANDLE_HOME
    // ======================================================================
    void handle_home(terminalpp::vk_modifier modifiers)
    {
        set_cursor_position(
            {0,
             modifiers == terminalpp::vk_modifier::ctrl ? 0
                                                        : cursor_position_.y_});
    }

    // ======================================================================
    // HANDLE_END
    // ======================================================================
    void handle_end(terminalpp::vk_modifier modifiers)
    {
        set_cursor_position(
            {width_,
             modifiers == terminalpp::vk_modifier::ctrl ? layout_.height() - 1
                                                        : cursor_position_.y_});
    }

    // ======================================================================
    // HANDLE_BACKSPACE
    // ======================================================================
    void handle_backspace()
    {
        submit({detail::text_change::backspace, caret_position_});
    }
    void handle_enter()
    {
        insert_text("\n"_ts);
    }
    void handle_control_key(terminalpp::virtual_key const &ev)
    {
        switch (ev.key)
        {
            case terminalpp::vk::cursor_left:
                handle_cursor_left(ev.repeat_count);
                break;

            case terminalpp::vk::cursor_right:
                handle_cursor_right(ev.repeat_count);
                break;

            case terminalpp::vk::cursor_up:
                handle_cursor_up(ev.repeat_count);
                break;

            case terminalpp::vk::cursor_down:
                handle_cursor_down(ev.repeat_count);
                break;

            case terminalpp::vk::home:
                handle_home(ev.modifiers);
                break;

            case terminalpp::vk::end:
                handle_end(ev.modifiers);
                break;

            case terminalpp::vk::del:
                // Fall-through
            case terminalpp::vk::bs:
                handle_backspace();
                break;

            case terminalpp::vk::enter:
                handle_enter();
                break;

            default:
                break;
        }
    }

    // ======================================================================
    // HANDLE_TEXT
    // ======================================================================
    void handle_text(terminalpp::byte by)
    {
        terminalpp::string text;
        text += by;
        insert_text(text);
    }
    void handle_keypress_event(terminalpp::virtual_key const &ev)
    {
        if (terminalpp::is_control_key(ev.key))
        {
            handle_control_key(ev);
        }
        else
        {
            handle_text(static_cast<terminalpp::byte>(ev.key));
        }
    }

    std::size_t revision_ = 0;
    text_area &self_;
    terminalpp::coordinate_type width_ = 0;
};

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
text_area::text_area() : text_area(make_multiline_text_document())
{
}
text_area::text_area(std::shared_ptr<text_document> document)
  : pimpl_(std::make_unique<impl>(*this, std::move(document)))
{
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
text_area::~text_area() = default;

// ==========================================================================
// SET_TEXT_DOCUMENT
// ==========================================================================
void text_area::set_text_document(std::shared_ptr<text_document> document)
{
    pimpl_->rebind(std::move(document));
}

// ==========================================================================
// SET_TEXT
// ==========================================================================
void text_area::set_text(terminalpp::string const &text)
{
    set_text_document(make_multiline_text_document(text));
}

// ==========================================================================
// GET_CARET_POSITION
// ==========================================================================
text_area::text_index text_area::get_caret_position() const
{
    return pimpl_->get_caret_position();
}

// ==========================================================================
// SET_CARET_POSITION
// ==========================================================================
void text_area::set_caret_position(text_index position)
{
    pimpl_->set_caret_position(position);
}

// ==========================================================================
// GET_LENGTH
// ==========================================================================
text_area::text_index text_area::get_length() const
{
    return pimpl_->get_length();
}

// ==========================================================================
// INSERT_TEXT
// ==========================================================================
void text_area::insert_text(terminalpp::string const &text)
{
    pimpl_->insert_text(text);
}

// ==========================================================================
// INSERT_TEXT
// ==========================================================================
void text_area::insert_text(
    terminalpp::string const &text, text_area::text_index position)
{
    pimpl_->insert_text(text, position);
}

// ==========================================================================
// GET_TEXT
// ==========================================================================
terminalpp::string text_area::get_text() const
{
    return pimpl_->get_text();
}

// ==========================================================================
// DO_SET_SIZE
// ==========================================================================
void text_area::do_set_size(terminalpp::extent const &size)
{
    auto const old_preferred_size = get_preferred_size();

    basic_component::do_set_size(size);
    pimpl_->resize(size);

    if (get_preferred_size() != old_preferred_size)
    {
        on_preferred_size_changed();
    }
}

// ==========================================================================
// DO_GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent text_area::do_get_preferred_size() const
{
    return pimpl_->get_preferred_size();
}

// ==========================================================================
// DO_GET_CURSOR_POSITION
// ==========================================================================
terminalpp::point text_area::do_get_cursor_position() const
{
    return pimpl_->get_cursor_position();
}

// ==========================================================================
// DO_GET_CURSOR_POSITION
// ==========================================================================
void text_area::do_set_cursor_position(terminalpp::point const &position)
{
    pimpl_->set_cursor_position(position);
}

// ==========================================================================
// DO_GET_CURSOR_STATE
// ==========================================================================
bool text_area::do_get_cursor_state() const
{
    return true;
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void text_area::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    pimpl_->synchronise();
    pimpl_->draw(surface, region);
}

// ==========================================================================
// DO_EVENT
// ==========================================================================
void text_area::do_event(std::any const &ev, event_context &context)
{
    pimpl_->event(ev, context);
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json text_area::do_to_json() const
{
    auto json = basic_component::do_to_json();
    json["type"] = "text_area";
    json["text"] = terminalpp::to_string(get_text());
    json["caret_position"] = get_caret_position();
    return json;
}

// ==========================================================================
// MAKE_TEXT_AREA
// ==========================================================================
std::shared_ptr<text_area> make_text_area()
{
    return std::make_shared<text_area>();
}

// ==========================================================================
// MAKE_TEXT_AREA_FROM_DOCUMENT
// ==========================================================================
std::shared_ptr<text_area> make_text_area_from_document(
    std::shared_ptr<text_document> document)
{
    return std::make_shared<text_area>(std::move(document));
}

// ==========================================================================
// MAKE_TRANSCRIPT_PANE
// ==========================================================================
std::shared_ptr<scroll_pane> make_transcript_pane(
    std::shared_ptr<text_area> const &area)
{
    if (!area) throw std::invalid_argument("A transcript needs a text area");
    auto pane =
        make_scroll_pane(area, make_vertical_viewport_resize_strategy());
    auto reading = std::make_shared<text_area::impl::reading_position>(
        *area->pimpl_, pane);
    area->pimpl_->reading_ = reading;
    pane->set_vertical_anchor(
        std::make_unique<text_area::impl::anchor>(std::move(reading)));
    return pane;
}

}  // namespace munin
