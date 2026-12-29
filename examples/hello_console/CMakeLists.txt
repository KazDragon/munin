project(HELLO_CONSOLE)

cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
cmake_policy(VERSION 3.13)

if (NOT TARGET KazDragon::terminalpp)
    find_package(terminalpp 4.0.0 REQUIRED)
endif()

if (NOT TARGET KazDragon::munin)
    find_package(munin 0.7.1 REQUIRED)
endif()

if (NOT TARGET KazDragon::consolepp)
    find_package(consolepp 0.1.1 REQUIRED)
endif()

find_package(Boost REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(Threads REQUIRED)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set (HELLO_CONSOLE_PUBLIC_SOURCE_FILES
    src/hello_console.cpp
)

set (HELLO_CONSOLE_PUBLIC_HEADER_FILES
)

add_executable(hello_console
    ${HELLO_CONSOLE_PUBLIC_HEADER_FILES}
    ${HELLO_CONSOLE_PUBLIC_SOURCE_FILES}
)

target_include_directories(hello_console
    PRIVATE 
        include
)

target_compile_definitions(hello_console
    PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:NOMINMAX>
        $<$<CXX_COMPILER_ID:MSVC>:_WIN32_WINNT=0x0A00>
)

target_link_libraries(hello_console
    PRIVATE
        KazDragon::terminalpp
        KazDragon::munin
        KazDragon::consolepp
        Boost::boost
        Threads::Threads
)
