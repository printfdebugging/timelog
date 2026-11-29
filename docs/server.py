#!/usr/bin/env python3
# Serves the files of timelog from the directory this script stands in, so that every machine that
# runs the window reads and writes the one log, the one task list and the one configuration.
#
# Copy it into the directory that holds config.toml, log.txt and tasks.txt, and run python3
# server.py there. It listens on 127.0.0.1:8765 only, so the window reaches it through an ssh
# tunnel. When the window asks where the log is, give it this machine as ssh takes it, such as
# me@192.168.1.10, or a host from ~/.ssh/config, here timelog:
#
#     Host timelog
#        HostName 192.168.1.10
#        User me
#        IdentityFile ~/.ssh/timelog
#        IdentitiesOnly yes
#        AddKeysToAgent yes
#
# ssh runs with no terminal, so the key needs no passphrase or has to be in the ssh agent.
#
# Where that directory is a git repository, every change written through the server is committed
# a couple of seconds after the writes stop, and pushed where the branch has an upstream.
#
#     GET  /files              the name and version of every file, as JSON
#     GET  /files/<name>       a file, with its version in the ETag header
#     PUT  /files/<name>       a new file, refused with 412 unless If-Match names its version now
#     GET  /events?known=<d>   held open until the versions differ from d, then as GET /files
#
# A version is the SHA-256 of the contents in hex, so a client can work it out for its own copy.
# The answers to /files and /events carry the digest of all the versions in the X-Versions header,
# which is what /events takes back as known.
# A file edited on this machine by hand is seen the same way as one written through a PUT.
#
# Where TIMELOG_TOKEN is set, every request has to carry "Authorization: Bearer <token>".

import argparse
import hashlib
import hmac
import json
import os
import re
import subprocess
import threading
import time
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlsplit

HERE = os.path.dirname(os.path.abspath(__file__))
# The window takes this port where the address it is given names none, so the two are changed
# together.
PORT = 8765
NAME = re.compile(r"^[A-Za-z0-9_-][A-Za-z0-9._-]*\.(txt|toml|ics)$")
TOKEN = os.environ.get("TIMELOG_TOKEN", "")
# How long an events request is held before it is answered with nothing new.
HOLD = 25
WRITING = threading.Lock()
# Set by every write. The writes of the last QUIET seconds go into one commit.
WRITTEN = threading.Event()
QUIET = 2


def version(data):
    return hashlib.sha256(data).hexdigest()


def versions():
    held = {}
    for name in sorted(os.listdir(HERE)):
        path = os.path.join(HERE, name)
        if NAME.match(name) and os.path.isfile(path):
            with open(path, "rb") as file:
                held[name] = version(file.read())
    return held


def digest(held):
    return version(json.dumps(held, sort_keys=True).encode())


def git(*words):
    return subprocess.run(["git", "-C", HERE, *words], capture_output=True, text=True)


# Commits what was written and pushes it, one run of writes at a time. Trouble with either is
# printed and the server goes on serving.
def record():
    while True:
        WRITTEN.wait()
        time.sleep(QUIET)
        WRITTEN.clear()
        names = list(versions())
        git("add", "--", *names)
        if git("diff", "--cached", "--quiet").returncode == 0:
            continue
        changed = git("diff", "--cached", "--name-only").stdout.split()
        done = git("commit", "-m", "record " + ", ".join(changed))
        if done.returncode != 0:
            print(done.stderr.strip(), flush=True)
            continue
        if git("rev-parse", "--abbrev-ref", "@{upstream}").returncode == 0:
            sent = git("push")
            if sent.returncode != 0:
                print(sent.stderr.strip(), flush=True)


class Handler(BaseHTTPRequestHandler):
    def answer(self, status, body=b"", kind="application/json", tag=None, known=None):
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        if tag is not None:
            self.send_header("ETag", tag)
        if known is not None:
            self.send_header("X-Versions", known)
        self.end_headers()
        self.wfile.write(body)

    def allowed(self):
        if not TOKEN:
            return True
        said = self.headers.get("Authorization", "")
        if hmac.compare_digest(said.encode(), ("Bearer " + TOKEN).encode()):
            return True
        self.answer(HTTPStatus.UNAUTHORIZED)
        return False

    # The name in /files/<name>, and None for any other path or a name outside the directory.
    def named(self, path):
        if not path.startswith("/files/"):
            return None
        name = path[len("/files/"):]
        return name if NAME.match(name) else None

    def do_GET(self):
        if not self.allowed():
            return
        url = urlsplit(self.path)
        if url.path == "/files":
            held = versions()
            self.answer(HTTPStatus.OK, json.dumps(held).encode(), known=digest(held))
            return
        if url.path == "/events":
            known = parse_qs(url.query).get("known", [""])[0]
            until = time.monotonic() + HOLD
            held = versions()
            while digest(held) == known and time.monotonic() < until:
                time.sleep(0.5)
                held = versions()
            self.answer(HTTPStatus.OK, json.dumps(held).encode(), known=digest(held))
            return
        name = self.named(url.path)
        path = os.path.join(HERE, name) if name else None
        if path is None or not os.path.isfile(path):
            self.answer(HTTPStatus.NOT_FOUND)
            return
        with open(path, "rb") as file:
            data = file.read()
        self.answer(HTTPStatus.OK, data, "text/plain; charset=utf-8", version(data))

    def do_PUT(self):
        if not self.allowed():
            return
        name = self.named(urlsplit(self.path).path)
        if name is None:
            self.answer(HTTPStatus.NOT_FOUND)
            return
        data = self.rfile.read(int(self.headers.get("Content-Length", "0")))
        path = os.path.join(HERE, name)
        # A file that does not exist yet has the version of no contents at all.
        with WRITING:
            now = b""
            if os.path.isfile(path):
                with open(path, "rb") as file:
                    now = file.read()
            if self.headers.get("If-Match", "") != version(now):
                self.answer(HTTPStatus.PRECONDITION_FAILED, now, "text/plain; charset=utf-8", version(now))
                return
            spare = path + ".writing"
            with open(spare, "wb") as file:
                file.write(data)
            os.replace(spare, path)
        WRITTEN.set()
        self.answer(HTTPStatus.OK, tag=version(data))


def main():
    said = argparse.ArgumentParser(description="Serve the timelog files in " + HERE)
    said.add_argument("--host", default="127.0.0.1", help="the address to listen on")
    said.add_argument("--port", type=int, default=PORT)
    given = said.parse_args()
    server = ThreadingHTTPServer((given.host, given.port), Handler)
    server.daemon_threads = True
    if git("rev-parse", "--is-inside-work-tree").returncode == 0:
        threading.Thread(target=record, daemon=True).start()
    print(f"serving {HERE} on {given.host}:{given.port}", flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
