#include "munin/bounded_range.hpp"

#include <boost/signals2/signal.hpp>

#include <algorithm>

namespace munin {
namespace {
class local_range final : public bounded_range
{
    snapshot_type current_ = std::make_shared<range_state>();
    mutable boost::signals2::signal<void()> changed_;
    snapshot_type do_snapshot() const override
    {
        return current_;
    }
    boost::signals2::connection do_observe(
        observer_type observer) const override
    {
        return changed_.connect(std::move(observer));
    }
    void do_install(snapshot_type state) override
    {
        current_ = std::move(state);
    }
    void do_notify() override
    {
        changed_();
    }
};
}  // namespace

bool bounded_range::install(range_state state)
{
    if (state.extent < 0 || state.visible_span < 0)
        throw std::invalid_argument("Negative range size");
    state.offset = state.visible_span == 0
                     ? 0
                     : std::clamp(state.offset, 0, state.maximum_offset());
    if (*snapshot() == state) return false;
    do_install(std::make_shared<range_state const>(state));
    return true;
}

void bounded_range::set(range_state state)
{
    if (install(state)) do_notify();
}

void bounded_range::set_offset(terminalpp::coordinate_type offset)
{
    auto next = *snapshot();
    next.offset = offset;
    set(next);
}
std::shared_ptr<bounded_range> make_bounded_range(range_state initial)
{
    auto range = std::make_shared<local_range>();
    range->set(initial);
    return range;
}
}  // namespace munin
