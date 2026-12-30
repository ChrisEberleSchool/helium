#!/usr/bin/env bats

@test "no command shows the help" {
    run "$HELIUM"
    [ "$status" -eq 0 ]
    [[ "$output" == "Usage: "* ]]
}
@test "an unknown command is an error" {
    run "$HELIUM" banana
    [ "$status" -eq 1 ]
    [[ "$output" == *"unknown command banana"* ]]
}

@test "extra words are an error" {
    run "$HELIUM" version help
    [ "$status" -eq 1 ]
    [[ "$output" == *"doesn't take any arguments"* ]]
}