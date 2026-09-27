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
    submit = true

`auth_header` is whatever goes in the `Authorization` header of the request. `submit` marks the
one category the window sends, since it asks for a report from a row of the sheet rather than from
a page where a category could be picked. A configuration that marks none sends nothing at all, and
where it marks several the first of them is the one.

**A value opening with a dollar names an environment variable and stands for whatever that holds.**
It works on any of the three, and it is how a token stays out of this file. Writing the token out
in the file instead puts it in every backup of the directory, in whatever syncs it between
machines, and in front of anyone you ever show the configuration to. A name the environment does
not hold stands for nothing, so a missing variable is a request with no credentials rather than
one carrying the word `$TIMELOG_OFFICE_TOKEN`.

## The keys

    a          write an entry: the cursor goes to the tag
    j k        move the cursor, up and down
    g / G      to the top, to the bottom
    space      open the week under the cursor, or close it
    e          change the words of the entry under the cursor
    s          what would be sent for the days the cursor's row covers
    c          the configuration, in a panel over the page
    r          read the files again
    q          close

**A panel over the page answers its own keys first**, and hands the keyboard back when it closes.
The report panel answers `ctrl-c` to copy, `s` to send, `return` to go through with the question
and `escape` to close. The configuration panel answers `ctrl-s` and `escape`.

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

## Editing the configuration

`c` opens `config.toml` over the page. It is a text box that saves, so undo, redo, selection,
select all and the clipboard are whatever they are everywhere else. `ctrl-s` writes the file and
everything on the page is worked out again from it. `escape` closes without writing, and with
unsaved changes it says so and waits for a second `escape`.

**A configuration that does not parse never reaches the disk.** It is read first, and where it
does not read the panel stays open with the text as typed, the trouble names the line and the
column it is on, and the file that was there is left alone.

## The report

**Right-click a week or a day**, or press `s` on the row the cursor is standing on, and a panel
opens holding what would be sent for the days that row covers. An entry row stands for the day it
was logged on, so the same key on one of those opens that day.

The panel holds the report itself: the category, the days, the address it would go to, and then
each day with its `H:MM entry` lines exactly as the far end is given them. A day the period holds
nothing on for the category is not there, because it is not sent either.

`Copy` puts that text on the clipboard, `ctrl-c` does the same, and `escape` closes the panel.
Where the configuration marks no server the panel does not open at all.

## Submitting

`Send`, or `s` while the panel stands, asks before anything leaves the machine. The question is
asked along the bottom of the panel, under the report it is about: it names the category, how many
days and the first and last of them. `return` or "send it" goes through with it and `escape` or
"stop" gives up. It asks every time.

What goes on the wire is one `POST` (or whatever `method` says) to `url`, with the body as
`application/x-www-form-urlencoded`: one field per day, named by the date and holding that day's
lines. `auth_header` goes in the `Authorization` header. That is what the editor plugins send.

The outcome takes the same line: what was sent and where, or what went wrong and the HTTP status
where the far end gave one. **Nothing is called sent unless the reply said so.** A
reply that never arrives is not a success, and neither is a 500.

A request gives up after four seconds if nothing answers at all, and after sixty for the whole of
it, so an unreachable host cannot hold the window.

That line otherwise says where the credentials are coming from -- the name of the environment
variable, or that it is not set, or that the header is written out in the configuration. It never
shows the value.

## The command line

    timelog                          open on the log
    timelog --pointer 600 260        put the pointer there before the grab
    timelog --pointer 500 300 -400   press there, drag that far sideways, let go
    timelog --pointer 500 300 0 1    press the right button there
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
