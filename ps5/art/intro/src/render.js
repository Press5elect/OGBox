// OGBox - hakuX for PS5. Copyright (C) 2026 Press5elect. SPDX-License-Identifier: GPL-3.0-or-later.
// Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
// The startup video (ps5/art/intro, README.md there): renders main.js frame by frame in Chromium (Playwright) into ffmpeg,
// one video for each camera path: node render.js [paths, default all] -> video_<path>.mp4; node render.js stills <path> <t>...
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { spawn } = require('child_process');
const root = __dirname, PORT = 8765, FPS = 60;
const mime = { '.html': 'text/html', '.js': 'text/javascript', '.png': 'image/png' };
const srv = http.createServer((q, s) => { const f = path.join(root, decodeURIComponent(q.url.split('?')[0])); fs.readFile(f, (e, d) => { if (e) { s.writeHead(404); s.end(); } else { s.writeHead(200, { 'content-type': mime[path.extname(f)] || 'application/octet-stream' }); s.end(d); } }); }).listen(PORT);
(async () => {
  const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 1920, height: 1080 }, deviceScaleFactor: 1 });
  p.on('pageerror', e => console.log('pageerror:', e.message));
  await p.goto(`http://localhost:${PORT}/index.html`);
  await p.waitForFunction('window.ready === true', null, { timeout: 60000 });
  const T = await p.evaluate('window.T'), all = await p.evaluate('window.PATHS');
  const shot = async (k, t) => Buffer.from((await p.evaluate(([k, t]) => { window.renderFrame(k, t); return window.grab(); }, [k, t])).split(',')[1], 'base64');
  if (process.argv[2] === 'stills') {
    const k = process.argv[3];
    for (const t of process.argv.slice(4).map(Number)) fs.writeFileSync(path.join(root, `s_${k}_${t.toFixed(2)}.png`), await shot(k, t));
  } else {
    const n = Math.round(T.end * FPS);
    for (const k of (process.argv[2] ? process.argv[2].split('') : all)) {
      const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', String(FPS), '-c:v', 'png', '-i', '-', '-c:v', 'libx264', '-preset', 'slow', '-crf', '14', '-pix_fmt', 'yuv420p', path.join(root, `video_${k}.mp4`)], { stdio: ['pipe', 'inherit', 'inherit'] });
      const t0 = Date.now();
      for (let i = 0; i < n; i++) { const png = await shot(k, i / FPS); if (!ff.stdin.write(png)) await new Promise(r => ff.stdin.once('drain', r)); }
      ff.stdin.end(); await new Promise(r => ff.on('close', r));
      console.log('path', k, n, 'frames', ((Date.now() - t0) / 1000).toFixed(0), 's');
    }
  }
  await b.close(); srv.close();
})();
