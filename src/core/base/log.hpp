// Core: prints messages for the user to stderr.
#pragma once

#include <string>

namespace helium {

// Debug messages only show after set_debug(true).
void set_debug(bool on);
void log_error(const std::string& message);
void log_debug(const std::string& message);

}  // namespace helium