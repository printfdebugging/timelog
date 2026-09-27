# The configuration

Everything the application reads lives in one directory, named by the `LOGS_HOME` environment
variable. Three files sit in it.

    log.txt       what happened
    tasks.txt     what is meant to happen
    config.toml   what the day is meant to be

`docs/config.example.toml` is a working configuration to copy into that directory. Running the
application against a directory that has no `config.toml` reports so on the bar along the bottom
and draws nothing.

## log.txt

A line is a timestamp, a colon, a space, and the entry.

    2026-09-26 11:20 +0530: office: cool: fixed the tile cache

The stamp says when the entry **ended**. An entry runs from the stamp on the line above it to its
own stamp, so writing a line closes whatever you were doing, and the first line of the file
measures nothing. An entry whose text holds `***` is excluded entirely. An entry holding `**` is
slack: it is counted and it is marked.

The text is a chain of colon-separated pieces, coarse to fine. A prefix matches a whole piece, so
`office` matches `office: cool` and never `officework`.

An entry that runs through midnight is two entries, split at midnight. The evening part belongs to
the day it began and the morning part to the day it ended. An entry ending exactly at midnight is
the last of the day it ran in, drawn as `24:00`.

## tasks.txt

    - [ ] office: cool | weekly meeting { every = "thu", at = "14:00" }
    - [3] upkeep: care | water the plants { every = "everyday" }
    - [x] 2026-09-26 11:07 upkeep: food | breakfast

A box, a chain, a bar, the words, and an optional list of fields at the end. A repeating task is
never crossed off: its box counts the times it has been kept, and the log holds when each of them
was.

The fields are `:from`, `:to`, `:on`, `:at`, `:every`, `:deadline` and `:priority`. `:every` takes
a day name, a list of them, or one of `"weekdays"`, `"weekends"` and `"everyday"`.

## config.toml

### groups

A name, the label it is drawn with, and the prefixes that stand for it. A group with no `match`
list stands for its own name.

    [groups.office]
    label = "Office"
    match = ["office", "collabora"]

### boxes

An ordered list. A box is a group, a size and a place in the order, and it has **no hour of its
own**. The first box is the anchor, which is sleep, and everything else follows it, so a day that
starts late is a day that runs late rather than one that failed.

    [[boxes]]
    group = "office"
    hours = 8
    days = "weekdays"

`days` says which days of the week the box holds on, in the same words a task's `every` takes: a
day name, a list of them, or one of `"weekdays"`, `"weekends"` and `"everyday"`. A box that names
no days holds on every one of them.

**On a day a box does not hold it is not there at all.** It is not owed its time, it is not drawn,
it is not in what is still to come, and it is not counted in the day's owed total. Time logged
against its group on such a day is still time; it just belongs to no box, so it lands where
anything unclaimed lands and wears the cross unless the `natural` list covers it. Over a period,
a box is asked for its size once for each day it holds on, so eight hours on weekdays over a month
with twenty-two weekdays in it is a hundred and seventy-six hours and not two hundred and forty.

`hours` and `minutes` add together, so a box of an hour and a half names both. A box asks for one
thing and puts up with nothing else; what happens anyway whichever box the day is in belongs on
the `natural` list above, not on the box.

A box may name its own `label` and its own `match` list instead of taking the group's.

### tasks

A category to the tasks under it. This is what the entry field completes against. A category
listing nothing stands on its own as a chain.

    [tasks]
    office = ["cool"]
    upkeep = ["food", "care"]

### server

Where a report is submitted, per category.

    [server.office]
    url = "https://example.invalid/timesheet"
    method = "POST"
    auth_header = "$TIMELOG_OFFICE_TOKEN"

`auth_header` is whatever goes in the `Authorization` header of the request. A category with no
`[server.<name>]` table has nowhere to send a report and is left off the report page.

**A value opening with a dollar names an environment variable and stands for whatever that holds.**
It works on any of the three, and it is how a token stays out of this file. Writing the token out
in the file instead puts it in every backup of the directory, in whatever syncs it between
machines, and in front of anyone you ever show the configuration to. A name the environment does
not hold stands for nothing, so a missing variable is a request with no credentials rather than
one carrying the word `$TIMELOG_OFFICE_TOKEN`.

## The keys

    1 2 3 4    the day, where the time went, the chart, the report
    d R        the day and the report
    e E        the configuration and the task list, in a panel over the page
    j k        move the cursor, up and down
    g g / G    to the top, to the bottom
    p n        the day before, the day after
    t .        today
    a          write an entry
    return     change the words of the entry under the cursor
    x          take the entry under the cursor out of the log
    r          read the files again
    q          close

**Every button prints the key that works it**, at the end of its label in a dimmer tone, so a page
says what it can do without this being read first. The two are the same thing underneath, so they
cannot come apart.

**A page answers its own keys first.** The same letter is free to mean one thing on the chart and
another on the report, and only the page in view answers to it. What a page does not want falls
through to the list above, which works wherever you are. So `d` opens the day view from most
places and picks the day period on the report page, and `a` writes an entry from most places and
picks the area depth on the chart. The numbers `1` to `4` always reach the four views. A small `e` opens `config.toml` and a capital
`E` opens `tasks.txt`; neither displaces anything, since no page claims either.

The chart page answers `a` area, `t` task, `s` count slacking, `c` curves, `u` up and down,
`l` lines, `-` and `+` the zoom, `f` fit, and `h` hide or show everything.

The breakdown page answers `d` `w` `m` `y` for the period, and `p` `n` `t` to step it and `r` to
read the files again.

The report page answers `d` `w` `m` for the period, `p` `n` `t` to step it, `r` to read the files
again, `ctrl-c` to copy, `s` to send, and then `return` to go through with it or `escape` to stop.

While the entry field is open the chains that hold what has been typed are listed under it,
wherever in them it sits, with the ones that open with it first. `up` and `down` move through the
list, `tab` or `return` takes the marked one, `escape` puts the list away, and `return` after that
writes the line as typed. The grey text after the cursor is the rest of the marked chain, and it
is shown only where that chain opens with what was typed, since otherwise there is no tail of it
to show.

## Where the time went

The second tab is a period as its parts, picked as a day, a week, a month or a year and stepped
with `p`, `n` and `t`. A period that has not finished is cut off at today, since days that have
not happened cannot have been logged.

The nesting is the chain of an entry rather than anything the configuration says, so work nobody
listed still shows: **the first piece of a chain is the group and the last piece before the
description is the row under it**. So `office: cool: tile cache` is office then cool, and
`office: cool: 1234: fix the crash` is office then 1234. A chain of one piece stands as a group
with one row of its own name.

Every row carries its time and what it came to out of the whole period, longest first at both
levels, and the last line is what nothing claimed. The bar beside a row is that row against the
longest one on the page, because a bar of the period would be a sliver on anything longer than a
day; the number beside it is the share of the period.

## Editing the files

`e` opens `config.toml` over the page and `E` opens `tasks.txt`. It is a text box that saves, so
undo, redo, selection, select all and the clipboard are whatever they are everywhere else.
`ctrl-s` writes the file and everything on every page is worked out again from it. `escape` closes
without writing, and with unsaved changes it says so and waits for a second `escape`.

`ctrl-space` in the task list offers what may go where the cursor is: the chains between the box
and the bar, the field names inside the braces, a field's own words after its equals, and the
whole shape of a line where there is nothing on one yet. A field that wants a date is offered
today's. It appears only when it is asked for, never while typing. `up` and `down` move through
it, `tab` or `return` takes the marked one, and `escape` puts it away without closing the panel.
The chains come from the configuration held in the panel where that parses, and from the one on
disk where it does not, so a half-edited configuration does not stop the plan completing.

**A configuration that does not parse never reaches the disk.** It is read first, and where it
does not read the panel stays open with the text as typed, the trouble names the line and the
column it is on, and the file that was there is left alone. The task list is free text and takes
whatever is typed.

## The chart

The fourth tab is the time a day went on each thing, over the whole log. Nothing about it is
configured: the series are the entries themselves, named by the first and the last piece of a
chain with the description dropped, so `office: cool: fixed the tile cache` is counted under
office and cool, and `office: cool: 1234: fix the crash` under office and 1234.

    area / task        one series per area, or one per task under an area
    curves / up and down / lines
                       the same days stacked as curves, stacked as a column a
                       day above and below the axis, or each series drawn from
                       the axis on its own
    count slacking     whether the entries holding a double asterisk are counted
    - slider + fit     how many days fit on the screen, and the whole period again
    drag               pans sideways

The two stacked shapes are drawn to the busiest day. Lines are not stacked, so they are drawn to
the busiest single series instead, and the hover names the series whose line runs nearest the
pointer rather than the band it is inside.

The legend is the control. Every row is a group or one of the tasks under it, with the time it
accounts for over the period. Its box is also its swatch: the colour says which band on the chart
the row is, and whether the box is filled says whether that band is being drawn. A row the depth
in hand gives no band of its own takes a grey that is none of the series colours. Ticking a group
carries the tasks under it, and a group whose tasks are all off reads as off.

The button at the end of a row says which side of the axis that row is drawn on in the up and down
shape: a plus is above the line and a minus below it, and pressing it moves the row across. A group
shows a minus when any one of the tasks under it is below. The other two shapes pay no attention to
the split. "hide all" at the top of the legend takes the whole period off the chart, and pressing
it again brings it back; that plus one ticked box is how a series is seen on its own.

## The report page

The fifth tab is what would be sent, for a period around the day the rest of the window is on.
`day`, `week` or `month` picks the period and `p`, `n` and `t` step it, the same keys the day view
steps days with. A week runs Monday to Sunday.

Under the heading are the days the period holds, each with its `H:MM entry` lines exactly as the
far end is given them. A day the period holds nothing on for the category is not shown, because it
is not sent either. A period with nothing in it says so.

A category is on this page only where the configuration names a `[server.<category>]` for it.
Where it names more than one, a row of pills picks which is in view, and that is the one that is
sent.

## Submitting

`s`, or the send button, asks before anything leaves the machine. The question names the category,
how many days and the first and last of them; `return` or the "send it" button goes through with
it and `escape` or "stop" gives up. It asks every time.

What goes on the wire is one `POST` (or whatever `method` says) to `url`, with the body as
`application/x-www-form-urlencoded`: one field per day, named by the date and holding that day's
lines. `auth_header` goes in the `Authorization` header. That is what the editor plugins send.

The outcome is put along the bottom of the page: what was sent and where, or what went wrong and
the HTTP status where the far end gave one. **Nothing is called sent unless the reply said so.** A
reply that never arrives is not a success, and neither is a 500.

A request gives up after four seconds if nothing answers at all, and after sixty for the whole of
it, so an unreachable host cannot hold the window.

The line along the bottom of the page otherwise says where the credentials are coming from -- the
name of the environment variable, or that it is not set, or that the header is written out in the
configuration. It never shows the value.

## The command line

    timelog                          open on today
    timelog --date 2026-09-26        open on another day
    timelog --view where             open on the breakdown, the chart or the report
    timelog --pointer 600 260        put the pointer there before the grab
    timelog --pointer 500 300 -400   press there, drag that far sideways, let go
    timelog --key s --key return     press those keys, in the order given
    timelog --settle 2500            wait that many milliseconds before the grab
    timelog --check                  read the files, print what came out, and stop
    timelog --shot page.png          write the window to a file once it is drawn, and stop

`--key` takes a letter, a capital for the shifted key, a caret in front for the control modifier
(`^c`, `^ ` for ctrl-space), or the name of one that has no letter of its own: `return`, `enter`, `escape`, `tab`,
`space`, `period`, `home`, `end`, `up`, `down`, `left`, `right`.
`--settle` is for a page that has set something going, such as a request, and has nothing to show
until the answer comes back.

`--pointer` may be given more than once, and each one is worked through on a frame of its own, so
a run of clicks can be made before the page is grabbed. A click is a drag of nought.

`--check` and `--shot` need no display, so a machine with none can still say whether the log is
being read the way it should be. Under X11 or Wayland `--shot` needs the platform to be forced to
one that draws off screen:

    LOGS_HOME=~/logs QT_QPA_PLATFORM=offscreen timelog --shot page.png
