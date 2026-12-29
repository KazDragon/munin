#pragma once

#include "munin/basic_component.hpp"
#include "munin/model.hpp"

#include <terminalpp/string.hpp>

#include <vector>

namespace munin {

using image_content = std::vector<terminalpp::string>;

//* =========================================================================
/// \brief A class that models a box that is always filled with a centred
/// pattern.
//* =========================================================================
class MUNIN_EXPORT image : public munin::basic_component
{
public:
    //* =====================================================================
    /// \brief Constructor
    /// By default, the image shows only the background fill.
    //* =====================================================================
    explicit image(terminalpp::element fill = ' ');

    //* =====================================================================
    /// \brief Constructor
    /// Initialises the image with the passed single-line content.
    //* =====================================================================
    explicit image(terminalpp::string content, terminalpp::element fill = ' ');

    //* =====================================================================
    /// \brief Constructor
    /// Initialises the image with the passed multi-line content.
    //* =====================================================================
    explicit image(
        std::vector<terminalpp::string> content,
        terminalpp::element fill = ' ');

    //* =====================================================================
    /// \brief Destructor
    //* =====================================================================
    ~image() override;

    //* =====================================================================
    /// \brief Sets the background fill of the content.
    //* =====================================================================
    void set_fill(terminalpp::element const &fill);

    //* =====================================================================
    /// \brief Sets the content to the default content (i.e. fill only).
    //* =====================================================================
    void set_content();

    //* =====================================================================
    /// \brief Sets the content to the given one-line content.
    //* =====================================================================
    void set_content(terminalpp::string const &content);

    //* =====================================================================
    /// \brief Sets the content to the given multi-line content.
    //* =====================================================================
    void set_content(std::vector<terminalpp::string> const &content);

    //* =====================================================================
    /// \brief Sets whether the image can receive focus.  By default, this
    /// is false.
    //* =====================================================================
    void set_can_receive_focus(bool can_receive_focus);

protected:
    /// \brief Follow multiline image_content. An empty line alone clears the
    /// image.
    void do_set_model(std::shared_ptr<model_base const> source) override;

    //* =====================================================================
    /// \brief Returns true if it is allowed for the component to receive
    /// focus, false otherwise.  This is used by the focus functions of
    /// basic_component.  By default, a component may receive focus at all
    /// times.  Override this function to specify different behaviour in your
    /// component.
    //* =====================================================================
    [[nodiscard]] bool do_can_receive_focus() const override;

    //* =====================================================================
    /// \brief Called by get_preferred_size().  Derived classes must override
    /// this function in order to get the size of the component in a custom
    /// manner.
    //* =====================================================================
    [[nodiscard]] terminalpp::extent do_get_preferred_size() const override;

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
    /// \brief Called by to_json().  Derived classes must override this
    /// function in order to add additional data about their implementation
    /// in a custom manner.
    //* =====================================================================
    [[nodiscard]] nlohmann::json do_to_json() const override;

private:
    void content_changed();
    struct impl;
    std::unique_ptr<impl> pimpl_;
};

//* =========================================================================
/// \brief Returns a newly created image with the default content and,
/// optionally, a fill character.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<image> make_image(terminalpp::element fill = ' ');

//* =========================================================================
/// \brief Returns a newly created image with the specified single-line
/// content and, optionally, a fill character.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<image> make_image(
    terminalpp::string content, terminalpp::element fill = ' ');

//* =========================================================================
/// \brief Returns a newly created image with the specified multi-line
/// content and, optionally, a fill character.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<image> make_image(
    std::vector<terminalpp::string> content, terminalpp::element fill = ' ');

//* =========================================================================
/// \brief Create a image following a non-null image_content model.
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<image> make_image_from_model(
    std::shared_ptr<model<image_content> const> source);

}  // namespace munin
