#!/usr/bin/env bash
set -euo pipefail

if ! command -v node >/dev/null 2>&1; then
  echo "Node.js is required. Install it, then run this script again."
  exit 1
fi

if ! command -v cloudflared >/dev/null 2>&1; then
  echo "cloudflared is required for a public link. Install it from:"
  echo "https://developers.cloudflare.com/cloudflare-one/connections/connect-networks/downloads/"
  exit 1
fi

cd "$(dirname "$0")"
node server.js &
server_pid=$!

cleanup() {
  kill "$server_pid" 2>/dev/null || true
}
trap cleanup EXIT INT TERM

echo "Starting Hangout room and public tunnel. Share the trycloudflare.com URL shown below."
echo "Keep this terminal open while you play."
cloudflared tunnel --url http://localhost:3000
