"""Serves hero_viewer.py's folder (index.html, heroes/<id>.glb, weapons/<name>.glb) over HTTP on this machine only
(127.0.0.1; the user's of 2026-12-19: "set up a three.js server"). Its GLBs as model/gltf-binary; nothing is cached by the
browser, so a page built again is seen on a reload.
Python: hero_viewer_serve.py <dir> [--port 8922] [--host 127.0.0.1]   (any Python 3; no packages)"""
import argparse, functools, http.server, os

ap = argparse.ArgumentParser()
ap.add_argument("dir"); ap.add_argument("--port", type=int, default=8922); ap.add_argument("--host", default="127.0.0.1")
A = ap.parse_args()
if not os.path.exists(os.path.join(A.dir, "index.html")): raise SystemExit(f"no index.html in {A.dir}: run hero_viewer.py <export> {A.dir} first")


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".glb": "model/gltf-binary", ".js": "text/javascript"}

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, fmt, *args):
        pass                                   # (quiet: a page asks for a dozen files)


srv = http.server.ThreadingHTTPServer((A.host, A.port), functools.partial(Handler, directory=os.path.abspath(A.dir)))
print(f"hero viewer at http://{A.host}:{A.port}/ ({os.path.abspath(A.dir)})", flush=True)
srv.serve_forever()
