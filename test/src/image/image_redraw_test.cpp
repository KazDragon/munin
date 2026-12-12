#include "redraw.hpp"

#include <gmock/gmock.h>
#include <munin/image.hpp>
#include <terminalpp/canvas.hpp>

#include <utility>

using namespace terminalpp::literals;  // NOLINT

class an_image_to_be_redrawn : public testing::Test
{
protected:
    an_image_to_be_redrawn() : an_image_to_be_redrawn("")
    {
    }

    template <class T>
    explicit an_image_to_be_redrawn(T &&t) : image_(std::forward<T>(t))
    {
        image_.set_size({6, 4});

        image_.on_preferred_size_changed.connect([this] {
            ++preferred_size_changed_called_;
            preferred_size_ = image_.get_preferred_size();
        });

        image_.on_redraw.connect(append_regions_to_container(redraw_regions_));
    }

    munin::image image_;

    int preferred_size_changed_called_ = 0;
    terminalpp::extent preferred_size_;

    std::vector<terminalpp::rectangle> redraw_regions_;
};

TEST_F(an_image_to_be_redrawn, redraws_entire_image_when_setting_fill)
{
    image_.set_fill('?');

    ASSERT_EQ(0, preferred_size_changed_called_);
    ASSERT_EQ(1U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({0, 0}, {6, 4}), redraw_regions_[0]);
}

class an_image_with_empty_content : public an_image_to_be_redrawn
{
};

TEST_F(
    an_image_with_empty_content, redraws_nothing_when_setting_content_to_empty)
{
    image_.set_content();

    ASSERT_EQ(0, preferred_size_changed_called_);
    ASSERT_TRUE(redraw_regions_.empty());
}

TEST_F(
    an_image_with_empty_content,
    redraws_new_image_area_when_setting_content_to_single_line)
{
    image_.set_content("test"_ts);

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(4, 1), preferred_size_);

    ASSERT_EQ(1U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 1}), redraw_regions_[0]);
}

TEST_F(
    an_image_with_empty_content,
    redraws_new_image_area_when_setting_content_to_multi_line)
{
    std::vector<terminalpp::string> const content = {"test", "test"};

    image_.set_content(content);

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(4, 2), preferred_size_);

    ASSERT_EQ(1U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 2}), redraw_regions_[0]);
}

class an_image_with_single_line_content : public an_image_to_be_redrawn
{
protected:
    an_image_with_single_line_content() : an_image_to_be_redrawn("test")
    {
    }
};

TEST_F(
    an_image_with_single_line_content,
    redraws_old_image_area_when_setting_content_to_empty)
{
    image_.set_content();

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(0, 0), preferred_size_);

    ASSERT_EQ(1U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 1}), redraw_regions_[0]);
}

TEST_F(
    an_image_with_single_line_content,
    redraws_old_and_new_image_area_when_setting_content_to_larger_content)
{
    image_.set_content("xtestx");

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(6, 1), preferred_size_);

    ASSERT_EQ(2U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 1}), redraw_regions_[0]);
    ASSERT_EQ(terminalpp::rectangle({0, 1}, {6, 1}), redraw_regions_[1]);
}

TEST_F(
    an_image_with_single_line_content,
    redraws_old_area_and_new_area_when_setting_content_to_multi_line_content)
{
    std::vector<terminalpp::string> content = {"test", "test"};

    image_.set_content(content);

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(4, 2), preferred_size_);

    ASSERT_EQ(2U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 1}), redraw_regions_[0]);
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 2}), redraw_regions_[1]);
}

class an_image_with_multi_line_content : public an_image_to_be_redrawn
{
protected:
    an_image_with_multi_line_content()
      : an_image_to_be_redrawn(std::vector<terminalpp::string>{"test", "test"})
    {
    }
};

TEST_F(
    an_image_with_multi_line_content,
    redraws_old_area_when_setting_content_empty)
{
    image_.set_content();

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(0, 0), preferred_size_);

    ASSERT_EQ(1U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 2}), redraw_regions_[0]);
}

TEST_F(
    an_image_with_multi_line_content,
    redraws_old_and_new_area_when_setting_content_to_single_line)
{
    image_.set_content("test");

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(4, 1), preferred_size_);

    ASSERT_EQ(2U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 2}), redraw_regions_[0]);
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 1}), redraw_regions_[1]);
}

TEST_F(
    an_image_with_multi_line_content,
    redraws_old_and_new_area_when_setting_content_to_multi_line)
{
    std::vector<terminalpp::string> content{"xtestx", "xtestx"};
    image_.set_content(content);

    ASSERT_EQ(1, preferred_size_changed_called_);
    ASSERT_EQ(terminalpp::extent(6, 2), preferred_size_);

    ASSERT_EQ(2U, redraw_regions_.size());
    ASSERT_EQ(terminalpp::rectangle({1, 1}, {4, 2}), redraw_regions_[0]);
    ASSERT_EQ(terminalpp::rectangle({0, 1}, {6, 2}), redraw_regions_[1]);
}

TEST_F(
    an_image_with_single_line_content,
    replacing_text_of_equal_width_repaints_without_relayout)
{
    image_.set_content("next"_ts);
    EXPECT_EQ(0, preferred_size_changed_called_);
    EXPECT_FALSE(redraw_regions_.empty());
}

TEST_F(
    an_image_with_single_line_content,
    clearing_an_unallocated_image_still_releases_preferred_space)
{
    image_.set_size({0, 0});
    image_.set_content();
    EXPECT_EQ(1, preferred_size_changed_called_);
    EXPECT_EQ(terminalpp::extent(0, 0), preferred_size_);
    EXPECT_TRUE(redraw_regions_.empty());
}

TEST(an_image, a_fixed_preferred_size_is_independent_of_visible_content)
{
    class fixed_image final : public munin::image
    {
        terminalpp::extent do_get_preferred_size() const override
        {
            return {12, 3};
        }
    };
    fixed_image image;
    image.set_size({6, 1});
    int changes = 0;
    image.on_preferred_size_changed.connect([&] { ++changes; });
    image.set_content("wide"_ts);
    image.set_content("x"_ts);
    image.set_content();
    EXPECT_EQ(0, changes);
}
