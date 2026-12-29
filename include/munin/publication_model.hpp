#pragma once
#include "munin/model.hpp"

#include <boost/signals2/signal.hpp>

#include <algorithm>
#include <type_traits>
#include <vector>

namespace munin {

namespace detail {

template <typename T>
class publication_value : public model<T>
{
public:
    explicit publication_value(T initial)
      : current_(std::make_shared<T const>(std::move(initial)))
    {
    }

protected:
    std::shared_ptr<T const> current_;
    mutable boost::signals2::signal<void()> changed_;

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
};

struct projection_equal
{
    template <typename U>
    bool operator()(U const &left, U const &right) const
    {
        if constexpr (requires { static_cast<bool>(left == right); })
            return static_cast<bool>(left == right);
        else
            return false;
    }
};

}  // namespace detail

//* =========================================================================
/// \brief Publishes related presentation values from a single snapshot.
///
/// \par
/// Use a publication_model when several views must agree on the same
/// application state. Each call to set() installs the new root snapshot and
/// all changed derived snapshots before notifying the first observer.
///
/// \par
/// For example, derive a room title and a roster from the same list of
/// occupants. When the title changes, its observers can already read the
/// updated roster.
/// \code
/// struct room_data
/// {
///     std::string name;
///     std::vector<terminalpp::string> occupants;
/// };
///
/// auto room = munin::make_publication_model(room_data{"Hall", {"Alice",
/// "Bob"}}); auto title = munin::derive(room, [](room_data const &data) {
///     auto count = std::to_string(data.occupants.size());
///     return terminalpp::string(data.name + " (" + count + ")");
/// });
/// auto roster = munin::derive(room, &room_data::occupants);
/// auto frame = munin::make_titled_frame_from_model(title);
/// auto list = munin::make_list_from_model(roster);
///
/// room->set({"Hall", {"Alice"}}); // "Hall (1)" and a single row for Alice.
/// \endcode
///
/// \par
/// Use on a serial UI context. Projections and comparisons must be pure.
/// Observers may refresh presentation, but must not write back during set().
//* =========================================================================
template <typename T>
class publication_model final : public detail::publication_value<T>
{
    struct projection
    {
        virtual ~projection() = default;
        virtual std::function<void()> prepare(T const &next) = 0;
        virtual void notify() const = 0;
    };

    template <typename F, typename Equal, typename U>
    class derived_value final : public detail::publication_value<U>,
                                public projection
    {
    public:
        derived_value(
            std::shared_ptr<publication_model> root, F project, Equal equal)
          : detail::publication_value<U>(
                std::invoke(project, *root->snapshot())),
            root_(std::move(root)),
            project_(std::move(project)),
            equal_(std::move(equal))
        {
        }

    private:
        std::function<void()> prepare(T const &next) override
        {
            auto &&candidate = std::invoke(project_, next);
            if (std::invoke(equal_, *this->current_, std::as_const(candidate)))
                return {};
            auto snapshot = std::make_shared<U const>(
                std::forward<decltype(candidate)>(candidate));
            return [this, snapshot = std::move(snapshot)] {
                this->current_ = snapshot;
            };
        }
        void notify() const override
        {
            this->changed_();
        }

        std::shared_ptr<publication_model> root_;
        F project_;
        Equal equal_;
    };

public:
    explicit publication_model(T initial)
      : detail::publication_value<T>(std::move(initial))
    {
    }

    //* =====================================================================
    /// \brief Publish every root assignment, then changed projections in
    /// registration order. Preparation failure leaves the old revision visible.
    /// Observer exceptions propagate with the new revision installed.
    //* =====================================================================
    void set(T next)
    {
        auto snapshot = std::make_shared<T const>(std::move(next));
        // Keep candidates local so a failed preparation releases them all.
        struct change
        {
            std::shared_ptr<projection> target;
            std::function<void()> install;
        };
        std::vector<change> changed;
        std::erase_if(
            projections_, [](auto const &entry) { return entry.expired(); });
        for (auto const &entry : projections_)
        {
            auto value = entry.lock();
            if (auto install = value->prepare(*snapshot))
                changed.push_back({std::move(value), std::move(install)});
        }
        this->current_ = std::move(snapshot);
        for (auto const &value : changed) value.install();
        this->changed_();
        for (auto const &value : changed) value.target->notify();
    }

private:
    template <typename Root, typename F, typename Equal>
    friend auto derive(std::shared_ptr<publication_model<Root>>, F, Equal);

    std::vector<std::weak_ptr<projection>> projections_;
};

//* =========================================================================
/// \brief Create a writable root for coherent presentation updates.
//* =========================================================================
template <typename T>
[[nodiscard]] auto make_publication_model(T initial)
{
    return std::make_shared<publication_model<T>>(std::move(initial));
}

//* =========================================================================
/// \brief Immediately project a non-null root into a read-only model.
/// The result retains its root. Equivalent values retain their snapshot.
/// By default compare with == when available, otherwise notify every time.
//* =========================================================================
template <typename T, typename F, typename Equal = detail::projection_equal>
[[nodiscard]] auto derive(
    std::shared_ptr<publication_model<T>> root, F project, Equal equal = {})
{
    if (!root)
        throw std::invalid_argument("Cannot derive from a null publication");
    using result = std::remove_cvref_t<std::invoke_result_t<F &, T const &>>;
    using derived =
        typename publication_model<T>::template derived_value<F, Equal, result>;
    auto value =
        std::make_shared<derived>(root, std::move(project), std::move(equal));
    root->projections_.push_back(value);
    return std::shared_ptr<model<result> const>(std::move(value));
}

}  // namespace munin
