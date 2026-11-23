# The configuration

Everything the application reads lives in one directory. On the first start the window asks
where it is: a directory on this machine, or the address of a timelog server that holds it. The
answer is kept in `timelog/config.toml` under the configuration directory of the user,
`~/.config` on Linux, and the window starts there every time after. Edit or remove that file to
choose again. These files sit in the directory.

    log.txt       what happened
    config.toml   what the names in the log stand for
    tasks.txt     what there is to do

`docs/config.example.toml` is a working configuration to copy into that directory. Running the
application against a directory that has no `config.toml` reports so at the right of the strip along
the top and draws nothing.

## One directory for several machines

The directory can instead live on one machine and be served to the others. `server/` is that
directory, ready to be taken out of this tree and made a repository of its own. Its README says
how to run it. On every other machine, give the window that machine as ssh takes it when it asks,
`me@192.168.1.50` or a name from `~/.ssh/config`.

The window opens an ssh tunnel to that machine and talks to the server through it, so the server
is reached with the keys ssh already uses and everything on the way is encrypted. ssh runs with no
terminal, so the key needs no passphrase or has to be in the ssh agent. A machine reached for the
first time is remembered, as answering yes would.

The window comes up at once and fetches the files while a ring turns in the middle of the page,
and holds them in memory only: nothing of the log is written to the machine the window runs on. A
file changed there, an entry, a ticked task or the configuration, is sent to the server straight
away, and a file changed on the server, from another machine or by hand, reaches every window
within a second. Until the files have come, nothing can be written, and where the server cannot
be reached the window says so along the top and keeps trying. Where two machines change the same file at the same
moment, the server keeps the one that arrived first and the other window says that its change
was not kept.

A report is sent from the machine the window runs on, through its own network, so the server
does not need to reach the far end itself.

## A directory that is a git clone

A directory that is the top of a git clone can be shared through its upstream instead of a
server. Every file the window writes is committed and pushed, and every ten seconds the upstream
is fetched and what it holds is rebased under the commits made here. Lines two machines added to
the end of `log.txt` at the same time are both kept. Any other file changed on both sides is left
for you to settle with git.

The box under the folder, **auto sync**, turns this off. It is kept as `sync` beside the
directory, and a configuration without it syncs:

    directory = "/home/me/logs"
    sync = false

With it off, the window reads and writes the files and never runs git, so committing, pulling and
pushing are left to you.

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

One task a line, written as tags and then the task, each piece separated from the next by a colon
and a space: `office: cool: review the patch`. The last `: ` separates the tags from the task, so a
colon with no space after it, as in `3:15`, stays part of the words. A line with no `: ` is a task
with no tags. A line that opens with `x ` is a task that is done. Blank lines and lines that open
with `#` are left alone.

An open task can also stand in the order of what to do next under its first tag. Its place is a
number in brackets in front of it, `[2] office: cool: review the patch`, and each first tag counts
from one. The numbers are written again after every change, so they never have gaps, and a task
that is done leaves the order.

The list reads as an outline. The first tag is a heading, the last tag a heading under it, and
the task an item with a box to tick. A task with only the one tag stands straight under the first
heading, ahead of the headings under it. The first tags stand in alphabetical order, apart from
case. Every heading starts open, and a click on it folds it until it is clicked again.

Ticking a task marks its line done and logs it as an entry stamped now, with its tags and its
words. Tasks ticked together share an entry: a task ticked within a minute of the one before,
under the same first tag, goes on the end of that entry after a comma, as
`office: cool: the tile cache, the sidebar`. A task under other tags of the same first tag keeps
them there, as `, lo: a crash`. The `+` beside a heading starts the field at the top with its tags, and tab there completes
a tag and adds the `: ` after it. A double click on a task opens its whole line for changing in
place.

## config.toml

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
    s          the report menu for the days the cursor's row covers
    t          where the cursor's week went, under each name it was logged under
    c          the configuration, in a panel over the page
    r          read the files again
    q          close

**A panel over the page answers its own keys first**, and hands the keyboard back when it closes.
The question answers `return` and `escape`, and the configuration panel `ctrl-s` and `escape`.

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

## Where a week went

The mark at the end of a week's row opens what that week came to under each of the names it was
logged under: the name, a bar and the hours, longest first. `t` opens the same thing for the week
the cursor is standing in, whichever of its rows that is, and `escape` closes it.

**Only the first piece of a chain counts.** `office: cool: tile cache` and `office: meeting` are
both office, and a name the configuration never listed stands for itself. **There is no target
and nothing owed**, so the bar is the row against the longest row, which is the only comparison
left that means anything. The lines add up to what the week's own row says.

## Writing an entry

The row along the top is the whole of it: the tag, a description, and `Save`. The description can
be as long as you like. A report sends at most 255 characters of words on a line, so longer words
are cut to 251 characters and end in ` ...`. The log keeps them whole.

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

**Right-click a week or a day** for the menu, or press `s` on the row the cursor is standing on.
An entry row stands for the day it was logged on, so the same key on one of those asks about that
day. The menu holds two things and nothing else: **Copy report** puts on the clipboard what would
be sent for those days, and **Send report** sends it. Where the configuration marks no server
there is no menu at all.

Nothing shows the lines a second time. The sheet under the menu is the report: the same days, the
same entries, the same times.

## Submitting

**Send report** asks before anything leaves the machine. The question names the category, how
many days and the first and last of them. `return` or "send it" goes through with it and `escape`
or "stop" gives up. It asks every time.

What goes on the wire is one `POST` (or whatever `method` says) to `url`, with the body as
`application/x-www-form-urlencoded`: one field per day, named by the date and holding that day's
lines. `auth_header` goes in the `Authorization` header. That is what the editor plugins send.

The outcome goes at the right of the strip along the top, where the window says everything else
it has to say: what
was sent and where, or what went wrong and the HTTP status where the far end gave one. It stands
until the next report is asked for. **Nothing is called sent unless the reply said so.** A
reply that never arrives is not a success, and neither is a 500.

A request gives up after four seconds if nothing answers at all, and after sixty for the whole of
it, so an unreachable host cannot hold the window.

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
being read the way it should be. Both read the log chosen in the window, and `--check` reads only
a directory, not a server. Under X11 or Wayland `--shot` needs the platform to be forced to one
that draws off screen. Pointing `XDG_CONFIG_HOME` at a directory holding a `timelog/config.toml`
of its own reads another log:

    QT_QPA_PLATFORM=offscreen timelog --shot page.png
