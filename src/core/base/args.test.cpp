#include "core/base/args.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

namespace {

using Words = std::vector<std::string>;

// Made-up options, so these tests don't change when Helium's real ones do.
const helium::KnownOptions known{
    .global = {{.name = "--debug"}, {.name = "--root", .takes_value = true}},
    .command = {{"run", {{.name = "--flag"}, {.name = "--name", .takes_value = true}}}},
};

// Parses words that should be fine.
helium::Args parse(const Words& words) {
    auto result = helium::parse_args(words, known);
    REQUIRE(result.has_value());
    return result.value();
}

// Parses words that should fail, and gives back the message.
std::string parse_error(const Words& words) {
    auto result = helium::parse_args(words, known);
    REQUIRE(!result.has_value());
    return helium::to_string(result.error());
}

}  // namespace

TEST_CASE("no words gives no command") {
    auto args = parse({});
    CHECK(args.command.empty());
    CHECK(args.rest.empty());
}

TEST_CASE("first word is the command") {
    CHECK(parse({"run"}).command == "run");
}

TEST_CASE("unknown commands are left for the caller to reject") {
    CHECK(parse({"banana"}).command == "banana");
}

TEST_CASE("every part of a full command is found") {
    auto args = parse({"--debug", "run", "--name", "web", "alpine", "--", "ls", "-a"});
    CHECK(args.global_options.contains("--debug"));
    CHECK(args.command == "run");
    CHECK(args.command_options.at("--name") == "web");
    CHECK(args.arguments == Words{"alpine"});
    CHECK(args.rest == Words{"ls", "-a"});
}

TEST_CASE("global options can take a value") {
    auto args = parse({"--root", "/tmp/x", "run"});
    CHECK(args.global_options.at("--root") == "/tmp/x");
    CHECK(args.command == "run");
}

TEST_CASE("options after -- are not Helium's") {
    auto args = parse({"run", "--flag", "--", "ls", "--flag"});
    CHECK(args.command_options.size() == 1);
    CHECK(args.rest == Words{"ls", "--flag"});
}

TEST_CASE("a second -- is kept") {
    CHECK(parse({"run", "--", "ls", "--", "x"}).rest == Words{"ls", "--", "x"});
}

TEST_CASE("the command is never --") {
    auto args = parse({"--", "ls"});
    CHECK(args.command.empty());
    CHECK(args.rest == Words{"ls"});
}

TEST_CASE("unknown options are errors") {
    CHECK(parse_error({"--nope"}) == "option --nope: not recognised");
    CHECK(parse_error({"run", "--nope"}) == "option --nope: not recognised");
}

TEST_CASE("options only work on their own side of the command") {
    CHECK(parse_error({"--name", "web", "run"}) == "option --name: not recognised");
    CHECK(parse_error({"run", "--debug"}) == "option --debug: not recognised");
}

TEST_CASE("a missing value is an error") {
    CHECK(parse_error({"run", "--name"}) == "option --name: needs a value");
    CHECK(parse_error({"run", "--name", "--flag"}) == "option --name: needs a value");
    CHECK(parse_error({"run", "--name", "--", "ls"}) == "option --name: needs a value");
}
