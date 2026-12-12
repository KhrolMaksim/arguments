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
Поддерживаются `std::string`, `bool`, целые и вещественные числа, а также enum.
Enum принимают имя перечислителя или объявленное числовое значение; неизвестные значения
отклоняются. Вложенные структуры и неподдерживаемые типы полей дают ошибку компиляции.

| Форма	| Пример |
|---|---|
| Длинный с = | --port=8080 |
| Длинный через пробел| --port 8080 |

Неизвестные ключи игнорируются. При дублировании побеждает последнее
значение. Если значение не удаётся разобрать, поле остаётся со значением по
умолчанию, а в stderr печатается предупреждение.
Текст аннотаций `name`, `required.message` и `help` ограничен 1024 байтами.

`parse_args<T>` возвращает `std::expected<ParseResult<T>, ParseError>`. Успешный результат
содержит разобранную структуру в `value` и некритичные уведомления в `messages`; библиотека
сама ничего не печатает. `required{Required::MESSAGE, "..."}` добавляет информационное
уведомление и продолжает разбор; `required{Required::ERROR}` добавляет событие ошибки, если поле
не задано. Вызов `parse_args<T, true>` трактует предупреждения как ошибку. `utils::describe`
формирует стандартный текст уведомления для вывода пользователю.
`position{1}` связывает
поле с позиционным аргументом; номера должны быть уникальными и идти подряд от 1.
Аннотации структуры задают режимы генерации: `generate_short_names{GenerateShortNames::AUTO}`
добавляет короткие имена по первой букве, а явные `short_name` имеют приоритет.
`--help` показывает все опции; с именами опций, например `--help --host`, выводится только
справка для них.

## Готовый пример
Цель `args_parse_example` показывает аннотированные имена и справку опций,
короткие ключи, обязательные поля и рабочее копирование файла.

```sh
meson compile -C build args_parse_example
./build/args_parse_example --source input.txt --destination output.txt -v
./build/args_parse_example --help
```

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
revision = v0.2.0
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
- `arguments::parse_args<T>(argc, argv)` возвращает `std::expected<ParseResult<T>, ParseError>`.
- Некорректное значение возвращается как предупреждение, а поле сохраняет значение по умолчанию.

- arguments::utils::print_members(const T&) — печатает каждое поле в
формате имя: значение.

## Ограничения
- Видны только public-поля (рефлексия использует
access_context::current()).
- Базовые классы пока не обходятся (в планах).
- bool принимает true/false/1/0/yes/no (без учёта регистра).

## Лицензия
MIT