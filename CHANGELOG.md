# Changelog

Notable changes to this project are documented here.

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

[v0.2.0]: https://github.com/KhrolMaksim/arguments/releases/tag/v0.2.0
[v0.1.0]: https://github.com/KhrolMaksim/arguments/releases/tag/v0.1.0
