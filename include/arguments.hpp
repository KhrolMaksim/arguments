#pragma once

#include <array>
#include <charconv>
#include <cstdint>
#include <expected>
#include <format>
#include <meta>
#include <optional>
#include <print>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace arguments {

namespace detail {
/// @brief Встроенное хранилище строк, используемых в аннотациях времени компиляции.
/// @details Значения аннотаций должны извлекаться средствами рефлексии во время константного
/// вычисления. Хотя в современных стандартах операции `std::string` являются `constexpr`, его
/// динамическое хранилище пока нельзя надёжно сохранить и извлечь в используемой реализации
/// рефлексии GCC. Это хранилище фиксированной ёмкости позволяет использовать текст аннотаций
/// в метаданных.
/// @todo Заменить это хранилище на `std::string`, когда константные значения аннотаций смогут
/// сохранять динамическую строку и GCC сможет надёжно извлекать её средствами рефлексии.
struct AnnotationText {
  static constexpr std::size_t capacity = 1024;

  std::array<char, capacity> value{};
  std::size_t size{};

  constexpr AnnotationText() = default;

  /// @brief Копирует строку с завершающим нулём во встроенное хранилище.
  /// @param text Исходная строка.
  /// @throws Ошибка константного вычисления, если длина текста превышает @ref capacity.
  consteval AnnotationText(const char *text) {
    assign(std::string_view{text});
  }

  /// @brief Присваивает текст во время константного вычисления.
  /// @param text Текст для копирования.
  /// @throws Ошибка константного вычисления, если длина текста превышает @ref capacity.
  consteval void assign(std::string_view text) {
    if (text.size() > capacity) {
      throw "annotation text exceeds 1024 bytes";
    }
    size = text.size();
    for (std::size_t i = 0; i < size; ++i) {
      value[i] = text[i];
    }
  }

  /// @brief Возвращает представление сохранённых байтов.
  /// @return Представление, действительное в течение времени жизни этого объекта.
  constexpr std::string_view view() const {
    return {value.data(), size};
  }
};
} // namespace detail

/// @brief Определяет способ задания коротких имён параметров структуры.
/// @details `OFF` отключает короткие имена, `MANUAL` использует только полевые аннотации
/// `short_name`, а `AUTO` учитывает явные аннотации и для остальных полей создаёт имя по первой
/// букве длинного имени.
enum class GenerateShortNames { OFF, MANUAL, AUTO };

/// @brief Задаёт режим генерации коротких имён параметров командной структуры.
/// @details Явная полевая аннотация `short_name` имеет приоритет над автоматически созданным
/// именем.
/// @see GenerateShortNames
struct generate_short_names {
  GenerateShortNames value;

  /// @brief Создаёт аннотацию режима генерации коротких имён.
  /// @param v Режим генерации.
  consteval generate_short_names(const GenerateShortNames v) : value(v) {
  }
};

/// @brief Определяет способ задания длинных имён параметров структуры.
/// @details `OFF` отключает длинные имена, `MANUAL` использует только полевые аннотации `name`,
/// а `AUTO` использует явные имена и для остальных полей берёт идентификатор поля C++.
enum class GenerateNames { OFF, MANUAL, AUTO };

/// @brief Задаёт режим генерации длинных имён параметров командной структуры.
/// @see GenerateNames
struct generate_names {
  GenerateNames value;

  /// @brief Создаёт аннотацию режима генерации длинных имён.
  /// @param v Режим генерации.
  consteval generate_names(const GenerateNames v) : value(v) {
  }
};

/// @brief Определяет способ формирования описаний параметров в справке структуры.
/// @details `OFF` отключает встроенную справку, `MANUAL` показывает поля с аннотацией `help`,
/// а `AUTO` включает все доступные параметры и оставляет описание пустым, если оно не задано.
enum class GenerateHelp { OFF, MANUAL, AUTO };

/// @brief Задаёт режим формирования справки для командной структуры.
/// @see GenerateHelp
struct generate_help {
  GenerateHelp value;

  /// @brief Создаёт аннотацию режима формирования справки.
  /// @param v Режим генерации.
  consteval generate_help(const GenerateHelp v) : value(v) {
  }
};

/// @brief Задаёт длинное имя параметра вместо автоматически сформированного.
struct name {
  detail::AnnotationText value;

  /// @brief Создаёт аннотацию длинного имени.
  /// @param v Имя параметра без начальных дефисов.
  consteval name(const char *v) : value(v) {
  }
};

/// @brief Назначает полю явное короткое имя из одного символа.
struct short_name {
  char value;

  /// @brief Создаёт аннотацию короткого имени.
  /// @param v Символ параметра без начального дефиса.
  consteval short_name(char v) : value(v) {
  }
};

/// @brief Задаёт описание поля для справки.
struct help {
  detail::AnnotationText value;

  /// @brief Создаёт аннотацию текста справки.
  /// @param v Описание, выводимое функцией `print_help`.
  consteval help(const char *v) : value(v) {
  }
};

/// @brief Определяет поведение, если поле не задано.
/// @details `NO` не делает поле обязательным. `MESSAGE` выводит сообщение и продолжает разбор.
/// `ERROR` возвращает ошибку разбора `RequiredMissing`. Для полей `std::optional` режим `ERROR`
/// недопустим.
enum class Required { NO, MESSAGE, ERROR };

/// @brief Помечает поле как необязательное, требующее сообщения или завершающей ошибкой.
struct required {
  Required value;
  detail::AnnotationText message;

  /// @brief Создаёт аннотацию обязательности без пользовательского сообщения.
  /// @param v Режим обязательности.
  consteval required(const Required v) : value(v), message("") {
  }

  /// @brief Создаёт аннотацию обязательности с пользовательским сообщением.
  /// @param v Режим обязательности.
  /// @param m Сообщение для `Required::MESSAGE` или текст ошибки для `Required::ERROR`.
  consteval required(const Required v, const char *m) : value(v), message(m) {
  }
};

/// @brief Связывает поле с позиционным аргументом, нумерация которого начинается с единицы.
struct position {
  size_t value;

  /// @brief Создаёт аннотацию позиционного поля.
  /// @param v Позиция, начиная с 1.
  consteval position(const size_t v) : value(v) {
  }
};

/// @brief Тип события, о котором сообщает разбор аргументов.
enum class ParseEvent { HelpRequested, InvalidValue, RequiredMessage, RequiredMissing };

/// @brief Событие разбора с контекстом, необходимым для пользовательского отображения.
struct ParseNotification {
  ParseEvent event;
  std::string subject;
  std::string value;
  std::string detail;
};

/// @brief Сообщения, сгруппированные по уровню важности.
struct ParseMessages {
  std::vector<ParseNotification> infos;
  std::vector<ParseNotification> warnings;
  std::vector<ParseNotification> errors;
};

namespace detail {
/// @brief Разбирает строку в число типа T через std::from_chars.
/// Требует полного потребления строки: "12abc" считается некорректным.
/// @tparam T Числовой тип результата (целый или с плавающей точкой).
/// @param sv Входная строка.
/// @param what Название разбираемой сущности для текста ошибки (например, «целое число»).
/// @return Преобразованное значение или описание ошибки разбора.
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
/// @param n Индекс поля, начиная с нуля.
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

/// @brief Строит отражение `std::tuple`, соответствующего нестатическим полям структуры.
/// @details Порядок и типы элементов кортежа совпадают с порядком и типами полей структуры.
/// Ссылки и cv-квалификаторы типов полей удаляются с помощью `std::meta::remove_cvref`.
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

template <typename T> struct optional_value {
  static constexpr bool is_optional = false;
  using type = T;
};

template <typename T> struct optional_value<std::optional<T>> {
  static constexpr bool is_optional = true;
  using type = T;
};

/// @brief Пара «имя/значение» одного enum типа @p T, доступная на этапе компиляции.
template <typename T> struct EnumEntry {
  std::string_view name;
  T value;
};

/// @brief Получает отражение одного enum.
/// @tparam T Тип enum.
/// @tparam Index Индекс enum, начиная с нуля.
/// @return Идентификатор и значение enum.
template <typename T, std::size_t Index> [[nodiscard]] consteval EnumEntry<T> enum_entry() {
  auto enumerators = std::meta::enumerators_of(^^T);
  return {std::meta::identifier_of(enumerators[Index]), std::meta::extract<T>(enumerators[Index])};
}

/// @brief Формирует таблицу enum типа @p T на этапе компиляции.
/// @tparam T Тип enum.
/// @tparam Is Индексы enum.
/// @return Массив фиксированного размера с именами и значениями enum.
template <typename T, std::size_t... Is>
[[nodiscard]] consteval auto enum_entries(std::index_sequence<Is...>) {
  return std::array<EnumEntry<T>, sizeof...(Is)>{enum_entry<T, Is>()...};
}

/// @brief Формирует таблицу всех enum типа @p T на этапе компиляции.
/// @tparam T Тип enum.
/// @return Массив фиксированного размера с именами и значениями enum.
template <typename T> [[nodiscard]] consteval auto enum_entries() {
  return enum_entries<T>(std::make_index_sequence<std::meta::enumerators_of(^^T).size()>{});
}

/// @brief Разбирает enum по имени enum или объявленному числовому значению.
/// @tparam T Тип enum.
/// @param sv Строка для разбора.
/// @return Подходящее значение enum либо описание ошибки, если совпадение не найдено.
template <typename T> [[nodiscard]] std::expected<T, std::string> parse_enum(std::string_view sv) {
  constexpr auto entries = enum_entries<T>();
  for (const auto &entry : entries) {
    if (sv == entry.name) {
      return static_cast<T>(entry.value);
    }
  }

  using Underlying = std::underlying_type_t<T>;
  const auto parsed = parse_number<Underlying>(sv, "enum");
  if (not parsed) {
    return std::unexpected(std::format("cannot parse enum value: {}", sv));
  }
  for (const auto &entry : entries) {
    if (parsed.value() == static_cast<Underlying>(entry.value)) {
      return entry.value;
    }
  }
  return std::unexpected(std::format("unknown enum value: {}", sv));
}

/// @brief Проверяет, поддерживается ли тип поля парсером.
/// @tparam T Тип поля, возможно обёрнутый в `std::optional`.
/// @return `true` для строк, логических, арифметических типов и enum.
template <typename T> consteval bool is_supported_field_type() {
  using ValueType = typename optional_value<T>::type;
  return std::is_same_v<ValueType, std::string> || std::is_same_v<ValueType, bool> ||
         std::is_integral_v<ValueType> || std::is_floating_point_v<ValueType> ||
         std::is_enum_v<ValueType>;
}

/// @brief Конвертирует строку в значение типа T.
///
/// Поддерживаемые типы:
/// - `std::string` копирует входную строку без преобразований.
/// - `std::optional<T>` разбирается как `T` и оборачивает успешный результат.
/// - `bool` принимает `true`, `True`, `1`, `yes`, `Yes`, `false`, `False`, `0`, `no`, `No`.
/// - Целые и вещественные типы разбираются через `std::from_chars` с полным потреблением строки.
/// - Перечисление принимает точное имя enum или его объявленное числовое значение.
///
/// @tparam T Целевой тип преобразования.
/// @param sv Входная строка.
/// @return `std::expected<T, std::string>` с преобразованным значением или описанием ошибки.
/// @warning Для целых и вещественных типов `std::from_chars` не допускает частичного разбора:
/// строка `"12abc"` считается некорректной.
template <typename T> [[nodiscard]] std::expected<T, std::string> from_string(std::string_view sv) {
  if constexpr (optional_value<T>::is_optional) {
    using ValueType = typename optional_value<T>::type;
    const auto parsed = from_string<ValueType>(sv);
    if (not parsed.has_value()) {
      return std::unexpected(parsed.error());
    }
    return T{parsed.value()};
  } else if constexpr (std::is_same_v<T, std::string>) {
    return std::string{sv};
  } else if constexpr (std::is_same_v<T, bool>) {
    if (sv == "true" or sv == "True" or sv == "1" or sv == "yes" or sv == "Yes") {
      return true;
    }
    if (sv == "false" or sv == "False" or sv == "0" or sv == "no" or sv == "No") {
      return false;
    }
    return std::unexpected(std::format("cannot parse bool: {}", sv));
  } else if constexpr (std::is_enum_v<T>) {
    return detail::parse_enum<T>(sv);
  } else if constexpr (std::is_integral_v<T> or std::is_floating_point_v<T>) {
    return detail::parse_number<T>(sv, "value");
  } else {
    static_assert(false, "unsupported field type");
  }
}

/// @brief Извлекает первую аннотацию типа @p Annotation из отражённого объявления.
/// @tparam Annotation Тип значения аннотации.
/// @param member Отражение поля или объявления структуры.
/// @return Значение аннотации либо `std::nullopt`, если она отсутствует.
template <typename Annotation>
[[nodiscard]] consteval std::optional<Annotation> get_annotation(std::meta::info member) {
  auto annotations = std::meta::annotations_of_with_type(member, ^^Annotation);
  for (auto ann : annotations) {
    return std::meta::extract<Annotation>(ann);
  }
  return std::nullopt;
}

/// @brief Нормализованные метаданные командной строки для одного отражённого поля.
struct MemberMetadata {
  AnnotationText field_name;
  std::optional<char> short_name;
  bool has_long_name{};
  AnnotationText long_name;
  bool has_help{};
  AnnotationText help_text;
  std::optional<std::size_t> position;
  Required required_state{Required::NO};
  AnnotationText required_message;
};

/// @brief Действующие режимы генерации, определённые аннотациями структуры.
struct StructureMetadata {
  GenerateNames names{GenerateNames::AUTO};
  GenerateShortNames short_names{GenerateShortNames::MANUAL};
  GenerateHelp help{GenerateHelp::AUTO};
};

/// @brief Читает режимы генерации из аннотаций структуры @p T.
/// @tparam T Тип структуры параметров командной строки.
/// @return Режимы с применёнными значениями по умолчанию библиотеки.
template <typename T> [[nodiscard]] consteval StructureMetadata get_structure_metadata() {
  StructureMetadata metadata;
  if (auto ann = get_annotation<generate_names>(^^T)) {
    metadata.names = ann->value;
  }
  if (auto ann = get_annotation<generate_short_names>(^^T)) {
    metadata.short_names = ann->value;
  }
  if (auto ann = get_annotation<generate_help>(^^T)) {
    metadata.help = ann->value;
  }
  return metadata;
}

/// @brief Вычисляет метаданные параметра поля с учётом заданных режимов генерации.
/// @param member Отражённое объявление поля.
/// @param settings Действующие режимы структуры.
/// @return Нормализованные метаданные поля.
[[nodiscard]] consteval MemberMetadata get_metadata(std::meta::info member,
                                                    StructureMetadata settings) {
  MemberMetadata meta;
  meta.field_name.assign(std::meta::identifier_of(member));

  if (settings.names != GenerateNames::OFF) {
    if (auto ann = get_annotation<name>(member)) {
      meta.long_name = ann->value;
      meta.has_long_name = true;
    } else if (settings.names == GenerateNames::AUTO) {
      meta.long_name.assign(std::meta::identifier_of(member));
      meta.has_long_name = true;
    }
  }

  if (settings.short_names != GenerateShortNames::OFF) {
    meta.short_name =
        get_annotation<short_name>(member).transform([](auto &&a) { return a.value; });
    if (not meta.short_name and settings.short_names == GenerateShortNames::AUTO and
        meta.has_long_name) {
      meta.short_name = meta.long_name.view().front();
    }
  }

  if (settings.help != GenerateHelp::OFF) {
    if (auto ann = get_annotation<help>(member)) {
      meta.help_text = ann->value;
      meta.has_help = true;
    } else {
      meta.has_help = settings.help == GenerateHelp::AUTO;
    }
  }

  if (auto ann = get_annotation<position>(member)) {
    meta.position = ann->value;
  }

  if (auto ann = get_annotation<required>(member)) {
    meta.required_state = ann->value;
    meta.required_message = ann->message;
  }

  return meta;
}

/// @brief Формирует нормализованные метаданные для всех полей структуры @p T.
/// @tparam T Тип структуры параметров командной строки.
/// @return Массив фиксированного размера в порядке объявления полей.
template <typename T> [[nodiscard]] consteval auto get_metadata() {
  constexpr auto settings = get_structure_metadata<T>();
  return []<std::size_t... Is>(std::index_sequence<Is...>, StructureMetadata options) {
    return std::array{get_metadata(member_number<T>(Is), options)...};
  }(std::make_index_sequence<count_fields<T>()>{}, settings);
}

/// @brief Проверяет, поддерживается ли тип одного отражённого поля.
/// @tparam T Тип содержащей поле структуры.
/// @tparam Index Индекс поля, начиная с нуля.
/// @return `true` для поддерживаемых скалярных типов и их обёрток `std::optional`.
template <typename T, std::size_t Index> [[nodiscard]] consteval bool field_type_supported() {
  using FieldType = typename[:std::meta::type_of(member_number<T>(Index)):];
  return is_supported_field_type<FieldType>();
}

/// @brief Проверяет допустимость режима обязательности одного поля.
/// @tparam T Тип содержащей поле структуры.
/// @tparam Index Индекс поля, начиная с нуля.
/// @return `false`, если поле `std::optional` помечено как `Required::ERROR`.
template <typename T, std::size_t Index> [[nodiscard]] consteval bool required_policy_valid() {
  using FieldType = typename[:std::meta::type_of(member_number<T>(Index)):];
  constexpr auto metadata = get_metadata<T>();
  return metadata[Index].required_state != Required::ERROR ||
         not optional_value<FieldType>::is_optional;
}

/// @brief Проверяет поддержку типов всех полей структуры свёрткой по индексам.
/// @tparam T Тип содержащей поля структуры.
/// @tparam Is Индексы полей, начиная с нуля.
/// @return `true`, если тип каждого поля поддерживается.
template <typename T, std::size_t... Is>
[[nodiscard]] consteval bool field_types_supported(std::index_sequence<Is...>) {
  return (field_type_supported<T, Is>() and ...);
}

/// @brief Проверяет режим обязательности всех полей структуры свёрткой по индексам.
/// @tparam T Тип содержащей поля структуры.
/// @tparam Is Индексы полей, начиная с нуля.
/// @return `true`, если режим обязательности каждого поля допустим.
template <typename T, std::size_t... Is>
[[nodiscard]] consteval bool required_policies_valid(std::index_sequence<Is...>) {
  return (required_policy_valid<T, Is>() and ...);
}

/// @brief Проверяет уникальность и непрерывность позиций, начиная с единицы.
/// @tparam T Проверяемый тип структуры.
/// @return `true`, если позиции образуют диапазон `[1, число позиционных полей]` без пропусков.
template <typename T> [[nodiscard]] consteval bool positions_are_contiguous() {
  constexpr auto metadata = get_metadata<T>();
  std::size_t count = 0;
  for (const auto &field : metadata) {
    count += field.position.has_value();
    if (field.position and (*field.position == 0 or *field.position > metadata.size())) {
      return false;
    }
  }
  for (std::size_t expected = 1; expected <= count; ++expected) {
    std::size_t matches = 0;
    for (const auto &field : metadata) {
      matches += field.position == expected;
    }
    if (matches != 1) {
      return false;
    }
  }
  return true;
}

/// @brief Проверяет совпадения имён параметров и конфликты со встроенной справкой.
/// @tparam T Проверяемый тип структуры.
/// @return `true`, если длинные и короткие имена уникальны и не занимают `help` или `h`.
template <typename T> [[nodiscard]] consteval bool option_names_are_unique() {
  constexpr auto metadata = get_metadata<T>();
  constexpr auto settings = get_structure_metadata<T>();
  for (std::size_t first = 0; first < metadata.size(); ++first) {
    if (metadata[first].short_name and settings.help != GenerateHelp::OFF and
        *metadata[first].short_name == 'h') {
      return false;
    }
    for (std::size_t second = first + 1; second < metadata.size(); ++second) {
      if (metadata[first].has_long_name and metadata[second].has_long_name and
          metadata[first].long_name.view() == metadata[second].long_name.view()) {
        return false;
      }
      if (metadata[first].short_name and metadata[second].short_name and
          metadata[first].short_name == metadata[second].short_name) {
        return false;
      }
    }
    if (metadata[first].has_long_name and settings.help != GenerateHelp::OFF and
        metadata[first].long_name.view() == "help") {
      return false;
    }
  }
  return true;
}

/// @brief Находит поле по длинному имени параметра.
/// @tparam MetadataArray Массив метаданных полей фиксированного размера.
/// @param metadata Метаданные для поиска.
/// @param name Длинное имя параметра без начальных дефисов.
/// @return Индекс поля или `metadata.size()`, если совпадение не найдено.
template <typename MetadataArray>
[[nodiscard]] constexpr std::size_t find_long_name(const MetadataArray &metadata,
                                                   std::string_view name) {
  for (std::size_t index = 0; index < metadata.size(); ++index) {
    if (metadata[index].has_long_name and metadata[index].long_name.view() == name) {
      return index;
    }
  }
  return metadata.size();
}

/// @brief Находит поле по символу короткого имени параметра.
/// @tparam MetadataArray Массив метаданных полей фиксированного размера.
/// @param metadata Метаданные для поиска.
/// @param name Символ короткого имени.
/// @return Индекс поля или `metadata.size()`, если совпадение не найдено.
template <typename MetadataArray>
[[nodiscard]] constexpr std::size_t find_short_name(const MetadataArray &metadata, char name) {
  for (std::size_t index = 0; index < metadata.size(); ++index) {
    if (metadata[index].short_name == name) {
      return index;
    }
  }
  return metadata.size();
}

/// @brief Определяет поле по токену длинного или короткого параметра.
/// @tparam MetadataArray Массив метаданных полей фиксированного размера.
/// @param metadata Метаданные для поиска.
/// @param argument Токен параметра, например `--count=3` или `-c`.
/// @return Индекс поля или `metadata.size()`, если токен не соответствует известному параметру.
template <typename MetadataArray>
[[nodiscard]] constexpr std::size_t find_option(const MetadataArray &metadata,
                                                std::string_view argument) {
  if (argument.starts_with("--") and argument.size() > 2) {
    argument.remove_prefix(2);
    argument = argument.substr(0, argument.find('='));
    return find_long_name(metadata, argument);
  }
  if (argument.starts_with('-') and argument.size() > 1) {
    argument.remove_prefix(1);
    argument = argument.substr(0, argument.find('='));
    if (argument.size() == 1) {
      return find_short_name(metadata, argument.front());
    }
  }
  return metadata.size();
}

/// @brief Проверяет, соответствует ли токен известному параметру.
/// @tparam MetadataArray Массив метаданных полей фиксированного размера.
/// @param metadata Метаданные для поиска.
/// @param argument Проверяемый токен командной строки.
/// @return `true`, если токен соответствует полю структуры.
template <typename MetadataArray>
[[nodiscard]] constexpr bool is_known_option(const MetadataArray &metadata,
                                             std::string_view argument) {
  return find_option(metadata, argument) != metadata.size();
}

/// @brief Разбирает и присваивает значение одному отражённому полю.
/// @tparam T Тип заполняемой структуры.
/// @tparam Index Индекс поля, начиная с нуля.
/// @param result Заполняемый объект.
/// @param value Текст для разбора.
/// @param switch_value Если значение отсутствует, присваивает `true` логическому полю.
/// @param was_set Устанавливается в `true` после успешного присваивания.
/// @param label Подпись, используемая в уведомлении о неверном значении.
/// @param messages Коллекция уведомлений текущего разбора.
template <typename T, std::size_t Index>
void assign_value(T &result, std::string_view value, bool switch_value, bool &was_set,
                  std::string_view label, ParseMessages &messages) {
  using FieldType = typename[:std::meta::type_of(member_number<T>(Index)):];
  using ValueType = typename optional_value<FieldType>::type;
  if constexpr (std::is_same_v<ValueType, bool>) {
    if (switch_value) {
      result.[:member_number<T>(Index):] = true;
      was_set = true;
      return;
    }
  }

  if (const auto parsed = from_string<FieldType>(value); parsed) {
    result.[:member_number<T>(Index):] = parsed.value();
    was_set = true;
  } else {
    messages.warnings.push_back(
        {ParseEvent::InvalidValue, std::string{label}, std::string{value}, parsed.error()});
  }
}

/// @brief Разбирает и присваивает значение параметра, включая логический флаг без значения.
/// @tparam T Тип заполняемой структуры.
/// @tparam Index Индекс поля, начиная с нуля.
/// @param result Заполняемый объект.
/// @param key Распознанное имя параметра.
/// @param equal_value Значение после `=`, если оно присутствует.
/// @param has_equal_value Показывает, содержит ли токен знак `=`.
/// @param next_value Следующий токен `argv`, если он есть.
/// @param has_next_value Показывает, можно ли использовать следующий токен как значение.
/// @param consume_next Устанавливается, если следующий токен был использован.
/// @param was_set Устанавливается после успешного присваивания.
/// @param messages Коллекция уведомлений текущего разбора.
template <typename T, std::size_t Index>
void assign_option(T &result, std::string_view key, std::string_view equal_value,
                   bool has_equal_value, std::string_view next_value, bool has_next_value,
                   bool &consume_next, bool &was_set, ParseMessages &messages) {
  using FieldType = typename[:std::meta::type_of(member_number<T>(Index)):];
  using ValueType = typename optional_value<FieldType>::type;
  const std::string label = std::format("--{}", key);

  if constexpr (std::is_same_v<ValueType, bool>) {
    if (has_equal_value) {
      assign_value<T, Index>(result, equal_value, false, was_set,
                             std::format("{}={}", label, equal_value), messages);
      return;
    }
    if (has_next_value) {
      if (const auto parsed = from_string<FieldType>(next_value); parsed) {
        result.[:member_number<T>(Index):] = parsed.value();
        was_set = true;
        consume_next = true;
        return;
      }
    }
    assign_value<T, Index>(result, {}, true, was_set, label, messages);
  } else if (has_equal_value) {
    assign_value<T, Index>(result, equal_value, false, was_set,
                           std::format("{}={}", label, equal_value), messages);
  } else if (has_next_value) {
    assign_value<T, Index>(result, next_value, false, was_set, label, messages);
    consume_next = true;
  }
}

/// @brief Разбирает и присваивает один позиционный токен отражённому полю.
/// @tparam T Тип заполняемой структуры.
/// @tparam Index Индекс поля, начиная с нуля.
/// @param result Заполняемый объект.
/// @param value Текст позиционного аргумента.
/// @param was_set Устанавливается после успешного присваивания.
/// @param messages Коллекция уведомлений текущего разбора.
template <typename T, std::size_t Index>
void assign_positional(T &result, std::string_view value, bool &was_set, ParseMessages &messages) {
  constexpr auto metadata = get_metadata<T>();
  const auto label = metadata[Index].long_name.view();
  assign_value<T, Index>(result, value, false, was_set, label, messages);
}

} // namespace detail

/// @brief Печатает сформированную справку по параметрам структуры.
/// @tparam T Тип структуры, аннотации полей которой задают параметры.
/// @param program_name Имя программы для строки использования.
/// @param selected Канонические имена параметров или позиционных полей для выборочного вывода.
/// @param selected_only Если `true`, выводятся только элементы из @p selected.
/// @details В режиме `GenerateHelp::MANUAL` показываются только поля с аннотацией `help`.
/// Режим `OFF` отключает встроенный параметр справки, а `AUTO` включает все именованные и
/// позиционные поля. Эта функция только печатает справку; автоматическая обработка `--help` и
/// `-h` выполняется функцией @ref parse_args.
template <typename T>
void print_help(std::string_view program_name, const std::vector<std::string_view> &selected = {},
                bool selected_only = false) {
  constexpr auto metadata = detail::get_metadata<T>();
  constexpr auto settings = detail::get_structure_metadata<T>();

  std::println("Usage: {} [options]", program_name);
  std::println("Options:");
  for (const auto &m : metadata) {
    if (settings.help == GenerateHelp::MANUAL and not m.has_help) {
      continue;
    }

    const bool matches =
        (m.has_long_name and std::ranges::find(selected, m.long_name.view()) != selected.end()) or
        (m.position and std::ranges::find(selected, m.field_name.view()) != selected.end()) or
        (m.short_name and std::ranges::find_if(selected, [&](auto name) {
                            return name.size() == 1 and name.front() == *m.short_name;
                          }) != selected.end());
    if (selected_only and not matches) {
      continue;
    }
    if (not m.has_long_name and not m.position and not m.short_name) {
      continue;
    }

    const auto description = m.has_help ? m.help_text.view() : std::string_view{};
    if (m.has_long_name) {
      const auto short_part = m.short_name ? std::format("-{}, ", *m.short_name) : "";
      std::println("  {}--{:<20} {}", short_part, m.long_name.view(), description);
    } else if (m.short_name) {
      std::println("  -{}, {:<20} {}", *m.short_name, "", description);
    }
    if (m.position) {
      std::println("      <{}>                  {}", *m.position, description);
    }
  }
  if (not selected_only and settings.help != GenerateHelp::OFF) {
    std::println("  -h, --help               Show this help");
  } else if (selected_only and selected.empty()) {
    std::println("  No matching options.");
  }
}

/// @brief Описывает результат @ref parse_args, при котором значение структуры не возвращено.
struct ParseError {
  /// @brief Категория результата разбора.
  enum class Kind {
    HelpRequested,   ///< Справка напечатана вместо результата разбора.
    RequiredMissing, ///< Не заданы одно или несколько полей с `required{Required::ERROR}`.
    WarningsAsErrors ///< Режим строгого разбора превратил предупреждения в ошибку.
  };

  /// @brief Категория результата.
  Kind kind;

  using Messages = ParseMessages;

  /// @brief Текстовое описание справки или отсутствующих обязательных полей.
  Messages message;
};

/// @brief Успешный результат разбора вместе с некритичными уведомлениями.
/// @tparam T Тип разобранной структуры.
template <typename T> struct ParseResult {
  /// @brief Заполненная структура.
  T value;

  /// @brief Информационные сообщения и предупреждения, возникшие во время разбора.
  ParseMessages messages;
};

namespace utils {
/// @brief Возвращает стандартное описание события разбора.
/// @param event Тип события.
/// @return Краткое описание события на русском языке.
[[nodiscard]] inline std::string_view describe(ParseEvent event) {
  switch (event) {
  case ParseEvent::HelpRequested:
    return "Запрошена справка";
  case ParseEvent::InvalidValue:
    return "Не удалось преобразовать значение параметра";
  case ParseEvent::RequiredMessage:
    return "Не задано поле, требующее уведомления";
  case ParseEvent::RequiredMissing:
    return "Не задано обязательное поле";
  }
  return "Неизвестное событие разбора";
}

/// @brief Формирует стандартный текст уведомления с контекстом события.
/// @param notification Событие и связанные с ним имя поля, значение и подробности.
/// @return Готовый к показу пользователю текст.
[[nodiscard]] inline std::string describe(const ParseNotification &notification) {
  switch (notification.event) {
  case ParseEvent::HelpRequested:
    return std::string{describe(notification.event)};
  case ParseEvent::InvalidValue:
    return std::format("{} «{}»: {}", describe(notification.event), notification.subject,
                       notification.detail);
  case ParseEvent::RequiredMessage:
  case ParseEvent::RequiredMissing:
    if (not notification.detail.empty()) {
      return notification.detail;
    }
    return std::format("{} «{}»", describe(notification.event), notification.subject);
  }
  return std::string{describe(notification.event)};
}
} // namespace utils

/// @brief Разбирает аргументы командной строки и заполняет структуру @p T.
///
/// Поддерживаемые форматы параметров:
/// - `--поле=значение`
/// - `--поле значение`
/// - `-п значение` и `-п=значение`, где `п` — явно заданная или сгенерированная короткая буква.
///
/// Механизм работы:
/// 1. На этапе компиляции рефлексия получает публичные нестатические поля структуры и строит для
///    каждого поля метаданные с учётом структурных и полевых аннотаций.
/// 2. До разбора аргументов проверяются поддерживаемость типов, уникальность имён, корректность
///    позиционной нумерации и допустимость политик `required`.
/// 3. Во время выполнения каждый распознанный ключ сопоставляется с метаданными поля.
/// 4. Значение преобразуется функцией @ref from_string и записывается в поле через сплайсинг
///    `result.[:member:]`.
///
/// Правила обработки аргументов:
/// - Параметр `--help` или `-h` печатает справку и возвращает ошибку с типом
///   `ParseError::Kind::HelpRequested`. Если одновременно указаны опции, справка ограничивается
///   распознанными опциями из командной строки.
/// - После отдельного токена `--` все последующие токены считаются позиционными.
/// - Распознанный bare-токен (не являющийся известной опцией) записывается в поле с очередной
///   аннотацией `position`. Позиции начинаются с 1, должны быть уникальными и идти без пропусков.
/// - Неизвестные длинные параметры `--имя` игнорируются. Неизвестные короткие параметры и прочие
///   bare-токены могут быть использованы как позиционные аргументы; без подходящего поля они
///   игнорируются.
/// - При повторении параметра сохраняется последнее успешно разобранное значение.
/// - Для `bool` отсутствие значения означает `true`; явное значение разбирается как обычное поле.
/// - Ошибка преобразования печатает предупреждение в `stderr` и не изменяет текущее значение поля.
/// - Незаданные `std::optional` остаются пустыми. `required{Required::MESSAGE}` печатает сообщение,
///   но не меняет успешный результат; отсутствие поля с `Required::ERROR` возвращает ошибку
///   `ParseError::Kind::RequiredMissing`.
///
/// @tparam T Тип структуры-результата. Поля должны иметь поддерживаемые скалярные типы или быть
/// `std::optional` от таких типов; вложенные структуры не поддерживаются.
/// @param argc Количество аргументов командной строки, переданное в `main`.
/// @param argv Массив аргументов командной строки, переданный в `main`.
/// @tparam WarningsAreErrors Если `true`, успешный результат не возвращается при наличии
/// предупреждений; они доступны в `ParseError::message.warnings`.
/// @return `std::expected<ParseResult<T>, ParseError>`: заполненная структура вместе с
/// уведомлениями либо ошибка разбора.
///
/// @note Имена генерируются согласно аннотациям `generate_names`, `generate_short_names` и
/// `generate_help`. Явные полевые аннотации имеют приоритет в режимах, которые их учитывают.
/// @warning Повторяющиеся имена, конфликт со встроенными `--help`/`-h`, неверные позиции,
/// неподдерживаемые типы, вложенные структуры и `required{Required::ERROR}` на `std::optional`
/// вызывают ошибку компиляции.
template <typename T, bool WarningsAreErrors = false>
[[nodiscard]] std::expected<ParseResult<T>, ParseError> parse_args(int argc, char **argv) {
  constexpr auto metadata = detail::get_metadata<T>();
  constexpr auto settings = detail::get_structure_metadata<T>();
  constexpr auto sequence = std::make_index_sequence<detail::count_fields<T>()>{};

  static_assert(detail::field_types_supported<T>(sequence),
                "parse_args: nested structures and unsupported field types are not supported");
  static_assert(detail::required_policies_valid<T>(sequence),
                "parse_args: required(ERROR) cannot be used with std::optional fields");
  static_assert(detail::positions_are_contiguous<T>(),
                "parse_args: position annotations must be unique and contiguous from 1");
  static_assert(detail::option_names_are_unique<T>(),
                "parse_args: duplicate option names or reserved short name '-h'");

  if (settings.help != GenerateHelp::OFF) {
    bool help_requested = false;
    for (int index = 1; index < argc; ++index) {
      const std::string_view argument{argv[index]};
      help_requested = help_requested or argument == "--help" or argument == "-h";
    }
    if (help_requested) {
      std::vector<std::string_view> selected;
      bool selected_only = false;
      for (int index = 1; index < argc; ++index) {
        std::string_view argument{argv[index]};
        if (argument == "--help" or argument == "-h") {
          continue;
        }
        if (argument.starts_with('-')) {
          selected_only = true;
        }
        const auto field_index = detail::find_option(metadata, argument);
        if (field_index == metadata.size()) {
          continue;
        }
        const auto equals = argument.find('=');
        argument = argument.substr(argument.starts_with("--") ? 2 : 1,
                                   equals == std::string_view::npos
                                       ? std::string_view::npos
                                       : equals - (argument.starts_with("--") ? 2 : 1));
        if (metadata[field_index].has_long_name) {
          selected.push_back(metadata[field_index].long_name.view());
        } else {
          selected.push_back(argument);
        }
      }
      print_help<T>(argc > 0 ? argv[0] : "program", selected, selected_only);
      ParseMessages messages;
      messages.infos.push_back({ParseEvent::HelpRequested, {}, {}, {}});
      return std::unexpected(ParseError{ParseError::Kind::HelpRequested, std::move(messages)});
    }
  }

  T result{};
  ParseMessages messages;
  std::array<bool, detail::count_fields<T>()> field_was_set{};
  std::size_t positional_count = 0;
  for (const auto &field : metadata) {
    positional_count += field.position.has_value();
  }

  bool positional_only = false;
  std::size_t next_position = 1;
  for (int index = 1; index < argc; ++index) {
    const std::string_view argument{argv[index]};
    if (not positional_only and argument == "--") {
      positional_only = true;
      continue;
    }

    if (not positional_only and argument.starts_with("--") and argument.size() > 2) {
      std::string_view body = argument.substr(2);
      const auto equals = body.find('=');
      const bool has_equal_value = equals != std::string_view::npos;
      const std::string_view key = body.substr(0, equals);
      const std::string_view equal_value = has_equal_value ? body.substr(equals + 1) : "";
      const auto field_index = detail::find_long_name(metadata, key);
      if (field_index == metadata.size()) {
        continue;
      }

      const std::string_view next_value = index + 1 < argc ? argv[index + 1] : "";
      const bool has_next_value = not has_equal_value and index + 1 < argc and
                                  next_value != "--" and not next_value.starts_with("--") and
                                  not detail::is_known_option(metadata, next_value);
      bool consume_next = false;
      [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        (
            [&] {
              if (field_index == Is) {
                detail::assign_option<T, Is>(result, key, equal_value, has_equal_value, next_value,
                                             has_next_value, consume_next, field_was_set[Is],
                                             messages);
              }
            }(),
            ...);
      }(sequence);
      if (consume_next) {
        ++index;
      }
      continue;
    }

    if (not positional_only and argument.starts_with('-') and argument.size() > 1) {
      const auto field_index = detail::find_option(metadata, argument);
      if (field_index != metadata.size()) {
        std::string_view body = argument.substr(1);
        const auto equals = body.find('=');
        const bool has_equal_value = equals != std::string_view::npos;
        const std::string_view key = body.substr(0, equals);
        const std::string_view equal_value = has_equal_value ? body.substr(equals + 1) : "";
        const std::string_view next_value = index + 1 < argc ? argv[index + 1] : "";
        const bool has_next_value = not has_equal_value and index + 1 < argc and
                                    next_value != "--" and not next_value.starts_with("--") and
                                    not detail::is_known_option(metadata, next_value);
        bool consume_next = false;
        [&]<std::size_t... Is>(std::index_sequence<Is...>) {
          (
              [&] {
                if (field_index == Is) {
                  detail::assign_option<T, Is>(result, key, equal_value, has_equal_value,
                                               next_value, has_next_value, consume_next,
                                               field_was_set[Is], messages);
                }
              }(),
              ...);
        }(sequence);
        if (consume_next) {
          ++index;
        }
        continue;
      }
    }

    if (next_position <= positional_count) {
      std::size_t field_index = metadata.size();
      for (std::size_t candidate = 0; candidate < metadata.size(); ++candidate) {
        if (metadata[candidate].position == next_position) {
          field_index = candidate;
          break;
        }
      }
      if (field_index != metadata.size()) {
        [&]<std::size_t... Is>(std::index_sequence<Is...>) {
          (
              [&] {
                if (field_index == Is) {
                  detail::assign_positional<T, Is>(result, argument, field_was_set[Is], messages);
                }
              }(),
              ...);
        }(sequence);
      }
      ++next_position;
    }
  }

  for (std::size_t index = 0; index < metadata.size(); ++index) {
    if (field_was_set[index] or metadata[index].required_state == Required::NO) {
      continue;
    }
    std::string message{metadata[index].required_message.view()};
    if (message.empty()) {
      message = metadata[index].has_long_name
                    ? std::format("--{} is required", metadata[index].long_name.view())
                : metadata[index].position
                    ? std::format("position {} is required", *metadata[index].position)
                    : std::format("field '{}' is required", metadata[index].field_name.view());
    }
    if (metadata[index].required_state == Required::MESSAGE) {
      messages.infos.push_back({ParseEvent::RequiredMessage,
                                std::string{metadata[index].field_name.view()},
                                {},
                                message});
    } else {
      messages.errors.push_back({ParseEvent::RequiredMissing,
                                 std::string{metadata[index].field_name.view()},
                                 {},
                                 message});
    }
  }
  if (not messages.errors.empty()) {
    return std::unexpected(ParseError{ParseError::Kind::RequiredMissing, std::move(messages)});
  }
  if constexpr (WarningsAreErrors) {
    if (not messages.warnings.empty()) {
      return std::unexpected(ParseError{ParseError::Kind::WarningsAsErrors, std::move(messages)});
    }
  }
  return ParseResult<T>{std::move(result), std::move(messages)};
}

namespace utils {
/// @brief Выводит все поля объекта в стандартный поток вывода.
/// Для каждого нестатического поля T выводится строка вида `имя: значение`. Порядок вывода
/// соответствует порядку объявления полей.
/// @tparam T Тип объекта.
/// @param obj Объект для вывода.
template <typename T> void print_members(const T &obj) {
  [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    (std::println("{}: {}", std::meta::identifier_of(detail::member_number<T>(Is)),
                  obj.[:detail::member_number<T>(Is):]),
     ...);
  }(std::make_index_sequence<detail::count_fields<T>()>{});
}
} // namespace utils
} // namespace arguments
