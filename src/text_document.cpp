#include "munin/text_document.hpp"

#include "text_change.hpp"
#include "munin/value_model.hpp"

#include <algorithm>
#include <deque>
#include <limits>

namespace munin {
namespace {
class default_text_document final : public text_document
{
public:
    explicit default_text_document(std::size_t limit, bool multiline = false)
      : text_document(limit, multiline)
    {
    }

private:
    snapshot_type do_snapshot() const override
    {
        return state_.snapshot();
    }
    boost::signals2::connection do_observe(
        observer_type observer) const override
    {
        return state_.observe(std::move(observer));
    }
    void do_publish(text_state next) override
    {
        state_.set(std::move(next));
    }
    value_model<text_state> state_{text_state{}};
};
}  // namespace

void detail::text_change::apply(
    text_state &state, std::size_t limit, bool multiline)
{
    auto &content = state.content_;
    position_ = std::clamp(
        position_, 0, static_cast<text_document::text_index>(content.size()));
    auto at = content.begin() + position_;
    switch (action_)
    {
        case replace:
        {
            auto count = limit ? std::min(text_.size(), limit) : text_.size();
            state = {
                terminalpp::string(text_.begin(), text_.begin() + count),
                text_.size() - count};
            break;
        }
        case insert:
        {
            terminalpp::string accepted;
            for (auto const &element : text_)
            {
                if (!multiline
                    && (!is_printable(element.glyph_)
                        || element.glyph_.character_
                               <= terminalpp::detail::ascii::esc))
                    continue;
                if (limit && content.size() + accepted.size() >= limit)
                    ++state.excess_;
                else
                    accepted += element;
            }
            content.insert(at, accepted.begin(), accepted.end());
            position_ +=
                static_cast<text_document::text_index>(accepted.size());
            break;
        }
        case backspace:
            undo_excess_ = state.excess_ != 0;
            if (undo_excess_)
                --state.excess_;
            else if (position_)
            {
                content.erase(at - 1, at);
                --position_;
            }
            break;
        case erase:
            if (!state.excess_ && at != content.end())
                content.erase(at, at + 1);
            break;
    }
}

bool detail::multiline_document::edit(text_change &change)
{
    auto &pos = change.position_;
    auto length = static_cast<text_index>(cells_.size());
    pos = std::clamp(pos, 0, length);
    change.start_ = pos;
    switch (change.action_)
    {
        case text_change::replace:
            if (std::ranges::equal(cells_, change.text_)) return false;
            do_publish({std::move(change.text_)});
            return true;
        case text_change::insert:
            if (change.text_.empty()) return false;
            cells_.insert(
                cells_.begin() + pos, change.text_.begin(), change.text_.end());
            change.inserted_ = static_cast<text_index>(change.text_.size());
            pos += change.inserted_;
            break;
        case text_change::backspace:
            if (!pos) return false;
            change.start_ = --pos;
            [[fallthrough]];
        case text_change::erase:
            if (pos == length) return false;
            cells_.erase(cells_.begin() + pos);
            change.removed_ = 1;
            break;
    }
    ++revision_;
    flat_.reset();
    changed_();
    return true;
}

struct text_document::impl
{
    impl(std::size_t limit, bool multiline)
      : limit_(limit), multiline_(multiline)
    {
    }
    std::size_t limit_;
    bool multiline_;
    std::deque<detail::text_change> pending_;
};

text_document::text_document(std::size_t limit, bool multiline)
  : pimpl_(std::make_unique<impl>(limit, multiline))
{
}

text_document::~text_document() = default;

bool text_document::multiline() const
{
    return pimpl_->multiline_;
}

std::size_t text_document::limit() const
{
    return pimpl_->limit_;
}

detail::text_change const *text_document::current_change() const
{
    auto const &pending = pimpl_->pending_;
    return pending.empty() ? nullptr : &pending.front();
}

bool text_document::commit(detail::text_change &change)
{
    if (auto *source = dynamic_cast<detail::multiline_document *>(this))
        return source->edit(change);
    auto current = snapshot();
    auto next = *current;
    change.apply(next, limit(), pimpl_->multiline_);
    if (next.content_ == current->content_ && next.excess_ == current->excess_)
        return false;
    do_publish(std::move(next));
    return true;
}

void text_document::apply(detail::text_change change)
{
    auto &pending = pimpl_->pending_;
    pending.push_back(std::move(change));
    if (pending.size() > 1) return;
    try
    {
        while (!pending.empty())
        {
            commit(pending.front());
            pending.pop_front();
        }
    }
    catch (...)
    {
        pending.clear();
        throw;
    }
}

void text_document::replace(terminalpp::string const &text)
{
    apply({detail::text_change::replace, 0, text});
}

void text_document::clear()
{
    replace({});
}

void text_document::insert(text_index position, terminalpp::string const &text)
{
    apply({detail::text_change::insert, position, text});
}

// ==========================================================================
// APPEND
// ==========================================================================
void text_document::append(terminalpp::string const &text)
{
    insert(std::numeric_limits<text_index>::max(), text);
}

void text_document::backspace(text_index position)
{
    apply({detail::text_change::backspace, position});
}

void text_document::erase(text_index position)
{
    apply({detail::text_change::erase, position});
}

std::shared_ptr<text_document> make_text_document(
    terminalpp::string const &text, std::size_t limit)
{
    auto result = std::make_shared<default_text_document>(limit);
    result->replace(text);
    return result;
}
std::shared_ptr<text_document> make_multiline_text_document(
    terminalpp::string const &text)
{
    auto result = std::make_shared<detail::multiline_document>();
    result->replace(text);
    return result;
}
}  // namespace munin
