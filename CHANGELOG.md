# Changelog

Notable changes to this project are documented here.

## [v0.3.0] - 13-12-2026

### Added

- Structure-level `generate_names`, `generate_short_names`, and `generate_help`
  annotations, with field-level `name`, `short_name`, `help`, `required`, and
  `position` annotations.
- Automatic `--help` and `-h` handling. When option names accompany the help
  request, the output is limited to those options.
- Positional argument parsing with compile-time validation that positions are
  unique and contiguous, starting at 1.
- Enum field parsing by enumerator name or declared underlying value. Unknown
  enum values are rejected.
- Typed parse notifications grouped as infos, warnings, and errors, plus
  `arguments::utils::describe` for default user-facing text.
- `parse_args<T, true>(...)` strict mode, which promotes warnings to parse errors.
- A runnable `args_parse_example` target and expanded usage documentation.

### Changed

- **Breaking:** `parse_args` no longer accepts `EnableShortNames` or
  `EnableRequiredFields` boolean template arguments. These policies are now set
  with structure and field annotations.
- **Breaking:** `parse_args<T>(...)` now returns
  `std::expected<ParseResult<T>, ParseError>`. The parsed structure is in
  `ParseResult::value`; infos and warnings are available in `ParseResult::messages`.
- Conversion failures and required-field notifications are collected and
  returned instead of being printed by the library to `stderr`. Applications
  decide how to display or handle them.
- `required{Required::MESSAGE, ...}` adds an informational notification and
  continues parsing; `required{Required::ERROR}` adds an error notification and
  makes parsing fail when the field is missing.
- Nested structures and unsupported field types are rejected at compile time.

## [v0.2.0] - 30-11-2026

### Added

- Automatic short options based on the first letter of each field, enabled with
  `parse_args<T, true>(...)`.
- `std::optional<T>` field support. Optional fields may be left unset.
- Required-field validation, enabled with
  `parse_args<T, false/true, true>(...)`. It returns `std::expected<T, std::string>`
  and reports non-optional fields that were not set to valid values.
- Usage and integration examples in the README.

### Changed

- Value conversion now returns `std::expected<T, std::string>` instead of
  throwing for invalid input. The parser reports conversion failures as
  warnings and leaves the field unset/defaulted.

## [v0.1.0] - 28-11-2026

### Added

- Initial header-only C++26 command-line parser using reflection.
- Parsing of long options in `--key=value` and `--key value` forms.
- Conversion for std::string, bool, integer, and floating-point fields.
- `arguments::utils::print_members` for printing public struct fields.
- Meson build and dependency integration.

[v0.3.0]: https://github.com/KhrolMaksim/arguments/releases/tag/v0.3.0
[v0.2.0]: https://github.com/KhrolMaksim/arguments/releases/tag/v0.2.0
[v0.1.0]: https://github.com/KhrolMaksim/arguments/releases/tag/v0.1.0
