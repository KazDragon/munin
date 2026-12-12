#include "mock/component.hpp"

#include <gtest/gtest.h>
#include <munin/padding_layout.hpp>
using terminalpp::extent;
using testing::Return;

TEST(padding_layout_test, empty_layout_needs_no_space)
{
    auto layout = munin::make_padding_layout({3, 2});
    EXPECT_EQ(extent{}, layout->get_preferred_size({}, {}));
    (*layout)({}, {}, {10, 8});
}

TEST(padding_layout_test, reports_normalised_margins)
{
    munin::padding_layout layout({-2, 3});
    auto json = layout.to_json();
    EXPECT_EQ("padding_layout", json["type"]);
    EXPECT_EQ(0, json["horizontal"]);
    EXPECT_EQ(3, json["vertical"]);
}

TEST(padding_layout_test, adds_both_margins_to_first_child_only)
{
    auto child = std::make_shared<mock_component>();
    auto other = std::make_shared<testing::StrictMock<mock_component>>();
    EXPECT_CALL(*child, do_get_preferred_size())
        .WillRepeatedly(Return(extent{6, 4}));
    auto layout = munin::make_padding_layout({3, 2});
    EXPECT_EQ((extent{12, 8}), layout->get_preferred_size({child, other}, {}));
    EXPECT_CALL(*child, do_set_position(terminalpp::point{3, 2}));
    EXPECT_CALL(*child, do_set_size(extent{6, 4}));
    (*layout)({child, other}, {}, {12, 8});
}

struct padding_case
{
    extent margin;
    extent available;
    terminalpp::point position;
    extent size;
};
class padding_placement : public testing::TestWithParam<padding_case>
{
};
TEST_P(padding_placement, collapses_each_axis_before_clipping)
{
    auto const &data = GetParam();
    auto child = std::make_shared<mock_component>();
    EXPECT_CALL(*child, do_get_preferred_size())
        .WillRepeatedly(Return(extent{6, 4}));
    EXPECT_CALL(*child, do_set_position(data.position));
    EXPECT_CALL(*child, do_set_size(data.size));
    auto layout = munin::make_padding_layout(data.margin);
    (*layout)({child}, {}, data.available);
}
INSTANTIATE_TEST_SUITE_P(
    boundaries,
    padding_placement,
    testing::Values(
        padding_case{
            {3,  2 },
            {16, 12},
            {3,  2 },
            {10, 8 }
},
        padding_case{{3, 2}, {12, 8}, {3, 2}, {6, 4}},
        padding_case{{3, 2}, {11, 7}, {2, 1}, {7, 5}},
        padding_case{{3, 2}, {8, 6}, {1, 1}, {6, 4}},
        padding_case{{3, 2}, {7, 5}, {0, 0}, {7, 5}},
        padding_case{{3, 2}, {6, 4}, {0, 0}, {6, 4}},
        padding_case{{3, 2}, {5, 8}, {0, 2}, {5, 4}},
        padding_case{{3, 2}, {12, 3}, {3, 0}, {6, 3}},
        padding_case{{3, 2}, {0, 0}, {0, 0}, {0, 0}},
        padding_case{{0, 0}, {12, 8}, {0, 0}, {12, 8}},
        padding_case{{-1, 2}, {12, 8}, {0, 2}, {12, 4}},
        padding_case{{3, -1}, {12, 8}, {3, 0}, {6, 8}}));
