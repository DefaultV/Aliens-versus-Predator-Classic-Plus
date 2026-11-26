'use strict';

// One server for everything: the game (build-web/) and the multiplayer relay
// (WebSocket at /avp) on the same port. Runs under Node or Bun:
//
//   node web-multiplayer/serve.js [address]
//   bun web-multiplayer/serve.js [address]
//
// address defaults to 127.0.0.1; use 0.0.0.0 (or a LAN IP) to play over the LAN.
// The port is 8788, or $PORT.

const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const relay = require('./relay.js');

const build = path.resolve(__dirname, '../build-web');
const address = process.argv[2] || process.env.HOST || '127.0.0.1';
const port = Number(process.env.PORT || 8788);
const files = new Map([
  ['/', ['index.html', 'text/html; charset=utf-8']],
  ['/index.html', ['index.html', 'text/html; charset=utf-8']],
  ['/assets.js', ['assets.js', 'application/javascript']],
  ['/avp.js', ['avp.js', 'application/javascript']],
  ['/avp.wasm', ['avp.wasm', 'application/wasm']],
  ['/avp.data', ['avp.data', 'application/octet-stream']]
]);
for (const [file] of files.values()) {
  try {
    fs.accessSync(path.join(build, file), fs.constants.R_OK);
  } catch (_) {
    console.error(`Missing ${path.join(build, file)}. Build the game first (./build-web.sh).`);
    process.exit(1);
  }
}

const server = http.createServer((req, res) => {
  const url = req.url.split('?')[0];
  if (url === '/health') {
    res.writeHead(200, {'Content-Type': 'text/plain'}).end('avp ready\n');
    return;
  }
  const resource = files.get(url);
  if (!resource || !['HEAD', 'GET'].includes(req.method)) {
    res.writeHead(404).end();
    return;
  }
  const [file, type] = resource;
  const filename = path.join(build, file);
  fs.stat(filename, (err, stat) => {
    if (err) { res.writeHead(404).end(); return; }
    // Browsers keep the files and revalidate each load ("no-cache"); unchanged
    // files come back as a tiny 304 instead of the full download.
    const etag = `"${stat.size.toString(16)}-${Math.floor(stat.mtimeMs).toString(16)}"`;
    const cacheHeaders = {'ETag': etag, 'Last-Modified': stat.mtime.toUTCString(), 'Cache-Control': 'no-cache'};
    const ifNoneMatch = req.headers['if-none-match'];
    const ifModifiedSince = Date.parse(req.headers['if-modified-since'] || '');
    if ((ifNoneMatch && ifNoneMatch.split(/\s*,\s*/).includes(etag)) ||
        (!ifNoneMatch && ifModifiedSince && Math.floor(stat.mtimeMs / 1000) <= Math.floor(ifModifiedSince / 1000))) {
      res.writeHead(304, cacheHeaders).end();
      return;
    }
    res.writeHead(200, {...cacheHeaders, 'Content-Type': type, 'Content-Length': stat.size});
    if (req.method === 'HEAD') res.end();
    else {
      const stream = fs.createReadStream(filename);
      stream.on('error', () => res.destroy());
      res.on('close', () => stream.destroy());
      stream.pipe(res);
    }
  });
});

relay.attach(server);

server.on('error', (err) => {
  console.error(err.code === 'EADDRINUSE' ? `Port ${port} is already in use (set PORT to use another).` : err.message);
  process.exit(1);
});

server.listen(port, address, () => {
  const shown = address === '0.0.0.0' ? 'localhost' : address;
  console.log(`AvP is ready at http://${shown}:${port}/ (multiplayer relay on the same port)`);
});
