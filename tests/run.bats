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

@test "run starts a program and shows its output" {
    run "$HELIUM" run -- echo hello
    [ "$status" -eq 0 ]
    [ "$output" = "hello" ]
}

@test "run passes options and spaces to the program" {
    run "$HELIUM" run -- printf '%s,' -a "two words"
    [ "$output" = "-a,two words," ]
}

@test "run waits for the program to finish" {
    run "$HELIUM" run -- sh -c 'sleep 0.3; echo finished'
    [ "$output" = "finished" ]
}

@test "run lets the program read the terminal's input" {
    run sh -c 'echo typed | "$HELIUM" run -- cat'
    [ "$output" = "typed" ]
}

@test "run without a program is an error" {
    run "$HELIUM" run
    [ "$status" -eq 1 ]
    [[ "$output" == *"needs a program"* ]]
}

@test "run without -- is an error" {
    run "$HELIUM" run echo hello
    [ "$status" -eq 1 ]
    [[ "$output" == *"needs a program"* ]]
}
