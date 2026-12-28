"""Downloads from a small server on this computer. Run with: python3 -m unittest discover tests

Needs the program: make. A test marked expectedFailure describes a known bug. Remove the mark together with the bug.
"""
import os
import pathlib
import socket
import subprocess
import tempfile
import threading
import unittest

PROGRAM = pathlib.Path(os.environ.get("PROGRAM", pathlib.Path(__file__).resolve().parent.parent / "mini_wget_c")).resolve()


class Server:
    """Gives fixed answers, one for each path, and remembers what it was asked."""

    def __init__(self, answers):
        self.answers, self.requests = answers, []
        self.socket = socket.create_server(("127.0.0.1", 0))
        self.port = self.socket.getsockname()[1]
        threading.Thread(target=self.run, daemon=True).start()

    def run(self):
        while True:
            try:
                client, _ = self.socket.accept()
            except OSError:
                return
            with client:
                request = b""
                while b"\r\n\r\n" not in request:
                    part = client.recv(4096)
                    if not part:
                        break
                    request += part
                self.requests.append(request.decode())
                answer = self.answers.get(request.split(b" ")[1].decode(), b"HTTP/1.1 404 Not Found\r\n\r\n")
                client.sendall(answer.replace(b"PORT", str(self.port).encode()))


def ok(body, *headers):
    lines = ["HTTP/1.1 200 OK", f"Content-Length: {len(body)}", *headers]
    return "\r\n".join(lines).encode() + b"\r\n\r\n" + body


class Download(unittest.TestCase):
    def fetch(self, path, answers):
        server = Server(answers)
        self.addCleanup(server.socket.close)
        with tempfile.TemporaryDirectory() as folder:
            target = pathlib.Path(folder, "out")
            run = subprocess.run([PROGRAM, f"http://127.0.0.1:{server.port}{path}", target], capture_output=True, text=True, timeout=30)
            self.assertNotIn("Sanitizer", run.stderr)
            return run, target.read_bytes() if target.exists() else None, server

    def test_text(self):
        run, body, server = self.fetch("/a.txt", {"/a.txt": ok(b"hello\n")})
        self.assertEqual((run.returncode, body), (0, b"hello\n"))
        self.assertIn(f"Host: 127.0.0.1:{server.port}\r\n", server.requests[0])

    def test_binary_and_larger_than_the_buffer(self):
        data = bytes(range(256)) * 1000 + b"\r\n\r\n\0end"
        run, body, _ = self.fetch("/big", {"/big": ok(data)})
        self.assertEqual(run.returncode, 0)
        self.assertEqual(body, data)

    def test_empty_file(self):
        self.assertEqual(self.fetch("/", {"/": ok(b"")})[1], b"")

    def test_without_content_length(self):
        self.assertEqual(self.fetch("/", {"/": b"HTTP/1.1 200 OK\r\n\r\nuntil the end"})[1], b"until the end")

    def test_redirects(self):
        answers = {"/1": b"HTTP/1.1 302 Found\r\nLocation: /2\r\n\r\n",
                   "/2": b"HTTP/1.1 301 Moved\r\nlocation:   http://127.0.0.1:PORT/3  \r\n\r\n", "/3": ok(b"found")}
        run, body, server = self.fetch("/1", answers)
        self.assertEqual((run.returncode, body, len(server.requests)), (0, b"found", 3))

    def test_endless_redirect_stops(self):
        run, body, server = self.fetch("/", {"/": b"HTTP/1.1 302 Found\r\nLocation: /\r\n\r\n"})
        self.assertEqual((run.returncode, body, len(server.requests)), (1, None, 6))

    def test_refuses_what_it_cannot_do(self):
        for answer in (b"HTTP/1.1 404 Not Found\r\n\r\n", b"nonsense", b"",
                       b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n2\r\nhi\r\n0\r\n\r\n",
                       b"HTTP/1.1 302 Found\r\n\r\n", b"HTTP/1.1 302 Found\r\nLocation: https://example.com/\r\n\r\n",
                       b"HTTP/1.1 200 OK\r\nContent-Length: 100\r\n\r\ncut off"):
            with self.subTest(answer):
                run, body, _ = self.fetch("/", {"/": answer})
                self.assertEqual((run.returncode, body), (1, None))

    def test_nobody_answers(self):
        with socket.create_server(("127.0.0.1", 0)) as closed:
            port = closed.getsockname()[1]
        run = subprocess.run([PROGRAM, f"http://127.0.0.1:{port}/", os.devnull], capture_output=True, timeout=30)
        self.assertEqual(run.returncode, 1)

    @unittest.expectedFailure
    def test_known_bug_the_part_after_the_hash_stays_here(self):
        # "#part" is for the browser only; it is sent to the server, which then answers 404
        self.assertEqual(self.fetch("/a#part", {"/a": ok(b"page")})[1], b"page")


if __name__ == "__main__":
    unittest.main()
