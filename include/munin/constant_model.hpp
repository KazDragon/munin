#pragma once
#include "munin/model.hpp"

namespace munin {

//* =========================================================================
/// \brief An immutable source with no active subscriptions.
//* =========================================================================
template <typename T>
class constant_model final : public model<T>
{
public:
    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    explicit constant_model(T value)
      : current_(std::make_shared<T const>(std::move(value)))
    {
    }

private:
    std::shared_ptr<T const> do_snapshot() const override
    {
        return current_;
    }

    boost::signals2::connection do_observe(
        typename model<T>::observer_type) const override
    {
        return {};
    }

    std::shared_ptr<T const> current_;
};

//* =========================================================================
/// \brief Own a single constant presentation value.
//* =========================================================================
template <typename T>
[[nodiscard]] std::shared_ptr<constant_model<T>> make_constant_model(T value)
{
    return std::make_shared<constant_model<T>>(std::move(value));
}
}  // namespace munin
