#!/usr/bin/env python3
"""Store the current public artwork for each Telegram account."""
from functools import lru_cache
import hashlib
import hmac
import io
import os
from pathlib import Path
import re
import secrets
from socketserver import ThreadingUnixStreamServer
import sqlite3
import tempfile
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from PIL import Image

LIMIT = 4 * 1024 * 1024
USER = r"[1-9][0-9]{0,15}"
ROUTE = re.compile(rf"/v1/wallet-cards/({USER})\.png")
TICKET = re.compile(rf"/v1/wallet-cards/ticket/({USER})/(put|delete)/([a-f0-9]{{64}})")
ROOT = Path(os.environ.get("WALLET_ARTWORK_ROOT", "/var/lib/mokagram-wallet-artwork"))
Image.MAX_IMAGE_PIXELS = 4096 * 4096


def db():
    return sqlite3.connect(ROOT / "tickets.db", timeout=5)


def token_digest(token):
    return hashlib.sha256(token.encode("ascii")).hexdigest()


@lru_cache(maxsize=16)
def cached_artwork(path, revision):
    data = path.read_bytes()
    return data, '"' + hashlib.sha256(data).hexdigest() + '"'


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def reply(self, code, data=b"", headers=()):
        self.send_response(code)
        for name, value in headers:
            self.send_header(name, value)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        if data and self.command != "HEAD":
            self.wfile.write(data)

    def do_GET(self):
        route = ROUTE.fullmatch(self.path)
        if not route:
            self.reply(404)
            return
        try:
            path = ROOT / f"{route[1]}.png"
            version = path.stat()
            data, etag = cached_artwork(path, (version.st_ino, version.st_mtime_ns))
        except FileNotFoundError:
            self.reply(404, headers=(("Cache-Control", "public, max-age=30"),))
            return
        headers = (
            ("ETag", etag),
            ("Cache-Control", "public, max-age=120, stale-while-revalidate=300"),
            ("Content-Type", "image/png"),
            ("X-Content-Type-Options", "nosniff"),
        )
        if self.headers.get("If-None-Match") == etag:
            self.reply(304, headers=headers)
        else:
            self.reply(200, data, headers)

    do_HEAD = do_GET

    def do_POST(self):
        route = TICKET.fullmatch(self.path)
        supplied = hashlib.sha256(self.headers.get("Authorization", "").encode()).digest()
        expected = hashlib.sha256(("Bearer " + os.environ["WALLET_ISSUER_KEY"]).encode()).digest()
        if not route or not hmac.compare_digest(supplied, expected):
            self.reply(403)
            return
        token = secrets.token_urlsafe(32)
        now = int(time.time())
        with db() as conn:
            conn.execute("DELETE FROM tickets WHERE expires < ?", (now,))
            conn.execute("INSERT INTO tickets VALUES (?, ?, ?, ?, ?)",
                         (token_digest(token), route[1], route[2], route[3], now + 90))
        self.reply(200, token.encode("ascii"), (("Cache-Control", "no-store"),))

    def save(self, operation):
        route = ROUTE.fullmatch(self.path)
        authorization = self.headers.get("Authorization", "")
        token = authorization.removeprefix("Bearer ")
        if not route or not re.fullmatch(r"[A-Za-z0-9_-]{43}", token):
            self.reply(403)
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
        except ValueError:
            self.reply(400)
            return
        if operation == "put" and not 0 < length <= LIMIT:
            self.reply(413)
            return
        data = self.rfile.read(length) if operation == "put" else b""
        digest = hashlib.sha256(data).hexdigest()
        dst = ROOT / f"{route[1]}.png"
        with db() as conn:
            conn.execute("BEGIN IMMEDIATE")
            result = conn.execute(
                "DELETE FROM tickets WHERE token = ? AND user = ? AND operation = ? "
                "AND digest = ? AND expires >= ?",
                (token_digest(token), route[1], operation, digest, int(time.time())),
            )
            if result.rowcount != 1:
                self.reply(403)
                return
            if operation == "delete":
                dst.unlink(missing_ok=True)
            else:
                try:
                    with Image.open(io.BytesIO(data), formats=["PNG"]) as image:
                        if max(image.size) > 960 or getattr(image, "n_frames", 1) != 1:
                            raise ValueError("image dimensions")
                        image.load()
                except (ValueError, OSError, Image.DecompressionBombError):
                    self.reply(422)
                    return
                try:
                    if dst.read_bytes() == data:
                        self.reply(204)
                        return
                except FileNotFoundError:
                    pass
                with tempfile.NamedTemporaryFile(dir=ROOT, delete=False) as temp:
                    temp.write(data)
                    staged = Path(temp.name)
                try:
                    staged.replace(dst)
                finally:
                    staged.unlink(missing_ok=True)
        self.reply(204)

    def do_PUT(self):
        self.save("put")

    def do_DELETE(self):
        self.save("delete")

    def setup(self):
        super().setup()
        self.connection.settimeout(10)


def main():
    if len(os.environ.get("WALLET_ISSUER_KEY", "")) < 32:
        raise SystemExit("WALLET_ISSUER_KEY must be configured")
    ROOT.mkdir(parents=True, exist_ok=True)
    with db() as conn:
        conn.execute("CREATE TABLE IF NOT EXISTS tickets ("
                     "token TEXT PRIMARY KEY, user TEXT, operation TEXT, digest TEXT, expires INTEGER)")
    socket = os.environ.get("WALLET_SOCKET")
    if socket:
        with ThreadingUnixStreamServer(socket, Handler) as server:
            Path(socket).chmod(0o666)
            server.serve_forever()
    else:
        with ThreadingHTTPServer(("127.0.0.1", int(os.environ.get("WALLET_PORT", "8789"))), Handler) as server:
            server.serve_forever()


if __name__ == "__main__":
    main()
