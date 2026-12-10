"""Browser-UI für sparsim: uv run python -m ui [--fw comet|app] [--port 8765] [--no-browser]"""
import argparse
import webbrowser

from aiohttp import web

from .bridge import FIRMWARE, make_app

ap = argparse.ArgumentParser(prog="python -m ui")
ap.add_argument("--fw", choices=sorted(FIRMWARE), default="comet")
ap.add_argument("--port", type=int, default=8765)
ap.add_argument("--no-browser", action="store_true")
args = ap.parse_args()
url = f"http://127.0.0.1:{args.port}/"


async def _open(app):
    if not args.no_browser:
        webbrowser.open(url)


app = make_app(args.fw)
app.on_startup.append(_open)
web.run_app(app, host="127.0.0.1", port=args.port, print=lambda _: print(f"sparsim-UI: {url}"))
