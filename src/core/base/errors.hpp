// Core: describes something that went wrong
#pragma once

#include <string>

namespace helium {
    struct Error {
        std::string operation;  // what Helium was doing, such as "open"
        std::string target;     // what it was doing it to, such as "/etc/helium.conf"
        std::string reason;     // why it failed, such as "Permission denied"
        std::string hint;       // how to fix it, or empty
    };

    std::string to_string(const Error& error);
} // namespace helium