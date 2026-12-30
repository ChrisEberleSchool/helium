#include "core/base/file_descriptor.hpp"

#include <fcntl.h>

#include <catch2/catch_test_macros.hpp>
#include <utility>

namespace {

bool is_open(int number) {
    return fcntl(number, F_GETFD) != -1;
}

// Opens a file that always exists.
helium::FileDescriptor open_something() {
    auto file = helium::open_file("/dev/null", O_RDONLY);
    REQUIRE(file.has_value());
    return std::move(file.value());
}

}  // namespace

TEST_CASE("the file closes at the end of the scope") {
    int number = -1;
    {
        const helium::FileDescriptor file = open_something();
        number = file.get();
        CHECK(is_open(number));
    }
    CHECK(!is_open(number));
}

TEST_CASE("moving a file keeps it open until the new owner is gone") {
    int number = -1;
    {
        helium::FileDescriptor new_owner;
        {
            helium::FileDescriptor old_owner = open_something();
            number = old_owner.get();
            new_owner = std::move(old_owner);
        }
        CHECK(is_open(number));
        CHECK(new_owner.get() == number);
    }
    CHECK(!is_open(number));
}

TEST_CASE("assigning a new file closes the old one") {
    helium::FileDescriptor file = open_something();
    helium::FileDescriptor other = open_something();
    const int old_number = file.get();
    const int new_number = other.get();

    file = std::move(other);
    CHECK(!is_open(old_number));
    CHECK(is_open(new_number));
}

TEST_CASE("opened files don't leak into other programs") {
    const helium::FileDescriptor file = open_something();
    CHECK((fcntl(file.get(), F_GETFD) & FD_CLOEXEC) != 0);
}

TEST_CASE("opening a missing file is an error") {
    const auto file = helium::open_file("/does/not/exist", O_RDONLY);
    REQUIRE(!file.has_value());
    CHECK(helium::to_string(file.error()) == "open /does/not/exist: No such file or directory");
}
