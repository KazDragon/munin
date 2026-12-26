#pragma once
#include "munin/detail/line_content.hpp"
#include "munin/scrolling_lines.hpp"

namespace munin {
// Read-only two-column table. The first column takes spare width.
class MUNIN_EXPORT table final : public scrolling_lines
{
public:
    using row = std::pair<std::string, std::string>;
    table(std::string first, std::string second);
    /// Detach the current source. Changed values reset the reading position.
    void set_rows(std::vector<row> rows);

private:
    void layout_lines(std::size_t width) override;
    bool focus_when_fitting() const override
    {
        return !rows_.get().empty();
    }
    row headings_;
    void do_set_model(std::shared_ptr<model_base const> source) override;
    detail::line_content<row> rows_{
        [this](bool appended) { refresh_content(appended); }};
};
/// Follow a non-null rows model. Appending items preserves the passage.
/// Other changes reset to the start. Equal replacements retain the passage.
MUNIN_EXPORT std::shared_ptr<table> make_table_from_model(
    std::string first,
    std::string second,
    std::shared_ptr<model<std::vector<table::row>> const> source);
}  // namespace munin
