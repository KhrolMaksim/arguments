# arguments

Одноголовый (header-only) парсер аргументов командной строки для C++26 на
основе рефлексии. Заполняет обычную структуру из `argc`/`argv` без
шаблонного кода.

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

  /// Продолжайте работу со своими аргументами, как с обычной структурой
  /// ...

  /// Отладочный вывод структуры
  /// arguments::utils::print_members(args);

  return 0;
}
```

```sh
./app --host=localhost --port=8080 --verbose=true --threshold=0.5
./app --host localhost --port 8080 --verbose true --threshold 0.5
```

## Поддерживаемые типы значений
std::string, bool, целые (int, long, short, …), вещественные
(float, double). Прочие типы дают static_assert на этапе компиляции.

| Форма	| Пример |
|---|---|
| Длинный с = | --port=8080 |
| Длинный через пробел| --port 8080 |

Неизвестные ключи игнорируются. При дублировании побеждает последнее
значение. Если значение не удаётся разобрать, поле остаётся со значением по
умолчанию, а в stderr печатается предупреждение.

## Требования
- Компилятор C++26 с поддержкой рефлексии (std::meta).
- GCC 16+ с флагом -freflection или сборка Clang с экспериментальной
рефлексией.

## Подключение
### Способ 1 — Meson wrap-git (рекомендуется)
Создайте subprojects/arguments.wrap в своём проекте:

  ```ini
  [wrap-git]
  url = https://github.com/KhrolMaksim/arguments.git
  revision = v0.1.0
```

```meson
project('myapp', 'cpp',
  default_options: ['cpp_std=c++26'])

add_project_arguments('-freflection', language: 'cpp')

arguments_dep = dependency('arguments',
  fallback: ['arguments', 'arguments_dep'])

executable('myapp', 'main.cpp', dependencies: [arguments_dep])
```

Meson сам скачает arguments при meson setup и пробросит флаг
-freflection — вручную ничего добавлять не нужно.

### Способ 2 — Ручной импорт заголовка
1. Скопируйте include/arguments.hpp в свой проект (например, в
third_party/arguments.hpp).
2. Добавьте -std=c++26 -freflection в флаги компиляции.

#### Meson:
```meson
project('myapp', 'cpp',
  default_options: ['cpp_std=c++26'])

add_project_arguments('-freflection', language: 'cpp')

inc = include_directories('third_party')
executable('myapp', 'main.cpp', include_directories: inc)
```

#### CMake
```cmake
set(CMAKE_CXX_STANDARD 26)
add_compile_options(-freflection)

add_executable(myapp main.cpp)
target_include_directories(myapp PRIVATE third_party)
```

#### Просто g++
```sh
g++-16 -std=c++26 -freflection -Ithird_party main.cpp -o myapp
```

## API
- arguments::parse_args<T>(argc, argv) -> T — заполняет T. Ошибки
разбора не прерывают программу: в stderr печатается warning, поле
остаётся дефолтным.

- arguments::utils::print_members(const T&) — печатает каждое поле в
формате имя: значение.

## Ограничения
- Видны только public-поля (рефлексия использует
access_context::current()).
- Базовые классы пока не обходятся (в планах).
- bool принимает true/false/1/0/yes/no (без учёта регистра).

## Лицензия
MIT