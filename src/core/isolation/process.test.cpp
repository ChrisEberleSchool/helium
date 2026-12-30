#include "core/isolation/process.hpp"

#include <sys/wait.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("run_process waits and gives back the program's status") {
    const auto status = helium::run_process({"sh", "-c", "exit 3"});
    REQUIRE(status.has_value());
    CHECK(WIFEXITED(*status));
    CHECK(WEXITSTATUS(*status) == 3);

    // Nothing is left to wait for, so the child was cleaned up.
    CHECK(waitpid(-1, nullptr, WNOHANG) == -1);
}

TEST_CASE("run_process needs a program") {
    CHECK(!helium::run_process({}).has_value());
}
