#pragma once

#include <string>
#include <vector>

#include "core/base/args.hpp"

namespace helium {

struct Command {
    std::string name;
    std::string summary;
    int (*run)(const Args& args, const std::vector<Command>& commands);
    bool takes_program = false;  // true if it accepts a program after --
};

} // namespace helium