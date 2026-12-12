#include "munin/edit.hpp"

#include "munin/render_surface.hpp"

#include <boost/range/adaptor/filtered.hpp>
#include <terminalpp/algorithm/for_each_in_region.hpp>
#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

#include <algorithm>
#include <iterator>
#include <memory>
#include <utility>

namespace munin {

// ==========================================================================
// EDIT::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct line_edit::impl
{
    // ======================================================================
    // CONSTRUCTOR
    // ======================================================================
    impl(line_edit &self, std::size_t limit, bool secret)
      : self_(self), limit_(limit), secret_(secret)
    {
    }

    // ======================================================================
    // GET_CONTENT
    // ======================================================================
    [[nodiscard]] terminalpp::string const &get_content() const
    {
        return content_;
    }

    // ======================================================================
    // GET_LENGTH
    // ======================================================================
    [[nodiscard]] line_edit::text_index get_length() const
    {
        return static_cast<line_edit::text_index>(content_.size());
    }

    // ======================================================================
    // GET_CARET_POSITION
    // ======================================================================
    [[nodiscard]] line_edit::text_index get_caret_position() const
    {
        return caret_position_;
    }

    // ======================================================================
    // SET_CARET_POSITION
    // ======================================================================
    void set_caret_position(line_edit::text_index position)
    {
        caret_position_ = std::clamp(position, 0, get_length());
        update_cursor_position();
    }

    // ======================================================================
    // GET_CURSOR_POSITION
    // ======================================================================
    [[nodiscard]] terminalpp::point get_cursor_position() const
    {
        return cursor_position_;
    }

    // ======================================================================
    // UPDATE_CURSOR_POSITION
    // ======================================================================
    void update_cursor_position()
    {
        auto const last_column = std::max(0, self_.get_size().width_ - 1);
        auto const max_offset = std::max(0, get_length() - last_column);
        // Preserve the visible range while the caret is still inside it.
        auto const offset = limit_
                              ? std::clamp(
                                    offset_,
                                    std::max(0, caret_position_ - last_column),
                                    std::min(caret_position_, max_offset))
                              : 0;
        cursor_position_ = {std::min(caret_position_ - offset, last_column), 0};
        if (std::exchange(offset_, offset) != offset)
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
        auto const old_caret_position = caret_position_;

        auto count = limit_ ? std::min(limit_, text.size()) : text.size();
        excess_ = text.size() - count;
        content_ = terminalpp::string(text.begin(), text.begin() + count);

        auto const new_caret_position = std::min(
            old_caret_position, static_cast<text_index>(content_.size()));

        set_caret_position(new_caret_position);

        self_.on_preferred_size_changed();
        self_.on_text_changed();

        self_.on_redraw({
            {{0, 0}, self_.get_size()}
        });
    }

    // ======================================================================
    // INSERT_TEXT
    // ======================================================================
    void insert_text(terminalpp::string const &text)
    {
        using std::begin;
        using std::end;

        auto const &is_visible_in_edits = [&](auto const &element) {
            auto const &is_control_element = [](auto const &control_element) {
                return control_element.glyph_.character_
                    <= terminalpp::detail::ascii::esc;
            };

            return is_printable(element.glyph_) && !is_control_element(element);
        };

        auto const insertable_text =
            text | boost::adaptors::filtered(is_visible_in_edits);

        auto first = begin(insertable_text);
        auto last = end(insertable_text);
        if (first == last) return;
        if (limit_)
        {
            auto available = limit_ - content_.size();
            auto count = static_cast<std::size_t>(std::distance(first, last));
            if (count > available)
            {
                excess_ += count - available;
                last = std::next(first, static_cast<std::ptrdiff_t>(available));
            }
        }
        auto old_length = get_length();
        content_.insert(content_.begin() + caret_position_, first, last);
        set_caret_position(caret_position_ + (get_length() - old_length));
        changed();
    }
    void changed()
    {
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
        if (excess_ && vk.key != terminalpp::vk::bs
            && vk.key != terminalpp::vk::del
            && static_cast<unsigned>(vk.key) > 127)
            return;
        if (vk.key == terminalpp::vk::del
            && std::holds_alternative<terminalpp::control_sequence>(
                vk.sequence))
        {
            if (!excess_ && caret_position_ < get_length())
            {
                auto at = content_.begin() + caret_position_;
                content_.erase(at, at + 1);
                changed();
            }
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
                    mouse.position_.x_ + offset_));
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
        if (excess_)
        {
            --excess_;
            self_.on_text_changed();
            return;
        }
        if (caret_position_)
        {
            auto at = content_.begin() + caret_position_ - 1;
            content_.erase(at, at + 1);
            set_caret_position(caret_position_ - 1);
            changed();
        }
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
    std::size_t excess_ = 0;
    text_index offset_ = 0;
    terminalpp::string content_;
    line_edit::text_index caret_position_ = 0;
    terminalpp::point cursor_position_{0, 0};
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
    pimpl_->set_caret_position(position.x_ + pimpl_->offset_);
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void line_edit::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    terminalpp::for_each_in_region(
        surface,
        region,
        [this, size = get_size()](
            terminalpp::element &elem,
            terminalpp::coordinate_type column,  // NOLINT
            terminalpp::coordinate_type row) {
            if (column + pimpl_->offset_ < get_length())
            {
                elem = pimpl_->secret_
                         ? terminalpp::element{'*'}
                         : pimpl_->get_content()[column + pimpl_->offset_];
            }
            else if (column < size.width_)
            {
                elem = ' ';
            }
        });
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
    return pimpl_->excess_ != 0;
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
