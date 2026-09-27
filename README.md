# timelog

A timesheet over a log of stamps.

Every line of `log.txt` is the moment something finished, so an entry is the stretch from the line
above it to its own stamp and a duration is never stored. The window reads that log back as weeks,
each holding its days and each day the entries logged on it, and writes to it from one row along
the top: a tag, a sentence, and a button that stamps the moment it is pressed.

    LOGS_HOME=~/logs ./build/Debug/bin/timelog

Right-clicking a week or a day offers to copy or send what would be sent for it, where the
configuration says. `c` opens that configuration to edit.

The log is the only record. Every total on the page is worked out from it, so the same two text
files produce the same screen on another machine. `docs/configuration.md` says what those files
hold and which keys the window takes.

## Building

    ./tooling/dependencies.sh
    make init
    make debug
    make test

Qt 6.5 or later comes from the system. The one thing vendored is the TOML reader, which is a git
submodule under `vendor/`.

## Looking at it without a display

    LOGS_HOME=$PWD/tests/fixtures ./build/Debug/bin/timelog --check
    LOGS_HOME=$PWD/tests/fixtures QT_QPA_PLATFORM=offscreen \
       ./build/Debug/bin/timelog --key space --shot week.png

`tests/fixtures` holds a short log and a configuration to read it against, which is also what the
tests are measured on.
