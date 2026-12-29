# List models

Build the `list_models` target with `MUNIN_WITH_EXAMPLES=ON`.
Click a row in either of the first two lists. Both highlight it. The third
list follows the same items with its own selection. Click Resize to switch
between three rows and one, then Quit to exit.

## Selection and replacement

Use `make_list_from_model`, `set_model` or `with_model` for the items.
Calling `set_items` detaches just that list, even for equal contents.

Each list starts with private writable selection. Use `set_selection_model`
or `with_selection_model` to share a `value_model<std::optional<int>>`.
It holds the last requested index. Read `get_selected_item_index()` for
the actual selection in a particular list.

Replacement preserves the numeric index while valid, even if the row text
changes. Removing rows past that boundary clamps selection to the last row.
Empty data clears selection. Growing the list retains the reconciled result.
These adjustments never write back to the shared model. Publishing the same
request again reapplies it to the current rows. Negative model requests
clear selection. Direct calls to `select_item` still require a valid index
or an empty optional and still signal on repeated selections.

## Checks for #11

With the Debug-PortablePostgres preset on Windows, built all Munin examples,
Hugin and Khoravel Game. All six Munin CTest entries passed, including
1,148 unit tests and the example interaction test. Hugin passed 42 tests
and Khoravel Game passed 200. A standalone installed-library consumer
checked subclassing, function addresses, empty braces and model construction.
