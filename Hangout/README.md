# Hangout

A small native raylib 3D hangout with one shared room. The Node server is the room authority; every running client posts its position and fetches the other players.

## Run

1. Start the room server: `node server.js` (listens on port 3000).
2. Build the client: `make`.
3. Run `./hangout`.

For other devices, set `HANGOUT_SERVER` to the host's address, for example `http://192.168.1.20:3000`, before launching the client. Allow port 3000 through the host firewall. The server must be hosted somewhere reachable for internet play.

Controls: WASD to move, mouse to look, Enter to join, Escape to release the mouse.
