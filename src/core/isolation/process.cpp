#include "core/isolation/process.hpp"

#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>

namespace helium {

// Runs a program in a child process, waits for it to finish, and returns its exit code.
std::expected<int, Error> run_process(std::vector<std::string> command) {
    if (command.empty()) {
        return std::unexpected(Error{"run", "program", "no program was given", ""});
    }

    // execvp wants a list of char* that ends with nullptr.
    // Build it before fork, because the child shouldn't allocate memory.
    std::vector<char*> argv;
    argv.reserve(command.size() + 1);
    for (std::string& word : command) {
        argv.push_back(word.data());
    }
    argv.push_back(nullptr);

    // From here on, two copies of Helium are running.
    const pid_t child = fork();
    if (child == -1) {
        return std::unexpected(errno_error("fork", command[0]));
    }

    // fork gives 0 to the child. It turns into the other program.
    if (child == 0) {
        execvp(argv[0], argv.data());
        if (errno == ENOENT) {
            _exit(127);  // command not found
        }
        _exit(126);  // command found but not executable
    }

    // The parent gets the child's ID, and waits for it to finish.
    int status = 0;
    if (waitpid(child, &status, 0) == -1) {
        return std::unexpected(errno_error("wait for", command[0]));
    }
    if(WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 128 + WTERMSIG(status);  // killed by a signal
}

}  // namespace helium
