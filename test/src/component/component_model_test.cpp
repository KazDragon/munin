#include <gtest/gtest.h>
#include <munin/brush.hpp>
#include <munin/button.hpp>
#include <munin/component.hpp>
#include <munin/value_model.hpp>

TEST(a_component_pointer, binds_a_model_and_preserves_the_original_pointer)
{
    auto source = munin::make_model(munin::brush_pattern{"abc"});
    std::shared_ptr<munin::component> view = munin::make_brush();
    EXPECT_EQ(view, view | munin::with_model(source));
    EXPECT_EQ(terminalpp::extent(3, 1), view->get_preferred_size());
    EXPECT_THROW(view->set_model(munin::make_model(1)), std::invalid_argument);
    EXPECT_THROW(view->set_model(nullptr), std::invalid_argument);
    source->set({"ok"});
    EXPECT_EQ(terminalpp::extent(2, 1), view->get_preferred_size());
}
TEST(a_component_without_a_model_role, rejects_a_model)
{
    std::shared_ptr<munin::component> view = munin::make_button("OK");
    EXPECT_THROW(view->set_model(munin::make_model(1)), std::invalid_argument);
}
