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
  auto args = arguments::parse_args<Args>(argc, argv);
  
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
std::string, bool, integers (int, long, short, …), floating point
(float, double). Other types trigger a static_assert at compile time.

## Supported syntax

| Form	| Example |
|---|---|
| Long with = |	--port=8080 |
| Long separated |	--port 8080 |

Unknown keys are ignored. On duplicate keys, the last value wins. A value that
fails to parse leaves the field at its default and prints a warning to stderr.

## Requirements
C++26 compiler with reflection support (std::meta).

GCC 16+ with -freflection, or a Clang build with experimental reflection.

## Installation
### Option 1 — Meson wrap-git (recommended)
Create subprojects/arguments.wrap in your project:

```ini
[wrap-git]
url = https://github.com/KhrolMaksim/arguments.git
revision = v0.2.0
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
- arguments::parse_args<T>(argc, argv) -> T — fill T, throw on parse errors?
No: warnings go to stderr, field keeps its default.
- arguments::utils::print_members(const T&) — print every field as name: value.

## Limitations
- Only public non-static fields are visible (reflection uses
access_context::current()).
- Base classes are not yet included (planned).
- bool accepts true/false/1/0/yes/no (case-insensitive).

## License
MIT