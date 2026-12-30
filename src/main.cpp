  #include <cstdio>
  #include <print>
  #include <string>
  #include <vector>

  #include "core/base/args.hpp"
  #include "core/base/commands.hpp"
  #include "features/help.hpp"
  #include "features/version.hpp"

int main(int argc, char** argv) {
    // Parse the command line arguments.
    const std::vector<std::string> words(argv + 1, argv + argc);
    const auto args = helium::parse_args(words, {});

    // If parsing failed, print the error and exit.
    if (!args) {
        std::println(stderr, "helium: {}", helium::to_string(args.error()));
        return 1;
    }

    // The list of commands that helium supports.
    const std::vector<helium::Command> commands{
      {"help", "Show this help", helium::help_command},
      {"version", "Show the version", helium::version_command},
    };

    // Find the command in the list and run it.
    for (const helium::Command& command : commands) {
        if (command.name == args->command) {
            // No command takes anything extra yet.
            if (!args->arguments.empty() || !args->rest.empty()) {
                std::println(stderr, "helium: {} doesn't take any arguments", command.name);
                return 1;
            }
            // run and return the exit code from the command.
            return command.run(commands);
        }
    }

    // If no command was given, show the help message.
    if (args->command.empty()) {
        return helium::help_command(commands);
    }

    // If we got here, the command was not recognized.
    std::println(stderr, "helium: unknown command {}", args->command);

    return 1;
}