#pragma once

#include <string>
#include <vector>

namespace helium {

struct Command {
    std::string name;
    std::string summary;
    int (*run)(const std::vector<Command>& commands);
};

} // namespace helium