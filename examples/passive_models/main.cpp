#include "content.hpp"

#include <boost/asio/io_context_strand.hpp>
#include <munin/background_animator.hpp>
#include <munin/console_application.hpp>
#include <terminalpp/terminal.hpp>

int main()
{
    boost::asio::io_context io_context;
    boost::asio::io_context::strand strand(io_context);
    munin::background_animator animator(strand);
    auto work_guard = boost::asio::make_work_guard(io_context);
    terminalpp::behaviour behaviour;
    behaviour.supports_basic_mouse_tracking = true;
    behaviour.supports_window_title_bel = true;

    munin::console_application app{
        behaviour, io_context, make_content(animator, [&] {
            io_context.stop();
            work_guard.reset();
        })};

    app.terminal() << terminalpp::enable_mouse() << terminalpp::hide_cursor()
                   << terminalpp::use_alternate_screen_buffer()
                   << terminalpp::set_window_title("Passive Models");
    io_context.run();
    app.terminal() << terminalpp::use_normal_screen_buffer()
                   << terminalpp::show_cursor() << terminalpp::disable_mouse();
}
