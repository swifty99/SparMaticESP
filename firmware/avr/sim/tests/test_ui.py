"""Browser-UI-Bridge (ui/bridge.py) ohne Browser: WebSocket ↔ sparsim."""
import asyncio
import time

from aiohttp.test_utils import TestClient, TestServer

from ui.bridge import make_app


async def lines_until(ws, pred, timeout=5):
    """Liest WebSocket-Nachrichten, bis eine Zeile pred erfüllt; liefert sie."""
    end = time.monotonic() + timeout
    while (left := end - time.monotonic()) > 0:
        msg = await ws.receive_json(timeout=left)
        for line in msg.get("lines", []):
            if pred(line):
                return line
    raise TimeoutError


def run(coro_fn, fw="comet"):
    async def main():
        async with TestClient(TestServer(make_app(fw))) as client:
            await coro_fn(client)
    asyncio.run(main())


def test_seite_und_lcd_daten():
    async def body(client):
        assert (await client.get("/")).status == 200
        assert (await client.get("/static/app.js")).status == 200
        assert "charset" in await (await client.get("/lcd-comet.json")).json()
    run(body)


def test_lcd_ereignis_und_befehl():
    async def body(client):
        ws = await client.ws_connect("/ws")
        hello = await ws.receive_json(timeout=5)
        assert hello["type"] == "hello" and hello["fw"] == "comet" and hello["f_cpu"] == 8_000_000
        await lines_until(ws, lambda l: l.split()[1] == "lcd")          # Firmware schreibt das LCD
        await ws.send_json({"type": "cmd", "line": "pos"})
        line = await lines_until(ws, lambda l: l.split()[1] == "pos")
        assert int(line.split()[2]) >= 0
        await ws.send_json({"type": "cmd", "line": "pause\nquit"})     # keine Zeilen-Einschleusung
        await lines_until(ws, lambda l: l.startswith("ok"))
        await ws.send_json({"type": "cmd", "line": "stats"})
        await lines_until(ws, lambda l: l.split()[1] == "stats")         # sparsim lebt noch
    run(body)


def test_neustart_mit_anderer_firmware():
    async def body(client):
        ws = await client.ws_connect("/ws")
        await ws.receive_json(timeout=5)
        await ws.send_json({"type": "restart", "fw": "app", "params": {"temp": 18}})
        while (msg := await ws.receive_json(timeout=5))["type"] != "start":
            pass
        assert msg["fw"] == "app" and msg["f_cpu"] == 4_000_000 and msg["params"]["temp"] == 18
        await ws.send_json({"type": "cmd", "line": "pause"})
        state = await ws.receive_json(timeout=5)
        while state["type"] != "state":
            state = await ws.receive_json(timeout=5)
        assert state["paused"] is True
    run(body)
