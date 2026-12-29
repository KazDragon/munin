#include "munin/status_bar.hpp"

#include "munin/constant_model.hpp"
#include "munin/detail/model_binding.hpp"

#include <munin/animator.hpp>
#include <munin/render_surface.hpp>
#include <terminalpp/algorithm/for_each_in_region.hpp>
#include <terminalpp/element.hpp>
#include <terminalpp/string.hpp>

#include <memory>

namespace munin {

namespace {

using namespace std::literals;

constexpr auto marquee_delay_time = 5s;
constexpr auto marquee_frame_time = 15ms;
constexpr auto characters_per_marquee_frame = 2;

}  // namespace

// ==========================================================================
// STATUS_BAR::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct status_bar::impl
{
    impl(status_bar &owner, animator &anim)
      : animator_(anim),
        message_(make_constant_model(terminalpp::string{}), [&owner] {
            owner.message_changed();
        })
    {
    }

    animator &animator_;
    detail::model_binding<terminalpp::string> message_;
    terminalpp::extent previous_size_{};
    std::optional<std::chrono::steady_clock::time_point> marquee_start_time_;
};

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
status_bar::status_bar(animator &anim)
  : pimpl_(std::make_unique<impl>(*this, anim))
{
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
status_bar::~status_bar() = default;

// ==========================================================================
// SET_MESSAGE
// ==========================================================================
void status_bar::set_message(terminalpp::string const &message)
{
    set_model(make_constant_model(message));
}

// ==========================================================================
// DO_SET_MODEL
// ==========================================================================
void status_bar::do_set_model(std::shared_ptr<model_base const> source)
{
    pimpl_->previous_size_ = get_preferred_size();
    pimpl_->message_.bind(std::move(source));
}

// ==========================================================================
// MESSAGE_CHANGED
// ==========================================================================
void status_bar::message_changed()
{
    // Equal publications also restart the delay from the next draw.
    pimpl_->marquee_start_time_.reset();
    auto const next = get_preferred_size();
    if (std::exchange(pimpl_->previous_size_, next) != next)
        on_preferred_size_changed();
    on_redraw({
        {{}, get_size()}
    });
}

// ==========================================================================
// DO_GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent status_bar::do_get_preferred_size() const
{
    auto message = pimpl_->message_.snapshot();
    return message->empty()
             ? terminalpp::extent{0, 0}
             : terminalpp::extent{
                   static_cast<terminalpp::coordinate_type>(message->size()),
                   1};
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void status_bar::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    // If there is no marquee start time, then grab the current time as the
    // starting marquee frame.
    auto const now = pimpl_->animator_.now();

    if (!pimpl_->marquee_start_time_)
    {
        pimpl_->marquee_start_time_ = now;
    }

    assert(pimpl_->marquee_start_time_.has_value());
    auto const frame_1_time =
        *pimpl_->marquee_start_time_ + marquee_delay_time;  // NOLINT
    auto const is_in_frame_0 = now < frame_1_time;
    auto const frame_number =
        is_in_frame_0 ? 0 : ((now - frame_1_time) / marquee_frame_time) + 1;
    auto const character_index = frame_number * characters_per_marquee_frame;

    auto message = pimpl_->message_.snapshot();
    auto const message_width =
        static_cast<terminalpp::coordinate_type>(message->size());

    terminalpp::for_each_in_region(
        surface,
        region,
        [&message, character_index, message_width](
            terminalpp::element &elem,
            terminalpp::coordinate_type column,  // NOLINT
            terminalpp::coordinate_type row) {
            elem = (character_index + column) < message_width
                     ? (*message)[character_index + column]
                     : ' ';
        });

    if (character_index < message_width)
    {
        auto const next_frame_time =
            is_in_frame_0
                ? frame_1_time
                : frame_1_time + ((frame_number + 1) * marquee_frame_time);

        pimpl_->animator_.redraw_component_at(
            shared_from_this(), {{}, get_size()}, next_frame_time);
    }
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json status_bar::do_to_json() const
{
    nlohmann::json patch = R"([
        { "op": "replace", "path": "/type", "value": "status_bar" }
    ])"_json;

    auto json = basic_component::do_to_json().patch(patch);
    json["name"] = terminalpp::to_string(*pimpl_->message_.snapshot());

    return json;
}

// ==========================================================================
// MAKE_STATUS_BAR
// ==========================================================================
std::shared_ptr<status_bar> make_status_bar(animator &anim)
{
    return std::make_shared<status_bar>(anim);
}

// ==========================================================================
// MAKE_STATUS_BAR_FROM_MODEL
// ==========================================================================
std::shared_ptr<status_bar> make_status_bar_from_model(
    animator &anim, std::shared_ptr<model<terminalpp::string> const> source)
{
    return make_status_bar(anim) | with_model(std::move(source));
}

}  // namespace munin
