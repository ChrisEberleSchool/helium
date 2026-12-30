#include "features/run.hpp"

#include "core/base/log.hpp"
#include "core/isolation/process.hpp"

int helium::run_command(const Args& args, const std::vector<Command>& /*commands*/) {
    // The program goes after --, so plain words before it are a mistake.
    if (args.rest.empty() || !args.arguments.empty()) {
        log_error("run needs a program after --, such as: helium run -- echo hello");
        return 1;
    }

    const auto status = run_process(args.rest);
    if (!status) {
        log_error(to_string(status.error()));
        return 1;
    }
    return 0;  // 2.2 will return the program's own exit code
}
