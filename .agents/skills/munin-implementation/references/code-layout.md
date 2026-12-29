# Code layout

Paths below are relative to the repository root. Compare `include/munin/grid_layout.hpp` with `src/grid_layout.cpp` for the overall rhythm.

## Place the code

- Give a public concept a snake_case header under `include/munin/` and out-of-line definitions in the matching `src/*.cpp`. Keep template definitions visible where needed.
- Keep file-local helpers and private collaborators in an anonymous namespace inside `namespace munin`. Shared internal helpers can live in `include/munin/detail/`.
- Add new files to the corresponding explicit lists in `CMakeLists.txt`, following local order. Tests live under `test/src/<feature>/`.
- Start headers with `#pragma once` immediately followed by includes. In a source file put its own header first, then other quoted Munin headers, external headers and standard headers. Let clang-format regroup them. Tests include public headers as `<munin/...>` and local helpers with quotes.

## Match the page

Use snake_case for types, functions, parameters and locals. Append an underscore to data members, including public aggregate fields. Use PascalCase for template type parameters. Mark public classes and exported free functions with `MUNIN_EXPORT` following their neighbours.

Copy separator widths from a declaration at the same indentation. Use Doxygen briefs between `//*` rules for classes, operations and factories. Describe the contract and the public operation that invokes a hook. Keep public, protected and private sections in that order where applicable.

```cpp
namespace munin {

//* =========================================================================
/// \brief Creates a new button
//* =========================================================================
MUNIN_EXPORT
std::shared_ptr<button> make_button(terminalpp::string const &text);

}  // namespace munin
```

Group definitions in declaration order where practical. Separate them with a blank line and a three-line heading. Use the uppercase operation name, including any `DO_` or `MAKE_` prefix. Use `CONSTRUCTOR` and `DESTRUCTOR` for special members. Put factories near the end.

```cpp
// ==========================================================================
// MAKE_BUTTON
// ==========================================================================
std::shared_ptr<button> make_button(terminalpp::string const &text)
{
    return std::make_shared<button>(text);
}
```

Use four spaces, 80 columns, east const and right-bound pointers and references (`component const &child`). Keep namespace braces on the same line and function, class and control braces on the next. Indent constructor initialisers by two spaces. Follow `.clang-format` for wrapping and alignment. Preserve intentional visual alignment in test data.

Prefer to minimize the number of entities exposed in the header file.  Use the pimpl idiom for classes with complex private members.

If a consumer of the class would likely use a dependency that could be foward-declared in the header, prefer to provide it via a #include instead.