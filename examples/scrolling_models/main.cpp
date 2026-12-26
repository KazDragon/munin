#include "content.hpp"

#include <boost/asio/io_context.hpp>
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

    readers demo;
    auto content = demo.make_content([&] {
        io_context.stop();
        work_guard.reset();
    });
    munin::console_application app{behaviour, io_context, content};

    app.terminal() << terminalpp::enable_mouse() << terminalpp::hide_cursor()
                   << terminalpp::use_alternate_screen_buffer()
                   << terminalpp::set_window_title("Shared paragraphs");
    io_context.run();
    app.terminal() << terminalpp::use_normal_screen_buffer()
                   << terminalpp::show_cursor() << terminalpp::disable_mouse();
}
