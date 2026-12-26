#pragma once
#include <munin/button.hpp>
#include <munin/compass_layout.hpp>
#include <munin/edit.hpp>
#include <munin/grid_layout.hpp>
#include <munin/value_model.hpp>
#include <munin/vertical_scrollbar.hpp>
#include <munin/view.hpp>
#include <munin/wrapped_text.hpp>

struct readers
{
    using paragraphs = std::vector<std::string>;
    using heading = munin::compass_layout::heading;
    static void append(paragraphs &lines)
    {
        lines.push_back(
            "Entry " + std::to_string(lines.size() + 1)
            + ": The watch reports from the eastern gate.");
    }
    static paragraphs initial()
    {
        paragraphs lines;
        while (lines.size() < 20) append(lines);
        return lines;
    }
    std::shared_ptr<munin::value_model<paragraphs>> source =
        munin::make_model(initial());
    std::shared_ptr<munin::wrapped_text> left =
        munin::make_wrapped_text_from_model(source);
    std::shared_ptr<munin::wrapped_text> right =
        std::make_shared<munin::wrapped_text>() | munin::with_model(source);

    static auto panel(std::shared_ptr<munin::wrapped_text> const &reader)
    {
        auto range = reader->get_vertical_range();
        auto bar = munin::make_vertical_scrollbar() | munin::with_range(range);
        bar->on_scroll_up.connect(
            [range] { range->set_offset(range->snapshot()->offset - 1); });
        bar->on_scroll_down.connect(
            [range] { range->set_offset(range->snapshot()->offset + 1); });
        return munin::view(
            munin::make_compass_layout(),
            bar,
            heading::east,
            reader,
            heading::centre);
    }

    auto make_content(std::function<void()> quit)
    {
        auto controls = munin::view(
            munin::make_grid_layout({3, 1}),
            munin::make_button("Append") | munin::on_click([model = source] {
                auto next = *model->snapshot();
                append(next);
                model->set(std::move(next));
            }),
            munin::make_button("Clear")
                | munin::on_click([model = source] { model->set({}); }),
            munin::make_button("Quit") | munin::on_click(std::move(quit)));
        auto panes = munin::view(
            munin::make_grid_layout({2, 1}),
            munin::padded(panel(left), {4, 0}),
            panel(right));
        auto edit = munin::make_edit();
        edit->set_text("Draft");
        auto body = munin::view(
            munin::make_compass_layout(),
            edit,
            heading::south,
            panes,
            heading::centre);
        return munin::view(
            munin::make_compass_layout(),
            controls,
            heading::south,
            body,
            heading::centre);
    }
};
