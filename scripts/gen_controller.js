// Capturas do controle pelo celular para o README (v0.11.0).
// Tira a pagina GAMEPAD_HTML de dentro do firmware, serve num servidor
// local que responde /s como o M5StickS3 e fotografa no Chromium com o
// joystick empurrado e o A apertado: a imagem e a pagina de verdade.
//   node scripts/gen_controller.js      (precisa do pacote playwright)
const fs = require('fs'), http = require('http'), path = require('path');
const { chromium } = require('playwright');
const root = path.join(__dirname, '..');
const ino = fs.readFileSync(path.join(root, 'cryptbound/cryptbound.ino'), 'utf8');
const a = ino.indexOf('R"HTML(') + 'R"HTML('.length, b = ino.indexOf(')HTML"', a);
const html = ino.slice(a, b).trim();
const srv = http.createServer((q, r) => {
  if (q.url.startsWith('/s')) return r.end('ok');
  r.setHeader('content-type', 'text/html; charset=utf-8');
  r.end(html);
}).listen(0);
(async () => {
  const port = srv.address().port, browser = await chromium.launch();
  const shots = [['controle-celular.png', 844, 390], ['controle-celular-retrato.png', 390, 844]];
  for (const [file, w, h] of shots) {
    const p = await browser.newPage({ viewport: { width: w, height: h }, deviceScaleFactor: 2 });
    await p.goto(`http://127.0.0.1:${port}/`);
    await p.waitForTimeout(300);
    const z = await (await p.$('#base')).boundingBox();   // o dedo cai no joystick parado
    const cx = z.x + z.width / 2, cy = z.y + z.height / 2;
    await p.mouse.move(cx, cy); await p.mouse.down();          // joystick: cima + direita
    await p.mouse.move(cx + 34, cy - 30, { steps: 5 });
    // A apertado ao mesmo tempo (segundo dedo, simulado pelo estado visual)
    await p.$eval('#a', el => el.classList.add('on'));
    await p.waitForTimeout(250);
    await p.screenshot({ path: path.join(root, 'assets', file) });
    console.log('assets/' + file);
    await p.close();
  }
  await browser.close(); srv.close();
})();
