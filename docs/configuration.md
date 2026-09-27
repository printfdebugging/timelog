# The configuration

Everything the application reads lives in one directory, named by the `LOGS_HOME` environment
variable. Two files sit in it.

    log.txt       what happened
    config.toml   what the names in the log stand for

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

## config.toml

### groups

A name, the label it is drawn with, and the prefixes that stand for it. A group with no `match`
list stands for its own name.

    [groups.office]
    label = "Office"
    match = ["office", "collabora"]

### tasks

A category to the tasks under it. This is what the tag field completes against, and it is also
what a written entry is read back against: the longest tag an entry sits under is its tag, and the
rest of the line is the description. A category listing nothing stands on its own as a tag.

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

    1 2        the log, the report
    a          write an entry: the cursor goes to the tag
    j k        move the cursor, up and down
    g / G      to the top, to the bottom
    space      open the week under the cursor, or close it
    e          change the words of the entry under the cursor
    r          read the files again
    q          close

**A page answers its own keys first.** The same letter is free to mean one thing on one page and
another on the next, and only the page in view answers to it. What a page does not want falls
through to the list above, which works wherever you are.

The report page answers `d` `w` `m` for the period, `p` `n` `t` to step it, `r` to read the files
again, `ctrl-c` to copy, `s` to send, and then `return` to go through with it or `escape` to stop.

`return` in either field of the top row saves the entry, and `escape` hands the keyboard back to
the page.

## The timesheet

One panel for each week the log has anything in, newest first, closed until it is opened. The
panel says which days it covers and what they came to. Opening one shows a section for each day
something was logged on, with that day's own total, and under it the entries of that day.

An entry shows what it was filed under, what was done, and how long it took. **No duration is
stored anywhere.** It is the stretch from the stamp on the line above to the entry's own stamp,
which is why an entry that is edited keeps the time it measured and one that is removed hands its
time to the entry after it.

The pencil on a row opens the words of that entry, and nothing else: the tag, the day and the hour
are what the log was written with. `return` writes the line again with its stamp untouched and
`escape` leaves it alone.

## Writing an entry

The row along the top is the whole of it: the tag, a description of at most 255 characters, and
`Save`.

**There is no date to pick.** A line of the log is a stamp, and the only stamp the application can
write honestly is the moment it saves, so today is the only day an entry can land on. The date
stands in the row as plain text to say which day that is.

**There is no length to type either.** `Duration` is a reading rather than a field: the gap
between the last stamp of the log and now, counting up while the row sits there, which is what the
entry is about to be worth.

The tag completes against the `[tasks]` table. What is typed is matched anywhere in a tag rather
than only at its start, and the ones that open with it come first. Where more than one tag holds
it they are listed under the field: `up` and `down` move through the list, `tab` or `return` takes
the marked one. Where exactly one holds it and that one opens with what was typed, the rest of it
is shown in grey after the cursor and `tab` takes it; where it does not, there is no tail to show,
so the list is put up instead. `tab` with nothing left to complete moves on to the description.

## The report page

The other page is what would be sent, for a period around the day it is standing on. `day`, `week`
or `month` picks the period and `p`, `n` and `t` step it. A week runs Monday to Sunday.

Under the heading are the days the period holds, each with its `H:MM entry` lines exactly as the
far end is given them. A day the period holds nothing on for the category is not shown, because it
is not sent either. A period with nothing in it says so.

A category is on this page only where the configuration names a `[server.<category>]` for it.
Where it names more than one, a row of tabs picks which is in view, and that is the one that is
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
    timelog --date 2026-09-26        take the report around another day
    timelog --view report            open on the report rather than the timesheet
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
