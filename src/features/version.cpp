#include "features/version.hpp"
#include <print>

namespace helium {

int version_command() {
    std::println("helium {}", HELIUM_VERSION);
    return 0;
}

} // helium namespace