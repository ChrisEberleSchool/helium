// Feature: `helium run -- <program>` runs a program and waits for it.
#pragma once

#include <vector>

#include "core/base/args.hpp"
#include "core/base/commands.hpp"

namespace helium {

int run_command(const Args& args, const std::vector<Command>& commands);

}  // namespace helium
