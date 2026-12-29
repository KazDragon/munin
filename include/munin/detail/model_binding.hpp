#pragma once
#include "munin/model.hpp"

namespace munin::detail {

//* =========================================================================
/// \brief Retain one source and disconnect before releasing it.
/// The component reads its initial value directly, without constructor signals.
//* =========================================================================
template <typename T>
class model_binding
{
public:
    using source_type = std::shared_ptr<model<T> const>;

    //* =====================================================================
    /// \brief Constructor
    //* =====================================================================
    model_binding(source_type source, std::function<void()> refresh)
      : refresh_(std::move(refresh))
    {
        install(std::move(source));
    }

    //* =====================================================================
    /// \brief Bind a new source, disconnecting the previous one.
    //* =====================================================================
    void bind(std::shared_ptr<model_base const> source)
    {
        bind_without_refresh(std::move(source));
        refresh_();
    }

    //* =====================================================================
    /// \brief Install a source so the caller can update interaction policy
    /// before performing the initial refresh.
    //* =====================================================================
    void bind_without_refresh(std::shared_ptr<model_base const> source)
    {
        auto typed =
            std::dynamic_pointer_cast<model<T> const>(std::move(source));
        if (!typed) throw std::invalid_argument("Incompatible model type");
        install(std::move(typed));
    }

    //* =====================================================================
    /// \brief Get a snapshot of the current value.
    //* =====================================================================
    [[nodiscard]] auto snapshot() const
    {
        return source_->snapshot();
    }

private:
    void install(source_type source)
    {
        if (!source) throw std::invalid_argument("Cannot bind a null model");
        // Subscribe first so a throwing source leaves the old binding intact.
        auto next = source->observe(refresh_);
        connection_.disconnect();
        source_ = std::move(source);
        connection_ = std::move(next);
    }

    std::function<void()> refresh_;
    source_type source_;
    boost::signals2::scoped_connection connection_;
};
}  // namespace munin::detail
