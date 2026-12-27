#include <gtest/gtest.h>
#include <munin/bounded_range.hpp>
TEST(a_bounded_range, publishes_only_effective_clamped_changes)
{
    auto range = munin::make_bounded_range();
    EXPECT_EQ(*range->snapshot(), munin::range_state{});
    int count = 0;
    auto connection = range->observe([&] {
        ++count;
        EXPECT_LE(
            range->snapshot()->offset, range->snapshot()->maximum_offset());
    });
    range->set({7, 4, 10});
    auto end = range->snapshot();
    EXPECT_EQ(end->offset, 6);
    range->set_offset(6);
    EXPECT_EQ(count, 1);
    range->set({6, 4, 6});
    EXPECT_EQ(range->snapshot()->offset, 2);
    EXPECT_EQ(count, 2);
    range->set_offset(-1);
    EXPECT_EQ(range->snapshot()->offset, 0);
    range->set({7, 0, 10});
    EXPECT_EQ(range->snapshot()->offset, 0);
    EXPECT_EQ(range->snapshot()->maximum_offset(), 10);
    range->set({5, 12, 10});
    EXPECT_EQ(range->snapshot()->maximum_offset(), 0);
    EXPECT_EQ(end->offset, 6);
    EXPECT_THROW(range->set({0, 2, -1}), std::invalid_argument);
    EXPECT_THROW(range->set({0, -2, 1}), std::invalid_argument);
}

TEST(a_bounded_range, growing_content_preserves_the_reading_position)
{
    auto range = munin::make_bounded_range({6, 4, 10});
    range->set({range->snapshot()->offset, 4, 20});
    EXPECT_EQ(range->snapshot()->offset, 6);
    range->set({6, 4, 4});
    EXPECT_EQ(range->snapshot()->offset, 0);
}
