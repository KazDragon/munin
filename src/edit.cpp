#include "munin/edit.hpp"

#include "editor_view.hpp"
#include "text_change.hpp"
#include "munin/render_surface.hpp"

#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace munin {

// ==========================================================================
// EDIT::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct line_edit::impl : detail::editor_view<detail::single_line_layout>
{
    // ======================================================================
    // CONSTRUCTOR
    // ======================================================================
    impl(line_edit &self, std::size_t limit, bool secret)
      : self_(self), limit_(limit), secret_(secret)
    {
        if (!secret_) document_ = make_text_document({}, limit);
    }

    void set_document(std::shared_ptr<text_document> document)
    {
        auto previous = document_->snapshot();
        auto limit = limit_;
        bind(std::move(document), false, [this](auto change) {
            refresh(change);
        });
        limit_ = document_->limit();
        auto current = document_->snapshot();
        if (previous->content_ != current->content_
            || previous->excess_ != current->excess_)
            replaced();
        else if (limit != limit_)
            update_cursor_position();
    }

    bool overflowed() const
    {
        return secret_ ? secret_text_.excess_ != 0
                       : document_->snapshot()->excess_ != 0;
    }

    // ======================================================================
    // GET_CONTENT
    // ======================================================================
    [[nodiscard]] terminalpp::string get_content() const
    {
        return secret_ ? secret_text_.content_
                       : document_->snapshot()->content_;
    }

    // ======================================================================
    // GET_LENGTH
    // ======================================================================
    [[nodiscard]] line_edit::text_index get_length() const
    {
        return static_cast<line_edit::text_index>(
            secret_ ? secret_text_.content_.size()
                    : document_->snapshot()->content_.size());
    }

    // ======================================================================
    // SET_CARET_POSITION
    // ======================================================================
    void set_caret_position(line_edit::text_index position)
    {
        seek(position, get_length());
        update_cursor_position();
    }

    // ======================================================================
    // UPDATE_CURSOR_POSITION
    // ======================================================================
    void update_cursor_position()
    {
        auto previous = layout_.offset_;
        layout_.length_ = get_length();
        cursor_position_ = layout_.location_of(
            caret_position_, self_.get_size().width_, limit_ != 0);
        if (layout_.offset_ != previous)
            self_.on_redraw({
                {{}, self_.get_size()}
            });
        self_.on_cursor_position_changed();
    }

    // ======================================================================
    // SET_TEXT
    // ======================================================================
    void set_text(terminalpp::string const &text)
    {
        if (secret_)
            detail::text_change{detail::text_change::replace, 0, text}.apply(
                secret_text_, limit_);
        else
        {
            auto next = make_text_document(text, limit_);
            connection_.disconnect();
            origin_.reset();
            document_ = std::move(next);
        }
        replaced();
    }
    void replaced()
    {
        set_caret_position(caret_position_);
        self_.on_preferred_size_changed();
        self_.on_text_changed();
        self_.on_redraw({
            {{}, self_.get_size()}
        });
    }

    void insert_text(terminalpp::string const &text)
    {
        apply({detail::text_change::insert, caret_position_, text});
    }
    void apply(detail::text_change change)
    {
        if (!secret_ && !origin_)
        {
            // Private documents have no other observers. Finish the commit
            // before calling legacy handlers so their nested edits remain
            // synchronous.
            if (document_->commit(change)) refresh(&change);
            return;
        }
        if (!secret_)
        {
            submit(std::move(change));
            return;
        }
        auto const length = get_length();
        auto const excess = secret_text_.excess_;
        change.apply(secret_text_, limit_);
        if (length != get_length() || excess != secret_text_.excess_)
            refresh(&change);
    }
    void refresh(detail::text_change const *change)
    {
        if (change && change->undo_excess_)
        {
            self_.on_text_changed();
            return;
        }
        if (!change || change->action_ != detail::text_change::erase
            || caret_position_ > get_length())
            set_caret_position(position_after(change));
        self_.on_preferred_size_changed();
        self_.on_redraw({
            {{}, self_.get_size()}
        });
        self_.on_text_changed();
    }

    // ======================================================================
    // EVENT
    // ======================================================================
    void key_event(terminalpp::virtual_key const &vk)
    {
        if (vk.key == terminalpp::vk::enter)
        {
            self_.on_accept();
            return;
        }
        if (overflowed() && vk.key != terminalpp::vk::bs
            && vk.key != terminalpp::vk::del
            && static_cast<unsigned>(vk.key) > 127)
            return;
        if (vk.key == terminalpp::vk::del
            && std::holds_alternative<terminalpp::control_sequence>(
                vk.sequence))
        {
            apply({detail::text_change::erase, caret_position_});
            return;
        }
        switch (vk.key)
        {
            case terminalpp::vk::cursor_left:
                handle_cursor_left();
                break;

            case terminalpp::vk::cursor_right:
                handle_cursor_right();
                break;

            case terminalpp::vk::home:
                handle_home();
                break;

            case terminalpp::vk::end:
                handle_end();
                break;

            case terminalpp::vk::bs:
                // Fall-through
            case terminalpp::vk::del:
                handle_backspace();
                break;

            default:
                if (static_cast<unsigned>(vk.key) < 127)
                    handle_text(static_cast<char>(vk.key));
                break;
        }
    }

    // ======================================================================
    // MOUSE_EVENT
    // ======================================================================
    void mouse_event(terminalpp::mouse::event const &mouse)
    {
        if (mouse.action_ == terminalpp::mouse::event_type::left_button_down)
        {
            set_caret_position(
                static_cast<line_edit::text_index>(
                    layout_.position_at(mouse.position_.x_)));
            self_.set_focus();
        }
    }

private:
    // ======================================================================
    // HANDLE_CURSOR_LEFT
    // ======================================================================
    void handle_cursor_left()
    {
        set_caret_position(caret_position_ - 1);
    }

    // ======================================================================
    // HANDLE_CURSOR_RIGHT
    // ======================================================================
    void handle_cursor_right()
    {
        set_caret_position(caret_position_ + 1);
    }

    // ======================================================================
    // HANDLE_HOME
    // ======================================================================
    void handle_home()
    {
        set_caret_position(0);
    }

    // ======================================================================
    // HANDLE_HOME
    // ======================================================================
    void handle_end()
    {
        set_caret_position(get_length());
    }

    // ======================================================================
    // HANDLE_BACKSPACE
    // ======================================================================
    void handle_backspace()
    {
        apply({detail::text_change::backspace, caret_position_});
    }
    // HANDLE_TEXT
    // ======================================================================
    void handle_text(char ch)
    {
        terminalpp::string text;
        text += static_cast<terminalpp::byte>(ch);

        insert_text(text);
    }

    friend class line_edit;
    line_edit &self_;
    std::size_t limit_;
    bool secret_;
    text_state secret_text_;
};

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
line_edit::line_edit(std::size_t limit, bool secret)
  : pimpl_(std::make_unique<impl>(*this, limit, secret))
{
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
line_edit::~line_edit() = default;

// ==========================================================================
// SET_CARET_POSITION
// ==========================================================================
void line_edit::set_caret_position(line_edit::text_index position)
{
    pimpl_->set_caret_position(position);
}

// ==========================================================================
// GET_CARET_POSITION
// ==========================================================================
line_edit::text_index line_edit::get_caret_position() const
{
    return pimpl_->get_caret_position();
}

// ==========================================================================
// GET_LENGTH
// ==========================================================================
line_edit::text_index line_edit::get_length() const
{
    return pimpl_->get_length();
}

// ==========================================================================
// GET_TEXT
// ==========================================================================
terminalpp::string line_edit::value() const
{
    return pimpl_->get_content();
}

// ==========================================================================
// INSERT_TEXT
// ==========================================================================
void line_edit::insert_text(terminalpp::string const &text)
{
    pimpl_->insert_text(text);
}

// ==========================================================================
// SET_TEXT
// ==========================================================================
void line_edit::replace_text(terminalpp::string const &content)
{
    pimpl_->set_text(content);
}

// ==========================================================================
// DO_SET_SIZE
// ==========================================================================
void line_edit::do_set_size(terminalpp::extent const &size)
{
    basic_component::do_set_size(size);
    pimpl_->update_cursor_position();
}

// ==========================================================================
// DO_GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent line_edit::do_get_preferred_size() const
{
    // A password field takes its width from the enclosing form. Entering
    // another character must not change the layout when the form reflows.
    return terminalpp::extent{pimpl_->secret_ ? 1 : get_length() + 1, 1};
}

// ==========================================================================
// DO_GET_CURSOR_STATE
// ==========================================================================
bool line_edit::do_get_cursor_state() const
{
    return true;
}

// ==========================================================================
// DO_GET_CURSOR_POSITION
// ==========================================================================
terminalpp::point line_edit::do_get_cursor_position() const
{
    return pimpl_->get_cursor_position();
}

// ==========================================================================
// DO_GET_CURSOR_POSITION
// ==========================================================================
void line_edit::do_set_cursor_position(terminalpp::point const &position)
{
    pimpl_->set_caret_position(pimpl_->layout_.position_at(position.x_));
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void line_edit::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    auto row = pimpl_->layout_;
    row.snapshot_ = pimpl_->secret_ ? nullptr : pimpl_->document_->snapshot();
    row.length_ = row.snapshot_
                    ? static_cast<text_index>(row.snapshot_->content_.size())
                    : get_length();
    detail::document_view<detail::single_line_layout>{std::move(row)}.draw(
        surface, region);
}

// ==========================================================================
// DO_EVENT
// ==========================================================================
void line_edit::do_event(std::any const &ev, event_context & /*context*/)
{
    if (auto const *vk = std::any_cast<terminalpp::virtual_key>(&ev);
        vk != nullptr)
    {
        pimpl_->key_event(*vk);
        return;
    }
    else if (
        auto const *mouse = std::any_cast<terminalpp::mouse::event>(&ev);
        mouse != nullptr)
    {
        pimpl_->mouse_event(*mouse);
        return;
    }
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json line_edit::do_to_json() const
{
    auto json = basic_component::do_to_json();
    json["type"] = pimpl_->secret_ ? "password_edit" : "edit";
    json["text"] = pimpl_->secret_ ? std::string(get_length(), '*')
                                   : terminalpp::to_string(value());
    json["caret_position"] = get_caret_position();
    return json;
}

// ==========================================================================
// MAKE_EDIT
// ==========================================================================
std::shared_ptr<edit> make_edit()
{
    return std::make_shared<edit>();
}

bool line_edit::overflowed() const
{
    return pimpl_->overflowed();
}
void line_edit::clear()
{
    replace_text({});
}
edit::edit() : edit(0)
{
}
edit::edit(std::size_t limit) : line_edit(limit, false)
{
}
terminalpp::string edit::get_text() const
{
    return value();
}
void edit::set_text(terminalpp::string const &text)
{
    replace_text(text);
}
void edit::set_text_document(std::shared_ptr<text_document> document)
{
    pimpl_->set_document(std::move(document));
}
std::shared_ptr<edit> make_edit_from_document(
    std::shared_ptr<text_document> document)
{
    return make_edit() | with_text_document(std::move(document));
}
password_edit::password_edit(std::size_t limit) : line_edit(limit, true)
{
}
terminalpp::string password_edit::take_secret()
{
    if (overflowed()) return {};
    auto result = value();
    clear();
    return result;
}
std::shared_ptr<password_edit> make_password_edit(std::size_t limit)
{
    return std::make_shared<password_edit>(limit);
}
std::shared_ptr<edit> make_edit(std::size_t limit)
{
    return std::make_shared<edit>(limit);
}
}  // namespace munin
