#pragma once
#include <munin/button.hpp>
#include <munin/compass_layout.hpp>
#include <munin/edit.hpp>
#include <munin/grid_layout.hpp>
#include <munin/scroll_pane.hpp>
#include <munin/text_area.hpp>
#include <munin/view.hpp>

#include <string>

struct live_transcript
{
    std::shared_ptr<munin::text_document> document =
        munin::make_multiline_text_document();
    std::shared_ptr<munin::scroll_pane> live = munin::make_transcript_pane(
        munin::make_text_area_from_document(document));
    std::shared_ptr<munin::scroll_pane> history = munin::make_transcript_pane(
        munin::make_text_area() | munin::with_text_document{document});
    std::shared_ptr<munin::edit> command = munin::make_edit();
    int sequence = 0;
    void append()
    {
        ++sequence;
        auto line = std::string(sequence > 1 ? "\n" : "") + "Report "
                  + std::to_string(sequence);
        document->append(terminalpp::string(line));
    }
    auto make_content(std::function<void()> quit)
    {
        using heading = munin::compass_layout::heading;
        while (sequence < 40) append();
        auto range = history->get_vertical_range();
        auto controls = munin::view(
            munin::make_grid_layout({5, 1}),
            munin::make_button("Up") | munin::on_click([range] {
                range->set_offset(range->snapshot()->offset - 1);
            }),
            munin::make_button("Down") | munin::on_click([range] {
                range->set_offset(range->snapshot()->offset + 1);
            }),
            munin::make_button("Insert") | munin::on_click([doc = document] {
                doc->insert(0, "Earlier\n");
            }),
            munin::make_button("Clear") | munin::on_click([this] {
                document->clear();
                sequence = 0;
            }),
            munin::make_button("Quit") | munin::on_click(std::move(quit)));
        auto panes = munin::view(
            munin::make_grid_layout({2, 1}),
            live,
            munin::padded(history, {2, 0}));
        auto body = munin::view(
            munin::make_compass_layout(),
            command,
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
