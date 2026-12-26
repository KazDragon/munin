#pragma once
#include "munin/constant_model.hpp"
#include "munin/detail/model_binding.hpp"

#include <algorithm>
#include <vector>

namespace munin::detail {
// Keep the immutable revision represented by the current line layout.
template <class Item>
class line_content
{
    using items = std::vector<Item>;

public:
    explicit line_content(std::function<void(bool)> changed)
      : changed_(std::move(changed))
    {
    }
    void bind(std::shared_ptr<model_base const> source)
    {
        binding_.bind_without_refresh(std::move(source));
        refresh(false);
    }
    items const &get() const
    {
        return *rendered_;
    }

private:
    void refresh(bool publication)
    {
        auto next = binding_.snapshot();
        if (*next == *rendered_) return;
        bool const appended =
            publication && next->size() > rendered_->size()
            && std::equal(rendered_->begin(), rendered_->end(), next->begin());
        rendered_ = std::move(next);
        changed_(appended);
    }
    std::function<void(bool)> changed_;
    model_binding<items> binding_{
        make_constant_model(items{}), [this] { refresh(true); }};
    typename model<items>::snapshot_type rendered_ = binding_.snapshot();
};
}  // namespace munin::detail
