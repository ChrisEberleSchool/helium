#!/usr/bin/env bats

@test "helium starts" {
    run "$HELIUM"
    [ "$status" -eq 0 ]
    [[ "$output" == *"Helium is running"* ]]
}
