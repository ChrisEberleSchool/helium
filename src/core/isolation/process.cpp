#include "core/isolation/process.hpp"

#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/signalfd.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <csignal>
#include <optional>
#include <utility>

#include "core/base/file_descriptor.hpp"

namespace helium {
namespace {

using Clock = std::chrono::steady_clock;

// Holds back the signals Helium passes on, so they wait to be read from a
// signalfd instead of ending Helium. Puts everything back at the end.
class SignalBlock {
public:
    SignalBlock() {
        sigemptyset(&blocked_);
        for (const int number : {SIGTERM, SIGINT, SIGHUP, SIGQUIT, SIGUSR1, SIGUSR2}) {
            sigaddset(&blocked_, number);
        }
        sigprocmask(SIG_BLOCK, &blocked_, &before_);
    }
    ~SignalBlock() { restore(); }

    SignalBlock(const SignalBlock&) = delete;
    SignalBlock& operator=(const SignalBlock&) = delete;

    const sigset_t& blocked() const { return blocked_; }
    void restore() const { sigprocmask(SIG_SETMASK, &before_, nullptr); }

private:
    sigset_t blocked_{};
    sigset_t before_{};
};

// Owns a running child. If Helium gives up early, the child is killed and
// waited for, so it never stays behind.
class Child {
public:
    explicit Child(pid_t pid) : pid_(pid) {}
    ~Child() {
        if (pid_ != -1) {
            ::kill(pid_, SIGKILL);
            waitpid(pid_, nullptr, 0);
        }
    }

    Child(const Child&) = delete;
    Child& operator=(const Child&) = delete;

    pid_t pid() const { return pid_; }

    // The ID can't be reused by another program before wait(), so this is safe.
    void send(int signal_number) const { ::kill(pid_, signal_number); }

    // Gives back the status from waitpid, or -1 if it failed.
    int wait() {
        int status = 0;
        const pid_t result = waitpid(std::exchange(pid_, -1), &status, 0);
        return result == -1 ? -1 : status;
    }

private:
    pid_t pid_;
};

// The child's side of fork. Only async-signal-safe functions are allowed here,
// see signal-safety(7). `out` and `err` are -1 to keep Helium's own.
[[noreturn]] void become_program(char* const* argv, const SignalBlock& signals, int report,
                                 int out, int err) {
    signals.restore();

    const bool ready = (out == -1 || dup2(out, STDOUT_FILENO) != -1) &&
                       (err == -1 || dup2(err, STDERR_FILENO) != -1);
    if (ready) {
        // The program only gets stdin, stdout and stderr. This also covers
        // files that were already open when Helium started.
        close_range(3, ~0U, CLOSE_RANGE_CLOEXEC);
        execvp(argv[0], argv);
    }

    // Only runs if something failed. Tell the parent why.
    const int reason = errno;
    (void)!write(report, &reason, sizeof(reason));
    _exit(127);
}

// Turns the errno from a failed exec into something the user can act on.
ProcessError exec_error(int reason, const std::string& program) {
    errno = reason;
    Error error = errno_error("run", program);
    if (reason == ENOENT) {
        const bool exists = program.contains('/') && access(program.c_str(), F_OK) == 0;
        error.hint = exists ? "the file exists, but the interpreter or loader it needs doesn't"
                            : "check the spelling, or give the full path";
        return {error, 127};
    }
    error.hint = "check that it's a program and that you're allowed to run it";
    return {error, 126};
}

// One of the program's outputs. Holds no pipe if it isn't being captured.
struct Output {
    FileDescriptor pipe;
    std::string text;

    // Takes up to 64 KB of what is waiting in the pipe, without blocking.
    std::expected<void, Error> read_some() {
        if (pipe.get() == -1) {
            return {};
        }
        std::array<char, 65536> buffer;
        const ssize_t count = read(pipe.get(), buffer.data(), buffer.size());
        if (count > 0) {
            text.append(buffer.data(), static_cast<std::size_t>(count));
        } else if (count == 0) {
            pipe = FileDescriptor();  // nobody can write any more
        } else if (errno != EAGAIN && errno != EINTR) {
            return std::unexpected(errno_error("read", "the program's output"));
        }
        return {};
    }

    // Takes everything that is in the pipe now. Asks for the amount first, so
    // something in the background that keeps writing can't make this go on forever.
    std::expected<void, Error> read_rest() {
        int waiting = 0;
        if (pipe.get() == -1 || ioctl(pipe.get(), FIONREAD, &waiting) == -1) {
            return {};
        }
        const std::size_t goal = text.size() + static_cast<std::size_t>(waiting);
        while (text.size() < goal) {
            if (const auto result = read_some(); !result) {
                return result;
            }
        }
        return {};
    }
};

// Passes on the signals Helium got. Returns true if one of them was SIGTERM.
bool forward_signals(int signals, const Child& child) {
    bool stopping = false;
    signalfd_siginfo info{};
    while (read(signals, &info, sizeof(info)) == static_cast<ssize_t>(sizeof(info))) {
        // Ctrl+C comes from the kernel, and the program already got it too.
        if (info.ssi_code == SI_KERNEL) {
            continue;
        }
        const int number = static_cast<int>(info.ssi_signo);
        child.send(number);
        stopping = stopping || number == SIGTERM;
    }
    return stopping;
}

// How long poll may sleep: until the deadline, or forever (-1) without one.
int poll_timeout(const std::optional<Clock::time_point>& deadline) {
    if (!deadline) {
        return -1;
    }
    const auto left = std::chrono::ceil<std::chrono::milliseconds>(*deadline - Clock::now());
    return static_cast<int>(std::max<std::chrono::milliseconds::rep>(left.count(), 0));
}

// Passes on signals and collects output until the program ends.
// Everything is watched at once, so no full pipe can make both sides wait forever.
std::expected<void, Error> watch(const Child& child, int signals, Output& out, Output& err,
                                 std::chrono::milliseconds stop_timeout) {
    // A pidfd becomes readable when the program ends. Called directly, because
    // some versions of <sys/pidfd.h> don't work from C++.
    const FileDescriptor ended(static_cast<int>(syscall(SYS_pidfd_open, child.pid(), 0)));
    if (ended.get() == -1) {
        return std::unexpected(errno_error("watch", "the program"));
    }

    std::optional<Clock::time_point> kill_at;
    bool stopping = false;
    while (true) {
        // poll skips entries that are -1.
        std::array<pollfd, 4> watched{{{ended.get(), POLLIN, 0},
                                       {signals, POLLIN, 0},
                                       {out.pipe.get(), POLLIN, 0},
                                       {err.pipe.get(), POLLIN, 0}}};
        if (poll(watched.data(), watched.size(), poll_timeout(kill_at)) == -1) {
            if (errno == EINTR) {
                continue;
            }
            return std::unexpected(errno_error("watch", "the program"));
        }

        // Only the first SIGTERM starts the countdown.
        if (forward_signals(signals, child) && !stopping) {
            stopping = true;
            kill_at = Clock::now() + stop_timeout;
        }
        if (kill_at && Clock::now() >= *kill_at) {
            child.send(SIGKILL);
            kill_at.reset();
        }

        const bool has_ended = watched[0].revents != 0;
        for (Output* output : {&out, &err}) {
            const auto result = has_ended ? output->read_rest() : output->read_some();
            if (!result) {
                return result;
            }
        }
        if (has_ended) {
            return {};
        }
    }
}

// Makes a pipe whose reading end never blocks.
std::expected<Pipe, Error> make_output_pipe() {
    auto pipe = make_pipe();
    if (pipe && fcntl(pipe->read_end.get(), F_SETFL, O_NONBLOCK) == -1) {
        return std::unexpected(errno_error("set up", "pipe"));
    }
    return pipe;
}

std::unexpected<ProcessError> helium_failed(Error error) {
    return std::unexpected(ProcessError{std::move(error), 125});
}

std::expected<ProcessOutput, ProcessError> execute(std::vector<std::string> command, bool capture,
                                                   std::chrono::milliseconds stop_timeout) {
    if (command.empty()) {
        return helium_failed({"run", "program", "no program was given", ""});
    }

    // execvp wants a list of char* that ends with nullptr.
    // Build it before fork, because the child shouldn't allocate memory.
    std::vector<char*> argv;
    argv.reserve(command.size() + 1);
    for (std::string& word : command) {
        argv.push_back(word.data());
    }
    argv.push_back(nullptr);

    // Whoever started Helium may have told it to ignore SIGCHLD. Linux would then
    // throw the exit code away before waitpid can read it.
    std::signal(SIGCHLD, SIG_DFL);

    // Block before fork, so a signal that arrives early isn't lost.
    const SignalBlock block;
    const FileDescriptor signals(signalfd(-1, &block.blocked(), SFD_CLOEXEC | SFD_NONBLOCK));
    if (signals.get() == -1) {
        return helium_failed(errno_error("listen for", "signals"));
    }

    // The child uses this pipe to say why execvp failed. It closes by itself
    // when execvp works, so reading nothing from it means success.
    auto report = make_pipe();
    if (!report) {
        return helium_failed(report.error());
    }

    Pipe out_pipe;
    Pipe err_pipe;
    if (capture) {
        for (Pipe* pipe : {&out_pipe, &err_pipe}) {
            auto made = make_output_pipe();
            if (!made) {
                return helium_failed(made.error());
            }
            *pipe = std::move(*made);
        }
    }

    // From here on, two copies of Helium are running.
    const pid_t pid = fork();
    if (pid == -1) {
        return helium_failed(errno_error("fork", command[0]));
    }

    // fork gives 0 to the child. It turns into the other program.
    if (pid == 0) {
        become_program(argv.data(), block, report->write_end.get(), out_pipe.write_end.get(),
                       err_pipe.write_end.get());
    }
    Child child(pid);

    // Close the parent's copies, or reading would never reach the end.
    report->write_end = FileDescriptor();
    out_pipe.write_end = FileDescriptor();
    err_pipe.write_end = FileDescriptor();

    // Waits until execvp has either worked or failed.
    int reason = 0;
    const ssize_t count = read(report->read_end.get(), &reason, sizeof(reason));
    if (count == -1) {
        return helium_failed(errno_error("start", command[0]));
    }
    if (count > 0) {
        return std::unexpected(exec_error(reason, command[0]));
    }

    Output out{std::move(out_pipe.read_end), ""};
    Output err{std::move(err_pipe.read_end), ""};
    if (const auto watched = watch(child, signals.get(), out, err, stop_timeout); !watched) {
        return helium_failed(watched.error());
    }

    const int status = child.wait();
    if (status == -1) {
        return helium_failed(errno_error("wait for", command[0]));
    }
    const int exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    return ProcessOutput{exit_code, std::move(out.text), std::move(err.text)};
}

}  // namespace

std::expected<int, ProcessError> run_process(std::vector<std::string> command,
                                             std::chrono::milliseconds stop_timeout) {
    const auto result = execute(std::move(command), false, stop_timeout);
    if (!result) {
        return std::unexpected(result.error());
    }
    return result->exit_code;
}

std::expected<ProcessOutput, ProcessError> capture_process(std::vector<std::string> command,
                                                           std::chrono::milliseconds stop_timeout) {
    return execute(std::move(command), true, stop_timeout);
}

}  // namespace helium
