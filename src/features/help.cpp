#include "features/help.hpp"

#include <print>

#include "core/base/commands.hpp"

int helium::help_command(const Args& /*args*/, const std::vector<Command>& commands) {
    std::println("Usage: helium <command>");
    std::println("");
    std::println("Commands:");
    for (const Command& command : commands) {
        std::println("  {:<10}{}", command.name, command.summary);
    }
    return 0;
}