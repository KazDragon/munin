#include "munin/list.hpp"

#include <boost/range/adaptor/transformed.hpp>
#include <boost/range/algorithm/max_element.hpp>
#include <munin/constant_model.hpp>
#include <munin/detail/model_binding.hpp>
#include <munin/render_surface.hpp>
#include <nlohmann/json.hpp>
#include <terminalpp/algorithm/for_each_in_region.hpp>
#include <terminalpp/mouse.hpp>
#include <terminalpp/virtual_key.hpp>

#include <algorithm>
#include <memory>

namespace munin {

// ==========================================================================
// LIST::IMPLEMENTATION STRUCTURE
// ==========================================================================
struct list::impl
{
    explicit impl(list &self) : self_(self)
    {
    }

    // ======================================================================
    // GET_PREFERRED_SIZE
    // ======================================================================
    [[nodiscard]] terminalpp::extent get_preferred_size() const
    {
        auto const items = items_.snapshot();
        using boost::adaptors::transformed;

        auto const &string_size = [](terminalpp::string const &item) {
            return item.size();
        };

        auto const preferred_width = terminalpp::coordinate_type(
            items->empty()
                ? 0
                : *boost::max_element(*items | transformed(string_size)));

        auto const preferred_height =
            static_cast<terminalpp::coordinate_type>(items->size());

        return {preferred_width, preferred_height};
    }

    // ======================================================================
    // GET_CURSOR_POSITION
    // ======================================================================
    [[nodiscard]] terminalpp::point get_cursor_position() const
    {
        return {0, self_.get_selected_item_index().value_or(0)};
    }

    // ======================================================================
    // DRAW
    // ======================================================================
    void draw(
        render_surface &surface, terminalpp::rectangle const &region) const
    {
        auto const items = items_.snapshot();
        auto const selected = selection_for(items->size());
        terminalpp::for_each_in_region(
            surface,
            region,
            [&](auto &elem, auto const column, auto const row) {
                elem = row < items->size() && column < (*items)[row].size()
                         ? (*items)[row][column]
                         : ' ';

                elem.attribute_.polarity_ =
                    selected == row ? terminalpp::graphics::polarity::negative
                                    : terminalpp::graphics::polarity::positive;
            });
    }

    // ======================================================================
    // HANDLE_MOUSE_REPORT
    // ======================================================================
    void handle_mouse_report(terminalpp::mouse::event const &ev)
    {
        if (auto const clicked_row = ev.position_.y_;
            clicked_row < items_.snapshot()->size())
        {
            self_.select_item(clicked_row);
        }
        else
        {
            self_.select_item(std::nullopt);
        }
    }

    // ======================================================================
    // HANDLE_CURSOR_UP
    // ======================================================================
    void handle_cursor_up()
    {
        auto const items = items_.snapshot();
        if (!items->empty())
        {
            if (auto const current_item = self_.get_selected_item_index();
                current_item.has_value())
            {
                self_.select_item(
                    *current_item == 0 ? std::nullopt
                                       : std::optional<int>(*current_item - 1));
            }
            else
            {
                self_.select_item(
                    std::optional(static_cast<int>(items->size() - 1)));
            }
        }
    }

    // ======================================================================
    // HANDLE_CURSOR_DOWN
    // ======================================================================
    void handle_cursor_down()
    {
        auto const items = items_.snapshot();
        if (!items->empty())
        {
            if (auto const current_item = self_.get_selected_item_index();
                current_item.has_value())
            {
                self_.select_item(
                    *current_item == items->size() - 1
                        ? std::nullopt
                        : std::optional<int>(*current_item + 1));
            }
            else
            {
                self_.select_item(0);
            }
        }
    }

    // ======================================================================
    // HANDLE_KEYPRESS
    // ======================================================================
    void handle_keypress(terminalpp::virtual_key const &vk)
    {
        switch (vk.key)
        {
            case terminalpp::vk::cursor_up:
                handle_cursor_up();
                break;

            case terminalpp::vk::cursor_down:
                handle_cursor_down();
                break;

            default:
                break;
        }
    }

    // ======================================================================
    // EVENT
    // ======================================================================
    void event(std::any const &ev, event_context & /*context*/)
    {
        if (auto const *mouse_report =
                std::any_cast<terminalpp::mouse::event>(&ev);
            mouse_report != nullptr)
        {
            handle_mouse_report(*mouse_report);
        }
        else if (
            auto const *keypress = std::any_cast<terminalpp::virtual_key>(&ev);
            keypress != nullptr)
        {
            handle_keypress(*keypress);
        }
    }

    // ======================================================================
    // SELECTION_FOR
    // ======================================================================
    [[nodiscard]] std::optional<int> selection_for(std::size_t count) const
    {
        // Another subscriber may query us before our refresh runs. Only
        // apply a previous clamp to the publication that caused it.
        auto const request = selection_->snapshot();
        auto const index =
            request == reconciled_request_ ? reconciled_index_ : *request;
        if (!index || *index < 0 || count == 0) return {};
        return std::min(*index, static_cast<int>(count - 1));
    }

    // ======================================================================
    // REFRESH
    // ======================================================================
    void refresh(bool items_changed)
    {
        reconciled_index_ = selection_for(items_.snapshot()->size());
        reconciled_request_ = selection_->snapshot();
        self_.on_item_changed();
        self_.on_cursor_position_changed();
        if (items_changed) self_.on_preferred_size_changed();
        self_.on_redraw({
            {{}, self_.get_size()}
        });
    }

    list &self_;
    detail::model_binding<std::vector<terminalpp::string>> items_{
        make_constant_model(std::vector<terminalpp::string>{}),
        [this] { refresh(true); }};
    std::shared_ptr<value_model<std::optional<int>>> selection_ =
        make_model(std::optional<int>{});
    boost::signals2::scoped_connection connection_{
        selection_->observe([this] { refresh(false); })};
    std::shared_ptr<std::optional<int> const> reconciled_request_;
    std::optional<int> reconciled_index_;
};

// ==========================================================================
// CONSTRUCTOR
// ==========================================================================
list::list() : pimpl_{std::make_unique<impl>(*this)}
{
}

// ==========================================================================
// DESTRUCTOR
// ==========================================================================
list::~list() = default;

// ==========================================================================
// GET_SELECTED_ITEM_INDEX
// ==========================================================================
std::optional<int> list::get_selected_item_index() const
{
    return pimpl_->selection_for(pimpl_->items_.snapshot()->size());
}

// ==========================================================================
// SELECT_ITEM
// ==========================================================================
void list::select_item(std::optional<int> const &index)
{
    // If the index is initialized, then it must refer to an actual
    // item in the list, otherwise it is a programming error.
    assert(!index.has_value() || index >= 0);
    assert(
        !index.has_value()
        || index < static_cast<int>(pimpl_->items_.snapshot()->size()));

    pimpl_->selection_->set(index);
}

// ==========================================================================
// SET_SELECTION_MODEL
// ==========================================================================
void list::set_selection_model(
    std::shared_ptr<value_model<std::optional<int>>> source)
{
    if (!source)
        throw std::invalid_argument("Cannot bind a null selection model");
    pimpl_->connection_ = source->observe([this] { pimpl_->refresh(false); });
    pimpl_->selection_ = std::move(source);
    pimpl_->reconciled_request_.reset();
    pimpl_->refresh(false);
}

// ==========================================================================
// DO_SET_MODEL
// ==========================================================================
void list::do_set_model(std::shared_ptr<model_base const> source)
{
    pimpl_->items_.bind(std::move(source));
}

// ==========================================================================
// SET_ITEMS
// ==========================================================================
void list::set_items(std::vector<terminalpp::string> const &items)
{
    pimpl_->items_.bind(make_constant_model(items));
}

// ==========================================================================
// DO_GET_PREFERRED_SIZE
// ==========================================================================
terminalpp::extent list::do_get_preferred_size() const
{
    return pimpl_->get_preferred_size();
}

// ==========================================================================
// DO_GET_CURSOR_POSITION
// ==========================================================================
terminalpp::point list::do_get_cursor_position() const
{
    return pimpl_->get_cursor_position();
}

// ==========================================================================
// DO_DRAW
// ==========================================================================
void list::do_draw(
    render_surface &surface, terminalpp::rectangle const &region) const
{
    pimpl_->draw(surface, region);
}

// ==========================================================================
// DO_EVENT
// ==========================================================================
void list::do_event(std::any const &ev, event_context &context)
{
    pimpl_->event(ev, context);
}

// ==========================================================================
// DO_TO_JSON
// ==========================================================================
nlohmann::json list::do_to_json() const
{
    nlohmann::json patch = R"([
        { "op": "replace", "path": "/type", "value": "list" }
    ])"_json;

    auto json = basic_component::do_to_json().patch(patch);
    auto const items = pimpl_->items_.snapshot();
    json["items"]["size"] = items->size();

    for (size_t index = 0; index < items->size(); ++index)
    {
        json["items"]["content"][index] =
            terminalpp::to_string((*items)[index]);
    }
    if (auto const selected = pimpl_->selection_for(items->size()))
    {
        json["selected_item_index"] = *selected;
    }
    else
    {
        json["selected_item_index"] = nullptr;
    }

    return json;
}

// ==========================================================================
// MAKE_LIST
// ==========================================================================
std::shared_ptr<list> make_list()
{
    return std::make_shared<list>();
}

// ==========================================================================
// MAKE_LIST_FROM_MODEL
// ==========================================================================
std::shared_ptr<list> make_list_from_model(
    std::shared_ptr<model<std::vector<terminalpp::string>> const> source)
{
    return make_list() | with_model(std::move(source));
}

}  // namespace munin
