#pragma once
#include <boost/signals2/connection.hpp>

#include <functional>
#include <memory>
#include <stdexcept>
#include <utility>

namespace munin {

/// \brief Common base for passing a typed source through a component pointer.
class model_base
{
public:
    virtual ~model_base() = default;
};

//* =========================================================================
/// \brief Read-only presentation data on the host's serial UI context.
/// Custom sources install an immutable snapshot before invoking observers.
/// Deliver synchronously and honour disconnection, including during delivery.
//* =========================================================================
template <typename T>
class model : public model_base
{
public:
    using value_type = T;
    using snapshot_type = std::shared_ptr<T const>;
    using observer_type = std::function<void()>;

    //* =====================================================================
    /// \brief Retain the current value across updates or source destruction.
    //* =====================================================================
    [[nodiscard]] snapshot_type snapshot() const
    {
        auto current = do_snapshot();
        if (!current) throw std::logic_error("A model must supply a snapshot");
        return current;
    }

    //* =====================================================================
    /// \brief Subscribe to future publications without an initial callback.
    //* =====================================================================
    [[nodiscard]] boost::signals2::connection observe(
        observer_type observer) const
    {
        return do_observe(std::move(observer));
    }

protected:
    //* =====================================================================
    /// \brief Override to return a snapshot of the current value.
    //* =====================================================================
    [[nodiscard]] virtual snapshot_type do_snapshot() const = 0;

    //* =====================================================================
    /// \brief Override to subscribe to future publications.
    //* =====================================================================
    [[nodiscard]] virtual boost::signals2::connection do_observe(
        observer_type observer) const = 0;
};

}  // namespace munin
