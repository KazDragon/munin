#include "munin/image.hpp"

#include "munin/constant_model.hpp"
#include "munin/detail/json_adaptors.hpp"
#include "munin/detail/model_binding.hpp"
#include "munin/render_surface.hpp"

#include <algorithm>
#include <memory>
#include <span>
#include <utility>

using namespace terminalpp::literals;  // NOLINT

namespace munin {

// ==========================================================================
// IMAGE::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct image::impl
{
    impl(image &owner, image_content rows, terminalpp::element background)
      : content(
            make_constant_model(std::move(rows)),
            [&owner] { owner.content_changed(); }),
        fill(background)
    {
    }
    detail::model_binding<image_content> content;
    terminalpp::extent previous_size{};
    terminalpp::element fill;
    bool can_receive_focus{false};
};

namespace {

std::span<terminalpp::string const> visible_rows(image_content const &rows)
{
    if (rows.size() == 1 && rows.front().empty()) return {};
    return rows;
}

// ==========================================================================
// GET_CONTENT_BASIS
// ==========================================================================
terminalpp::point get_content_basis(
    terminalpp::extent const &component_size,
    terminalpp::extent const &content_size)
{
    return {
        (component_size.width_ - content_size.width_) / 2,
        (component_size.height_ - content_size.height_) / 2};
}

// ==========================================================================
// GET_CONTENT_EXTENT
// ==========================================================================
terminalpp::extent get_content_extent(
    terminalpp::extent const &component_size,
    terminalpp::extent const &content_size)
{
    return {
        (std::min)(content_size.width_, component_size.width_),
        (std::min)(content_size.height_, component_size.height_)};
}

// ==========================================================================
// GET_CONTENT_BOUNDS
// ==========================================================================
terminalpp::rectangle get_content_bounds(
    terminalpp::extent const &component_size,
    terminalpp::extent const &content_size)
{
    auto origin = get_content_basis(component_size, content_size);
    origin.x_ = (std::max)(0, origin.x_);
    origin.y_ = (std::max)(0, origin.y_);
    return {origin, get_content_extent(component_size, content_size)};
}

// ==========================================================================
// HAS_ZERO_DIMENSION
// ==========================================================================
bool has_zero_dimension(terminalpp::rectangle const &bounds)
{
    return bounds.size_.width_ == 0 || bounds.size_.height_ == 0;
}

// ==========================================================================
// ADD_REDRAW_REGION
// ==========================================================================
void add_redraw_region(
    std::vector<terminalpp::rectangle> &redraw_regions,
    terminalpp::extent const &component_size,
    terminalpp::extent const &content_size)
{
    if (auto const content_bounds =
            get_content_bounds(component_size, content_size);
        !has_zero_dimension(content_bounds))
    {
        redraw_regions.push_back(content_bounds);
    }
}

// ==========================================================================
// DRAW_FILL_LINE
// ==========================================================================
void draw_fill_line(
    render_surface &surface,
    terminalpp::point const &origin,
    terminalpp::coordinate_type const &width,
    terminalpp::element const &fill)
{
    for (terminalpp::coordinate_type column = origin.x_;
         column < origin.x_ + width;
         ++column)
    {
        surface[column][origin.y_] = fill;
    }
}

// ==========================================================================
// DRAW_CONTENT_LINE
// ==========================================================================
void draw_content_line(
    render_surface &surface,
    terminalpp::point const &origin,
    terminalpp::coordinate_type const &content_start,  // NOLINT
    terminalpp::coordinate_type const &line_width,
    terminalpp::string const &content,
    terminalpp::element const &fill)
{
    for (auto column = origin.x_; column < origin.x_ + line_width; ++column)
    {
        bool const column_has_content =
            column >= content_start && column < content_start + content.size();

        surface[column][origin.y_] =
            column_has_content ? content[column - content_start] : fill;
    }
}

}  // namespace

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
image::image(terminalpp::element fill) : image("", fill)
{
}

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
image::image(terminalpp::string content, terminalpp::element fill)
  : image(std::vector<terminalpp::string>{std::move(content)}, fill)
{
}

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
image::image(std::vector<terminalpp::string> content, terminalpp::element fill)
  : pimpl_(std::make_unique<impl>(*this, std::move(content), fill))
{
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
image::~image() = default;

// ==========================================================================
// SET_FILL
// ==========================================================================
void image::set_fill(terminalpp::element const &fill)
{
    pimpl_->fill = fill;
    on_redraw({
        {{0, 0}, get_size()}
    });
}

// ==========================================================================
// SET_CONTENT
// ==========================================================================
void image::set_content()
{
    set_content(image_content{});
}

// ==========================================================================
// SET_CONTENT
// ==========================================================================
void image::set_content(terminalpp::string const &content)
{
    set_content(std::vector<terminalpp::string>{content});
}

// ==========================================================================
// SET_CONTENT
// ==========================================================================
void image::set_content(image_content const &content)
{
    set_model(make_constant_model(content));
}

// ==========================================================================
// DO_SET_MODEL
// ==========================================================================
void image::do_set_model(std::shared_ptr<model_base const> source)
{
    pimpl_->previous_size = get_preferred_size();
    pimpl_->content.bind(std::move(source));
}

// ==========================================================================
// CONTENT_CHANGED
// ==========================================================================
void image::content_changed()
{
    auto const preferred_size = get_preferred_size();
    auto const previous_size =
        std::exchange(pimpl_->previous_size, preferred_size);
    std::vector<terminalpp::rectangle> regions;
    add_redraw_region(regions, get_size(), previous_size);
    auto const cleared = visible_rows(*pimpl_->content.snapshot()).empty();
    if (!cleared) add_redraw_region(regions, get_size(), preferred_size);
    if (preferred_size != previous_size) on_preferred_size_changed();
    if (!cleared || !regions.empty()) on_redraw(regions);
}

// ==========================================================================
// SET_CAN_RECEIVE_FOCUS
// ==========================================================================
void image::set_can_receive_focus(bool can_receive_focus)
{
    pimpl_->can_receive_focus = can_receive_focus;
}

// ==========================================================================
// DO_CAN_RECEIVE_FOCUS
// ==========================================================================
bool image::do_can_receive_focus() const
{
    return pimpl_->can_receive_focus;
}

// ==========================================================================
// DO_GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent image::do_get_preferred_size() const
{
    auto snapshot = pimpl_->content.snapshot();
    auto const content = visible_rows(*snapshot);
    return content.empty()
             ? terminalpp::extent()
             : terminalpp::extent(
                   static_cast<terminalpp::coordinate_type>(
                       std::max_element(
                           content.begin(),
                           content.end(),
                           [](auto const &lhs, auto const &rhs) {
                               return lhs.size() < rhs.size();
                           })
                           ->size()),
                   static_cast<terminalpp::coordinate_type>(content.size()));
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void image::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    auto snapshot = pimpl_->content.snapshot();
    auto const content = visible_rows(*snapshot);
    auto const size = get_size();
    auto const content_size = get_preferred_size();
    auto const content_basis = get_content_basis(size, content_size);

    for (terminalpp::coordinate_type row = region.origin_.y_;
         row < region.origin_.y_ + region.size_.height_;
         ++row)
    {
        bool const row_has_content =
            row >= content_basis.y_ && row < content_basis.y_ + content.size();

        if (row_has_content)
        {
            draw_content_line(
                surface,
                {region.origin_.x_, row},
                content_basis.x_,
                region.size_.width_,
                content[row - content_basis.y_],
                pimpl_->fill);
        }
        else
        {
            draw_fill_line(
                surface,
                {region.origin_.x_, row},
                region.size_.width_,
                pimpl_->fill);
        }
    }
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json image::do_to_json() const
{
    auto snapshot = pimpl_->content.snapshot();
    auto const content = visible_rows(*snapshot);
    nlohmann::json patch = R"([
        { "op": "replace", "path": "/type", "value": "image" }
    ])"_json;

    auto json = basic_component::do_to_json().patch(patch);

    json["fill"] = detail::to_json(pimpl_->fill);
    json["content"]["size"] = content.size();

    for (size_t index = 0; index < content.size(); ++index)
    {
        json["content"]["content"][index] =
            terminalpp::to_string(content[index]);
    }

    if (content.size() == 1U)
    {
        json["name"] = terminalpp::to_string(content[0]);
    }
    else if (!content.empty())
    {
        auto name = terminalpp::to_string(content[0]);

        for (size_t index = 1; index < content.size(); ++index)
        {
            name += "\n";
            name += terminalpp::to_string(content[index]);
        }

        json["name"] = name;
    }

    return json;
}

// ==========================================================================
// MAKE_IMAGE
// ==========================================================================
std::shared_ptr<image> make_image(terminalpp::element fill)
{
    return std::make_shared<image>(std::move(fill));
}

// ==========================================================================
// MAKE_IMAGE
// ==========================================================================
std::shared_ptr<image> make_image(
    terminalpp::string content, terminalpp::element fill)
{
    return std::make_shared<image>(std::move(content), std::move(fill));
}

// ==========================================================================
// MAKE_IMAGE
// ==========================================================================
std::shared_ptr<image> make_image(
    std::vector<terminalpp::string> content, terminalpp::element fill)
{
    return std::make_shared<image>(std::move(content), std::move(fill));
}

// ==========================================================================
// MAKE_IMAGE_FROM_MODEL
// ==========================================================================
std::shared_ptr<image> make_image_from_model(
    std::shared_ptr<model<image_content> const> source)
{
    return make_image() | with_model(std::move(source));
}

}  // namespace munin
