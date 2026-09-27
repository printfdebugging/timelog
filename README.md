# timelog

One question, asked once a day: did enough of what mattered actually happen.

The log is the only record. Every view is derived from it, so the same three text files produce the
same screen on another machine.

    LOGS_HOME=~/logs ./build/Debug/bin/timelog

The report a period would submit reads the log. `docs/configuration.md` says what the three files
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
       ./build/Debug/bin/timelog --date 2026-09-26 --shot day.png

`tests/fixtures` holds a short log, a task list and a configuration to read them against, which is
also what the tests are measured on.
