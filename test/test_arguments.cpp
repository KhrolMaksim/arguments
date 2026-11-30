#include <gtest/gtest.h>

#include <arguments.hpp>
#include <stdexcept>

/// @defgroup tests_arguments_hpp arguments.hpp Tests
/// @brief Тесты публичного API arguments.hpp: compile-time рефлексия и парсинг.
/// @{

struct Args {
  std::vector<std::string> storage;
  std::vector<char *> ptrs;

  Args(std::initializer_list<std::string_view> args) {
    storage.emplace_back("test");
    for (auto sv : args) {
      storage.emplace_back(sv);
    }
    for (auto &s : storage) {
      ptrs.push_back(s.data());
    }
  }

  int argc() const {
    return static_cast<int>(ptrs.size());
  }
  char **argv() {
    return ptrs.data();
  }
};

struct Empty {};
struct Single {
  int x;
};
struct Full {
  std::string name;
  int count;
  bool flag;
  double ratio;
};
struct Integers {
  int i;
  long l;
  short s;
};
struct OptionalFields {
  std::optional<int> count;
  std::optional<std::string> name;
  std::optional<bool> enabled;
};

consteval std::size_t tuple_arity(std::meta::info t) {
  return std::meta::template_arguments_of(t).size();
}

/// @defgroup tests_count_fields arguments::detail::count_fields
/// @ingroup tests_arguments_hpp
/// @brief `arguments::detail::count_fields<T>()` количество нестатических полей структуры T.
///
/// Вычисляется на этапе компиляции:
/// @code
/// static_assert(arguments::detail::count_fields<MyStruct>() == 3);
/// std::size_t n = arguments::detail::count_fields<MyStruct>(); // также работает в runtime
/// @endcode
/// @{

/// @brief Пустая структура без полей возвращает 0.
TEST(CountFields, EmptyStruct) {
  static_assert(arguments::detail::count_fields<Empty>() == 0);
  EXPECT_EQ(arguments::detail::count_fields<Empty>(), 0u);
}

/// @brief Структура с одним полем возвращает 1.
TEST(CountFields, SingleField) {
  static_assert(arguments::detail::count_fields<Single>() == 1);
  EXPECT_EQ(arguments::detail::count_fields<Single>(), 1u);
}

/// @brief Структура с несколькими полями возвращает их точное количество.
TEST(CountFields, MultipleFields) {
  static_assert(arguments::detail::count_fields<Full>() == 4);
  EXPECT_EQ(arguments::detail::count_fields<Full>(), 4u);
}

/// @}

/// @defgroup tests_member_access member_number / member_named
/// @ingroup tests_arguments_hpp
/// @brief Доступ к полям структуры через C++26 рефлексию и сплайсинг.
///
/// `arguments::detail::member_number<T>(n)` отражение n-го поля (0-based).
/// `arguments::detail::member_named<T>(name)` поиск поля по имени на этапе компиляции.
/// Оба возвращают `std::meta::info`, пригодный для сплайсинга:
/// @code
/// constexpr auto f = arguments::detail::member_named<MyStruct>("field");
/// obj.[:f:] = value; // запись
/// auto v = obj.[:f:]; // чтение
/// @endcode
/// @{

/// @brief Поля возвращаются в порядке объявления.
TEST(MemberAccess, FieldOrderMatchesDeclaration) {
  constexpr auto f0 = arguments::detail::member_number<Full>(0);
  constexpr auto f1 = arguments::detail::member_number<Full>(1);
  constexpr auto f2 = arguments::detail::member_number<Full>(2);
  constexpr auto f3 = arguments::detail::member_number<Full>(3);

  static_assert(std::meta::identifier_of(f0) == "name");
  static_assert(std::meta::identifier_of(f1) == "count");
  static_assert(std::meta::identifier_of(f2) == "flag");
  static_assert(std::meta::identifier_of(f3) == "ratio");

  EXPECT_EQ(std::meta::identifier_of(f0), "name");
  EXPECT_EQ(std::meta::identifier_of(f1), "count");
  EXPECT_EQ(std::meta::identifier_of(f2), "flag");
  EXPECT_EQ(std::meta::identifier_of(f3), "ratio");
}

/// @brief Сплайсинг по имени позволяет читать значение поля.
TEST(MemberAccess, SpliceReadViaName) {
  constexpr auto count_field = arguments::detail::member_named<Full>("count");
  static_assert(std::meta::identifier_of(count_field) == "count");

  Full obj{"hello", 42, true, 3.14};
  EXPECT_EQ(obj.[:count_field:], 42);
}

/// @brief Сплайсинг по имени позволяет записывать значение поля.
TEST(MemberAccess, SpliceWriteViaName) {
  constexpr auto count_field = arguments::detail::member_named<Full>("count");
  Full obj{"", 0, false, 0.0};
  obj.[:count_field:] = 99;
  EXPECT_EQ(obj.count, 99);
}

/// @brief Сплайсинг работает для поля типа `std::string`.
TEST(MemberAccess, SpliceStringField) {
  constexpr auto name_field = arguments::detail::member_named<Full>("name");
  Full obj{"world", 0, false, 0.0};
  EXPECT_EQ(obj.[:name_field:], "world");
}

/// @brief Сплайсинг работает для поля типа `bool`.
TEST(MemberAccess, SpliceBoolField) {
  constexpr auto flag_field = arguments::detail::member_named<Full>("flag");
  Full obj{"", 0, true, 0.0};
  EXPECT_TRUE(obj.[:flag_field:]);
}

/// @brief Сплайсинг работает для поля типа `double`.
TEST(MemberAccess, SpliceDoubleField) {
  constexpr auto ratio_field = arguments::detail::member_named<Full>("ratio");
  Full obj{"", 0, false, 2.71};
  EXPECT_DOUBLE_EQ(obj.[:ratio_field:], 2.71);
}

/// @}

/// @defgroup tests_from_string arguments::detail::from_string
/// @ingroup tests_arguments_hpp
/// @brief `arguments::detail::from_string<T>(sv)` конвертация строки в значение типа T.
///
/// Поддерживаемые типы: `std::string`, `bool`, целые, вещественные и `std::optional<T>`.
/// @code
/// int n = arguments::detail::from_string<int>("42");
/// bool b = arguments::detail::from_string<bool>("yes"); // true
/// @endcode
/// @{

/// @brief Строка конвертируется в `std::string` без изменений.
TEST(FromString, String) {
  EXPECT_EQ(arguments::detail::from_string<std::string>("hello").value(), "hello");
  EXPECT_EQ(arguments::detail::from_string<std::string>("").value(), "");
  EXPECT_EQ(arguments::detail::from_string<std::string>("123").value(), "123");
}

/// @brief `"true"`, `"True"`, `"1"`, `"yes"`, `"Yes"` распознаются как `true`.
TEST(FromString, BoolTrueValues) {
  EXPECT_TRUE(arguments::detail::from_string<bool>("true").value());
  EXPECT_TRUE(arguments::detail::from_string<bool>("True").value());
  EXPECT_TRUE(arguments::detail::from_string<bool>("1").value());
  EXPECT_TRUE(arguments::detail::from_string<bool>("yes").value());
  EXPECT_TRUE(arguments::detail::from_string<bool>("Yes").value());
}

/// @brief `"false"`, `"False"`, `"0"`, `"no"`, `"No"` распознаются как `false`.
TEST(FromString, BoolFalseValues) {
  EXPECT_FALSE(arguments::detail::from_string<bool>("false").value());
  EXPECT_FALSE(arguments::detail::from_string<bool>("False").value());
  EXPECT_FALSE(arguments::detail::from_string<bool>("0").value());
  EXPECT_FALSE(arguments::detail::from_string<bool>("no").value());
  EXPECT_FALSE(arguments::detail::from_string<bool>("No").value());
}

/// @brief Всё прочее, включая пустую строку, распознаются как ошибочные.
TEST(FromString, BoolInvalidValues) {
  EXPECT_FALSE(arguments::detail::from_string<bool>("").has_value());
  EXPECT_FALSE(arguments::detail::from_string<bool>("maybe").has_value());
}

/// @brief Корректные целые строки разбираются без ошибок.
TEST(FromString, IntValidInput) {
  EXPECT_EQ(arguments::detail::from_string<int>("0").value(), 0);
  EXPECT_EQ(arguments::detail::from_string<int>("42").value(), 42);
  EXPECT_EQ(arguments::detail::from_string<int>("-7").value(), -7);
  EXPECT_EQ(arguments::detail::from_string<int>("2147483647").value(), 2147483647);
}

/// @brief Частичный разбор (`"12abc"`) и нецелые строки бросают исключение.
///
/// Вся строка должна быть потреблена `"12abc"` не является корректным целым.
TEST(FromString, IntInvalidInputThrows) {
  EXPECT_FALSE(arguments::detail::from_string<int>("abc").has_value());
  EXPECT_FALSE(arguments::detail::from_string<int>("").has_value());
  EXPECT_FALSE(arguments::detail::from_string<int>("1.5").has_value());
  EXPECT_FALSE(arguments::detail::from_string<int>("12abc").has_value());
}

/// @brief Тип `long` разбирается корректно, включая отрицательные значения.
TEST(FromString, Long) {
  EXPECT_EQ(arguments::detail::from_string<long>("100").value(), 100L);
  EXPECT_EQ(arguments::detail::from_string<long>("-1").value(), -1L);
}

/// @brief Тип `double` разбирается, включая экспоненциальную запись.
TEST(FromString, Double) {
  EXPECT_DOUBLE_EQ(arguments::detail::from_string<double>("3.14").value(), 3.14);
  EXPECT_DOUBLE_EQ(arguments::detail::from_string<double>("0.0").value(), 0.0);
  EXPECT_DOUBLE_EQ(arguments::detail::from_string<double>("-1.5").value(), -1.5);
  EXPECT_DOUBLE_EQ(arguments::detail::from_string<double>("1e10").value(), 1e10);
}

/// @brief Тип `float` разбирается с корректным приведением.
TEST(FromString, Float) {
  EXPECT_FLOAT_EQ(arguments::detail::from_string<float>("1.5").value(), 1.5f);
}

/// @brief Optional оборачивает успешное преобразование базового типа.
TEST(FromString, OptionalValue) {
  const auto parsed_int = arguments::detail::from_string<std::optional<int>>("42");
  ASSERT_TRUE(parsed_int.has_value());
  ASSERT_TRUE(parsed_int->has_value());
  EXPECT_EQ(parsed_int->value(), 42);

  const auto parsed_string = arguments::detail::from_string<std::optional<std::string>>("hello");
  ASSERT_TRUE(parsed_string.has_value());
  ASSERT_TRUE(parsed_string->has_value());
  EXPECT_EQ(parsed_string->value(), "hello");
}

/// @brief Ошибка преобразования базового типа сохраняется для optional.
TEST(FromString, OptionalInvalidValue) {
  const auto parsed = arguments::detail::from_string<std::optional<int>>("not-a-number");
  ASSERT_FALSE(parsed.has_value());
  EXPECT_FALSE(parsed.error().empty());
}

/// @}

/// @defgroup tests_parse_args parse_args
/// @ingroup tests_arguments_hpp
/// @brief ` arguments::parse_args<T>(argc, argv)` заполнение структуры из аргументов CLI.
///
/// Поддерживаемые форматы: `--key=value` и `--key value`.
/// Неизвестные ключи игнорируются. При дублировании побеждает последнее значение.
/// @code
/// struct Config { std::string host; int port; bool verbose; };
/// auto cfg =  arguments::parse_args<Config>(argc, argv);
/// // ./app --host=localhost --port=8080 --verbose=true
/// @endcode
/// @{

/// @brief Формат `--key=value` заполняет все поля структуры.
TEST(ParseArgs, KeyEqualsValueAllFields) {
  Args a{"--name=Alice", "--count=7", "--flag=true", "--ratio=2.5"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "Alice");
  EXPECT_EQ(r.count, 7);
  EXPECT_TRUE(r.flag);
  EXPECT_DOUBLE_EQ(r.ratio, 2.5);
}

/// @brief Незаданные поля сохраняют значение по умолчанию.
TEST(ParseArgs, KeyEqualsValuePartialFields) {
  Args a{"--count=10"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "");
  EXPECT_EQ(r.count, 10);
  EXPECT_FALSE(r.flag);
  EXPECT_DOUBLE_EQ(r.ratio, 0.0);
}

/// @brief Строковое значение с пробелом передаётся через `--key=value` без потерь.
TEST(ParseArgs, StringValueWithSpaces) {
  Args a{"--name=hello world"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());
  EXPECT_EQ(r.name, "hello world");
}

/// @brief Пустое значение через `--key=` устанавливает пустую строку.
TEST(ParseArgs, EmptyValueViaEquals) {
  Args a{"--name="};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());
  EXPECT_EQ(r.name, "");
}

/// @brief Формат `--key value` (через пробел) заполняет все поля.
TEST(ParseArgs, SeparatedKeyValueAllFields) {
  Args a{"--name", "Bob", "--count", "3", "--flag", "1", "--ratio", "0.1"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "Bob");
  EXPECT_EQ(r.count, 3);
  EXPECT_TRUE(r.flag);
  EXPECT_NEAR(r.ratio, 0.1, 1e-9);
}

/// @brief Оба формата можно смешивать в одной командной строке.
TEST(ParseArgs, MixedFormats) {
  Args a{"--name", "Carol", "--count=99"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "Carol");
  EXPECT_EQ(r.count, 99);
}

/// @brief Ключ в конце argv без значения игнорируется, поле не изменяется.
TEST(ParseArgs, KeyAtEndWithoutValueIsIgnored) {
  Args a{"--count=5", "--name"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.count, 5);
  EXPECT_EQ(r.name, "");
}

/// @brief Пустой argv возвращает структуру со значениями по умолчанию.
TEST(ParseArgs, EmptyArgvReturnsDefaultValues) {
  Args a{};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "");
  EXPECT_EQ(r.count, 0);
  EXPECT_FALSE(r.flag);
  EXPECT_DOUBLE_EQ(r.ratio, 0.0);
}

/// @brief Аргументы без префикса `--` игнорируются полностью.
TEST(ParseArgs, ArgsWithoutDoubleDashAreIgnored) {
  Args a{"name=Alice", "--count=5", "count=64", "--flag"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "");
  EXPECT_EQ(r.count, 5);
  EXPECT_TRUE(r.flag);
}

/// @brief bool флаг без значения не поглощает следующий аргумент.
TEST(ParseArgs, BooleanFlagDoesNotConsumeFollowingOption) {
  Args a{"--flag", "--count=5"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_TRUE(r.flag);
  EXPECT_EQ(r.count, 5);
}

/// @brief Неполная опция не поглощает следующий аргумент-опцию.
TEST(ParseArgs, OptionWithoutValueDoesNotConsumeFollowingOption) {
  Args a{"--count", "--flag"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.count, 0);
  EXPECT_TRUE(r.flag);
}

/// @brief bool значение в формате `--key value` разбирается так же, как через `=`.
TEST(ParseArgs, SeparatedBooleanFalseValue) {
  Args a{"--flag", "false"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_FALSE(r.flag);
}

TEST(ParseArgs, SeparatedBooleanTrueValue) {
  Args a{"--flag", "true"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_TRUE(r.flag);
}

/// @brief Включенные короткие имена используют первые буквы полей.
TEST(ParseArgs, AutomaticShortNames) {
  Args a{"-n=Alice", "-c", "7", "-f", "-r", "2.5"};
  auto r = arguments::parse_args<Full, true>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "Alice");
  EXPECT_EQ(r.count, 7);
  EXPECT_TRUE(r.flag);
  EXPECT_DOUBLE_EQ(r.ratio, 2.5);
}

/// @brief Выключенные короткие имена не используют первые буквы полей.
TEST(ParseArgs, DisabledShortNames) {
  Args a{"-n=Alice", "-c", "7", "-f", "-r", "2.5"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "");
  EXPECT_EQ(r.count, 0);
  EXPECT_FALSE(r.flag);
  EXPECT_DOUBLE_EQ(r.ratio, 0.0);
}

/// @brief Короткий синтаксис не мешает длинным ключам и не принимает полное имя после одного '-'.
TEST(ParseArgs, ShortNamesKeepLongOptionsAndRequireSingleCharacter) {
  Args a{"-name=ignored", "--count=5", "-f=false"};
  auto r = arguments::parse_args<Full, true>(a.argc(), a.argv());

  EXPECT_EQ(r.name, "");
  EXPECT_EQ(r.count, 5);
  EXPECT_FALSE(r.flag);
}

/// @brief Неизвестные ключи не вызывают ошибку и игнорируются.
TEST(ParseArgs, UnknownKeysAreIgnored) {
  Args a{"--unknown=123", "--count=7", "--nonexistent", "xyz"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());

  EXPECT_EQ(r.count, 7);
  EXPECT_EQ(r.name, "");
}

/// @brief При дублировании ключа побеждает последнее переданное значение.
TEST(ParseArgs, DuplicateKeyLastValueWins) {
  Args a{"--count=1", "--count=2", "--count=3"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());
  EXPECT_EQ(r.count, 3);
}

/// @brief Для `bool` истинными считаются `"true"`, `"1"`, `"yes"`.
TEST(ParseArgs, BoolTrueVariants) {
  for (const char *val : {"true", "1", "yes"}) {
    Args a{std::string{"--flag="} + val};
    auto r = arguments::parse_args<Full>(a.argc(), a.argv());
    EXPECT_TRUE(r.flag) << "failed for value: " << val;
  }
}

/// @brief Для `bool` ложными считаются `"false"`, `"0"`, `"no"` и прочие строки.
TEST(ParseArgs, BoolFalseVariants) {
  for (const char *val : {"false", "0", "no"}) {
    Args a{std::string{"--flag="} + val};
    auto r = arguments::parse_args<Full>(a.argc(), a.argv());
    EXPECT_FALSE(r.flag) << "failed for value: " << val;
  }
}

TEST(ParseArgs, InvalidBoolValueLeavesDefault) {
  Args a{"--flag=maybe"};
  auto r = arguments::parse_args<Full>(
      a.argc(), a.argv()); // Выполниться вывод о невозможности преобразования.
  EXPECT_FALSE(r.flag);    // В данном случае false, так как он стандартный для типа bool.
}

/// @brief Отрицательные целые числа разбираются корректно.
TEST(ParseArgs, NegativeInt) {
  Args a{"--count=-42"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());
  EXPECT_EQ(r.count, -42);
}

/// @brief Отрицательные вещественные числа разбираются корректно.
TEST(ParseArgs, NegativeDouble) {
  Args a{"--ratio=-3.14"};
  auto r = arguments::parse_args<Full>(a.argc(), a.argv());
  EXPECT_DOUBLE_EQ(r.ratio, -3.14);
}

/// @brief Целые поля разных размеров (`int`, `long`, `short`) разбираются корректно.
TEST(ParseArgs, MixedIntegerSizes) {
  Args a{"--i=10", "--l=200", "--s=3"};
  auto r = arguments::parse_args<Integers>(a.argc(), a.argv());

  EXPECT_EQ(r.i, 10);
  EXPECT_EQ(r.l, 200L);
  EXPECT_EQ(r.s, 3);
}

/// @brief Optional поля заполняются через конвертацию базового типа.
TEST(ParseArgs, OptionalFields) {
  Args a{"--count=42", "--name=Alice", "--enabled=false"};
  auto r = arguments::parse_args<OptionalFields>(a.argc(), a.argv());

  ASSERT_TRUE(r.count.has_value());
  EXPECT_EQ(r.count.value(), 42);
  ASSERT_TRUE(r.name.has_value());
  EXPECT_EQ(r.name.value(), "Alice");
  ASSERT_TRUE(r.enabled.has_value());
  EXPECT_FALSE(r.enabled.value());
}

/// @brief Optional bool-поле может задаваться как флаг без значения.
TEST(ParseArgs, OptionalBooleanSwitch) {
  Args a{"--enabled"};
  auto r = arguments::parse_args<OptionalFields>(a.argc(), a.argv());

  ASSERT_TRUE(r.enabled.has_value());
  EXPECT_TRUE(r.enabled.value());
}

/// @brief Неуказанные optional поля остаются пустыми, ошибки не заполняют поле.
TEST(ParseArgs, OptionalFieldsRemainEmptyWhenMissingOrInvalid) {
  Args a{"--count=invalid"};
  auto r = arguments::parse_args<OptionalFields>(a.argc(), a.argv());

  EXPECT_FALSE(r.count.has_value());
  EXPECT_FALSE(r.name.has_value());
}

/// @brief Required-режим возвращает структуру только после установки всех обычных полей.
TEST(ParseArgs, RequiredFieldsAllProvided) {
  Args a{"--name=Alice", "--count=7", "--flag", "--ratio=2.5"};
  auto r = arguments::parse_args<Full, false, true>(a.argc(), a.argv());

  ASSERT_TRUE(r.has_value());
  EXPECT_EQ(r->name, "Alice");
  EXPECT_EQ(r->count, 7);
  EXPECT_TRUE(r->flag);
  EXPECT_DOUBLE_EQ(r->ratio, 2.5);
}

/// @brief Required-режим сообщает имена неустановленных обычных полей.
TEST(ParseArgs, RequiredFieldsMissing) {
  Args a{"--name=Alice", "--count=7"};
  auto r = arguments::parse_args<Full, false, true>(a.argc(), a.argv());

  ASSERT_FALSE(r.has_value());
  EXPECT_NE(r.error().find("flag"), std::string::npos);
  EXPECT_NE(r.error().find("ratio"), std::string::npos);
}

/// @brief Ошибка преобразования не считается установкой обязательного поля.
TEST(ParseArgs, RequiredFieldWithInvalidValue) {
  Args a{"--name=Alice", "--count=invalid", "--flag", "--ratio=2.5"};
  auto r = arguments::parse_args<Full, false, true>(a.argc(), a.argv());

  ASSERT_FALSE(r.has_value());
  EXPECT_NE(r.error().find("count"), std::string::npos);
}

/// @brief В required-режиме optional-поля могут оставаться незаданными.
TEST(ParseArgs, RequiredFieldsIgnoreOptionalFields) {
  Args a{};
  auto r = arguments::parse_args<OptionalFields, false, true>(a.argc(), a.argv());

  ASSERT_TRUE(r.has_value());
  EXPECT_FALSE(r->count.has_value());
  EXPECT_FALSE(r->name.has_value());
  EXPECT_FALSE(r->enabled.has_value());
}

/// @}

/// @defgroup tests_struct_to_tuple arguments::detail::type_struct_to_tuple
/// @ingroup tests_arguments_hpp
/// @brief `arguments::detail::type_struct_to_tuple(^^T)` построение отражения `std::tuple` из
/// структуры.
///
/// Параметры tuple совпадают с полями структуры по порядку и типу.
///
/// @note `std::meta::info` является consteval-only типом его нельзя передавать
/// напрямую в `EXPECT_*`. Паттерн для таких проверок:
/// @code
/// constexpr bool ok = (arguments::detail::type_struct_to_tuple(^^S) == ^^std::tuple<int>);
/// static_assert(ok);
/// EXPECT_TRUE(ok);
/// @endcode
/// @{

/// @brief Количество аргументов tuple равно количеству полей исходной структуры.
TEST(StructToTuple, ArityMatchesFieldCount) {
  static_assert(tuple_arity(arguments::detail::type_struct_to_tuple(^^Full)) ==
                arguments::detail::count_fields<Full>());
  static_assert(tuple_arity(arguments::detail::type_struct_to_tuple(^^Empty)) ==
                arguments::detail::count_fields<Empty>());
  static_assert(tuple_arity(arguments::detail::type_struct_to_tuple(^^Single)) ==
                arguments::detail::count_fields<Single>());
  static_assert(tuple_arity(arguments::detail::type_struct_to_tuple(^^Integers)) ==
                arguments::detail::count_fields<Integers>());

  EXPECT_EQ(tuple_arity(arguments::detail::type_struct_to_tuple(^^Full)),
            arguments::detail::count_fields<Full>());
  EXPECT_EQ(tuple_arity(arguments::detail::type_struct_to_tuple(^^Empty)),
            arguments::detail::count_fields<Empty>());
  EXPECT_EQ(tuple_arity(arguments::detail::type_struct_to_tuple(^^Single)),
            arguments::detail::count_fields<Single>());
  EXPECT_EQ(tuple_arity(arguments::detail::type_struct_to_tuple(^^Integers)),
            arguments::detail::count_fields<Integers>());
}

/// @brief Результат является специализацией `std::tuple`.
TEST(StructToTuple, ResultIsStdTupleSpecialization) {
  constexpr bool is_tuple =
      std::meta::template_of(arguments::detail::type_struct_to_tuple(^^Full)) ==
      std::meta::template_of(^^std::tuple<int>);

  static_assert(is_tuple);
  EXPECT_TRUE(is_tuple);
}

/// @brief Структура с одним `int` полем отображается в `std::tuple<int>`.
TEST(StructToTuple, SingleIntFieldMapsToTupleInt) {
  constexpr bool ok = (arguments::detail::type_struct_to_tuple(^^Single) == ^^std::tuple<int>);
  static_assert(ok);
  EXPECT_TRUE(ok);
}

/// @brief Пустая структура отображается в `std::tuple<>`.
TEST(StructToTuple, EmptyStructMapsToEmptyTuple) {
  constexpr bool ok = (arguments::detail::type_struct_to_tuple(^^Empty) == ^^std::tuple<>);
  static_assert(ok);
  EXPECT_TRUE(ok);
}

/// @}

/// @} // tests_arguments_hpp
