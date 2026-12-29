# Behavioural tests

Start in `test/src/<feature>/`. Name the suite for the subject and initial state, then complete the sentence with the behaviour, as in `TEST(a_button, reports_its_visible_text_as_accessible_name)`.

Keep related cases together. Split substantial state-specific fixtures or distinct concerns such as `button_json_test.cpp` and `brush_redraw_test.cpp` when useful. Reuse helpers in `test/include/`, mocks in `test/include/mock/` and fakes in `test/include/fake/`. Register new test sources under `munin_tester` in `CMakeLists.txt`.

## Choose cases from the contract

- For a regression, reproduce the failure first when feasible. Exercise the public operation that led to it.
- For geometry, compare preferred size with placement at normal, constrained and empty sizes where valid.
- For state changes, check notifications and their payloads. Include repeat assignments when duplicate notifications matter.
- For input, cover relevant event paths and verify the action count. For introspection, check public fields and any deliberate omissions.
- For drawing, check both the intended cells and the cells that must remain untouched. Include attributes when appearance depends on focus or styling.

## Canvas pattern

See `test/src/button/button_test.cpp` for the full fixture and includes. This excerpt assumes a button sized to six by three cells with the label `" OK "` and Terminal++ literals in scope.

```cpp
terminalpp::canvas canvas(terminalpp::extent{8, 5});
fill_canvas(canvas, 'X');

munin::render_surface surface(canvas);
surface.offset_by({1, 1});
button->draw(surface);

assert_similar_canvas_block(
    {
        // clang-format off
        R"(XXXXXXXX)"_ts,
        R"(X\U256D\U2500\U2500\U2500\U2500\U256EX)"_ets,
        R"(X\U2502 OK \U2502X)"_ets,
        R"(X\U2570\U2500\U2500\U2500\U2500\U256FX)"_ets,
        R"(XXXXXXXX)"_ts,
        // clang-format on
    },
    canvas);
```

The sentinel margin detects writes outside the control. For partial redraws also leave sentinel cells inside the component but outside the requested region. For shrinking content, draw the old state first and reuse the canvas.

## Run checks

Use the project's configured build and dependencies with `MUNIN_WITH_TESTS=ON`. For a single-configuration build in `build/`, for example, run the following and adjust the binary path and filter to match the feature.

```sh
cmake --build build --target munin_tester
./build/munin_tester --gtest_filter='a_new_button.*:a_button.*'
ctest --test-dir build --output-on-failure
```

Confirm the filter selected the intended cases. CTest registers the executable as `munin_test`, so use GoogleTest filtering for individual cases.
