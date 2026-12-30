// Core: turns the words someone typed into something organised.
#pragma once

#include <expected>
#include <map>
#include <string>
#include <vector>

#include "core/base/errors.hpp"

namespace helium {

// An option Helium accepts, such as --debug or --name.
struct Option {
    std::string name;
    bool takes_value = false;  // true for `--name web`, false for `--debug`
};

// Every option Helium accepts, and where each one is allowed.
struct KnownOptions {
    std::vector<Option> global;                          // before the command
    std::map<std::string, std::vector<Option>> command;  // after it, by command name
};

// What was typed. For `helium --debug run --name web -- ls -a`:
struct Args {
    std::map<std::string, std::string> global_options;   // {"--debug": ""}
    std::string command;                                 // "run", or empty if there wasn't one
    std::map<std::string, std::string> command_options;  // {"--name": "web"}
    std::vector<std::string> arguments;                  // plain words after the command
    std::vector<std::string> rest;                       // {"ls", "-a"}
};

// `words` is everything typed after `helium`. Gives back an error message if it makes no sense.
std::expected<Args, Error> parse_args(const std::vector<std::string>& words,
                                      const KnownOptions& known);

}  // namespace helium
