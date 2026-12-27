# Live transcript

Build and run the live_transcript target. Reports arrive every two seconds.
Type a draft in the command line while the left pane follows the latest
report. Up and Down scroll the right pane. Return to the bottom to follow
new reports. Insert adds a line before the history. Clear empties both views.
Resize the terminal to rewrap each pane independently.

Use make_transcript_pane with a separate text_area for each view of one
make_multiline_text_document. Document edits preserve a history reader's
logical position. Replacement resets history to the beginning. Following
survives both replacement and clear. A raw set_text detaches just one area.

The built-in multiline document stores styled cells in a deque. Appends
update only the affected rows. Interior edits can move cells and adjust
subsequent row indexes. Explicit snapshot() materialises immutable contiguous
text once per revision. get_text() returns a copy. Custom sources without
incremental updates refresh from a complete snapshot.
