// Core: starts other programs.
#pragma once

#include <expected>
#include <string>
#include <vector>

#include "core/base/errors.hpp"

namespace helium {

// Runs a program and waits for it to finish. `command` is the program's name,
// then its arguments, such as {"ls", "-a"}.
// Gives back the status from waitpid. Read it with WIFEXITED and WEXITSTATUS.
std::expected<int, Error> run_process(std::vector<std::string> command);

}  // namespace helium
