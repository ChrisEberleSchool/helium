#!/usr/bin/env bats

@test "version prints the version" {
    run "$HELIUM" version
    [ "$status" -eq 0 ]
    [[ "$output" == "helium "* ]]
}