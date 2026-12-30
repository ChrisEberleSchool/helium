#include "core/base/errors.hpp"

#include <cerrno>
#include <system_error>

helium::Error helium::errno_error(const std::string& operation, const std::string& target) {
    const int number = errno;  // save it before anything else can change it
    return {operation, target, std::generic_category().message(number), ""};
}

std::string helium::to_string(const Error &error) {
    std::string result = error.operation + " " + error.target + ": " + error.reason;
    if (!error.hint.empty()) {
        result += "\nHint: " + error.hint;
    }
    return result;
}