#pragma once
#include "munin/detail/line_content.hpp"
#include "munin/scrolling_lines.hpp"

namespace munin {
class MUNIN_EXPORT wrapped_text final : public scrolling_lines
{
public:
    /// Detach the current source. Changed values reset the reading position.
    void set_content(std::vector<std::string> paragraphs);

private:
    void layout_lines(std::size_t width) override;
    void do_set_model(std::shared_ptr<model_base const> source) override;
    detail::line_content<std::string> paragraphs_{
        [this](bool appended) { refresh_content(appended); }};
};
/// Follow a non-null paragraph model. Appending items preserves the passage.
/// Other changes reset to the start. Equal replacements retain the passage.
MUNIN_EXPORT std::shared_ptr<wrapped_text> make_wrapped_text_from_model(
    std::shared_ptr<model<std::vector<std::string>> const> source);
}  // namespace munin
