#include "core/isolation/process.hpp"

#include <sys/wait.h>

#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <filesystem>
#include <iterator>

namespace {

using std::chrono::milliseconds;

// True if there is no child left to wait for.
bool no_children() {
    return waitpid(-1, nullptr, WNOHANG) == -1;
}

auto count_open_files() {
    return std::distance(std::filesystem::directory_iterator("/proc/self/fd"), {});
}

}  // namespace

TEST_CASE("run_process waits and gives back the program's exit code") {
    const auto status = helium::run_process({"sh", "-c", "exit 3"});
    REQUIRE(status.has_value());
    CHECK(*status == 3);
    CHECK(no_children());
}

TEST_CASE("run_process needs a program") {
    CHECK(!helium::run_process({}).has_value());
}

TEST_CASE("a missing program is an error, not an exit code") {
    const auto missing = helium::run_process({"doesnotexist"});
    REQUIRE(!missing.has_value());
    CHECK(missing.error().exit_code == 127);
    CHECK(missing.error().error.reason == "No such file or directory");
    CHECK(no_children());

    // This program exists and chose 127 itself.
    const auto chosen = helium::run_process({"sh", "-c", "exit 127"});
    REQUIRE(chosen.has_value());
    CHECK(*chosen == 127);
}

TEST_CASE("a file that can't be run is an error") {
    const auto status = helium::run_process({"/etc/passwd"});
    REQUIRE(!status.has_value());
    CHECK(status.error().exit_code == 126);
    CHECK(status.error().error.reason == "Permission denied");
}

TEST_CASE("capture_process keeps stdout and stderr apart") {
    const auto result = helium::capture_process({"sh", "-c", "echo good; echo bad >&2; exit 4"});
    REQUIRE(result.has_value());
    CHECK(result->out == "good\n");
    CHECK(result->err == "bad\n");
    CHECK(result->exit_code == 4);
}

TEST_CASE("capture_process handles more output than a pipe holds") {
    // Fills stderr first, which hangs if stdout is read to the end first.
    const auto result = helium::capture_process(
        {"sh", "-c", "head -c 3000000 /dev/zero >&2; head -c 4000000 /dev/zero"});
    REQUIRE(result.has_value());
    CHECK(result->err.size() == 3000000);
    CHECK(result->out.size() == 4000000);
}

TEST_CASE("capture_process doesn't wait for programs left in the background") {
    const auto start = std::chrono::steady_clock::now();
    const auto result = helium::capture_process({"sh", "-c", "sleep 5 & echo done"});
    REQUIRE(result.has_value());
    CHECK(result->out == "done\n");
    CHECK(std::chrono::steady_clock::now() - start < milliseconds(4000));
}

// In the next two, the program sends a signal to its parent, which is this test.
TEST_CASE("signals are passed on to the program") {
    const auto status = helium::run_process(
        {"sh", "-c", "trap 'exit 7' TERM; kill -TERM $PPID; while :; do sleep 0.05; done"});
    REQUIRE(status.has_value());
    CHECK(*status == 7);
}

TEST_CASE("a program that ignores SIGTERM is killed after the timeout") {
    const auto status = helium::run_process(
        {"sh", "-c", "trap '' TERM; kill -TERM $PPID; exec sleep 30"}, milliseconds(200));
    REQUIRE(status.has_value());
    CHECK(*status == 128 + SIGKILL);
    CHECK(no_children());
}

TEST_CASE("no files stay open afterwards") {
    const auto before = count_open_files();
    CHECK(helium::run_process({"true"}).has_value());
    CHECK(!helium::run_process({"doesnotexist"}).has_value());
    CHECK(helium::capture_process({"true"}).has_value());
    CHECK(!helium::capture_process({"doesnotexist"}).has_value());
    CHECK(count_open_files() == before);
    CHECK(no_children());
}
