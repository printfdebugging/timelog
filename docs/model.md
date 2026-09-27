# Notes on the model

What follows is what had to be decided on the way, and why the pieces are where they are.

## An entry that ends exactly at midnight

The design brief says an entry ending exactly at midnight is the last of its day, drawn as `24:00`, and
not the first of the next. The Emacs parser splits an entry only when the time it measures runs
**past** midnight, and gives every other entry the day of its own stamp. An entry stamped
`2026-09-27 00:00` that began at 23:00 the evening before therefore landed on the twenty-seventh
with a start of 23:00, which puts it in that day's future.

This reads that instead. The entry takes the day the line above it was stamped on. For every
other entry that day and the day of its own stamp are the same, so nothing else changes. The
drawing half of the rule, where a start plus a length that comes to a whole number of days reads
as 1440 rather than zero, is the same in both.

## A stamp is the only thing that can be written

The log is a run of stamps, and a duration is the gap between two of them. So the row that writes
an entry has no date to pick and no length to type: it stamps the moment it is saved, and the
duration it shows is a reading of the gap from the last stamp to now rather than a field.

The screenshot this page was drawn after works the other way round, storing a duration against a
day and letting either be typed. Taking that literally would mean writing a stamp the clock never
said, either by working backwards from a length or by putting a line in the middle of the file,
and both of those move the time some other entry measured. Neither is worth a date picker.

## What an entry is filed under

The tag of an entry is the longest one the configuration lists that the entry sits under, by the
same prefix rule everything else rests on, and the description is whatever is left once that tag
has been taken off. An entry no configured tag covers keeps the whole of its text as its
description.

That is why changing the words of an entry can leave its tag alone: the tag is found again from
the line, the new words are put after it, and the stamp is never touched.

## The report is asked for from the row it is about

The sheet already draws the days and the lines a report holds, so a page that gathered them again
under a period picked by hand was the same fact drawn twice. The period now comes from the row:
the week for a week row, the day for a day row and for an entry logged on it. Nothing draws the
lines a second time, which is what a preview would have been.

That leaves nowhere to pick a category, so the configuration says which one the window submits:
`submit = true` on a server table. A configuration that marks none submits nothing, and the panel
does not open at all.

## Where the arithmetic lives

Everything that can be measured without a display is in `timelog-core`, which links no Qt beyond
the standard library: the parser, the prefix rule, the weeks and days a timesheet is made of, the
report, and reading and writing the files. `timelog-models` wraps it in list models for QML and
holds no arithmetic of its own. The test binary links only `timelog-core`, so the whole of the
model is measured with no window and no platform plugin.

## The configuration is declarative

`config.el` was an ordinary Lisp file, so it could work out what it returned. `config.toml` cannot,
and does not need to. The shape is groups, the tags that may be completed, and the servers a
report goes to.

## What is not here yet

Submitting a stretch that is neither a day nor a week, since those are the rows the sheet has.
