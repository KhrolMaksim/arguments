#pragma once

#include <array>
#include <charconv>
#include <format>
#include <meta>
#include <print>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <vector>

namespace arguments {
namespace detail {
/// @brief Разбирает строку в число типа T через std::from_chars.
/// Требует полного потребления строки: "12abc" считается некорректным.
/// @tparam T Числовой тип результата (целый или с плавающей точкой).
/// @param sv Входная строка.
/// @param what Название разбираемой сущности для текста ошибки (например, "integer").
/// @throws std::invalid_argument если строка не разбирается целиком как T.
/// @return Возвращает результат преобразования (значение).
template <typename T> [[nodiscard]] T parse_number(std::string_view sv, std::string_view what) {
  T result{};
  auto [ptr, ec] = std::from_chars(sv.data(), sv.end(), result);
  if (ec != std::errc{} or ptr != sv.end()) {
    throw std::invalid_argument(std::format("cannot parse {}: {}", what, sv));
  }
  return result;
}

/// @brief Возвращает отражение n-го нестатического поля структуры T.
/// @tparam T Тип структуры.
/// @param n Индекс поля (0-based).
/// @return std::meta::info Отражение поля с индексом @p n.
template <typename T> [[nodiscard]] consteval auto member_number(std::size_t n) {
  auto ctx = std::meta::access_context::current();
  return std::meta::nonstatic_data_members_of(^^T, ctx)[n];
}

/// @brief Возвращает количество нестатических полей структуры T.
/// @tparam T Тип структуры.
/// @return std::size_t Количество полей.
template <typename T> [[nodiscard]] consteval std::size_t count_fields() {
  auto ctx = std::meta::access_context::current();
  return std::meta::nonstatic_data_members_of(^^T, ctx).size();
}

/// @brief Возвращает отражение поля структуры T с заданным именем.
/// @tparam T Тип структуры.
/// @param name Имя поля.
/// @return std::meta::info Отражение найденного поля.
/// @warning Если поле с именем @p name не существует в структуре T, функция бросает исключение
/// внутри consteval-контекста, что приводит к ошибке компиляции.
template <typename T> [[nodiscard]] consteval std::meta::info member_named(std::string_view name) {
  auto ctx = std::meta::access_context::current();
  for (std::meta::info field : std::meta::nonstatic_data_members_of(^^T, ctx)) {
    if (std::meta::has_identifier(field) and std::meta::identifier_of(field) == name) {
      return field;
    }
  }
  throw std::invalid_argument(std::format("member '{}' not found", name));
}

/// @brief Строит отражение типа `std::tuple`, чьи параметры соответствуют нестатическим полям
/// переданной структуры. Порядок и типы элементов tuple совпадают с порядком и типами полей
/// структуры cv-квалификаторы и ссылки снимаются через `std::meta::remove_cvref`.
/// @param type Отражение типа структуры.
/// @return std::meta::info Отражение соответствующей специализации `std::tuple`.
/// @todo Рассмотреть поддержку базовых классов через `bases_of`.
[[nodiscard]] consteval auto type_struct_to_tuple(std::meta::info type) {
  auto ctx = std::meta::access_context::current();
  return substitute(^^std::tuple, std::meta::nonstatic_data_members_of(type, ctx) |
                                      std::views::transform(std::meta::type_of) |
                                      std::views::transform(std::meta::remove_cvref) |
                                      std::ranges::to<std::vector>());
}

/// @brief Конвертирует строку в значение типа T.
///
/// Специализации:
/// - `std::string` прямое конструирование из `string_view`.
/// - `bool`
///     истина при значениях `"true"`, `"True"`, `"1"`, `"yes"`, `"Yes"`;
///     лож при значениях `"false"`, `"False"`, `"0"`, `"no"`, `"No"`.
/// - Целые типы разбор через `std::from_chars`; требует потребления всей строки.
/// - Типы с плавающей точкой разбор через `std::from_chars`.
///
/// @tparam T Целевой тип преобразования.
/// @param sv Входная строка.
/// @return T Преобразованное значение.
/// @throws std::invalid_argument Если строка не может быть разобрана как тип T.
/// @warning Для целых и вещественных типов `std::from_chars` не допускает частичного разбора:
/// строка `"12abc"` считается некорректной.
template <typename T> [[nodiscard]] T from_string(std::string_view sv) {
  if constexpr (std::is_same_v<T, std::string>) {
    return std::string{sv};
  } else if constexpr (std::is_same_v<T, bool>) {
    if (sv == "true" or sv == "True" or sv == "1" or sv == "yes" or sv == "Yes") {
      return true;
    }
    if (sv == "false" or sv == "False" or sv == "0" or sv == "no" or sv == "No") {
      return false;
    }
    throw std::invalid_argument(std::format("cannot parse bool: {}", sv));
  } else if constexpr (std::is_integral_v<T> or std::is_floating_point_v<T>) {
    return detail::parse_number<T>(sv, "value");
  } else {
    static_assert(false, "unsupported field type");
  }
}
} // namespace detail

/// @brief Разбирает аргументы командной строки и заполняет структуру T.
///
/// Поддерживаемые форматы:
/// - `--поле=значение`
/// - `--поле значение`
///
/// Механизм работы:
/// 1. На этапе компиляции имена полей T собираются в `constexpr std::array` с помощью
/// `std::meta::identifier_of`.
/// 2. При обходе `argv` каждый ключ сравнивается с массивом имён в рантайме.
/// 3. При совпадении тип поля определяется через `std::meta::type_of`, значение конвертируется
/// через @ref from_string и записывается в поле результата через сплайсинг `result.[:member:]`.
///
/// Аргументы, не начинающиеся с `--`, игнорируются.
/// Неизвестные ключи игнорируются.
/// При дублировании ключа побеждает последнее значение.
/// Ключ без следующего за ним значения (в конце `argv`) игнорируется.
/// Значение, которое не удаётся разобрать как тип поля (см. @ref from_string), не приводит к
/// завершению программы: в stderr выводится предупреждение, а поле остаётся со значением по
/// умолчанию.
///
/// @tparam T Тип структуры-результата. Все поля должны поддерживаться @ref from_string.
/// @param argc Количество аргументов (из `main`).
/// @param argv Массив строк аргументов (из `main`).
/// @return T Заполненная структура; незаданные поля имеют значение по умолчанию.
///
/// @note Поддерживаются только public-поля. Private/protected-поля не видны рефлексии, потому что
/// используется access_context::current().
///
/// @warning Типы полей T должны быть поддержаны @ref from_string. Неподдерживаемый тип вызывает
/// ошибку компиляции через `static_assert`.
///
/// @todo Добавить поддержку коротких флагов (`-v`, `-p 8080`).
/// @todo Добавить механизм обязательных полей и валидации после разбора.
/// @todo Рассмотреть возврат `std::expected<T, std::string>` вместо исключений.
template <typename T> [[nodiscard]] T parse_args(int argc, char **argv) {
  constexpr auto names = []<std::size_t... Is>(std::index_sequence<Is...>) {
    return std::array{std::meta::identifier_of(arguments::detail::member_number<T>(Is))...};
  }(std::make_index_sequence<detail::count_fields<T>()>{});

  T result{};

  for (int i = 1; i < argc; ++i) {
    std::string_view arg{argv[i]};
    if (!arg.starts_with("--")) {
      continue;
    }
    arg.remove_prefix(2);

    std::string_view key, value;
    if (auto eq = arg.find('='); eq != std::string_view::npos) {
      key = arg.substr(0, eq);
      value = arg.substr(eq + 1);
    } else {
      key = arg;
      if (i + 1 < argc) {
        value = std::string_view{argv[++i]};
      } else {
        continue;
      }
    }

    [&]<std::size_t... Is>(std::index_sequence<Is...>) {
      (
          [&]() {
            if (names[Is] == key) {
              using FieldType = typename[:std::meta::type_of(detail::member_number<T>(Is)):];
              try {
                result.[:detail::member_number<T>(Is):] = detail::from_string<FieldType>(value);
              } catch (const std::exception &e) {
                std::println(stderr, "warning: --{}={}: {}", key, value, e.what());
              }
            }
          }(),
          ...);
    }(std::make_index_sequence<detail::count_fields<T>()>{});
  }

  return result;
}

namespace utils {
/// @brief Выводит все поля объекта в стандартный поток вывода.
/// Для каждого нестатического поля T выводится строка вида `имя: значение`. Порядок вывода
/// соответствует порядку объявления полей.
/// @tparam T Тип объекта.
/// @param obj Объект для вывода.
template <typename T> void print_members(const T &obj) {
  [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    (std::println("{}: {}", std::meta::identifier_of(arguments::detail::member_number<T>(Is)),
                  obj.[:arguments::detail::member_number<T>(Is):]),
     ...);
  }(std::make_index_sequence<detail::count_fields<T>()>{});
}
} // namespace utils
} // namespace arguments
