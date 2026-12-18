"""Simulator of the cam timer web interface, for testing without the board.

Serves the same page (data/index.html) and the same JSON API as the firmware
(src/web.cpp), with the same password check and the same cycle logic
(src/cycle.cpp). The simulated time runs on the PC clock.

Not stored between restarts: the simulator keeps the configuration in memory.

Run from the project root:

    mise run sim:web            # http://127.0.0.1:8080, user admin, password password
"""

import base64
import contextlib
import hmac
import json
import sys
import threading
import time
from dataclasses import dataclass
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

CHANNEL_COUNT = 8
DEFAULT_CYCLE_DECI_SEC = 855
WEB_USER = "admin"
WEB_PASSWORD = "password"
PAGE_PATH = Path(__file__).resolve().parents[2] / "data" / "index.html"
AP_NAME = "CamTimer"
AP_IP = "192.168.4.1"
SIM_STA_IP = "192.168.0.100"  # simulated address of the home network
MSG_CHANNEL_FIELDS = "each channel needs enabled, permanent, start and end"
MSG_RANGE = "start and end must be between 0 and the cycle length"


@dataclass
class Channel:
    enabled: bool = False
    permanent: bool = False  # runtime only, off after start of the simulator
    start_ds: int = 0
    end_ds: int = 0


def channel_on(ch: Channel, t_ds: int, running: bool) -> bool:
    if not ch.enabled:
        return False
    if ch.permanent:
        return True
    if not running:
        return False
    if ch.end_ds <= ch.start_ds:
        return False
    return ch.start_ds <= t_ds < ch.end_ds


class Simulator:
    """Holds the state. Mirrors TimerState in the firmware."""

    def __init__(self) -> None:
        self.lock = threading.Lock()
        self.channels = [Channel() for _ in range(CHANNEL_COUNT)]
        self.sta_ssid: str | None = None
        self.cycle_ds = DEFAULT_CYCLE_DECI_SEC
        self._start_s: float | None = None
        self._paused_at: float | None = None
        self._paused_total = 0.0
        self._frozen_ds = 0

    def _active(self) -> bool:
        return self._start_s is not None and self._paused_at is None

    def _elapsed_ds(self) -> int:
        if self._start_s is None:
            return self._frozen_ds
        reference = self._paused_at if self._paused_at is not None else time.monotonic()
        ds = int((reference - self._start_s - self._paused_total) * 10)
        return min(max(ds, 0), self.cycle_ds)

    def _update(self) -> None:
        if self._active() and self._elapsed_ds() >= self.cycle_ds:
            self._frozen_ds = self.cycle_ds
            self._start_s = None
            self._paused_at = None

    def start(self) -> None:
        with self.lock:
            self._update()
            if self._start_s is None:
                self._start_s = time.monotonic()
                self._paused_at = None
                self._paused_total = 0.0
                self._frozen_ds = 0

    def stop(self) -> None:
        with self.lock:
            self._update()
            if self._start_s is not None:
                self._frozen_ds = self._elapsed_ds()
                self._start_s = None
                self._paused_at = None

    def pause(self) -> None:
        with self.lock:
            self._update()
            if self._active():
                self._paused_at = time.monotonic()

    def reset(self) -> None:
        with self.lock:
            self._start_s = None
            self._paused_at = None
            self._paused_total = 0.0
            self._frozen_ds = 0

    def resume(self) -> None:
        with self.lock:
            if self._start_s is not None and self._paused_at is not None:
                self._paused_total += time.monotonic() - self._paused_at
                self._paused_at = None

    def status(self) -> dict:
        with self.lock:
            self._update()
            running = self._start_s is not None
            paused = running and self._paused_at is not None
            elapsed = self._elapsed_ds()
            active = self._active()
            return {
                "running": running,
                "paused": paused,
                "elapsedSec": elapsed / 10,
                "cycleSec": self.cycle_ds / 10,
                "di1": False,
                "outputs": [channel_on(c, elapsed, active) for c in self.channels],
            }

    def wifi(self) -> dict:
        with self.lock:
            return self._wifi_locked()

    def _wifi_locked(self) -> dict:
        connected = self.sta_ssid is not None
        return {
            "ap": {"ssid": AP_NAME, "ip": AP_IP},
            "sta": {
                "connected": connected,
                "ssid": self.sta_ssid or "",
                "ip": SIM_STA_IP if connected else "",
            },
        }

    def connect_wifi(self, ssid: str) -> dict:
        """Simulates a successful connection and stores the network name."""
        with self.lock:
            self.sta_ssid = ssid
            return self._wifi_locked()

    def forget_wifi(self) -> dict:
        with self.lock:
            self.sta_ssid = None
            return self._wifi_locked()

    def config(self) -> dict:
        with self.lock:
            return {"channels": self._config_locked()}

    def _config_locked(self) -> list[dict]:
        return [
            {
                "channel": i + 1,
                "enabled": c.enabled,
                "permanent": c.permanent,
                "start": c.start_ds / 10,
                "end": c.end_ds / 10,
            }
            for i, c in enumerate(self.channels)
        ]

    def save(self, body: dict) -> tuple[int, dict]:
        """Validates and applies a configuration, like handlePostConfig()."""
        channels = body.get("channels") if isinstance(body, dict) else None
        if not isinstance(channels, list) or len(channels) != CHANNEL_COUNT:
            return 400, {"error": "channels must contain exactly 8 entries"}

        next_channels = []
        for entry in channels:
            if not isinstance(entry, dict):
                return 400, {"error": MSG_CHANNEL_FIELDS}
            enabled, permanent = entry.get("enabled"), entry.get("permanent")
            start, end = entry.get("start"), entry.get("end")
            if not isinstance(enabled, bool) or not isinstance(permanent, bool):
                return 400, {"error": MSG_CHANNEL_FIELDS}
            if not all(
                isinstance(v, (int, float)) and not isinstance(v, bool)
                for v in (start, end)
            ):
                return 400, {"error": MSG_CHANNEL_FIELDS}
            cycle_sec = self.cycle_ds / 10
            if not (0 <= start <= cycle_sec and 0 <= end <= cycle_sec):
                return 400, {"error": MSG_RANGE}
            start_ds, end_ds = round(start * 10), round(end * 10)
            if end_ds < start_ds:
                return 400, {"error": "end must not be before start"}
            if end_ds > self.cycle_ds:
                number = len(next_channels) + 1
                return 400, {
                    "error": f"channel {number}: end is after the cycle length"
                }
            next_channels.append(Channel(enabled, permanent, start_ds, end_ds))

        with self.lock:
            self.channels = next_channels
            return 200, {"channels": self._config_locked()}

    def service(self) -> dict:
        with self.lock:
            return {
                "cycleSec": self.cycle_ds / 10,
                "defaultSec": DEFAULT_CYCLE_DECI_SEC / 10,
                "running": self._start_s is not None,
            }

    def set_cycle_length(self, cycle_ds: int) -> tuple[int, dict]:
        """Like the firmware: only while idle, and no channel may end after it."""
        with self.lock:
            if self._start_s is not None:
                return 409, {"error": "stop the cycle before changing the cycle length"}
            for number, ch in enumerate(self.channels, start=1):
                if ch.end_ds > cycle_ds:
                    return 400, {
                        "error": f"channel {number} ends after the new cycle length"
                    }
            self.cycle_ds = cycle_ds
        return 200, self.service()


class Handler(BaseHTTPRequestHandler):
    sim: Simulator

    def log_message(self, fmt: str, *args) -> None:  # keep the console quiet
        sys.stderr.write(f"{self.command} {self.path}\n")

    def _authorized(self) -> bool:
        header = self.headers.get("Authorization", "")
        if not header.startswith("Basic "):
            return False
        try:
            decoded = base64.b64decode(header[6:]).decode("utf-8")
        except (ValueError, UnicodeDecodeError):
            return False
        user, _, password = decoded.partition(":")
        return hmac.compare_digest(user, WEB_USER) and hmac.compare_digest(
            password, WEB_PASSWORD
        )

    def _challenge(self) -> None:
        self.send_response(401)
        self.send_header("WWW-Authenticate", 'Basic realm="Cam timer"')
        self.send_header("Content-Length", "0")
        self.end_headers()

    def _json(self, code: int, payload: dict) -> None:
        body = json.dumps(payload).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _read_json(self) -> dict | None:
        length = int(self.headers.get("Content-Length", "0") or 0)
        raw = self.rfile.read(length) if length else b""
        try:
            return json.loads(raw.decode("utf-8"))
        except (ValueError, UnicodeDecodeError):
            return None

    def do_GET(self) -> None:
        if not self._authorized():
            return self._challenge()
        if self.path == "/":
            body = PAGE_PATH.read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path == "/api/config":
            self._json(200, self.sim.config())
        elif self.path == "/api/status":
            self._json(200, self.sim.status())
        elif self.path == "/api/wifi":
            self._json(200, self.sim.wifi())
        elif self.path == "/api/service":
            self._json(200, self.sim.service())
        else:
            self._json(404, {"error": "not found"})

    def do_POST(self) -> None:
        if not self._authorized():
            return self._challenge()
        if self.path == "/api/config":
            body = self._read_json()
            if body is None:
                return self._json(400, {"error": "invalid JSON"})
            code, payload = self.sim.save(body)
            return self._json(code, payload)
        if self.path == "/api/start":
            self.sim.start()
            return self._json(200, self.sim.status())
        if self.path == "/api/stop":
            self.sim.stop()
            return self._json(200, self.sim.status())
        if self.path == "/api/pause":
            self.sim.pause()
            return self._json(200, self.sim.status())
        if self.path == "/api/reset":
            self.sim.reset()
            return self._json(200, self.sim.status())
        if self.path == "/api/service":
            body = self._read_json()
            sec = body.get("cycleSec") if isinstance(body, dict) else None
            if not isinstance(sec, (int, float)) or isinstance(sec, bool):
                return self._json(400, {"error": "cycleSec must be a number"})
            if not 0 < sec <= 6553.5:
                return self._json(
                    400, {"error": "cycleSec must be greater than 0 and at most 6553.5"}
                )
            cycle_ds = round(sec * 10)
            if cycle_ds == 0:
                return self._json(400, {"error": "cycleSec must be at least 0.1"})
            code, payload = self.sim.set_cycle_length(cycle_ds)
            return self._json(code, payload)
        if self.path == "/api/service/reset":
            code, payload = self.sim.set_cycle_length(DEFAULT_CYCLE_DECI_SEC)
            return self._json(code, payload)
        if self.path == "/api/resume":
            self.sim.resume()
            return self._json(200, self.sim.status())
        if self.path == "/api/wifi":
            body = self._read_json()
            ssid = body.get("ssid") if isinstance(body, dict) else None
            if not isinstance(ssid, str) or not 1 <= len(ssid) <= 32:
                return self._json(
                    400, {"error": "network name must have 1 to 32 characters"}
                )
            return self._json(200, self.sim.connect_wifi(ssid))
        if self.path == "/api/wifi/forget":
            return self._json(200, self.sim.forget_wifi())
        self._json(404, {"error": "not found"})


def main() -> None:
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    Handler.sim = Simulator()
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"Simulator (not the firmware) on http://127.0.0.1:{port}")
    print(f"User: {WEB_USER}  Password: {WEB_PASSWORD}  (Ctrl+C to stop)")
    with contextlib.suppress(KeyboardInterrupt):
        server.serve_forever()


if __name__ == "__main__":
    main()
