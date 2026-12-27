#pragma once

#include "munin/basic_component.hpp"
#include "munin/text_document.hpp"

#include <terminalpp/string.hpp>

#include <concepts>

namespace munin {
class text_document;

//* =========================================================================
/// \brief A component that represents a horizontally-scrolling editable
/// text area.
//* =========================================================================
class MUNIN_EXPORT line_edit : public basic_component
{
public:
    using text_index = std::int32_t;
    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
protected:
    explicit line_edit(std::size_t limit, bool secret);
    terminalpp::string value() const;
    void replace_text(terminalpp::string const &text);

public:
    /// True until each excess character is undone or the field is cleared.
    [[nodiscard]] bool overflowed() const;
    /// Detach to a private empty value with the current limit.
    void clear();
    boost::signals2::signal<void()> on_text_changed;
    boost::signals2::signal<void()> on_accept;

    //* =====================================================================
    /// \brief Destructor
    //* =====================================================================
    ~line_edit() override;

    //* =====================================================================
    /// \brief Sets the text caret position
    //* =====================================================================
    void set_caret_position(text_index position);

    //* =====================================================================
    /// \brief Returns the position of the text caret (insert position)
    //* =====================================================================
    [[nodiscard]] text_index get_caret_position() const;

    //* =====================================================================
    /// \brief Returns the length of the text.
    //* =====================================================================
    [[nodiscard]] text_index get_length() const;

    //* =====================================================================
    /// \brief Inserts the given text at the current cursor position, moving
    /// the cursor with the text.
    //* =====================================================================
    void insert_text(terminalpp::string const &text);

private:
    //* =====================================================================
    /// \brief Called by set_size().  Derived classes must override this
    /// function in order to set the size of the component in a custom
    /// manner.
    //* =====================================================================
    void do_set_size(terminalpp::extent const &size) override;

    //* =====================================================================
    /// \brief Called by get_preferred_size().  Derived classes must override
    /// this function in order to get the size of the component in a custom
    /// manner.
    //* =====================================================================
    [[nodiscard]] terminalpp::extent do_get_preferred_size() const override;

    //* =====================================================================
    /// \brief Called by get_cursor_state().  Derived classes must override
    /// this function in order to return the cursor state in a custom manner.
    //* =====================================================================
    [[nodiscard]] bool do_get_cursor_state() const override;

    //* =====================================================================
    /// \brief Called by get_cursor_position().  Derived classes must
    /// override this function in order to return the cursor position in
    /// a custom manner.
    //* =====================================================================
    [[nodiscard]] terminalpp::point do_get_cursor_position() const override;

    //* =====================================================================
    /// \brief Called by set_cursor_position().  Derived classes must
    /// override this function in order to set the cursor position in
    /// a custom manner.
    //* =====================================================================
    void do_set_cursor_position(terminalpp::point const &position) override;

    //* =====================================================================
    /// \brief Called by draw().  Derived classes must override this function
    /// in order to draw onto the passed canvas.  A component must only draw
    /// the part of itself specified by the region.
    ///
    /// \param surface the surface on which the component should draw itself.
    /// \param region the region relative to this component's origin that
    /// should be drawn.
    //* =====================================================================
    void do_draw(render_surface &surface, terminalpp::rectangle const &region)
        const override;

    //* =====================================================================
    /// \brief Called by event().  Derived classes must override this
    /// function in order to handle events in a custom manner.
    //* =====================================================================
    void do_event(std::any const &event, event_context &context) override;

    //* =====================================================================
    /// \brief Called by to_json().  Derived classes must override this
    /// function in order to report their attributes as JSON.
    //* =====================================================================
    [[nodiscard]] nlohmann::json do_to_json() const override;

    friend class edit;
    struct impl;
    std::unique_ptr<impl> pimpl_;
};

class MUNIN_EXPORT edit : public line_edit
{
public:
    edit();
    /// A positive limit enables scrolling and tracks input beyond the limit.
    /// A zero limit preserves the original unbounded, clipped editor.
    explicit edit(std::size_t limit);
    [[nodiscard]] terminalpp::string get_text() const;
    /// Replace only this editor's binding with private writable text.
    void set_text(terminalpp::string const &text);
    /// Adopt a non-null document and its limit. Edits write through.
    void set_text_document(std::shared_ptr<text_document> document);
};
/// Create an editor following a writable document.
MUNIN_EXPORT std::shared_ptr<edit> make_edit_from_document(
    std::shared_ptr<text_document> document);
class MUNIN_EXPORT password_edit final : public line_edit
{
public:
    explicit password_edit(std::size_t limit);
    /// Transfer the secret and clear the field. Excess input returns an
    /// empty result and leaves the field available for correction.
    [[nodiscard]] terminalpp::string take_secret();
};
MUNIN_EXPORT std::shared_ptr<password_edit> make_password_edit(
    std::size_t limit);
MUNIN_EXPORT std::shared_ptr<edit> make_edit(std::size_t limit);
//* =========================================================================
/// \brief Returns a newly created empty edit box.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<edit> make_edit();

}  // namespace munin
