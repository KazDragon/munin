#pragma once
#include "munin/detail/document_layout.hpp"
#include "munin/detail/line_content.hpp"

#include <utility>
namespace munin::detail {
// Read-only documents retain a published revision. Each caller supplies
// its own layout storage, including the compatibility reader's lines.
class paragraph_document final : public line_content<std::string>
{
public:
    using line_content::line_content;
    void layout(std::size_t width, std::vector<line> &lines) const;
};

using table_row = std::pair<std::string, std::string>;
class table_document final : public line_content<table_row>
{
public:
    table_document(table_row headings, std::function<void(bool)> changed)
      : line_content(std::move(changed)), headings_(std::move(headings))
    {
    }
    void layout(
        std::size_t width,
        std::vector<line> &lines,
        terminalpp::string &heading) const;

private:
    table_row headings_;
};
}  // namespace munin::detail
