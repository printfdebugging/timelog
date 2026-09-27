# Notes on the port

The model here is the one the Emacs implementation carries, and the brief is the description of
it. Both were read before any of this was written. What follows is what had to be decided on the
way, and where the two disagreed.

## An entry that ends exactly at midnight

The brief says an entry ending exactly at midnight is the last of its day, drawn as `24:00`, and
not the first of the next. The Emacs parser splits an entry only when the time it measures runs
**past** midnight, and gives every other entry the day of its own stamp. An entry stamped
`2026-09-27 00:00` that began at 23:00 the evening before therefore landed on the twenty-seventh
with a start of 23:00, which puts it in that day's future.

This reads the brief instead. The entry takes the day the line above it was stamped on. For every
other entry that day and the day of its own stamp are the same, so nothing else changes. The
drawing half of the rule, where a start plus a length that comes to a whole number of days reads
as 1440 rather than zero, is the same in both.

## Where the arithmetic lives

Everything that can be measured without a display is in `timelog-core`, which links no Qt beyond
the standard library: the parser, the prefix rule, the box state machine, the timeline layout, the
breakdown, the report, and reading and writing the files. `timelog-models` wraps it in
list models for QML and holds no arithmetic of its own. The test binary links only `timelog-core`,
so the whole of the model is measured with no window and no platform plugin.

## The configuration is declarative

`config.el` was an ordinary Lisp file, so it could work out what it returned. `config.toml` cannot,
and does not need to. The shape is the same: groups, the tasks that may be
completed, and the servers a report goes to.

## What is not here yet

Submission over the wire. `buildReport` produces the days, the lines sorted longest first, and the
form body for each, and the server table names the address and the method. Nothing sends it, so
`:Submit` has no counterpart; `--check` and the report text stand in for `:Report`.
