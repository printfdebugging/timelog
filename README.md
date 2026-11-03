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
MSYS2 clang64 shell on Windows, Homebrew's tools on macOS. It installs for the user who runs it,
under `PREFIX`, with the window under `APPS`, where the platform's launcher finds it. Either can
be given on the command line.

- Linux: everything in `~/.local`: `bin/timelog`, a desktop entry in `share/applications` that
  names the binary by its full path, so the launcher lists and runs it whatever the PATH of the
  session, and an icon. Qt is the one the distribution installs.
- Windows: everything in `%LOCALAPPDATA%\Programs\timelog`: `bin\timelog.exe` with the Qt
  libraries and QML modules it needs copied beside it, so the directory runs on a machine with no
  Qt of its own, and a shortcut in the Start Menu, so Start finds it.
- macOS: `timelog.app` in `~/Applications`, so Spotlight finds it, and the rest in `~/.local`.
  Spotlight does not look in a hidden directory. The bundle loads Qt from Homebrew, so run
  `make install` again after Homebrew upgrades Qt.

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
