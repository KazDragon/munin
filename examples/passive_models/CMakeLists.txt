add_executable(passive_models main.cpp)
target_link_libraries(passive_models PRIVATE
    KazDragon::munin KazDragon::terminalpp KazDragon::consolepp
    Boost::boost Threads::Threads)
target_compile_definitions(passive_models PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:NOMINMAX>
    $<$<CXX_COMPILER_ID:MSVC>:_WIN32_WINNT=0x0A00>)

if (MUNIN_WITH_TESTS)
    add_executable(passive_models_tester content_test.cpp)
    target_link_libraries(passive_models_tester PRIVATE
        KazDragon::munin KazDragon::terminalpp GTest::gmock_main)
    target_compile_definitions(passive_models_tester PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:NOMINMAX>
        $<$<CXX_COMPILER_ID:MSVC>:_WIN32_WINNT=0x0A00>)
    add_test(passive_models_test passive_models_tester)
endif()
