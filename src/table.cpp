#include "munin/table.hpp"
namespace munin {
table::table(std::string first, std::string second)
  : rows_({std::move(first), std::move(second)}, [this](bool appended) {
        refresh_content(appended);
    })
{
}
void table::set_rows(std::vector<row> rows)
{
    set_model(make_constant_model(std::move(rows)));
}
void table::do_set_model(std::shared_ptr<model_base const> source)
{
    rows_.bind(std::move(source));
}
std::shared_ptr<table> make_table_from_model(
    std::string first,
    std::string second,
    std::shared_ptr<model<std::vector<table::row>> const> source)
{
    return std::make_shared<table>(std::move(first), std::move(second))
         | with_model(std::move(source));
}

void table::layout_lines(std::size_t width)
{
    rows_.layout(width, lines_, header_);
}
}  // namespace munin
