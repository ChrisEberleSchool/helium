#!/usr/bin/env bats

@test "help prints the usage guide" {
    run "$HELIUM" help
    [ "$status" -eq 0 ]
    [[ "$output" == "Usage: "* ]]
}