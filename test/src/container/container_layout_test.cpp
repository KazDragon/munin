#include "container_test.hpp"
#include "mock/layout.hpp"

using testing::_;
using testing::InSequence;
using testing::Return;

TEST(
    a_container_with_no_elements,
    does_not_lay_the_container_out_when_a_component_is_added)
{
    auto layout = make_mock_layout();

    munin::container container;

    EXPECT_CALL(*layout, do_layout(_, _, _));
    container.set_layout(std::move(layout));
}

TEST(
    a_container_with_elements, lays_the_container_out_when_a_component_is_added)
{
    auto layout = make_mock_layout();
    auto component = std::make_shared<mock_component>();

    munin::container container;
    container.add_component(component);

    EXPECT_CALL(*layout, do_layout(_, _, _));
    container.set_layout(std::move(layout));
}

TEST_F(a_container, lays_out_the_container_when_a_component_is_added)
{
    auto layout = make_mock_layout();
    auto hint = std::string{"hint"};
    auto component = std::make_shared<mock_component>();
    auto size = terminalpp::extent{80, 24};

    EXPECT_CALL(*layout, do_layout(_, _, _)).Times(2);

    container_.set_size(size);
    container_.set_layout(std::move(layout));
    container_.add_component(component, hint);
}

TEST_F(a_container, reports_a_preferred_size_change_when_a_component_is_added)
{
    auto component = std::make_shared<mock_component>();

    container_.add_component(component);
    ASSERT_EQ(1, preferred_size_changed_count_);
}

TEST_F(a_container, lays_out_the_container_when_a_component_is_removed)
{
    auto layout = make_mock_layout();
    auto component = std::make_shared<mock_component>();

    container_.add_component(component);

    EXPECT_CALL(*layout, do_layout(_, _, _)).Times(2);

    container_.set_layout(std::move(layout));

    container_.remove_component(component);
}

TEST_F(a_container, lays_out_the_container_when_its_size_is_changed)
{
    auto layout = make_mock_layout();

    EXPECT_CALL(*layout, do_layout(_, _, _)).Times(2);

    container_.set_layout(std::move(layout));
    container_.set_size({1, 1});
}

TEST_F(a_container, has_the_preferred_size_of_its_layout)
{
    auto layout = make_mock_layout();
    auto hint = std::string{"preferred hint"};
    auto component = std::make_shared<mock_component>();

    auto const expected_result = terminalpp::extent{42, 69};

    {
        InSequence s1;
        EXPECT_CALL(*layout, do_layout(_, _, _));
        EXPECT_CALL(*layout, do_get_preferred_size(_, _))
            .WillOnce(Return(expected_result));
    }

    container_.add_component(component, hint);
    container_.set_layout(std::move(layout));

    ASSERT_EQ(expected_result, container_.get_preferred_size());
}

TEST_F(
    a_container,
    relays_preferred_size_changes_after_laying_out_attached_children)
{
    auto layout = make_mock_layout();
    auto child = std::make_shared<mock_component>();
    auto &policy = *layout;
    EXPECT_CALL(policy, do_layout(_, _, _)).Times(2);
    container_.set_layout(std::move(layout));
    container_.add_component(child);
    reset_counters();
    EXPECT_CALL(policy, do_layout(_, _, _)).Times(1);
    child->on_preferred_size_changed();
    EXPECT_EQ(1, preferred_size_changed_count_);
    testing::Mock::VerifyAndClearExpectations(&policy);
    EXPECT_CALL(policy, do_layout(_, _, _)).Times(1);
    container_.remove_component(child);
    reset_counters();
    child->on_preferred_size_changed();
    EXPECT_EQ(0, preferred_size_changed_count_);
}
TEST_F(a_container, preferred_size_change_during_layout_does_not_reenter_layout)
{
    auto child = std::make_shared<mock_component>();
    container_.add_component(child);
    auto layout = make_mock_layout();
    EXPECT_CALL(*layout, do_layout(_, _, _))
        .WillOnce([&](auto const &, auto const &, auto const &) {
            child->on_preferred_size_changed();
        });
    container_.set_layout(std::move(layout));
}
