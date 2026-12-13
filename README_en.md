# arguments

A single-header C++26 CLI argument parser built on reflection. Fill a plain
struct from `argc`/`argv` without writing boilerplate.

```cpp
#include <arguments.hpp>

struct Args {
  std::string host;
  int port;
  bool verbose;
  double threshold;
};

int main(int argc, char **argv) {
  auto parsed = arguments::parse_args<Args>(argc, argv);
  if (not parsed) {
    if (parsed.error().kind == arguments::ParseError::Kind::HelpRequested) {
      return 0;
    }
    for (const auto &event : parsed.error().message.errors) {
      std::println(stderr, "{}", arguments::utils::describe(event));
    }
    return 2;
  }
  auto args = parsed->value;
  for (const auto &warning : parsed->messages.warnings) {
    std::println(stderr, "{}", arguments::utils::describe(warning));
  }

  /// Continue working with your arguments, treating them as a standard structure
  /// ...

  /// Debug output of the structure
  /// arguments::utils::print_members(args);

  return 0;
}
```

```sh
./app --host=localhost --port=8080 --verbose=true --threshold=0.5
./app --host localhost --port 8080 --verbose true --threshold 0.5
```

## Supported value types
`std::string`, `bool`, integers, floating-point values, and enums. Enums accept
enumerator names and declared underlying values; undeclared values are rejected.
Nested structures and other unsupported field types trigger a compile-time error.

## Supported syntax

| Form	| Example |
|---|---|
| Long with = |	--port=8080 |
| Long separated |	--port 8080 |

Unknown keys are ignored. On duplicate keys, the last value wins. A value that
fails to parse leaves the field at its default and prints a warning to stderr.
Text in `name`, `required.message` and `help` annotations is limited to 1024 bytes.

`parse_args<T>` returns `std::expected<ParseResult<T>, ParseError>`. A successful result contains
the parsed structure in `value` and non-fatal events in `messages`; the library does not print
notifications. `required{Required::MESSAGE, "..."}` adds an info event and continues parsing;
`required{Required::ERROR}` adds an error event when the field is missing. Use
`parse_args<T, true>` to treat warnings as an error. `utils::describe` formats events for display.
`position{1}` binds a positional argument;
positions must be unique and contiguous from 1. Structure annotations configure generation:
`generate_short_names{GenerateShortNames::AUTO}` adds first-letter aliases, while explicit
`short_name` annotations take precedence. `--help` prints all option help; when accompanied by
option names (for example `--help --host`), it prints help only for those options.

## Runnable example
The `args_parse_example` target demonstrates annotated option names and help text,
short options, required fields, and a working file-copy command.

```sh
meson compile -C build args_parse_example
./build/args_parse_example --source input.txt --destination output.txt -v
./build/args_parse_example --help
```

## Requirements
C++26 compiler with reflection support (std::meta).

GCC 16+ with -freflection, or a Clang build with experimental reflection.

## Installation
### Option 1 — Meson wrap-git (recommended)
Create subprojects/arguments.wrap in your project:

```ini
[wrap-git]
url = https://github.com/KhrolMaksim/arguments.git
revision = v0.3.0
```

In your meson.build:
```meson
project('myapp', 'cpp',
  default_options: ['cpp_std=c++26'])

add_project_arguments('-freflection', language: 'cpp')

arguments_dep = dependency('arguments',
  fallback: ['arguments', 'arguments_dep'])

executable('myapp', 'main.cpp', dependencies: [arguments_dep])
```

Meson will fetch arguments on meson setup and wire the dependency
automatically — including -freflection.

### Option 2 — Manual header import
1. Copy include/arguments.hpp into your project (e.g. third_party/arguments.hpp).
2. Add -std=c++26 -freflection to your compile flags.

#### Meson:

```meson
project('myapp', 'cpp',
  default_options: ['cpp_std=c++26'])

add_project_arguments('-freflection', language: 'cpp')

inc = include_directories('third_party')
executable('myapp', 'main.cpp', include_directories: inc)
```

#### CMake:

```cmake
set(CMAKE_CXX_STANDARD 26)
add_compile_options(-freflection)

add_executable(myapp main.cpp)
target_include_directories(myapp PRIVATE third_party)
```

#### Plain g++:

```sh
g++-16 -std=c++26 -freflection -Ithird_party main.cpp -o myapp
```

## API
- `arguments::parse_args<T>(argc, argv)` returns `std::expected<ParseResult<T>, ParseError>`.
- Invalid field values are returned as warnings and leave the field at its default.
- arguments::utils::print_members(const T&) — print every field as name: value.

## Limitations
- Only public non-static fields are visible (reflection uses
access_context::current()).
- Base classes are not yet included (planned).
- bool accepts true/false/1/0/yes/no (case-insensitive).

## License
MIT