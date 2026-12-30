#!/usr/bin/env bats

bats_require_minimum_version 1.5.0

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

@test "run returns the program's exit code" {
    run "$HELIUM" run -- sh -c 'exit 42'
    [ "$status" -eq 42 ]
}

@test "run returns 128 + the signal if the program is killed" {
    run "$HELIUM" run -- sh -c 'kill -9 $$'
    [ "$status" -eq 137 ]
}

@test "run returns 127 if the program isn't found" {
    run -127 "$HELIUM" run -- doesnotexist
}

@test "run returns 126 if the program can't be run" {
    run "$HELIUM" run -- /etc/passwd
    [ "$status" -eq 126 ]
}

@test "run returns 125 if Helium itself fails" {
    # Root ignores this limit, so fork would still work.
    [ "$(id -u)" -ne 0 ] || skip "needs a normal user"
    # No new processes allowed, so fork fails. The leak checker needs to fork too, so it's off.
    run bash -c 'ulimit -u 1; ASAN_OPTIONS=detect_leaks=0 exec "$HELIUM" run -- echo hello'
    [ "$status" -eq 125 ]
    [[ "$output" == *"fork echo"* ]]
}

@test "run says why a program couldn't start" {
    run -127 "$HELIUM" run -- doesnotexist
    [[ "$output" == *"run doesnotexist: No such file or directory"* ]]

    run -126 "$HELIUM" run -- /etc/passwd
    [[ "$output" == *"run /etc/passwd: Permission denied"* ]]
}

@test "run gives the program only stdin, stdout and stderr" {
    # ls opens 3 itself, to read the folder.
    exec 9</dev/null
    run "$HELIUM" run -- ls /proc/self/fd
    [ "$output" = $'0\n1\n2\n3' ]
}

@test "run works when SIGCHLD is ignored" {
    run bash -c 'trap "" CHLD; exec "$HELIUM" run -- sh -c "exit 42"'
    [ "$status" -eq 42 ]
}

@test "SIGTERM stops the program and leaves nothing behind" {
    "$HELIUM" run -- sleep 98.7654 3>&- &
    sleep 0.5
    pgrep -f '^sleep 98.7654'
    kill -TERM $!
    code=0
    wait $! || code=$?
    [ "$code" -eq 143 ]
    ! pgrep -f '^sleep 98.7654'
}

@test "Ctrl+C reaches the program once and leaves nothing behind" {
    # script gives Helium a real terminal, and \003 is what Ctrl+C types.
    program='trap "echo got-it" INT; sleep 97.6543; sleep 0.3; exit 5'
    export program
    run bash -c '(sleep 1; printf "\003"; sleep 1) |
        script -qec "\"$HELIUM\" run -- bash -c \"\$program\"" /dev/null'
    echo "$output"
    [ "$status" -eq 5 ]
    [ "$(grep -o got-it <<<"$output" | wc -l)" -eq 1 ]
    ! pgrep -f '^sleep 97.6543'
}
