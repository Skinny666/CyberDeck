// CyberDeck-lote 2 de modelos: conceitos fortes, olho protagonista.
// Reusa do redesign_app.js: Tela, Deck, olho(), ICONES, rgb/junta, EASE_*, clamp01, nivel, MOD, TITULO, PROF, tingeOlho.

// ---------- utilidades novas ----------
function ringArc(t, cx, cy, r, cor, passo = 5, a = 255) { for (let d = 0; d < 360; d += passo) { const g = d * Math.PI / 180; t.px(cx + Math.cos(g) * r, cy + Math.sin(g) * r, rgb(cor), a); } }
function veia(t, x1, y1, x2, y2, cor, ms, a) { const c = rgb(cor); for (let i = 0; i <= 20; i++) { const u = i / 20, x = x1 + (x2 - x1) * u, y = y1 + (y2 - y1) * u, nx = -(y2 - y1), ny = x2 - x1, L = Math.hypot(nx, ny) || 1, off = Math.sin(u * 6.28 + ms / 280) * 3 * Math.sin(u * Math.PI); t.px(x + nx / L * off, y + ny / L * off, c, a); t.px(x + nx / L * off + 1, y + ny / L * off, c, a * .5); } }
function pontos(t, cor) { const c = rgb(cor); for (let y = 10; y < 318; y += 12) for (let x = 8; x < 236; x += 12) { const i = (y * 240 + x) * 4, d = t.im.data; d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255; } }
function cotaH(t, x1, x2, y, txt, cor, mu) { t.bloco(x1, y, x2 - x1, 1, cor); for (const x of [x1, x2]) t.bloco(x, y - 3, 1, 7, cor); const w = t.largura('N', txt); t.bloco((x1 + x2) / 2 - w / 2 - 3, y - 5, w + 6, 9, '#081421'); t.escreve('N', txt, (x1 + x2) / 2 - w / 2, y - 5, mu); }
function leader(t, x1, y1, x2, y2, txt, cor, tx) { t.bloco(x1 - 1, y1 - 1, 3, 3, cor); const n = 14; for (let i = 0; i <= n; i++) t.px(x1 + (x2 - x1) * i / n, y1 + (y2 - y1) * i / n, rgb(cor)); t.escreve('N', txt, x2 + 3, y2 - 4, tx); }
function blocoTitulo(t, x, y, w, l1, l2, cor, tx, mu) { t.ret(x, y, w, 24, cor); t.bloco(x, y + 12, w, 1, cor); t.bloco(x + w * .55, y, 1, 24, cor); t.escreve('N', l1, x + 4, y + 2, tx); t.escreve('N', l2, x + 4, y + 14, mu); t.escreve('N', 'v0.9.3', x + w * .55 + 4, y + 8, cor); }

// =====================================================================
// MODELO 4-FÓSFORO : monitor CRT. Scanlines, bloom, flicker, cursor,
// vídeo invertido no toque, olho em fósforo com rastro. Transição: roll.
// =====================================================================
const M4 = {
  nome: 'Fósforo', tag: 'monitor CRT', trans: 'crt',
  pal: { bg: '#030705', card: '#0A160D', linha: '#1B4A2C', tx: '#6FE6A0', mu: '#3E7A54', ac: '#D6FFE6', apag: '#1C3A26', ok: '#D6FFE6' },
  acc() { return this.pal.ac; },
  tinte() { return tingeOlho({ r: '#44F58E', o: '#B4FFCE', d: '#2E7A4E', g: '#123A24' }); },
  cur(ms) { return ms % 900 < 500; },
  glow(t, f, s, x, y, bri, dim) { for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) t.escreve(f, s, x + dx, y + dy, dim); t.escreve(f, s, x, y, bri); },
  gc(t, f, s, cx, y, bri, dim) { this.glow(t, f, s, Math.round(cx - t.largura(f, s) / 2), y, bri, dim); },
  render(d, t, n, ms, dd) { t.limpa(this.pal.bg); n === 'inicio' ? this.inicio(d, t, ms, dd) : this.modulo(d, t, n, ms, dd); },
  cab(d, t, n) { const p = this.pal, ap = d.botao('voltar', 0, 0, 72, 20); if (ap) t.bloco(0, 0, 72, 18, p.ac); this.glow(t, 'G', '< BACK', 6, 2, ap ? p.bg : p.tx, p.linha); t.dir('G', n.toUpperCase() + '.EXE', 234, 2, p.mu); t.bloco(0, 22, 240, 1, p.linha); },
  inicio(d, t, ms, dd) {
    const p = this.pal;
    this.glow(t, 'T', 'CYBERDECK//OS', 8, 6, p.ac, p.linha);
    this.glow(t, 'P', 'v0.9.3  MEM 273K  RDY' + (this.cur(ms) ? '_' : ''), 8, 30, p.tx, p.bg);
    t.bloco(8, 46, 224, 1, p.linha);
    const o = this.tinte(); olho(t, 90, 56, 1, 'normal', ms, 2, .4); olho(t, 88, 54, 1, 'normal', ms, 2, 1); restauraOlho(o);
    this.glow(t, 'G', 'SELECT MODULE:', 10, 104, p.tx, p.bg);
    MOD.forEach(([id, lab, ic], i) => {
      const y = 128 + i * 34, ap = d.botao(id, 6, y, 228, 28), ent = clamp01((dd - i * 70) / 200);
      if (ent <= 0) return;
      if (ap) { t.bloco(6, y, 228, 26, p.ac); t.escreve('G', '> ' + lab, 16, y + 5, p.bg); t.icone(ic, 210, y + 5, 1, p.bg); }
      else { this.glow(t, 'G', '> ', 10, y + 5, p.ac, p.bg); t.escreve('G', lab, 30, y + 5, p.tx); t.icone(ic, 210, y + 5, 1, p.linha); }
      if (ent < 1) t.bloco(6 + 228 * ent, y, 228 * (1 - ent) + 1, 28, p.bg);
    });
    t.bloco(8, 300, 224, 1, p.linha);
    this.glow(t, 'P', '27 NETS · 9 BLE · PN532 OK' + (this.cur(ms) ? '_' : ''), 8, 305, p.mu, p.bg);
  },
  modulo(d, t, n, ms, dd) { this.cab(d, t, n); if (n === 'wifi') this.wifi(d, t, ms, dd); else if (n === 'nfc') this.nfc(d, t, ms); else if (n === 'ir') this.ir(d, t, ms); else this.ajustes(d, t, dd); },
  bar(t, x, y, nb, on, off) { for (let b = 0; b < 4; b++) t.bloco(x + b * 6, y + 12 - b * 4, 4, 4 + b * 4, b < nb ? on : off); },
  wifi(d, t, ms, dd) {
    const p = this.pal, prog = clamp01((ms - d.scanIni) / 2200);
    if (prog < 1) { this.glow(t, 'G', '$ scan wlan0' + (this.cur(ms) ? '_' : ''), 8, 32, p.ac, p.bg); t.escreve('P', 'found ' + (prog * 27 | 0) + ' networks', 8, 54, p.tx); let bar = '['; for (let i = 0; i < 24; i++) bar += i < prog * 24 ? '#' : '.'; t.escreve('P', bar + ']', 8, 74, p.ac); return; }
    const redes = REDES.filter(r => !d.soAbertas || !r[2]);
    this.glow(t, 'G', '$ ' + redes.length + ' NETWORKS', 8, 30, p.ac, p.bg);
    const ar = d.botao('atualiza', 144, 28, 44, 18); if (ar) t.bloco(144, 28, 44, 18, p.ac); t.escreve('P', 'rescan', 147, 31, ar ? p.bg : p.mu);
    const fr = d.botao('filtro', 192, 28, 44, 18); t.ret(192, 28, 44, 18, d.soAbertas ? p.ac : p.linha); t.escreve('P', 'open', 200, 31, d.soAbertas ? p.ac : p.mu);
    t.escreve('P', 'SSID', 10, 50, p.mu); t.dir('P', 'SEC/SIG', 230, 50, p.mu); t.bloco(8, 62, 224, 1, p.linha);
    redes.forEach(([nome, sinal, fechada], i) => {
      const y = 68 + i * 30, ap = d.botao('rede' + i, 6, y, 228, 26), sel = d.sel === i, ent = clamp01((dd - i * 55) / 190), inv = ap || sel;
      if (inv) t.bloco(6, y, 228, 24, p.ac);
      t.escreve('G', (fechada ? '* ' : '  ') + nome, 12, y + 4, inv ? p.bg : p.tx, 150);
      this.bar(t, 198, y + 6, nivel(sinal), inv ? p.bg : p.ac, inv ? p.card : p.apag);
      if (ent < 1) t.bloco(6 + 228 * ent, y, 228 * (1 - ent) + 1, 26, p.bg);
    });
  },
  nfc(d, t, ms) {
    const p = this.pal, o = this.tinte(); olho(t, 88, 40, 1, 'busca', ms, 2, 1); restauraOlho(o);
    this.gc(t, 'T', 'AWAIT CARD' + (this.cur(ms) ? '_' : ' '), 120, 108, p.ac, p.linha);
    this.gc(t, 'P', 'present a tag to the reader', 120, 134, p.mu, p.bg);
    const sp = '|/-\\'[(ms / 110 | 0) % 4]; this.gc(t, 'T', sp, 120, 158, p.ac, p.linha);
    t.bloco(8, 210, 224, 1, p.linha); this.glow(t, 'P', 'SAVED', 10, 218, p.mu, p.bg); t.dir('G', '06/06', 230, 217, p.ac);
    const ab = d.botao('clona', 20, 250, 200, 34); if (ab) t.bloco(20, 250, 200, 32, p.ac); else t.ret(20, 250, 200, 32, p.ac); this.gc(t, 'T', ab ? '[ CLONING ]' : '[ CLONE ]', 120, 258, ab ? p.bg : p.ac, ab ? p.ac : p.linha);
  },
  ir(d, t, ms) {
    const p = this.pal, rx = ms % 1000 < 500;
    t.bloco(12, 34, 10, 10, rx ? p.ac : p.apag); this.glow(t, 'G', 'RX', 28, 33, rx ? p.ac : p.mu, p.bg);
    this.gc(t, 'T', 'LISTENING IR' + (this.cur(ms) ? '_' : ''), 120, 70, p.ac, p.linha);
    for (let k = 0; k < 3; k++) { const ph = (ms / 650 + k / 3) % 1; ringArc(t, 120, 130, 10 + ph * 40, p.ac, 8, (1 - ph) * 255); }
    t.bloco(8, 186, 224, 1, p.linha); this.glow(t, 'P', 'last frame:', 10, 192, p.mu, p.bg); this.glow(t, 'G', 'NEC  0x20DF10EF', 10, 208, p.ac, p.linha);
    const b1 = d.botao('capturar', 14, 248, 100, 32), b2 = d.botao('reenviar', 126, 248, 100, 32);
    if (b1) t.bloco(14, 248, 100, 30, p.ac); else t.ret(14, 248, 100, 30, p.linha); this.gc(t, 'G', '[CAPTURE]', 64, 256, b1 ? p.bg : p.tx, p.bg);
    if (b2) t.bloco(126, 248, 100, 30, p.ac); else t.ret(126, 248, 100, 30, p.linha); this.gc(t, 'G', '[RESEND]', 176, 256, b2 ? p.bg : p.tx, p.bg);
  },
  ajustes(d, t, dd) {
    const p = this.pal; this.glow(t, 'G', '$ config --list', 8, 30, p.ac, p.bg); t.bloco(8, 48, 224, 1, p.linha);
    d.cfg.forEach((o, i) => {
      const y = 58 + i * 36, ap = d.botao('cfg' + i, 6, y, 228, 30), ent = clamp01((dd - i * 55) / 190);
      if (ap) t.bloco(6, y, 228, 28, p.ac);
      const inv = ap; t.escreve('G', o.lab, 12, y + 6, inv ? p.bg : p.tx);
      const lx = 14 + t.largura('G', o.lab), val = o.t === 'sw' ? (o.v ? '[ON]' : '[OFF]') : o.v.toUpperCase(), vx = 230 - t.largura('G', val);
      for (let x = lx + 4; x < vx - 2; x += 7) t.bloco(x, y + 12, 2, 2, inv ? p.card : p.linha);
      t.escreve('G', val, vx, y + 6, inv ? p.bg : (o.t === 'sw' && o.v ? p.ac : p.mu));
      if (ent < 1) t.bloco(6 + 228 * ent, y, 228 * (1 - ent) + 1, 30, p.bg);
    });
  },
  compor(d, A, B, p) { const o = d.saida.data, a = A.data, b = B.data, ez = EASE_OUT(p), fr = Math.round(ez * 320); for (let y = 0; y < 320; y++) { const s2 = y < fr ? b : a; for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4; o[s] = s2[s]; o[s + 1] = s2[s + 1]; o[s + 2] = s2[s + 2]; o[s + 3] = 255; } if (Math.abs(y - fr) < 3) for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4; o[s] = 190; o[s + 1] = 255; o[s + 2] = 215; } } return d.saida; },
  pos(d, im, ms) {
    const data = im.data;
    if (!d._vig) { d._vig = new Float32Array(240 * 320); for (let y = 0; y < 320; y++) for (let x = 0; x < 240; x++) { const dx = (x - 120) / 170, dy = (y - 160) / 210, r = dx * dx + dy * dy; d._vig[y * 240 + x] = Math.max(0.55, 1 - r * 0.6); } }
    const fl = OPC.reduzido ? 1 : (0.96 + 0.04 * Math.sin(ms / 37) + (Math.random() < 0.03 ? -0.08 : 0));
    for (let y = 0; y < 320; y++) { const sl = OPC.reduzido ? 1 : ((y & 1) ? 0.72 : 1); for (let x = 0; x < 240; x++) { const i = (y * 240 + x) * 4, m = sl * fl * d._vig[y * 240 + x]; data[i] *= m; data[i + 1] *= m; data[i + 2] *= m; } }
  },
};

// =====================================================================
// MODELO 5-ÍRIS : organismo vivo. Olho GRANDE no centro, módulos num
// anel radial com veias pulsando-a navegação é a íris. Transição: íris.
// =====================================================================
const M5 = {
  nome: 'Íris', tag: 'organismo radial', trans: 'iris',
  pal: { bg: '#070304', card: '#1A080C', linha: '#4A1420', tx: '#F3DADA', mu: '#9A6A6E', ac: '#FF2E44', ember: '#FF7A52', vein: '#5A1622', apag: '#3A1016', ok: '#FF7A52' },
  acc() { return this.pal.ac; },
  tinte() { return tingeOlho({ r: '#FF2E44', o: '#F3DADA', d: '#7A2630', g: '#2A0E12' }); },
  render(d, t, n, ms, dd) { t.limpa(this.pal.bg); n === 'inicio' ? this.inicio(d, t, ms, dd) : this.modulo(d, t, n, ms, dd); },
  no(d, t, id, cx, cy, lab, ic, ms) {
    const p = this.pal, w = 54, h = 46, x = cx - w / 2, y = cy - h / 2, ap = d.botao(id, x, y, w, h);
    if (ap) for (let k = 0; k < 2; k++) ringArc(t, cx, cy - 6, 26 + k * 4 + 2 * Math.sin(ms / 160), p.ac, 7, 150 - k * 60);
    t.chapa(x, y, w, h, ap ? junta(p.bg, p.ac, .32) : p.card, ap ? p.ac : p.vein, 12);
    t.icone(ic, cx - 8, y + 7, 1, ap ? p.ac : p.ember);
    t.centro('P', lab, cx, y + 30, ap ? p.tx : p.mu);
  },
  inicio(d, t, ms, dd) {
    const p = this.pal, cx = 120, cy = 164;
    t.centro('N', 'C Y B E R D E C K · 0.9.3', 120, 6, p.mu);
    const nodes = [[120, 44], [214, 152], [120, 290], [26, 152]];
    nodes.forEach(([nx, ny], i) => veia(t, cx, cy, nx, ny, d.press === MOD[i][0] ? p.ac : p.vein, ms, d.press === MOD[i][0] ? 230 : 95));
    for (let k = 0; k < 3; k++) ringArc(t, cx, cy, 46 + k * 11 + 4 * Math.sin(ms / 520 + k), junta(p.bg, p.ac, .55 - k * .14), 5, 210);
    const o = this.tinte(); olho(t, 56, 132, 1, 'normal', ms, 1, 1); restauraOlho(o);
    nodes.forEach(([nx, ny], i) => { const ent = clamp01((dd - i * 75) / 280); if (ent <= 0) return; this.no(d, t, MOD[i][0], nx, ny, MOD[i][1], MOD[i][2], ms); if (ent < 1) { const s = EASE_OUT(ent); t.bloco(nx - 28, ny - 24, 56, 48 * (1 - s), p.bg); } });
  },
  topo(d, t, n, ms) {
    const p = this.pal, o = this.tinte(); olho(t, 88, 10, 1, n === 'nfc' ? 'busca' : 'normal', ms, 2, 1); restauraOlho(o);
    for (let k = 0; k < 2; k++) ringArc(t, 120, 26, 22 + k * 7 + 3 * Math.sin(ms / 430 + k), junta(p.bg, p.ac, .42 - k * .16));
    const ap = d.botao('voltar', 6, 6, 30, 30); t.chapa(6, 6, 30, 30, ap ? p.ac : p.card, p.vein, 8); t.icone('volta', 14, 14, 1.3, ap ? p.bg : p.ac);
    t.centro('G', TITULO[n], 120, 50, p.tx);
    t.chapa(8, 66, 224, 246, p.card, p.vein, 16);
  },
  modulo(d, t, n, ms, dd) { this.topo(d, t, n, ms); if (n === 'wifi') this.wifi(d, t, ms, dd); else if (n === 'nfc') this.nfc(d, t, ms); else if (n === 'ir') this.ir(d, t, ms); else this.ajustes(d, t, dd); },
  wifi(d, t, ms, dd) {
    const p = this.pal, prog = clamp01((ms - d.scanIni) / 2200);
    if (prog < 1) { t.centro('G', 'sentindo o ar…', 120, 150, p.tx); for (let k = 0; k < 3; k++) { const ph = (ms / 700 + k / 3) % 1; ringArc(t, 120, 190, 8 + ph * 46, p.ac, 6, (1 - ph) * 220); } return; }
    const redes = REDES.filter(r => !d.soAbertas || !r[2]);
    const fr = d.botao('filtro', 150, 74, 74, 22); t.chapa(150, 74, 74, 22, d.soAbertas ? junta(p.bg, p.ac, .3) : p.apag, p.vein, 6); t.centro('P', 'abertas', 187, 79, d.soAbertas ? p.ac : p.mu);
    t.escreve('P', redes.length + ' presenças', 18, 78, p.mu);
    redes.forEach(([nome, sinal, fechada], i) => {
      const y = 100 + i * 30, ap = d.botao('rede' + i, 14, y, 212, 27), sel = d.sel === i, ent = clamp01((dd - i * 55) / 190);
      if (ap || sel) t.chapa(14, y, 212, 27, junta(p.bg, p.ac, ap ? .3 : .14), p.ac, 7);
      t.escreve('G', nome, 22, y + 6, sel ? p.ac : p.tx, 150);
      if (fechada) t.sprite(ICONES.cadeado, 168, y + 8, 1.3, p.mu);
      const nb = nivel(sinal); for (let b = 0; b < 4; b++) t.bloco(192 + b * 7, y + 18 - b * 4, 5, 4 + b * 4, b < nb ? p.ac : p.apag);
      if (ent < 1) t.bloco(14, y, 212 * (1 - EASE_OUT(ent)), 27, p.card);
    });
  },
  nfc(d, t, ms) {
    const p = this.pal; t.centro('G', 'aproxime o cartão', 120, 92, p.tx);
    for (let k = 0; k < 3; k++) { const ph = (ms / 760 + k / 3) % 1; ringArc(t, 120, 170, 14 + ph * 56, junta(p.bg, p.ac, (1 - ph)), 5, (1 - ph) * 230); }
    t.icone('nfc', 112, 162, 1, p.ac);
    t.bloco(24, 240, 192, 1, p.vein); t.escreve('P', 'guardados', 24, 248, p.mu); t.dir('G', '6 / 6', 216, 247, p.ember);
    const ab = d.botao('clona', 24, 272, 192, 32); t.chapa(24, 272, 192, 32, ab ? junta(p.bg, p.ac, .3) : p.apag, p.ac, 8); t.centro('G', 'Clonar', 120, 281, ab ? p.tx : p.ember);
  },
  ir(d, t, ms) {
    const p = this.pal; t.centro('G', 'escutando', 120, 88, p.tx);
    for (let k = 0; k < 4; k++) { const ph = (ms / 620 + k / 4) % 1; for (let a = -50; a <= 50; a += 4) t.px(120 + Math.cos(a * Math.PI / 180) * (8 + ph * 52), 150 + Math.sin(a * Math.PI / 180) * (8 + ph * 52), rgb(p.ac), (1 - ph) * 220); }
    t.icone('ir', 112, 140, 1, p.ac);
    t.bloco(24, 214, 192, 1, p.vein); t.escreve('P', 'último pulso', 24, 222, p.mu); t.escreve('G', 'NEC · 0x20DF10EF', 24, 236, p.ember);
    const b1 = d.botao('capturar', 24, 266, 92, 34), b2 = d.botao('reenviar', 124, 266, 92, 34);
    t.chapa(24, 266, 92, 34, b1 ? junta(p.bg, p.ac, .3) : p.apag, p.ac, 7); t.centro('G', 'Captar', 70, 276, b1 ? p.tx : p.ember);
    t.chapa(124, 266, 92, 34, b2 ? junta(p.bg, p.ac, .3) : p.apag, p.vein, 7); t.centro('G', 'Enviar', 170, 276, p.tx);
  },
  ajustes(d, t, dd) {
    const p = this.pal;
    d.cfg.forEach((o, i) => {
      const y = 78 + i * 37, ap = d.botao('cfg' + i, 16, y, 208, 31), ent = clamp01((dd - i * 55) / 190);
      t.chapa(16, y, 208, 31, ap ? junta(p.bg, p.ac, .18) : junta(p.bg, p.card, .7), p.vein, 7);
      t.escreve('G', o.lab, 24, y + 8, p.tx);
      if (o.t === 'sw') { t.chapa(186, y + 8, 30, 15, o.v ? p.ac : p.apag, 0, 6); ringArc(t, o.v ? 208 : 194, y + 15, 5, p.tx, 20); }
      else t.dir('P', o.v, 216, y + 10, p.ember);
      if (ent < 1) t.bloco(16, y, 208 * (1 - EASE_OUT(ent)), 31, p.card);
    });
  },
  compor(d, A, B, p) {
    const o = d.saida.data, a = A.data, b = B.data, ez = EASE_INOUT(p), cx = 120, cy = 164, R = ez * 210, R2 = R * R, cr = rgb(this.pal.ac);
    for (let y = 0; y < 320; y++) for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4, dd = (x - cx) * (x - cx) + (y - cy) * (y - cy), src = dd < R2 ? b : a, ring = Math.abs(Math.sqrt(dd) - R) < 2.2; if (ring) { o[s] = cr[0]; o[s + 1] = cr[1]; o[s + 2] = cr[2]; } else { o[s] = src[s]; o[s + 1] = src[s + 1]; o[s + 2] = src[s + 2]; } o[s + 3] = 255; }
    return d.saida;
  },
};

// =====================================================================
// MODELO 6-ESQUEMÁTICO : desenho técnico. Papel blueprint, cotas,
// chamadas (leaders), olho em wireframe anotado, bloco de título,
// diagrama de tempo no IR. Transição: caneta plotter (varredura).
// =====================================================================
const M6 = {
  nome: 'Esquemático', tag: 'blueprint', trans: 'blueprint',
  pal: { bg: '#081421', card: '#0C1E30', linha: '#7FE0FF', grid: '#153049', tx: '#CDEBFB', mu: '#5E86A6', ac: '#7FE0FF', apag: '#1C3A52', ok: '#7FE0FF' },
  acc() { return this.pal.ac; },
  tinte() { return tingeOlho({ r: '#7FE0FF', o: '#CDEBFB', d: '#3E6B8C', g: '#102A40' }); },
  render(d, t, n, ms, dd) { const p = this.pal; t.limpa(p.bg); pontos(t, p.grid); t.ret(4, 4, 232, 312, p.linha); t.cantos(4, 4, 232, 312, p.ac, 9); n === 'inicio' ? this.inicio(d, t, ms, dd) : this.modulo(d, t, n, ms, dd); },
  cab(d, t, n) { const p = this.pal, ap = d.botao('voltar', 8, 8, 26, 22); t.ret(8, 8, 26, 22, ap ? p.ac : p.mu); t.icone('volta', 16, 13, 1.2, ap ? p.ac : p.mu); t.escreve('G', TITULO[n], 42, 11, p.tx); },
  inicio(d, t, ms, dd) {
    const p = this.pal;
    t.escreve('G', 'CYBERDECK', 12, 10, p.tx); t.escreve('N', 'ESQUEMÁTICO DA INTERFACE', 12, 26, p.mu);
    cotaH(t, 16, 224, 44, '240 px', p.linha, p.mu);
    const o = this.tinte(); olho(t, 88, 56, 1, 'normal', ms, 2, 1); restauraOlho(o);
    t.ret(84, 52, 72, 40, p.apag); leader(t, 156, 62, 168, 56, 'U0 LENTE', p.linha, p.tx);
    MOD.forEach(([id, lab, ic], i) => {
      const x = 18 + (i % 2) * 105, y = 112 + ((i / 2) | 0) * 80, ap = d.botao(id, x, y, 97, 72), ent = clamp01((dd - i * 70) / 240);
      t.bloco(x, y, 97, 72, ap ? junta(p.bg, p.ac, .14) : p.card); t.ret(x, y, 97, 72, ap ? p.ac : p.apag); t.cantos(x, y, 97, 72, ap ? p.ac : p.linha, 7);
      t.icone(ic, x + 41, y + 20, 1, ap ? p.ac : p.linha);
      t.escreve('N', 'U' + (i + 1), x + 5, y + 5, p.mu); t.escreve('G', lab, x + 8, y + 50, p.tx, 84);
      if (ent < 1) t.bloco(x, y, 97 * (1 - EASE_OUT(ent)), 72, p.bg);
    });
    blocoTitulo(t, 116, 286, 116, 'CYBERDECK', 'SHEET 1/5', p.ac, p.tx, p.mu);
  },
  modulo(d, t, n, ms, dd) { const p = this.pal; this.cab(d, t, n); t.bloco(8, 30, 224, 1, p.apag); const sh = { wifi: 2, nfc: 3, ir: 4, ajustes: 5 }[n]; if (n === 'wifi') this.wifi(d, t, ms, dd); else if (n === 'nfc') this.nfc(d, t, ms); else if (n === 'ir') this.ir(d, t, ms); else this.ajustes(d, t, dd); blocoTitulo(t, 116, 286, 116, 'SHEET ' + sh + '/5', n.toUpperCase(), p.ac, p.tx, p.mu); },
  wifi(d, t, ms, dd) {
    const p = this.pal, prog = clamp01((ms - d.scanIni) / 2200);
    if (prog < 1) { t.escreve('N', 'MEDINDO ESPECTRO 2.4GHz', 12, 40, p.mu); for (let i = 0; i < 27; i++) { const h = ((i * 37 % 11) + 2) * (i < prog * 27 ? 1 : .25); t.bloco(12 + i * 8, 110 - h, 6, h, i < prog * 27 ? p.ac : p.apag); } t.bloco(12, 110, 216, 1, p.linha); return; }
    const redes = REDES.filter(r => !d.soAbertas || !r[2]);
    const ar = d.botao('atualiza', 196, 36, 30, 20); t.ret(196, 36, 30, 20, ar ? p.ac : p.apag); t.icone('atualiza', 206, 40, 1.3, ar ? p.ac : p.mu);
    const fr = d.botao('filtro', 134, 38, 56, 16); t.ret(134, 38, 56, 16, d.soAbertas ? p.ac : p.apag); t.escreve('N', 'ABERTAS', 140, 41, d.soAbertas ? p.ac : p.mu);
    t.escreve('N', 'TAB.1-' + redes.length + ' NÓS', 12, 40, p.tx);
    t.ret(10, 58, 220, 12 + redes.length * 28, p.apag); t.escreve('N', 'SSID', 16, 60, p.mu); t.dir('N', 'SEC  SIG', 224, 60, p.mu); t.bloco(10, 72, 220, 1, p.apag);
    redes.forEach(([nome, sinal, fechada], i) => {
      const y = 74 + i * 28, ap = d.botao('rede' + i, 11, y, 218, 26), sel = d.sel === i, ent = clamp01((dd - i * 55) / 190);
      if (ap || sel) t.bloco(11, y, 218, 26, junta(p.bg, p.ac, ap ? .2 : .1));
      t.escreve('G', nome, 16, y + 6, sel ? p.ac : p.tx, 140); if (i < redes.length - 1) t.bloco(10, y + 26, 220, 1, p.apag);
      t.escreve('N', fechada ? 'WPA' : 'OPEN', 168, y + 3, p.mu);
      const nb = nivel(sinal); for (let b = 0; b < 4; b++) t.ret(198 + b * 7, y + 18 - b * 4, 5, 4 + b * 4, b < nb ? p.ac : p.apag);
      if (ent < 1) t.bloco(11, y, 218 * (1 - EASE_OUT(ent)), 26, p.bg);
    });
  },
  nfc(d, t, ms) {
    const p = this.pal, o = this.tinte(); olho(t, 88, 44, 1, 'busca', ms, 2, 1); restauraOlho(o);
    t.ret(84, 40, 72, 40, p.apag); leader(t, 156, 48, 176, 52, '13.56MHz', p.linha, p.tx);
    t.ret(40, 100, 160, 48, p.apag); t.cantos(40, 100, 160, 48, p.linha, 8); t.escreve('N', 'ANTENA-PN532 V3', 46, 104, p.mu); t.icone('nfc', 52, 118, 1, p.ac);
    for (let k = 0; k < 3; k++) { const ph = (ms / 760 + k / 3) % 1; t.ret(120 - ph * 30, 124 - ph * 20, ph * 60, ph * 40, junta(p.bg, p.ac, (1 - ph))); }
    cotaH(t, 40, 200, 158, 'alcance ~3cm', p.apag, p.mu);
    t.escreve('N', 'NOTA: 06/06 dumps em PSRAM', 16, 190, p.mu);
    const ab = d.botao('clona', 40, 210, 160, 30); t.ret(40, 210, 160, 30, p.ac); t.cantos(40, 210, 160, 30, p.ac, 8); if (ab) t.bloco(42, 212, 156, 26, junta(p.bg, p.ac, .2)); t.centro('G', 'CLONAR →', 120, 218, p.ac);
  },
  ir(d, t, ms) {
    const p = this.pal; t.escreve('N', 'DIAGRAMA DE TEMPO-NEC', 12, 40, p.mu);
    const y0 = 96, hi = 20, x0 = 14, W = 212; t.bloco(x0, y0, W, 1, p.apag); t.bloco(x0, y0 - hi, 1, hi, p.apag);
    let x = x0, lvl = 0; const segs = [18, 9, 2, 2, 2, 5, 2, 2, 2, 2, 2, 8, 2, 2, 2, 5, 2, 2]; const sweep = ((ms / 1800) % 1) * W;
    for (const s of segs) { const w = s * 3; if (lvl) t.bloco(x, y0 - hi, w, 2, p.ac); else t.bloco(x, y0, w, 2, p.ac); if (lvl) t.bloco(x, y0 - hi, 1, hi, p.ac); else if (x > x0) t.bloco(x, y0 - hi, 1, hi, p.ac); x += w; lvl ^= 1; if (x > x0 + W) break; }
    t.bloco(x0 + sweep, y0 - hi - 4, 1, hi + 8, p.linha);
    t.escreve('N', '9ms  4.5ms  32 bits', 14, y0 + 8, p.mu);
    t.ret(12, 132, 216, 34, p.apag); t.cantos(12, 132, 216, 34, p.linha, 8); t.escreve('N', 'CÓDIGO CAPTURADO', 18, 136, p.mu); t.escreve('G', '0x20DF10EF', 18, 148, p.ac);
    const b1 = d.botao('capturar', 14, 178, 103, 30), b2 = d.botao('reenviar', 125, 178, 103, 30);
    t.ret(14, 178, 103, 30, p.ac); if (b1) t.bloco(16, 180, 99, 26, junta(p.bg, p.ac, .2)); t.centro('G', 'CAPTURAR', 65, 186, p.ac);
    t.ret(125, 178, 103, 30, p.apag); if (b2) t.bloco(127, 180, 99, 26, junta(p.bg, p.ac, .2)); t.centro('G', 'REENVIAR', 176, 186, p.tx);
  },
  ajustes(d, t, dd) {
    const p = this.pal; t.escreve('N', 'TAB.2-PARÂMETROS', 12, 40, p.tx); t.ret(10, 56, 220, 6 + d.cfg.length * 30, p.apag);
    d.cfg.forEach((o, i) => {
      const y = 60 + i * 30, ap = d.botao('cfg' + i, 11, y, 218, 28), ent = clamp01((dd - i * 50) / 190);
      if (ap) t.bloco(11, y, 218, 28, junta(p.bg, p.ac, .14)); if (i) t.bloco(10, y, 220, 1, p.apag);
      t.escreve('N', String(i + 1).padStart(2, '0'), 16, y + 8, p.mu); t.escreve('G', o.lab, 36, y + 6, p.tx);
      if (o.t === 'sw') { t.ret(192, y + 7, 14, 14, p.ac); if (o.v) { t.bloco(195, y + 10, 8, 8, p.ac); } }
      else t.dir('N', o.v.toUpperCase(), 224, y + 10, p.ac);
      if (ent < 1) t.bloco(11, y, 218 * (1 - EASE_OUT(ent)), 28, p.bg);
    });
  },
  compor(d, A, B, p) { const o = d.saida.data, a = A.data, b = B.data, fr = Math.round(EASE_OUT(p) * 240); for (let y = 0; y < 320; y++) for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4, src = x < fr ? b : a; o[s] = src[s]; o[s + 1] = src[s + 1]; o[s + 2] = src[s + 2]; o[s + 3] = 255; } for (let y = 0; y < 320; y++) if (fr > 0 && fr < 240) { const s = (y * 240 + fr) * 4; o[s] = 127; o[s + 1] = 224; o[s + 2] = 255; } return d.saida; },
};

window.MODELOS = [M4, M5, M6];
window.Deck = Deck;
