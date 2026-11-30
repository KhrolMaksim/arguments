#pragma once

#include <array>
#include <expected>
#include <format>
#include <meta>
#include <print>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>

namespace arguments {
namespace detail {
/// @brief Разбирает строку в число типа T через std::from_chars.
/// Требует полного потребления строки: "12abc" считается некорректным.
/// @tparam T Числовой тип результата (целый или с плавающей точкой).
/// @param sv Входная строка.
/// @param what Название разбираемой сущности для текста ошибки (например, "integer").
/// @throws std::invalid_argument если строка не разбирается целиком как T.
/// @return Возвращает результат преобразования (значение).
template <typename T>
[[nodiscard]] std::expected<T, std::string> parse_number(std::string_view sv,
                                                         std::string_view what) {
  T result{};
  auto [ptr, ec] = std::from_chars(sv.data(), sv.end(), result);
  if (ec != std::errc{} or ptr != sv.end()) {
    return std::unexpected(std::format("cannot parse {}: {}", what, sv));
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
template <typename T> [[nodiscard]] std::expected<T, std::string> from_string(std::string_view sv) {
  if constexpr (std::is_same_v<T, std::string>) {
    return std::string{sv};
  } else if constexpr (std::is_same_v<T, bool>) {
    if (sv == "true" or sv == "True" or sv == "1" or sv == "yes" or sv == "Yes") {
      return true;
    }
    if (sv == "false" or sv == "False" or sv == "0" or sv == "no" or sv == "No") {
      return false;
    }
    return std::unexpected(std::format("cannot parse bool: {}", sv));
  } else if constexpr (std::is_integral_v<T> or std::is_floating_point_v<T>) {
    return detail::parse_number<T>(sv, "value");
  } else {
    static_assert(false, "unsupported field type");
  }
}

template <std::size_t N>
[[nodiscard]] consteval bool short_names_unique(const std::array<std::string_view, N> &names) {
  for (std::size_t a = 0; a < N; ++a) {
    for (std::size_t b = a + 1; b < N; b++) {
      if (names[a][0] == names[b][0]) {
        return false;
      }
    }
  }

  return true;
}
} // namespace detail

struct ParseState {
  enum class ArgumentType { Long, Short, Unknown };
  enum class ArgumentKeyType { Switch, Option, KVPair, Operand, Error, Unknown };

  bool isLong() {
    return argument_type == ArgumentType::Long;
  }
  bool isShort() {
    return argument_type == ArgumentType::Short;
  }

  ArgumentType argument_type = ArgumentType::Unknown;
  ArgumentKeyType argument_key_type = ArgumentKeyType::Unknown;
};

/// @brief Разбирает аргументы командной строки и заполняет структуру T.
///
/// Поддерживаемые форматы:
/// - `--поле=значение`
/// - `--поле значение`
/// - `-п значение` и `-п=значение`, если `EnableShortNames` равен `true`, где `п` — первая буква
///   имени поля.
///
/// Механизм работы:
/// 1. На этапе компиляции имена полей T собираются в `constexpr std::array` с помощью
/// `std::meta::identifier_of`.
/// 2. При обходе `argv` каждый ключ сравнивается с массивом имён в рантайме.
/// 3. При совпадении тип поля определяется через `std::meta::type_of`, значение конвертируется
/// через @ref from_string и записывается в поле результата через сплайсинг `result.[:member:]`.
///
/// Аргументы, не начинающиеся с `--` игнорируются; при включённом `EnableShortNames` также
/// поддерживаются короткие имена с одним дефисом и одной буквой.
/// Неизвестные ключи игнорируются.
/// При дублировании ключа побеждает последнее значение.
/// Ключ без следующего за ним значения игнорируется, кроме bool полей: bool флаг устанавливается в
/// `true`. Значение, которое не удаётся разобрать как тип поля (см. @ref from_string), не приводит
/// к завершению программы: в stderr выводится предупреждение, а поле остаётся со значением по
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
/// @todo Добавить механизм обязательных полей и валидации после разбора.
template <typename T, bool EnableShortNames = false>
[[nodiscard]] T parse_args(int argc, char **argv) {
  constexpr auto names = []<std::size_t... Is>(std::index_sequence<Is...>) {
    return std::array{std::meta::identifier_of(arguments::detail::member_number<T>(Is))...};
  }(std::make_index_sequence<detail::count_fields<T>()>{});

  constexpr auto short_names = []<std::size_t... Is>(std::index_sequence<Is...>) {
    return std::array{std::meta::identifier_of(arguments::detail::member_number<T>(Is)).at(0)...};
  }(std::make_index_sequence<detail::count_fields<T>()>{});

  if constexpr (EnableShortNames) {
    static_assert(detail::short_names_unique(names),
                  "parse_args: два поля начинаются с одной буквы, их короткие опции конфликтуют. "
                  "Переименуйте одно из полей или не используйте режим коротких имен.");
  }

  T result{};

  for (int i = 1; i < argc; ++i) {
    std::string_view arg{argv[i]};

    ParseState parse_state;

    if (arg.size() > 2 and arg.starts_with("--")) {
      parse_state.argument_type = ParseState::ArgumentType::Long;
    }

    if constexpr (EnableShortNames) {
      if (not parse_state.isLong() and arg.size() > 1 and arg.starts_with("-")) {
        parse_state.argument_type = ParseState::ArgumentType::Short;
      }
    }

    if (parse_state.argument_type == ParseState::ArgumentType::Unknown) {
      continue;
    }

    if (parse_state.isLong()) {
      arg.remove_prefix(2);
    }

    if constexpr (EnableShortNames) {
      if (parse_state.isShort()) {
        arg.remove_prefix(1);
      }
    }

    std::string_view key, value;
    char short_key = '\0';
    if (auto eq = arg.find('='); eq != std::string_view::npos) {
      parse_state.argument_key_type = ParseState::ArgumentKeyType::KVPair;
      key = arg.substr(0, eq);
      value = arg.substr(eq + 1);
    } else {
      key = arg;
      if (i + 1 < argc) {
        std::string_view next{argv[i + 1]};
        if (not next.starts_with("-")) {
          value = next;
          parse_state.argument_key_type = ParseState::ArgumentKeyType::Option;
        }
      }
    }

    if constexpr (EnableShortNames) {
      if (parse_state.isShort() and key.size() == 1) {
        short_key = key[0];
      }
    }

    [&]<std::size_t... Is>(std::index_sequence<Is...>) {
      (
          [&]() {
            if ((names[Is] == key and
                 parse_state.argument_type == ParseState::ArgumentType::Long) or
                (key.size() == 1 and short_names[Is] == short_key and
                 parse_state.argument_type == ParseState::ArgumentType::Short)) {
              using FieldType = typename[:std::meta::type_of(detail::member_number<T>(Is)):];
              if constexpr (std::is_same_v<FieldType, bool>) {
                if (parse_state.argument_key_type == ParseState::ArgumentKeyType::KVPair or
                    parse_state.argument_key_type == ParseState::ArgumentKeyType::Option) {
                  if (const auto val = detail::from_string<FieldType>(value); val.has_value()) {
                    result.[:detail::member_number<T>(Is):] = val.value();
                  } else {
                    std::println(stderr, "warning: --{}={}: {}", key, value, val.error());
                  }
                } else {
                  result.[:detail::member_number<T>(Is):] = true;
                  parse_state.argument_key_type = ParseState::ArgumentKeyType::Switch;
                }
              } else if (parse_state.argument_key_type == ParseState::ArgumentKeyType::KVPair or
                         parse_state.argument_key_type == ParseState::ArgumentKeyType::Option) {
                if (const auto val = detail::from_string<FieldType>(value); val.has_value()) {
                  result.[:detail::member_number<T>(Is):] = val.value();
                } else {
                  std::println(stderr, "warning: --{}={}: {}", key, value, val.error());
                }
              }
            }
          }(),
          ...);
    }(std::make_index_sequence<detail::count_fields<T>()>{});

    if (parse_state.argument_key_type == ParseState::ArgumentKeyType::Option) {
      i += 1;
    }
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
