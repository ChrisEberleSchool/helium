#pragma once

#include <vector>

#include "core/base/args.hpp"
#include "core/base/commands.hpp"

namespace helium {

int version_command(const Args& args, const std::vector<Command>& commands);

} // helium namespace