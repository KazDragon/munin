#include "content.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/steady_timer.hpp>
#include <munin/console_application.hpp>
#include <terminalpp/terminal.hpp>

int main()
{
    boost::asio::io_context io_context;
    auto work_guard = boost::asio::make_work_guard(io_context);
    terminalpp::behaviour behaviour;
    behaviour.supports_basic_mouse_tracking = true;
    behaviour.supports_button_event_mouse_tracking = true;
    behaviour.supports_sgr_mouse_encoding = true;
    behaviour.supports_window_title_bel = true;

    live_transcript demo;
    auto content = demo.make_content([&] {
        io_context.stop();
        work_guard.reset();
    });
    munin::console_application app{behaviour, io_context, content};

    app.terminal() << terminalpp::enable_mouse() << terminalpp::hide_cursor()
                   << terminalpp::use_alternate_screen_buffer()
                   << terminalpp::set_window_title(
                          "Live transcript and history");
    // The console posts its initial layout to this context.
    boost::asio::post(io_context, [&] {
        demo.command->set_focus();
        demo.history->get_vertical_range()->set_offset(2);
    });
    boost::asio::steady_timer timer(io_context);
    std::function<void()> schedule = [&] {
        timer.expires_after(std::chrono::seconds(2));
        timer.async_wait([&](auto error) {
            if (error) return;
            demo.append();
            schedule();
        });
    };
    schedule();
    io_context.run();
    app.terminal() << terminalpp::use_normal_screen_buffer()
                   << terminalpp::show_cursor() << terminalpp::disable_mouse();
}
