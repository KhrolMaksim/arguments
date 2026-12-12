#include <arguments.hpp>

#include <filesystem>
#include <print>
#include <string>

struct[[
  = arguments::generate_help{arguments::GenerateHelp::OFF},
  = arguments::generate_short_names{arguments::GenerateShortNames::AUTO}
]] CopyOptions {
  [[
    = arguments::name{"source"}, = arguments::short_name{'i'}, = arguments::help{"File to copy"},
    = arguments::required{arguments::Required::ERROR}, = arguments::position{1}
  ]] std::string input;

  [[
    = arguments::name{"destination"}, = arguments::short_name{'o'},
    = arguments::help{"Copy destination"}, = arguments::required{arguments::Required::ERROR},
    = arguments::position{2}
  ]] std::string output;

  [[= arguments::help{"Print copy details"}]] bool verbose = false;
};

int main(int argc, char **argv) {
  auto parsed = arguments::parse_args<CopyOptions>(argc, argv);
  if (not parsed) {
    if (parsed.error().kind == arguments::ParseError::Kind::HelpRequested) {
      return 0;
    }

    for (const auto &notification : parsed.error().message.infos) {
      std::println("{}", arguments::utils::describe(notification));
    }
    for (const auto &notification : parsed.error().message.warnings) {
      std::println(stderr, "{}", arguments::utils::describe(notification));
    }
    for (const auto &notification : parsed.error().message.errors) {
      std::println(stderr, "{}", arguments::utils::describe(notification));
    }
    arguments::print_help<CopyOptions>(argv[0]);
    return 2;
  }

  for (const auto &notification : parsed->messages.infos) {
    std::println("{}", arguments::utils::describe(notification));
  }
  for (const auto &notification : parsed->messages.warnings) {
    std::println(stderr, "{}", arguments::utils::describe(notification));
  }

  const auto &options = parsed->value;
  std::error_code error;
  const bool copied = std::filesystem::copy_file(
      options.input, options.output, std::filesystem::copy_options::overwrite_existing, error);

  if (error or not copied) {
    std::println(stderr, "Could not copy '{}' to '{}': {}", options.input, options.output,
                 error ? error.message() : "copy operation did not complete");
    return 1;
  }

  if (options.verbose) {
    std::println("Copied '{}' to '{}'", options.input, options.output);
  }
  return 0;
}