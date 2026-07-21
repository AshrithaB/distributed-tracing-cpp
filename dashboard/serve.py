#!/usr/bin/env python3
"""Serve the metrics dashboard and proxy the collector/query-service
metrics endpoints so the browser can fetch them same-origin (the C++
services don't send CORS headers).

Usage: python3 serve.py [port]   (default 8088)
"""

import os
import sys
import urllib.request
import urllib.error
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

DASHBOARD_DIR = os.path.dirname(os.path.abspath(__file__))

# Collector is exposed on host port 9091 (see docker-compose.override.yml —
# host 9090 is taken by another project's Prometheus).
UPSTREAMS = {
    "/proxy/collector/metrics": "http://localhost:9091/metrics",
    "/proxy/collector/health": "http://localhost:9091/health",
    "/proxy/query/metrics": "http://localhost:16686/metrics",
    "/proxy/query/health": "http://localhost:16686/health",
}


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path in ("/", "/index.html"):
            self.serve_index()
        elif self.path in UPSTREAMS:
            self.proxy(UPSTREAMS[self.path])
        else:
            self.send_error(404)

    def serve_index(self):
        try:
            with open(os.path.join(DASHBOARD_DIR, "index.html"), "rb") as f:
                body = f.read()
        except OSError:
            self.send_error(500, "index.html not found")
            return
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def proxy(self, upstream):
        try:
            with urllib.request.urlopen(upstream, timeout=3) as res:
                body = res.read()
                ctype = res.headers.get("Content-Type", "text/plain")
        except (urllib.error.URLError, OSError) as e:
            self.send_response(502)
            self.send_header("Content-Type", "text/plain")
            self.end_headers()
            self.wfile.write(f"upstream {upstream} unreachable: {e}".encode())
            return
        self.send_response(200)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, fmt, *args):
        pass  # keep the terminal quiet; errors surface via HTTP status


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8088
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"Dashboard: http://localhost:{port}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
