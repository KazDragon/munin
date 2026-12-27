#include <gtest/gtest.h>
#include <munin/text_document.hpp>
TEST(
    a_text_document,
    publishes_only_effective_edits_and_counts_each_excess_element)
{
    auto doc = munin::make_text_document("ad", 4);
    auto original = doc->snapshot();
    int changes = 0;
    auto connection = doc->observe([&] { ++changes; });
    doc->insert(1, "\nbc");
    EXPECT_EQ("abcd", terminalpp::to_string(doc->snapshot()->content_));
    EXPECT_EQ(0U, doc->snapshot()->excess_);
    doc->insert(4, "XY");
    EXPECT_EQ(2U, doc->snapshot()->excess_);
    doc->erase(0);
    doc->backspace(0);
    EXPECT_EQ(1U, doc->snapshot()->excess_);
    doc->replace("abcd");
    EXPECT_EQ(0U, doc->snapshot()->excess_);
    doc->replace("abcd");
    doc->insert(1, "\n");
    doc->erase(4);
    doc->backspace(0);
    EXPECT_EQ(4, changes);
    doc->erase(1);
    doc->backspace(2);
    EXPECT_EQ("ad", terminalpp::to_string(doc->snapshot()->content_));
    doc->clear();
    doc->clear();
    EXPECT_EQ(7, changes);
    EXPECT_EQ("ad", terminalpp::to_string(original->content_));
}
TEST(a_text_document, serialises_nested_edits_against_committed_state)
{
    auto doc = munin::make_text_document();
    std::vector<std::string> seen;
    auto first = doc->observe([&] {
        if (doc->snapshot()->content_.size() == 1)
        {
            doc->insert(1, "b");
            doc->insert(2, "c");
        }
    });
    auto second = doc->observe([&] {
        seen.push_back(terminalpp::to_string(doc->snapshot()->content_));
    });
    doc->replace("a");
    EXPECT_EQ((std::vector<std::string>{"a", "ab", "abc"}), seen);
}
TEST(a_text_document, clamps_positions_and_bounds_initial_text)
{
    auto doc = munin::make_text_document("long", 3);
    EXPECT_EQ(3U, doc->limit());
    EXPECT_EQ(1U, doc->snapshot()->excess_);
    doc->clear();
    doc->insert(99, "x");
    doc->insert(-1, "y");
    EXPECT_EQ("yx", terminalpp::to_string(doc->snapshot()->content_));
}
TEST(a_text_document, discards_pending_operations_when_an_observer_throws)
{
    auto doc = munin::make_text_document();
    auto connection = doc->observe([&] {
        doc->clear();
        throw std::runtime_error("observer failure");
    });
    EXPECT_THROW(doc->replace("a"), std::runtime_error);
    connection.disconnect();
    doc->insert(1, "b");
    EXPECT_EQ("ab", terminalpp::to_string(doc->snapshot()->content_));
}
TEST(
    a_multiline_document,
    queues_appends_at_the_latest_end_and_retains_snapshots)
{
    auto doc = munin::make_multiline_text_document("a");
    auto first = doc->snapshot();
    int calls = 0;
    auto connection = doc->observe([&] {
        if (++calls == 1)
        {
            doc->append("c");
            doc->append("d");
            EXPECT_EQ("ab", terminalpp::to_string(doc->snapshot()->content_));
        }
    });
    doc->append("");
    doc->append("b");
    EXPECT_EQ(3, calls);
    EXPECT_EQ("abcd", terminalpp::to_string(doc->snapshot()->content_));
    EXPECT_EQ("a", terminalpp::to_string(first->content_));
}
