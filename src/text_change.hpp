#pragma once
#include "munin/text_document.hpp"

#include <boost/signals2/signal.hpp>

#include <deque>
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
    text_document::text_index start_ = 0, removed_ = 0, inserted_ = 0;
    void apply(text_state &state, std::size_t limit, bool multiline = false);
};
// Segmented storage for the built-in unbounded multiline source. The UI
// reads cells directly. Only explicit snapshot readers need a flat copy.
class multiline_document final : public text_document
{
public:
    multiline_document() : text_document(0, true)
    {
    }
    std::deque<terminalpp::element> cells_;
    std::size_t revision_ = 0;
    bool edit(text_change &change);

private:
    mutable snapshot_type flat_;
    mutable boost::signals2::signal<void()> changed_;
    snapshot_type do_snapshot() const override
    {
        if (!flat_)
            flat_ = std::make_shared<text_state>(
                text_state{terminalpp::string(cells_.begin(), cells_.end())});
        return flat_;
    }
    boost::signals2::connection do_observe(
        observer_type callback) const override
    {
        return changed_.connect(std::move(callback));
    }
    void do_publish(text_state state) override
    {
        cells_.assign(state.content_.begin(), state.content_.end());
        ++revision_;
        flat_.reset();
        changed_();
    }
};
}  // namespace munin::detail
