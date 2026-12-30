// Core: starts other programs.
#pragma once

#include <chrono>
#include <expected>
#include <string>
#include <vector>

#include "core/base/errors.hpp"

namespace helium {

// Why there is no result from the program, and the code Helium should exit with:
// 127 if the program wasn't found, 126 if it can't be run, 125 if Helium itself failed.
struct ProcessError {
    Error error;
    int exit_code = 125;
};

struct ProcessOutput {
    int exit_code = 0;
    std::string out;  // what it wrote to stdout
    std::string err;  // what it wrote to stderr
};

// How long a program gets to stop after SIGTERM, before SIGKILL.
constexpr std::chrono::milliseconds default_stop_timeout = std::chrono::seconds(10);

// Runs a program and waits for it to finish. `command` is the program's name,
// then its arguments, such as {"ls", "-a"}. It uses Helium's own input and output.
// Gives back the program's exit code, or 128 + the signal number if it was killed.
// Signals sent to Helium meanwhile are passed on to the program.
std::expected<int, ProcessError> run_process(
    std::vector<std::string> command,
    std::chrono::milliseconds stop_timeout = default_stop_timeout);

// The same, but collects what the program writes instead of showing it.
// Stops collecting when the program ends, even if something it started is still running.
std::expected<ProcessOutput, ProcessError> capture_process(
    std::vector<std::string> command,
    std::chrono::milliseconds stop_timeout = default_stop_timeout);

}  // namespace helium
