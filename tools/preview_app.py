"""Preview the web app on your PC without the display.

    python tools/preview_app.py        then open http://localhost:8000

Serves web/app.html with a fake API: a few made-up planes around Ottawa that
move a little on each refresh, settings that save in memory, and a test
pattern for the LED preview. Handy for changing the app's look without
flashing the board each time. Edit web/app.html, then reload the page.
"""
import json
import math
import os
import random
import struct
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP = os.path.join(ROOT, "web", "app.html")

SETTINGS = {
    "lat": 45.4215, "lon": -75.6972, "radiusKm": 10, "minAltFt": 0, "maxAltFt": 45000,
    "kindMask": 63, "recentMin": 60, "hideNoRoute": False,
    "follow": "", "maxPlanes": 3, "secondsPerPlane": 6,
    "animate": True, "theme": 0, "metrics": "alt,spd,vr,dist",
    "logoUrl": "", "altUnit": 0, "speedUnit": 0,
    "vrUnit": 0, "distUnit": 0, "brightDayPct": 50, "brightNightPct": 10,
    "nightStartHour": 22, "nightEndHour": 7, "nightMode": 0, "screenOn": True,
    "tz": "EST5EDT,M3.2.0,M11.1.0", "clock24h": False,
}

# Made-up flights (fictional airline "XA" so the logo test pattern is generic).
PLANES = [
    dict(hex="c0ffee", cs="XAA455", reg="C-FXAA", type="A20N", typeName="A320neo", cls="airliner",
         alt=23000, spd=412, vr=1280, trk=238, b=315, d=6.2,
         route=dict(known=True, airline="Example Air", iata="XA", icao="XAA", fn="XAA455",
                    **{"from": "YOW"}, fromCity="Ottawa", to="YYZ", toCity="Toronto")),
    dict(hex="c0b1a2", cs="XAA612", reg="C-GXAB", type="B38M", typeName="737 MAX 8", cls="airliner",
         alt=8400, spd=268, vr=-900, trk=60, b=90, d=3.4,
         route=dict(known=True, airline="Example Air", iata="XA", icao="XAA", fn="XAA612",
                    **{"from": "YUL"}, fromCity="Montreal", to="YVR", toCity="Vancouver")),
    dict(hex="a1b2c3", cs="N172SP", reg="N172SP", type="C172", typeName="Cessna 172", cls="light",
         alt=2500, spd=105, vr=0, trk=90, b=200, d=1.8, route=dict(known=False)),
    dict(hex="c07777", cs="QQQ88", reg="C-FQQQ", type="DH8D", typeName="Dash 8-400", cls="small",
         alt=4100, spd=190, vr=-640, trk=170, b=20, d=8.9,
         route=dict(known=True, airline="Sample Regional", iata="QQ", icao="QQQ", fn="QQQ88",
                    **{"from": "YTZ"}, fromCity="Toronto", to="YOW", toCity="Ottawa")),
]
LOGOS = {}
START = time.time()


def test_logo():
    px = []
    for y in range(32):
        for x in range(32):
            dx, dy = x - 16, y - 16
            inside = dx * dx + dy * dy < 225
            px.append((0xFFFF if abs(dy) < 3 and abs(dx) < 9 else 0xD8A3) if inside else 0)
    return struct.pack("<1024H", *px)


LOGOS["XA"] = test_logo()

PREFETCH = {"start": 0.0}
COMMON_TOTAL = 118


def prefetch_status():
    if not PREFETCH["start"]:
        return {"running": False, "done": 0, "total": COMMON_TOTAL, "got": 0}
    done = min(COMMON_TOTAL, int((time.time() - PREFETCH["start"]) * 8))
    if done >= COMMON_TOTAL:
        PREFETCH["start"] = 0.0
        for c in ("QQ", "XB", "XC"):
            LOGOS.setdefault(c, pattern_logo(c))
        return {"running": False, "done": 0, "total": COMMON_TOTAL, "got": 3}
    return {"running": True, "done": done, "total": COMMON_TOTAL, "got": done // 3}


def pattern_logo(code, variant=0):
    """A made-up 32x32 test logo, different per code and variant."""
    h = sum(map(ord, code)) * 37 + variant * 101
    col = ((h % 32) << 11) | (((h // 7) % 64) << 5) | ((h // 3) % 32)
    px = []
    for y in range(32):
        for x in range(32):
            dx, dy = x - 16, y - 16
            if variant == 0:
                on = dx * dx + dy * dy < 196
            elif variant == 1:
                on = abs(dx) + abs(dy) < 14
            else:
                on = 4 < y < 28 and 2 < x < 30 and (x // 4 + y // 4) % 2 == 0
            px.append(col if on else 0)
    return struct.pack("<1024H", *px)


def frame():
    raw = os.path.join(ROOT, "tools", "sample_frame.raw")
    if os.path.exists(raw):
        with open(raw, "rb") as f:
            return f.read()
    # Test pattern: a border and a sweeping bar.
    t = int(time.time() * 4) % 128
    px = [0] * (128 * 64)
    for x in range(128):
        px[x] = px[63 * 128 + x] = 0x8410
    for y in range(64):
        px[y * 128] = px[y * 128 + 127] = 0x8410
        px[y * 128 + t] = 0xFD20
    return struct.pack("<8192H", *px)


def follow():
    """AC455 flies, AC1 is out of range, AC2 has landed. FlightAware knows AC3 is
    in the air, AC4 is late and AC5 is cancelled. The rest are waiting."""
    n = SETTINGS["follow"]
    st = {"": "", "AC455": "flying", "AC1": "lost", "AC2": "landed", "AC3": "enroute"}.get(n, "waiting")
    out = {"flight": n, "status": st}
    if n in ("AC4", "AC5"):
        out.update(departs=int(time.time()) + 7200, lateMin=25, cancelled=n == "AC5", fromCity="Montreal", toCity="Paris")
    if st in ("flying", "lost", "landed", "enroute"):
        p = {k: v for k, v in PLANES[0].items() if k not in "bd"}
        if st == "enroute":
            p["hex"] = ""
        out.update(plane=p, toGoKm=941, etaMin=84, lostMin=95 if st == "lost" else 0)
    return out


def state():
    planes = []
    for p in PLANES if SETTINGS["screenOn"] else []:
        q = dict(p)
        q["d"] = max(0.3, p["d"] + math.sin(time.time() / 7 + p["b"]) * 0.6)
        lat = SETTINGS["lat"] + q["d"] / 111 * math.cos(math.radians(p["b"]))
        lon = SETTINGS["lon"] + q["d"] / (111 * math.cos(math.radians(SETTINGS["lat"]))) * math.sin(math.radians(p["b"]))
        q.update(lat=f"{lat:.4f}", lon=f"{lon:.4f}", dist=f"{q['d']:.2f}",
                 dir=["N", "NE", "E", "SE", "S", "SW", "W", "NW"][int((p["b"] + 22.5) // 45) % 8])
        r = p["route"]
        q["logo"] = r.get("iata", "") if r.get("known") and r.get("iata") in LOGOS else ""
        for k in ("b", "d"):
            q.pop(k)
        if float(q["dist"]) <= SETTINGS["radiusKm"]:
            planes.append(q)
    planes.sort(key=lambda q: float(q["dist"]))
    return {
        "device": {"name": "flightdisplay", "version": VERSION["v"], "updateError": "", "ip": "127.0.0.1", "ssid": "Home",
                   "rssi": -58, "uptimeS": int(time.time() - START) + 7200, "lastFetchSAgo": random.randint(0, 11),
                   "fetchFails": 0, "freeHeap": 142000, "freePsram": 7900000, "fsUsedKb": 24, "fsTotalKb": 1408,
                   "localTime": time.strftime("%Y-%m-%d %H:%M")},
        "showing": planes[0]["hex"] if planes else "",
        "sleeping": not SETTINGS["screenOn"], "filteredOut": 1, "logoDownload": prefetch_status(), "pinned": PIN.get("hex", "") if PIN.get("until", 0) > time.time() else "",
        "settings": SETTINGS, "planes": planes, "follow": follow(),
        "flightaware": {"hasKey": bool(FA["key"]), "used": 12, "limit": 900, "error": ""},
    }


def recent():
    """The made-up planes again, as if each flew over every 7 minutes."""
    out = []
    for i in range(min(40, SETTINGS["recentMin"] // 7)):
        p = {k: v for k, v in PLANES[i % len(PLANES)].items() if k not in "bd"}
        r = p["route"]
        p.update(hex=f"c1{i:04x}", dist=f"{1 + i % 5 * 1.7:.2f}", dir="NE", agoS=40 + i * 420,
                 logo=r.get("iata", "") if r.get("known") and r.get("iata") in LOGOS else "")
        out.append(p)
    return out


PIN = {}
FA = {"key": ""}
VERSION = {"v": "2.1"}


class H(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, code, body, ctype="application/json"):
        if isinstance(body, (dict, list)):
            body = json.dumps(body).encode()
        elif isinstance(body, str):
            body = body.encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def body(self):
        n = int(self.headers.get("Content-Length") or 0)
        return json.loads(self.rfile.read(n) or b"{}")

    def do_GET(self):
        path, _, query = self.path.partition("?")
        if path == "/":
            with open(APP, "rb") as f:
                return self.send(200, f.read(), "text/html")
        if path in ("/api/state", "/status"):
            return self.send(200, state())
        if path == "/api/recent":
            return self.send(200, recent())
        if path == "/api/update":
            return self.send(200, {"latest": "2.2", "available": VERSION["v"] != "2.2"})
        if path == "/api/frame":
            return self.send(200, frame(), "application/octet-stream")
        if path == "/api/logos":
            return self.send(200, sorted(LOGOS))
        if path == "/api/logo/candidates":
            code = query.partition("=")[2].upper()
            time.sleep(1.2)  # the board downloads each source
            if code in ("FX", "5X"):
                return self.send(200, {"code": code, "sources": []})
            srcs = [("square", False), ("kiwi", False), ("wide", code == "PD")]
            return self.send(200, {"code": code, "sources": [
                {"name": n, "badge": b, "data": pattern_logo(code, i).hex()} for i, (n, b) in enumerate(srcs)]})
        if path == "/api/logo":
            code = query.partition("=")[2].upper()
            if code in LOGOS:
                return self.send(200, LOGOS[code], "application/octet-stream")
            return self.send(404, {"error": "no logo"})
        self.send(404, "Not found", "text/plain")

    def do_POST(self):
        b = self.body()
        if self.path == "/api/settings":
            FA["key"] = b.get("faKey", FA["key"])
            for k, v in b.items():
                if k in SETTINGS:
                    SETTINGS[k] = v
            return self.send(200, {"settings": SETTINGS})
        if self.path == "/api/pin":
            PIN.update(hex=b.get("hex", ""), until=time.time() + b.get("secs", 60))
            return self.send(200, {"ok": True})
        if self.path == "/api/logo":
            LOGOS[b["code"].upper()] = bytes.fromhex(b["data"])
            return self.send(200, {"ok": True})
        if self.path == "/api/logo/delete":
            LOGOS.pop(b.get("code", "").upper(), None)
            return self.send(200, {"ok": True})
        if self.path == "/api/logos/prefetch":
            PREFETCH["start"] = time.time()
            return self.send(200, {"ok": True})
        if self.path == "/api/logos/clear":
            LOGOS.clear()
            return self.send(200, {"ok": True})
        if self.path == "/api/update":
            VERSION["v"] = "2.2"
            return self.send(200, {"ok": True})
        if self.path in ("/api/restart", "/api/resetwifi"):
            return self.send(200, {"ok": True})
        self.send(404, {"error": "not found"})


if __name__ == "__main__":
    port = int(os.environ.get("PORT", 8000))
    print(f"Preview at http://localhost:{port}  (Ctrl+C to stop)")
    ThreadingHTTPServer(("", port), H).serve_forever()
