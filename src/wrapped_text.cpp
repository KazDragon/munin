#include "munin/wrapped_text.hpp"

#include "wrap.hpp"

namespace munin {

void wrapped_text::set_content(std::vector<std::string> paragraphs)
{
    set_model(make_constant_model(std::move(paragraphs)));
}
void wrapped_text::do_set_model(std::shared_ptr<model_base const> source)
{
    paragraphs_.bind(std::move(source));
}
std::shared_ptr<wrapped_text> make_wrapped_text_from_model(
    std::shared_ptr<model<std::vector<std::string>> const> source)
{
    return std::make_shared<wrapped_text>() | with_model(std::move(source));
}

void wrapped_text::layout_lines(std::size_t width)
{
    for (std::size_t i = 0; i < paragraphs_.get().size(); ++i)
    {
        if (i)
            lines_.push_back({
                {i, 0},
                {}
            });
        detail::wrap(paragraphs_.get()[i], width, [&](auto offset, auto text) {
            lines_.push_back({
                {i, offset + 1},
                terminalpp::string{text}
            });
        });
    }
}

}  // namespace munin
