# timelog

A timesheet over a log of stamps.

Every line of `log.txt` is the moment something finished, so an entry is the stretch from the line
above it to its own stamp and a duration is never stored. The window reads that log back as weeks,
each holding its days and each day the entries logged on it, and writes to it from one row along
the top: a tag, a sentence, and a button that stamps the moment it is pressed.

    ./build/Debug/bin/timelog

The first start asks where the log is, a directory or a timelog server, and keeps the answer.

Right-clicking a week or a day offers to copy or send what would be sent for it, where the
configuration says, and the mark at the end of a week says where that week went. `c` opens the
configuration to edit.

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

## Installing

    make install

The same command on every platform, run from the shell `tooling/dependencies.sh` sets up: the
MSYS2 clang64 shell on Windows, Homebrew's tools on macOS. It installs under `PREFIX`, which is
`~/.local` unless given.

- Linux: `bin/timelog`, with a desktop entry and an icon, so the launcher lists it. Qt is the
  one the distribution installs.
- Windows: `bin/timelog.exe` with the Qt libraries and QML modules it needs copied beside it, so
  the directory runs on a machine with no Qt of its own.
- macOS: `timelog.app`, with Qt inside the bundle.

On first start the window asks where the log is, and remembers it in `timelog/config.toml` in
the configuration directory of the platform.

## The sanitizers

The debug build carries the address and undefined-behaviour sanitizers, so `make run` and
`make test` are already checked runs. `tooling/leaks.supp` names the blocks Qt leaks by design --
it starts FreeType on the scene graph thread and never takes it down -- and the Makefile points
the leak checker at it, so anything the checker does report belongs to this application. To see
the whole of what it found, run the binary with `LSAN_OPTIONS=` set to nothing.

## Looking at it without a display

    mkdir -p /tmp/fixtures/timelog
    echo "directory = '$PWD/tests/fixtures'" > /tmp/fixtures/timelog/config.toml
    XDG_CONFIG_HOME=/tmp/fixtures ./build/Debug/bin/timelog --check
    XDG_CONFIG_HOME=/tmp/fixtures QT_QPA_PLATFORM=offscreen \
       ./build/Debug/bin/timelog --key space --shot week.png

`tests/fixtures` holds a short log and a configuration to read it against, which is also what the
tests are measured on.
