#include "core/base/errors.hpp"

std::string helium::to_string(const Error &error) {
    std::string result = error.operation + " " + error.target + ": " + error.reason;
    if (!error.hint.empty()) {
        result += "\nHint: " + error.hint;
    }
    return result;
}