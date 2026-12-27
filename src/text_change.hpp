#pragma once
#include "munin/text_document.hpp"
namespace munin::detail {
// Transient editing intent. Only the initiating binding follows the edit.
struct edit_origin
{
};
struct text_change
{
    enum action
    {
        replace,
        insert,
        backspace,
        erase
    };
    action action_;
    text_document::text_index position_ = 0;
    terminalpp::string text_{};
    std::shared_ptr<edit_origin const> origin_{};
    bool undo_excess_ = false;
    void apply(text_state &state, std::size_t limit, bool multiline = false);
};
}  // namespace munin::detail
