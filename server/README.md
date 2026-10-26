# timelog server

This directory holds the files of timelog, `config.toml`, `log.txt`, `tasks.txt` and
`calendar.ics`, together with the server that hands them to every machine running the window.
Put the files here beside the script.

## Running it

    make install      start the server now and at every boot
    make uninstall    stop it and take away what install put in place

Install runs the server as a systemd service of the user. Starting at boot without a login needs
lingering, which install turns on where it was off. Uninstall turns it off again only in that
case. Neither touches the files of the log.

The server can also be started by hand with `python3 timelog-server.py`. It listens on port 8765
of this machine only, and every window reaches it through an ssh tunnel, so a machine that can
log in here over ssh can read and change the files and no other can.

On the machines that run the window, give it this machine as ssh takes it, `me@192.168.1.50`,
when it asks where the log is. The window logs in with the keys ssh already uses there, which
need no passphrase or have to be in the ssh agent.

## Keeping the history

Where this directory is a git repository, every change written through the server is committed
a couple of seconds after the writes stop, and pushed where the branch has an upstream. The
service runs as the user, so it commits with the user's git name and pushes with the user's
keys. A key that asks for a passphrase cannot be used without a login, so the push needs one
that does not, or a remote over HTTPS with stored credentials. A failed push is printed to the
journal (`journalctl --user -u timelog-server`) and the next commit tries again.

A file edited here by hand reaches every window at once, and is committed with the next change
that comes through the server.

## Keeping it to yourself

Every user of this machine can reach the port. Where other users share it, set the same
`TIMELOG_TOKEN` for the server and for every window. For the service, put it in with
`systemctl --user edit timelog-server` as `Environment=TIMELOG_TOKEN=...`.
