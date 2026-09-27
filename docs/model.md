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

## The verdict a box in hand gives

Every entry is judged against the first box that still owes time. An entry belonging to that box
is right, an entry belonging to a box further down the order is early, and an entry no box asks
for is either allowed or wrong.

A box the day never meets holds the order open. The whole of a day logged after an unfinished
sleep therefore reads as early. That is the model working, not a fault, but it is worth knowing
before setting a size: a sleep box of eight hours is met by one calendar day only when both halves
of the night fall on it. The fixture under `tests/fixtures` asks for seven.

## What the still-to-come layout leaves out

The first box is the anchor. It is not laid out again in what is still to come, because a day that
starts late runs late rather than failing. Every other box with time still owed is laid end to end
from now, in order, and a task with a time of its own splits the box it falls inside.

## Where the arithmetic lives

Everything that can be measured without a display is in `timelog-core`, which links no Qt beyond
the standard library: the parser, the prefix rule, the box state machine, the timeline layout, the
breakdown, the report, and reading and writing the files. `timelog-models` wraps it in
list models for QML and holds no arithmetic of its own. The test binary links only `timelog-core`,
so the whole of the model is measured with no window and no platform plugin.

## The configuration is declarative

`config.el` was an ordinary Lisp file, so it could work out what it returned. `config.toml` cannot,
and does not need to. The shape is the same: groups, an ordered list of boxes, the tasks that may
be completed, and the servers a report goes to.

## What a box holds on

A box may name the days of the week it holds on, in the same words a task's `every` takes and read
by the same function, so the two can never come to differ about what a word covers. On a day a box
does not hold it is not one of the day's boxes at all: not owed, not drawn, not in what is still
to come. Time logged against its group that day is still time and lands where anything unclaimed
lands. Over a period a box is asked for its size once for each day it holds on, which is what
keeps "office had a hundred and seventy of two hundred and sixteen hours" from being a lie about
a month with weekends in it.

## What is not here yet

Submission over the wire. `buildReport` produces the days, the lines sorted longest first, and the
form body for each, and the server table names the address and the method. Nothing sends it, so
`:Submit` has no counterpart; `--check` and the report text stand in for `:Report`.

Ticking a task in `tasks.txt` from inside the window. The parser reads the task list, the pins
reach the day view, and `Store` can write the log, but the window has no task page.
