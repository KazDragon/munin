add_executable(brush_model main.cpp)
target_link_libraries(brush_model PRIVATE
    KazDragon::munin KazDragon::terminalpp KazDragon::consolepp
    Boost::boost Threads::Threads)
target_compile_definitions(brush_model PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:NOMINMAX>
    $<$<CXX_COMPILER_ID:MSVC>:_WIN32_WINNT=0x0A00>)

if (MUNIN_WITH_TESTS)
    add_executable(brush_model_tester content_test.cpp)
    target_link_libraries(brush_model_tester PRIVATE
        KazDragon::munin KazDragon::terminalpp GTest::gmock_main)
    target_compile_definitions(brush_model_tester PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:NOMINMAX>
        $<$<CXX_COMPILER_ID:MSVC>:_WIN32_WINNT=0x0A00>)
    add_test(brush_model_test brush_model_tester)
endif()
