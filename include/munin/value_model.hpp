#pragma once
#include "munin/model.hpp"

#include <boost/signals2/signal.hpp>

#include <deque>

namespace munin {

//* =========================================================================
/// \brief Mutable presentation data with serial, synchronous publication.
//* =========================================================================
template <typename T>
class value_model final : public model<T>
{
public:
    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    explicit value_model(T initial)
      : current_(std::make_shared<T const>(std::move(initial)))
    {
    }

    //* =====================================================================
    /// \brief Publish every assignment, even equal or non-comparable values.
    /// Nested writes wait for all observers of the current value to finish.
    /// An observer exception cancels pending writes and propagates to the
    /// caller.
    //* =====================================================================
    void set(T next)
    {
        pending_.push_back(std::make_shared<T const>(std::move(next)));
        if (pending_.size() > 1) return;
        try
        {
            while (!pending_.empty())
            {
                current_ = std::move(pending_.front());
                changed_();
                pending_.pop_front();
            }
        }
        catch (...)
        {
            pending_.clear();
            throw;
        }
    }

private:
    std::shared_ptr<T const> do_snapshot() const override
    {
        return current_;
    }

    boost::signals2::connection do_observe(
        typename model<T>::observer_type observer) const override
    {
        return changed_.connect(std::move(observer));
    }

    std::shared_ptr<T const> current_;
    std::deque<std::shared_ptr<T const>> pending_;
    mutable boost::signals2::signal<void()> changed_;
};

//* =========================================================================
/// \brief Create a writable source shareable through the read-only interface.
//* =========================================================================
template <typename T>
[[nodiscard]] std::shared_ptr<value_model<T>> make_model(T initial)
{
    return std::make_shared<value_model<T>>(std::move(initial));
}

}  // namespace munin
