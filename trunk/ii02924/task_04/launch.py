"""Start the local browser interface and pass form values to the C++ program."""

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import threading
import webbrowser

ROOT = Path(__file__).resolve().parent
WEB = ROOT / "web"
FIELDS = ("mode", "setpoint", "strength", "start", "duration", "steps")
FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/style.css": ("style.css", "text/css; charset=utf-8"),
    "/app.mjs": ("app.mjs", "text/javascript; charset=utf-8"),
    "/plot.mjs": ("plot.mjs", "text/javascript; charset=utf-8"),
}


def build(directory):
    subprocess.run(["cmake", "-S", str(ROOT), "-B", str(directory), "-DBUILD_TESTING=OFF"],
                   check=True)
    subprocess.run(["cmake", "--build", str(directory), "--config", "Release", "--target", "ii02924_task_04"],
                   check=True)
    for name in ("src/Release/lab4.exe", "src/lab4.exe", "src/lab4"):
        executable = directory / name
        if executable.is_file():
            return executable
    raise RuntimeError("CMake finished, but the simulation executable is missing.")


class LabPage(BaseHTTPRequestHandler):
    def send_content(self, status, content_type, data):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def send_json(self, status, data):
        self.send_content(status, "application/json", json.dumps(data).encode("utf-8"))

    def do_GET(self):
        if self.path not in FILES:
            self.send_error(404)
            return
        filename, content_type = FILES[self.path]
        self.send_content(200, content_type, (WEB / filename).read_bytes())

    def do_POST(self):
        if self.path not in ("/calculate", "/close"):
            self.send_error(404)
            return
        origin = "http://127.0.0.1:" + str(self.server.server_port)
        if self.headers.get("Origin") != origin or self.headers.get_content_type() != "application/json":
            self.send_error(403)
            return
        if self.path == "/close":
            self.send_json(200, {"closed": True})
            threading.Thread(target=self.server.shutdown, daemon=True).start()
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 < length <= 2048:
                raise ValueError("Invalid request length")
            settings = json.loads(self.rfile.read(length))
            arguments = [str(settings[field]) for field in FIELDS]
            result = subprocess.run([str(self.server.executable), *arguments],
                                    capture_output=True, timeout=5)
        except (ValueError, KeyError, TypeError):
            self.send_json(400, {"error": "Проверьте параметры опыта."})
            return
        except (OSError, subprocess.TimeoutExpired):
            self.send_json(500, {"error": "Не удалось запустить расчёт."})
            return
        if result.returncode:
            self.send_json(400, {"error": "Проверьте значения и границы охлаждения."})
            return
        self.send_content(200, "application/json", result.stdout)

    def log_message(self, _format, *_args):
        pass


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--no-browser", action="store_true", help=argparse.SUPPRESS)
    options = parser.parse_args()
    with TemporaryDirectory(prefix="otis-lab4-") as directory:
        executable = build(Path(directory))
        with ThreadingHTTPServer(("127.0.0.1", 0), LabPage) as server:
            server.executable = executable
            url = f"http://127.0.0.1:{server.server_port}"
            print(url, flush=True)
            if not options.no_browser:
                if sys.platform == "darwin":
                    subprocess.run(["open", url], check=True)
                elif not webbrowser.open(url):
                    print("Откройте показанный адрес в браузере.", flush=True)
            server.serve_forever()


if __name__ == "__main__":
    main()
