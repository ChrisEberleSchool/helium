#include <string>
#include <vector>

#include "core/base/args.hpp"
#include "core/base/commands.hpp"
#include "core/base/log.hpp"
#include "features/help.hpp"
#include "features/version.hpp"

int main(int argc, char** argv) {
    // The options Helium accepts.
    const helium::KnownOptions known{
        .global = {{.name = "--debug"}},
        .command = {},
    };

    // Parse the command line arguments.
    const std::vector<std::string> words(argv + 1, argv + argc);
    const auto args = helium::parse_args(words, known);

    // If parsing failed, print the error and exit.
    if (!args) {
        helium::log_error(helium::to_string(args.error()));
        return 1;
    }

    // Turn on debug messages.
    if (args->global_options.contains("--debug")) {
        helium::set_debug(true);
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
                helium::log_error(command.name + " doesn't take any arguments");
                return 1;
            }

            // Run it and return its exit code.
            helium::log_debug("running " + command.name);
            return command.run(commands);
        }
    }

    // If no command was given, show the help message.
    if (args->command.empty()) {
        return helium::help_command(commands);
    }

    // If we got here, the command was not recognized.
    helium::log_error("unknown command " + args->command);
    return 1;
}
