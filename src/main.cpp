#include <print>
#include <string>
#include <vector>

#include "core/base/args.hpp"
#include "features/version.hpp"
#include "features/help.hpp"

int main(int argc, char** argv) {
    // Everything typed after `helium`.
    const std::vector<std::string> words(argv + 1, argv + argc);
    const auto args = helium::parse_args(words, {});
    if (!args) {
        std::println(stderr, "helium: {}", args.error());
        return 1;
    }
    if (args->command == "version") {
        return helium::version_command();
    }
    if (args->command == "help") {
        return helium::help_command();
    }

    // If no command was given, show the help message.
    if (args->command.empty()) {
        return helium::help_command();
    }

    std::println(stderr, "helium: unknown command {}", args->command);
    return 1;
}