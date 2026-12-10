"""Bridge Browser ↔ sparsim: statische Seite + WebSocket, sparsim im Echtzeitmodus.

WebSocket-Nachrichten (JSON):
  Server → Browser: {type: hello|start, fw, f_cpu, fws, state}, {type: lines, lines: [...]},
                    {type: state, factor, paused}, {type: exit, code}
  Browser → Server: {type: cmd, line: "<sparsim-Befehl>"}, {type: restart, fw, params: {k: v}}
"""
import asyncio
import json
import re
from pathlib import Path

import yaml

from aiohttp import WSMsgType, web

from runner.sim import ROOT, SPARSIM

STATIC = Path(__file__).resolve().parent / "static"
LCD_JSON = ROOT / "data/lcd-comet.json"
# Firmware unter build/fw/<name>.elf → CPU-Takt und bekannte Faults, Quelle wie die Szenarien
FW_DATA = yaml.safe_load((ROOT / "data/firmwares.yaml").read_text())
FIRMWARE = {n: d["f_cpu"] for n, d in FW_DATA.items()}
TICK = 0.2        # s Wanduhr zwischen `time`-Ereignissen
BATCH = 0.05      # s Wanduhr: Zeilen gebündelt an den Browser
POS_POLL = 0.1    # s Wanduhr: `pos`-Abfrage, solange der Motor läuft
MAX_BATCH = 2000  # Zeilen je Bündel, Rest wird als ausgelassen gezählt
# Startwerte der Regler = sparsim-Defaults (sparsim.c, esplink.c); bei jedem Start per -s gesetzt,
# damit Regler und Modell übereinstimmen. Browser kann sie beim Neustart überschreiben.
UI_PARAMS = {"temp": 21.0, "vbat": 3.0, "link_c_pf": 50.0}
# Anzeige-Skala Ventil = sparsim-Defaults pos_max/pos_contact (sparsim.c)
VALVE = {"pos_max": 380, "pos_contact": 250}
PARAM = re.compile(r"^[a-z_0-9]+$")
NUMBER = re.compile(r"^-?\d+(\.\d*)?$")


class Bridge:
    def __init__(self, fw="comet"):
        self.fw = fw
        self.proc = None
        self.clients: set[web.WebSocketResponse] = set()
        self.pending: list[str] = []
        self.dropped = 0
        self.last = {}          # letzte Zeile je Art (lcd, motor) für neu verbundene Browser
        self.motor = "stop"
        self.factor, self.paused = "1", False
        self.params = {}
        self.tasks = []

    # --- sparsim-Prozess ---
    async def start(self, fw=None, params=None):
        if (fw or self.fw) not in FIRMWARE:
            raise ValueError(f"unbekannte Firmware {fw}")
        await self.stop()
        self.fw = fw or self.fw
        self.params = dict(UI_PARAMS)
        self.params.update({k: float(v) for k, v in (params or {}).items() if PARAM.match(k)})
        cmd = [str(SPARSIM), "-r", "1", "-f", str(FIRMWARE[self.fw]), "-s", f"tick={TICK}"]
        for k, v in self.params.items():
            cmd += ["-s", f"{k}={float(v)}"]
        cmd.append(str(ROOT / "build/fw" / f"{self.fw}.elf"))
        self.proc = await asyncio.create_subprocess_exec(
            *cmd, stdin=asyncio.subprocess.PIPE, stdout=asyncio.subprocess.PIPE,
            stderr=asyncio.subprocess.STDOUT)
        self.last, self.motor, self.factor, self.paused = {}, "stop", "1", False
        self.pending.clear()
        await self.broadcast(self.info("start"))
        self.tasks = [asyncio.create_task(self._reader(self.proc)),
                      asyncio.create_task(self._poll_pos(self.proc))]

    async def stop(self):
        for t in self.tasks:
            t.cancel()
        self.tasks = []
        if self.proc and self.proc.returncode is None:
            try:
                self.proc.stdin.write(b"quit\n")
                await asyncio.wait_for(self.proc.wait(), 2)
            except (TimeoutError, ConnectionError):
                self.proc.kill()
                await self.proc.wait()
        self.proc = None

    def send(self, line):
        """Eine Befehlszeile an sparsim; Zustand für Pause/Faktor mitführen."""
        line = line.replace("\r", " ").replace("\n", " ").strip()
        if not line or not self.proc or self.proc.returncode is not None:
            return False
        word = line.split()
        if word[0] == "realtime" and len(word) > 1:
            self.factor = word[1]
        elif word[0] in ("pause", "resume"):
            self.paused = word[0] == "pause"
        elif word[0] == "run":
            self.paused = False
        elif word[0] == "set" and len(word) == 3 and word[1] in self.params and NUMBER.match(word[2]):
            self.params[word[1]] = float(word[2])   # für neu verbundene Browser
        self.proc.stdin.write((line + "\n").encode())
        return True

    async def _reader(self, proc):
        flusher = asyncio.create_task(self._flusher())
        try:
            while line := await proc.stdout.readline():
                self._line(line.decode(errors="replace").strip())
        finally:
            flusher.cancel()
            await self._flush()
        await proc.wait()
        await self.broadcast({"type": "exit", "code": proc.returncode})

    def _line(self, line):
        if not line or line.startswith("Loaded "):
            return
        parts = line.split()
        kind = parts[1] if len(parts) > 1 else ""
        if kind in ("lcd", "motor"):
            self.last[kind] = line
        if kind == "motor":
            self.motor = parts[2]
        if kind == "paused":
            self.paused = True
            asyncio.get_running_loop().create_task(self.broadcast(self.state()))
        # aufeinanderfolgende LCD-Bilder zusammenfassen (Zeitraffer erzeugt sehr viele)
        if kind == "lcd" and self.pending and self.pending[-1].split()[1:2] == ["lcd"]:
            self.pending[-1] = line
        elif len(self.pending) < MAX_BATCH:
            self.pending.append(line)
        else:
            self.dropped += 1

    async def _flusher(self):
        while True:
            await asyncio.sleep(BATCH)
            await self._flush()

    async def _flush(self):
        if not self.pending:
            return
        lines, self.pending = self.pending, []
        if self.dropped:
            lines.append(f"# {self.dropped} Zeilen ausgelassen")
            self.dropped = 0
        await self.broadcast({"type": "lines", "lines": lines})

    async def _poll_pos(self, proc):
        while proc.returncode is None:
            await asyncio.sleep(POS_POLL)
            if self.motor != "stop" and not self.paused:
                self.send("pos")

    # --- Browser ---
    def state(self):
        return {"type": "state", "factor": self.factor, "paused": self.paused}

    def info(self, kind):
        return {"type": kind, "fw": self.fw, "f_cpu": FIRMWARE[self.fw], "fws": FIRMWARE,
                "valve": VALVE, "params": self.params, "state": self.state(),
                "known_faults": FW_DATA[self.fw].get("known_faults", [])}

    async def broadcast(self, msg):
        data = json.dumps(msg)
        for ws in list(self.clients):
            try:
                await ws.send_str(data)
            except ConnectionError:
                self.clients.discard(ws)

    async def handle_ws(self, request):
        ws = web.WebSocketResponse(heartbeat=20)
        await ws.prepare(request)
        self.clients.add(ws)
        await ws.send_json(self.info("hello"))
        if self.last:
            await ws.send_json({"type": "lines", "lines": list(self.last.values())})
        try:
            async for msg in ws:
                if msg.type != WSMsgType.TEXT:
                    continue
                m = json.loads(msg.data)
                if m.get("type") == "cmd":
                    self.send(str(m.get("line", "")))
                    if str(m.get("line", "")).split()[:1] in (["realtime"], ["pause"], ["resume"], ["run"]):
                        await self.broadcast(self.state())
                elif m.get("type") == "restart":
                    try:
                        await self.start(m.get("fw"), m.get("params"))
                    except ValueError as e:
                        await ws.send_json({"type": "lines", "lines": [f"err {e}"]})
        finally:
            self.clients.discard(ws)
        return ws


BRIDGE = web.AppKey("bridge", Bridge)


def make_app(fw="comet"):
    bridge = Bridge(fw)
    app = web.Application()
    app[BRIDGE] = bridge

    async def lcd_json(request):
        return web.FileResponse(LCD_JSON)

    async def index(request):
        return web.FileResponse(STATIC / "index.html")

    app.router.add_get("/ws", bridge.handle_ws)
    app.router.add_get("/lcd-comet.json", lcd_json)
    app.router.add_get("/", index)
    app.router.add_static("/static", STATIC)

    async def on_startup(app):
        await bridge.start()

    async def on_shutdown(app):
        for ws in list(bridge.clients):
            await ws.close()
        await bridge.stop()

    app.on_startup.append(on_startup)
    app.on_shutdown.append(on_shutdown)
    return app
