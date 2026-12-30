#include "features/help.hpp"
#include <print>

namespace helium {

int help_command() {
    std::println("Usage: helium <command>");

    std::println("");
    std::println("Commands:");
    std::println("  help      Show this help");
    std::println("  version   Show the version");
    
    return 0;
}

} // helium namespace