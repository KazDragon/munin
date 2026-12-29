#pragma once
#include <munin/button.hpp>
#include <munin/edit.hpp>
#include <munin/framed_component.hpp>
#include <munin/grid_layout.hpp>
#include <munin/image.hpp>
#include <munin/list.hpp>
#include <munin/publication_model.hpp>
#include <munin/titled_frame.hpp>
#include <munin/view.hpp>

struct room_data
{
    std::string name;
    std::vector<terminalpp::string> occupants;
};

struct room_page
{
    std::shared_ptr<munin::publication_model<room_data>> room =
        munin::make_publication_model(
            room_data{
                "Observatory", {"Alice", "Bob"}
    });
    std::shared_ptr<munin::titled_frame> title =
        munin::make_titled_frame_from_model(
            munin::derive(room, [](room_data const &data) {
                return terminalpp::string(
                    data.name + " (" + std::to_string(data.occupants.size())
                    + ")");
            }));
    std::shared_ptr<munin::edit> prompt = munin::make_edit();
    std::shared_ptr<munin::button> reject = munin::make_button("Enter");
    std::shared_ptr<munin::value_model<int>> rejections = munin::make_model(0);

    auto content(std::function<void()> quit) const
    {
        auto roster = munin::derive(room, &room_data::occupants);
        auto update =
            munin::make_button("Update") | munin::on_click([source = room] {
                source->set(source->snapshot()->occupants.size()==1
                ? room_data{"Observatory",{"Alice","Bob"}}
                : room_data{"Hall",{"Carol"}});
            });
        auto feedback = munin::make_image("Ready");
        reject->on_click.connect([count = rejections, source = room, feedback] {
            source->set(*source->snapshot());
            count->set(*count->snapshot() + 1);
            feedback->set_content(
                terminalpp::string(
                    "Locked x" + std::to_string(*count->snapshot())));
        });
        return munin::view(
            munin::make_grid_layout({4, 1}),
            munin::make_framed_component(
                title, munin::make_list_from_model(roster)),
            prompt,
            update,
            munin::view(
                munin::make_grid_layout({1, 3}),
                reject,
                feedback,
                munin::make_button("Quit") | munin::on_click(std::move(quit))));
    }
};
