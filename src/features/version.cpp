#include "features/version.hpp"

#include <print>

int helium::version_command(const Args& /*args*/, const std::vector<Command>& /*commands*/) {
    std::println("helium {}", HELIUM_VERSION);
    return 0;
}