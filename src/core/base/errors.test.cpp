#include "core/base/errors.hpp"

#include <fcntl.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("an error without a hint is one line") {
    const helium::Error error{"open", "/etc/helium.conf", "Permission denied", ""};
    CHECK(helium::to_string(error) == "open /etc/helium.conf: Permission denied");
}

TEST_CASE("an error with a hint is two lines") {
    const helium::Error error{"open", "/etc/helium.conf", "Permission denied", "Check the file permissions"};
    CHECK(helium::to_string(error) == "open /etc/helium.conf: Permission denied\nHint: Check the file permissions");
}

TEST_CASE("errno_error gives the reason from Linux") {
    REQUIRE(open("/does/not/exist", O_RDONLY) == -1);
    const helium::Error error = helium::errno_error("open", "/does/not/exist");
    CHECK(helium::to_string(error) == "open /does/not/exist: No such file or directory");
}