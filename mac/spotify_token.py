#!/usr/bin/env python3
"""One-off helper: get a Spotify refresh token. Prints it once, never saves it."""
import base64, json, os, secrets, sys, threading, webbrowser
import urllib.error, urllib.parse, urllib.request
from http.server import BaseHTTPRequestHandler, HTTPServer

PORT = 8888
REDIRECT = f"http://127.0.0.1:{PORT}/callback"  # Spotify rejects localhost; use the IP
SCOPES = "user-read-currently-playing user-read-playback-state"

cid = os.environ.get("SPOTIFY_CLIENT_ID")
secret = os.environ.get("SPOTIFY_CLIENT_SECRET")
if not cid or not secret:
    sys.exit("Set SPOTIFY_CLIENT_ID and SPOTIFY_CLIENT_SECRET first, e.g.\n"
             "  export SPOTIFY_CLIENT_ID=...\n  export SPOTIFY_CLIENT_SECRET=...")

state = secrets.token_urlsafe(16)
result = {}

class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        url = urllib.parse.urlparse(self.path)
        if url.path != "/callback":
            self.send_response(404); self.end_headers(); return
        q = urllib.parse.parse_qs(url.query)
        result["code"] = q.get("code", [None])[0]
        result["error"] = q.get("error", [None])[0]
        result["state"] = q.get("state", [None])[0]
        self.send_response(200)
        self.send_header("Content-Type", "text/plain")
        self.end_headers()
        self.wfile.write(b"Done. You can close this tab and go back to the terminal.")
        threading.Thread(target=self.server.shutdown, daemon=True).start()
    def log_message(self, *a):
        pass

server = HTTPServer(("127.0.0.1", PORT), Handler)
auth_url = "https://accounts.spotify.com/authorize?" + urllib.parse.urlencode({
    "client_id": cid, "response_type": "code", "redirect_uri": REDIRECT,
    "scope": SCOPES, "state": state,
})
print("Opening browser. If nothing opens, go to:\n" + auth_url + "\n")
webbrowser.open(auth_url)
server.serve_forever()

if result.get("error"):
    sys.exit("Spotify returned an error: " + result["error"])
if result.get("state") != state:
    sys.exit("State mismatch, aborting.")
if not result.get("code"):
    sys.exit("No code received.")

body = urllib.parse.urlencode({
    "grant_type": "authorization_code", "code": result["code"], "redirect_uri": REDIRECT,
}).encode()
req = urllib.request.Request("https://accounts.spotify.com/api/token", data=body)
req.add_header("Authorization", "Basic " + base64.b64encode(f"{cid}:{secret}".encode()).decode())
try:
    with urllib.request.urlopen(req, timeout=15) as r:
        tok = json.load(r)
except urllib.error.HTTPError as e:
    sys.exit(f"Token exchange failed ({e.code}): {e.read().decode(errors='replace')}")

print("Refresh token (paste into secrets.h, it is not saved anywhere):\n")
print(tok["refresh_token"])
