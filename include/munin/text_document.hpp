#pragma once
#include "munin/export.hpp"
#include "munin/model.hpp"

#include <terminalpp/string.hpp>

#include <concepts>
#include <cstdint>

namespace munin {
namespace detail {
struct text_change;
template <class Layout>
struct editor_view;
}  // namespace detail
//* =========================================================================
/// \brief Retained elements and number of discarded elements still to undo.
//* =========================================================================
struct text_state
{
    terminalpp::string content_;
    std::size_t excess_ = 0;
};

//* =========================================================================
/// \brief Writable text shared independently of editor carets.
/// Operations run on the host UI context. Nested writes wait for all
/// observers of the current snapshot before applying to the latest state.
//* =========================================================================
class MUNIN_EXPORT text_document : public model<text_state>
{
public:
    using text_index = std::int32_t;
    ~text_document() override;
    /// True for a document accepting explicit line breaks.
    [[nodiscard]] bool multiline() const;
    /// Zero denotes unbounded input.
    [[nodiscard]] std::size_t limit() const;
    /// Replace the entire value, recomputing excess even for an equal prefix.
    void replace(terminalpp::string const &text);
    /// Empty every bound view without disconnecting any of them.
    void clear();
    /// Insert at the end when this operation reaches the front of the queue.
    void append(terminalpp::string const &text);
    /// Insert elements according to the document's input rules at a position
    /// clamped to the retained text.
    void insert(text_index position, terminalpp::string const &text);
    /// Undo one excess element, otherwise remove the preceding element.
    void backspace(text_index position);
    /// Erase at the caret unless overflowing or at the end.
    void erase(text_index position);

protected:
    explicit text_document(std::size_t limit, bool multiline = false);
    /// Install the new snapshot before synchronously notifying observers once.
    virtual void do_publish(text_state next) = 0;

private:
    friend class line_edit;
    template <class Layout>
    friend struct detail::editor_view;
    bool commit(detail::text_change &change);
    void apply(detail::text_change change);
    [[nodiscard]] detail::text_change const *current_change() const;
    struct impl;
    std::unique_ptr<impl> pimpl_;
};
MUNIN_EXPORT std::shared_ptr<text_document> make_text_document(
    terminalpp::string const &text = {}, std::size_t limit = 0);
/// Unbounded styled text including explicit line breaks.
MUNIN_EXPORT std::shared_ptr<text_document> make_multiline_text_document(
    terminalpp::string const &text = {});
class edit;
class text_area;
/// Bind a writable document while preserving the concrete editor type.
struct with_text_document
{
    template <typename Editor>
        requires(
            std::derived_from<Editor, edit>
            || std::derived_from<Editor, text_area>)
    friend std::shared_ptr<Editor> operator|(
        std::shared_ptr<Editor> const &field, with_text_document const &binding)
    {
        field->set_text_document(binding.document_);
        return field;
    }
    std::shared_ptr<text_document> document_;
};
}  // namespace munin
