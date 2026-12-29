# Button models

Build the `button_models` target with `MUNIN_WITH_EXAMPLES=ON` and run it
in a mouse-enabled terminal. Click either of the first two boxes or the
**Set** button. Both boxes show an X and the action becomes **Clear**.
Click **Clear** to reset both boxes or **Quit** to exit.

The two toggles share a `model<bool>`. Each activation of a bound toggle
emits `on_toggle_requested` with the proposed value. The example accepts
every request. An owner may ignore a request and the next activation will
propose the same change again. Each view emits `on_state_changed` only
when its displayed value changes. Publish from the request handler to
avoid feeding state notifications back into the model.

The action button follows a `model<terminalpp::string>`. Changing the
label leaves focus alone and never calls `on_click`. Use `set_text` to
stop following the label or `set_toggle_state` to restore automatic local
toggling. Both replacements affect only the receiving control, even when
the supplied value equals the current value.

## Verification for Munin #10

On Windows with MSVC and the Debug-PortablePostgres build, all existing
examples and the new example built. All five Munin CTest entries passed,
including 1,143 library tests and the example canvas test. All 42 Hugin
and 200 Khoravel tests passed with unchanged downstream sources.
A separate installed-library consumer compiled and ran with derived
controls, factory and setter addresses, empty braces and both new factories.
