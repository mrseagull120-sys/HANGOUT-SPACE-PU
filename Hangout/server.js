const http = require('http');

const players = new Map();
const port = Number(process.env.PORT || 3000);

const server = http.createServer((req, res) => {
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type');
  if (req.method === 'OPTIONS') {
    res.writeHead(204);
    return res.end();
  }

  if (req.method === 'GET' && req.url === '/players') {
    const now = Date.now();
    for (const [id, player] of players) {
      if (now - player.seen > 12000) {
        players.delete(id);
      }
    }

    res.setHeader('Content-Type', 'application/json');
    return res.end(JSON.stringify([...players.values()]));
  }

  if (req.method === 'POST' && req.url === '/player') {
    let body = ''; req.on('data', chunk => body += chunk);

    req.on('end', () => {
      try {
        const p = JSON.parse(body);
        if (typeof p.id !== 'string' || typeof p.name !== 'string') {
          throw Error('bad player');
        }

        const player = {
          id: p.id.slice(0, 40),
          name: p.name.slice(0, 18),
          x: Number(p.x) || 0,
          y: Number(p.y) || 1,
          z: Number(p.z) || 0,
          yaw: Number(p.yaw) || 0,
          seen: Date.now()
        };

        players.set(player.id, player);
        res.writeHead(204);
        res.end();
      } catch {
        res.writeHead(400);
        res.end('invalid player');
      }
    });

    return;
  }

  res.writeHead(404); res.end('not found');
});

server.listen(port, '0.0.0.0', () => console.log(`Hangout room listening on :${port}`));
