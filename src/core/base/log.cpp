#include "core/base/log.hpp"

#include <cstdio>
#include <print>

namespace {

bool debug_on = false;

}  // namespace

void helium::set_debug(bool on) {
    debug_on = on;
}

void helium::log_error(const std::string& message) {
    std::println(stderr, "helium: {}", message);
}

void helium::log_debug(const std::string& message) {
    if (debug_on) {
        std::println(stderr, "debug: {}", message);
    }
}
