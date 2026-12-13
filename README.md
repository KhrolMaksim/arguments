# arguments

A single-header C++26 command-line argument parser built on reflection (`std::meta`).

## Usage example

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

  std::println("parsed:");
  arguments::utils::print_members(args);

  return 0;
}
```

> **Choose your language / Выберите язык:**
> - 🇬🇧 [English](README_en.md)
> - 🇷🇺 [Русский](README_ru.md)

## Info

__Header-only__: #include <arguments.hpp> — and nothing else.

__Supports__ --key=value, --key value

__Requires__ C++26 + _reflection_ (GCC 16+ with -freflection).

## Quick Start

1. Create `subprojects/arguments.wrap` in your project and link `arguments_dep` to your targets.

```subprojects/arguments.wrap
[wrap-git]
url = https://github.com/KhrolMaksim/arguments.git
revision = v0.3.0
```

Alternatively, simply copy `include/arguments.hpp` into your project.

2. Define a structure with public fields representing the list of arguments.

```cpp
struct MyArgs {
    std::string myArgument;
    int anotherMyArgument;
    bool myFlag;
};
```

3. Call `arguments::parse_args` for your structure, passing in the standard `main` arguments.

```cpp
int main(int argc, char **argv) {
    auto a = arguments::parse_args<MyArgs>(argc, argv);
```

4. Done! You can now build and run your program with arguments that will be populated into your structure. From that point on, you can work with your arguments just like any other structure—however is most convenient for you.

```sh
./yourApp --myArgument=local_sub_host --anotherMyArgument=42 --myFlag=true
```
