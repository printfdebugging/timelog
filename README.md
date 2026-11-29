# timelog

A timesheet over a plain text log of stamps.

> [!NOTE]
> I prefer to write code by hand, but this tool is an exception: an LLM wrote
> it and I haven't read the code. Having something that works now is better
> than spending a month writing a UI for appending lines to a text file.
>
> I use it every day on Windows, macOS and Linux and it works, and from how it
> behaves the quality is reasonable. I am happy with that for now.

> [!WARNING]
> [docs/server.py](./docs/server.py) is unreviewed code that accepts requests
> and writes files. It listens on 127.0.0.1 only and is meant to be reached
> through ssh, so keep it that way, and set `TIMELOG_TOKEN` if other users share
> the machine it runs on.

<p>
  <a href="docs/screenshots/timesheet.png"><img src="docs/screenshots/timesheet.png" alt="timesheet" width="32%"></a>
  <a href="docs/screenshots/tasks.png"><img src="docs/screenshots/tasks.png" alt="tasks" width="32%"></a>
  <a href="docs/screenshots/stats.png"><img src="docs/screenshots/stats.png" alt="stats" width="32%"></a>
</p>

# Build Instructions

## Environment Setup
- Run [dependencies.sh](./tooling/dependencies.sh)
- On Windows
  - Installs MSYS2, Git, VSCode
  - Installs the compilers, build tools and Qt under the `clang64/mingw-w64-clang-x86_64` MSYS2 toolchain
  - Adds `C:\msys64\clang64\bin` to the path
- On MacOS
  - Installs Homebrew
  - Installs the compilers, build tools and Qt with `brew`
- On Linux
  - Installs the packages

> [!NOTE]
> `dependencies.sh` only installs packages for Archlinux. If you use some
> other distribution, feel free to find the equivalent package names and add
> them to the script, thanks!

## Build Steps
```bash
make debug    # Debug build with CMake, with the address and UB sanitizers
make test     # Unit tests and QML tests
make run      # Debug build, then start the window
make bench    # Release build, then time ten years of log
make reformat # clang-format the sources
```

## Installing
```bash
make install  # Release build, installed for the user who runs it
```

Run it from the shell `dependencies.sh` set up: the MSYS2 clang64 shell on Windows, Homebrew's
tools on macOS. `PREFIX` and `APPS` can be given on the command line.

- On Linux
  - `~/.local/bin/timelog`, a desktop entry and an icon, so the launcher lists it
- On Windows
  - `%LOCALAPPDATA%\Programs\timelog`, with the Qt libraries copied beside the binary, so it runs on a machine without Qt
  - A shortcut in the Start Menu
- On MacOS
  - `timelog.app` in `~/Applications`, so Spotlight finds it, and the rest in `~/.local`
  - The bundle loads Qt from Homebrew

# How it works

Every line of `log.txt` is the moment something finished, so an entry is the stretch from the
line above it to its own stamp, and a duration is never stored. The window reads that log back as
weeks, days and entries, and writes to it from one row along the top: a tag, a sentence, and a
button that stamps the moment it is pressed.

    2026-11-27 09:30 +0000: work: website: page load time

# See also

- [docs/server.py](./docs/server.py)
- [~/.config/timelog](./docs/example-config)
