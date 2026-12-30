#!/usr/bin/env bats

@test "--debug shows which command is running" {
    run "$HELIUM" --debug version
    [ "$status" -eq 0 ]
    [[ "$output" == *"debug: running version"* ]]
}

@test "debug messages are off by default" {
    run "$HELIUM" version
    [ "$status" -eq 0 ]
    [[ "$output" != *"debug:"* ]]
}
