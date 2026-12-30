#include "core/base/args.hpp"

#include <cstddef>

namespace {

bool looks_like_option(const std::string& word) {
    return word.size() > 1 && word[0] == '-';
}

// The option with this name, or nullptr if it isn't in the list.
const helium::Option* find_option(const std::vector<helium::Option>& options,
                                  const std::string& name) {
    for (const helium::Option& option : options) {
        if (option.name == name) {
            return &option;
        }
    }
    return nullptr;
}

}  // namespace

std::expected<helium::Args, helium::Error> helium::parse_args(const std::vector<std::string>& words,
                                                              const KnownOptions& known) {
    Args result;

    // Which options are allowed right now, and where to save them.
    // Both change once we reach the command.
    std::vector<Option> allowed = known.global;
    std::map<std::string, std::string>* found = &result.global_options;

    for (std::size_t i = 0; i < words.size(); i++) {
        const std::string& word = words[i];

        // The wall: everything after it is kept as it is, and we're done.
        if (word == "--") {
            for (std::size_t j = i + 1; j < words.size(); j++) {
                result.rest.push_back(words[j]);
            }
            break;
        }

        if (looks_like_option(word)) {
            const Option* option = find_option(allowed, word);
            if (option == nullptr) {
                return std::unexpected(helium::Error{"option", word, "not recognised", ""});
            }

            std::string value;
            if (option->takes_value) {
                // The value is the next word, so move on to it.
                i++;
                if (i >= words.size() || looks_like_option(words[i])) {
                    return std::unexpected(helium::Error{"option", word, "needs a value", ""});
                }
                value = words[i];
            }
            (*found)[word] = value;
            continue;
        }

        // A plain word: the first is the command, any others are its arguments.
        if (result.command.empty()) {
            result.command = word;
            found = &result.command_options;

            auto entry = known.command.find(word);
            if (entry != known.command.end()) {
                allowed = entry->second;
            } else {
                allowed.clear();
            }
        } else {
            result.arguments.push_back(word);
        }
    }

    return result;
}
