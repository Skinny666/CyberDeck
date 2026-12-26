// CyberDeck — ORGANISMO (estilo Carrion). Um modelo só, visceral: biomassa, tentáculos, bocas que
// engolem a tela. Reusa do redesign_app.js: Tela, Deck, olho(), ICONES, rgb/junta, EASE_*, clamp01, nivel, MOD, TITULO.

// ---------- primitivas orgânicas ----------
function disco(t, cx, cy, r, cor, a = 255) {
  const c = typeof cor === 'string' ? rgb(cor) : cor, r2 = r * r; cx = Math.round(cx); cy = Math.round(cy);
  for (let y = -Math.ceil(r); y <= r; y++) { const yy = cy + y; if (yy < 0 || yy >= 320) continue; const d = r2 - y * y; if (d < 0) continue; const xw = Math.sqrt(d); for (let x = -Math.ceil(xw); x <= xw; x++) t.px(cx + x, yy, c, a); }
}
function elipseF(t, cx, cy, rx, ry, cor, a = 255) {
  const c = typeof cor === 'string' ? rgb(cor) : cor; cx = Math.round(cx); cy = Math.round(cy);
  for (let y = -Math.ceil(ry); y <= ry; y++) { const yy = cy + y; if (yy < 0 || yy >= 320) continue; const d = 1 - y * y / (ry * ry); if (d < 0) continue; const xw = rx * Math.sqrt(d); for (let x = -Math.ceil(xw); x <= xw; x++) t.px(cx + x, yy, c, a); }
}
function tentaculo(t, bx, by, ang, len, seg, baseW, pal, ms, phase, bend) {
  let x = bx, y = by, a = ang; const st = len / seg, pts = [];
  for (let i = 0; i <= seg; i++) { const u = i / seg; a += Math.sin(ms / 320 + phase + i * 0.55) * 0.14 + bend * u * 0.45; x += Math.cos(a) * st; y += Math.sin(a) * st; pts.push([x, y, baseW * (1 - u * 0.85)]); }
  for (const [px, py, w] of pts) disco(t, px, py, w + 1.4, pal.meatD);
  for (const [px, py, w] of pts) disco(t, px, py, Math.max(1, w), pal.meat);
  for (let i = 2; i < pts.length; i += 3) { const [px, py, w] = pts[i]; disco(t, px, py, Math.max(0.6, w * 0.4), pal.meatM); }
}
function cordao(t, x1, y1, x2, y2, pal, ms, on) {
  const n = 30; for (let i = 0; i <= n; i++) { const u = i / n, x = x1 + (x2 - x1) * u, y = y1 + (y2 - y1) * u, nx = -(y2 - y1), ny = x2 - x1, L = Math.hypot(nx, ny) || 1, off = Math.sin(u * 5 + ms / 380) * 5 * Math.sin(u * Math.PI), w = (on ? 5.2 : 3.4) * (0.5 + 0.8 * Math.sin(u * Math.PI)); disco(t, x + nx / L * off, y + ny / L * off, w + 1.3, pal.edge); disco(t, x + nx / L * off, y + ny / L * off, w, on ? pal.meatM : pal.meat); if (i % 3 === 0) disco(t, x + nx / L * off, y + ny / L * off, w * 0.4, pal.meatH); }
}
function biomassa(t, cx, cy, ms, pal, esc = 1) {
  const L = [[0, 0, 46], [-34, -14, 30], [32, -12, 31], [-26, 28, 30], [26, 30, 28], [2, -36, 26], [-44, 8, 24], [44, 12, 24], [0, 42, 24], [-14, -32, 22], [18, -30, 22]];
  const lob = L.map(([dx, dy, r], i) => [cx + dx * esc, cy + dy * esc, (r + 2.5 * Math.sin(ms / 430 + i * 1.3)) * esc]);
  let a0 = 240, b0 = 320, a1 = 0, b1 = 0; for (const [x, y, r] of lob) { a0 = Math.min(a0, x - r); a1 = Math.max(a1, x + r); b0 = Math.min(b0, y - r); b1 = Math.max(b1, y + r); }
  a0 = Math.max(0, a0 | 0); b0 = Math.max(0, b0 | 0); a1 = Math.min(239, a1 | 0); b1 = Math.min(319, b1 | 0);
  const cE = rgb(pal.edge), cD = rgb(pal.meatD), cM = rgb(pal.meat), cMid = rgb(pal.meatM), cH = rgb(pal.meatH);
  for (let y = b0; y <= b1; y++) for (let x = a0; x <= a1; x++) {
    let f = 0; for (const [lx, ly, r] of lob) { const dx = x - lx, dy = y - ly; f += r * r / (dx * dx + dy * dy + 1); }
    if (f < 1.02) continue;
    const g = f + (((x * 7 + y * 13) % 7) - 3) * 0.022;            // mottle: quebra o degradê liso
    t.px(x, y, g > 3.1 ? cH : g > 2.1 ? cMid : g > 1.45 ? cM : g > 1.13 ? cD : cE);
  }
  for (let k = 0; k < 8; k++) { const a = k / 8 * 6.28 + Math.sin(k) ; let x = cx + Math.cos(a) * 6, y = cy + Math.sin(a) * 6; let aa = a; for (let i = 0; i < 26; i++) { const u = i / 26; aa += Math.sin(i * 0.6 + k + ms / 700) * 0.28; x += Math.cos(aa) * 2.1 * esc; y += Math.sin(aa) * 2.1 * esc; disco(t, x, y, u < .7 ? 1.4 : 0.8, pal.edge, 150 * (1 - u * 0.6)); } }
}

// =====================================================================
// MODELO 7 — ORGANISMO : a criatura. Olho do projeto na carne.
// =====================================================================
const M7 = {
  nome: 'Organismo', tag: 'Carrion', dur: 380,
  pal: { bg: '#080A0C', tile: '#101820', rivet: '#0B1116', steel: '#1C2A33', steelL: '#32484F',
    meatD: '#2A060C', meat: '#6E0A16', meatM: '#A80F20', meatH: '#E0182E', meatB: '#FF4A5C',
    blood: '#C0101F', bone: '#E8DCC8', veia: '#FF5566', tx: '#E8DCC8', mu: '#6E7A84', ac: '#D4142A' },
  acc() { return this.pal.ac; },
  tinte() { return tingeOlho({ r: '#FF2838', o: '#F2C8C8', d: '#8A1620', g: '#1C0609' }); },
  render(d, t, n, ms, dd) { n === 'inicio' ? this.inicio(d, t, ms, dd) : this.modulo(d, t, n, ms, dd); },
  facility(t, ms) {
    const p = this.pal; t.limpa(p.bg);
    for (let y = 0; y < 320; y += 40) t.bloco(0, y, 240, 1, p.tile);
    for (let x = 0; x < 240; x += 40) t.bloco(x, 0, 1, 320, p.tile);
    for (let y = 0; y <= 320; y += 40) for (let x = 0; x <= 240; x += 40) t.bloco(x - 1, y - 1, 2, 2, p.rivet);
  },
  gota(t, x, y0, ms, ph) { const p = this.pal, u = ((ms / 7 + ph) % 100) / 100; disco(t, x, y0 + u * 72, 2.4 - u * 1.4, p.blood); if (u < 0.12) disco(t, x, y0, 3, p.meat); },
  boca(d, t, id, cx, cy, ic, lab, ms) {
    const p = this.pal, ap = d.botao(id, cx - 26, cy - 24, 52, 50), dil = ap ? 1.35 : 1 + 0.08 * Math.sin(ms / 360 + cx * 0.3), rx = 18 * dil, ry = 15 * dil;
    elipseF(t, cx, cy, rx + 5, ry + 5, p.meatM); elipseF(t, cx, cy, rx + 2, ry + 2, p.meat);
    elipseF(t, cx, cy, rx, ry, ap ? '#200308' : '#0b0406');
    for (let i = 0; i < 11; i++) { const a = i / 11 * 6.28, ex = cx + Math.cos(a) * (rx - 1), ey = cy + Math.sin(a) * (ry - 1), ix = cx + Math.cos(a) * (rx - 5), iy = cy + Math.sin(a) * (ry - 4); disco(t, (ex + ix) / 2, (ey + iy) / 2, 1.7, p.bone); }
    t.icone(ic, cx - 8, cy - 8, 1, ap ? p.meatB : p.blood);
    t.centro('P', lab, cx, cy + ry + 6, ap ? p.bone : p.mu);
  },
  inicio(d, t, ms, dd) {
    const p = this.pal; this.facility(t, ms);
    const cx = 120, cy = 182, P = [[44, 92], [196, 92], [44, 262], [196, 262]];
    MOD.forEach(([id], i) => cordao(t, cx + (P[i][0] < cx ? -22 : 22), cy + (P[i][1] < cy ? -16 : 16), P[i][0], P[i][1], p, ms, d.press === id));
    tentaculo(t, cx - 4, cy - 14, -2.1, 72, 11, 7, p, ms, 0, 0);
    tentaculo(t, cx + 6, cy - 6, 4.0, 64, 10, 6, p, ms, 2, 0);
    tentaculo(t, cx - 12, cy + 8, 1.4, 58, 9, 6, p, ms, 4, 0);
    biomassa(t, cx, cy, ms, p);
    tentaculo(t, cx + 18, cy + 10, 0.5, 46, 8, 5, p, ms, 1, 0);
    const o = this.tinte(); olho(t, 56, 150, 1, 'normal', ms, 1, 1); restauraOlho(o);
    if (OPC.chuva) { this.gota(t, 96, 226, ms, 0); this.gota(t, 150, 220, ms, 40); this.gota(t, 122, 238, ms, 75); }
    MOD.forEach(([id, lab, ic], i) => { const ent = clamp01((dd - i * 80) / 300); if (ent <= 0) return; this.boca(d, t, id, P[i][0], P[i][1], ic, lab, ms); });
    t.centro('N', 'CYBERDECK · v0.9.3 · vivo', 120, 6, p.mu);
  },
  moldura(d, t, ms) {
    const p = this.pal; this.facility(t, ms);
    for (let x = -12; x < 252; x += 17) { disco(t, x, 1 + 4 * Math.sin(x * 0.3 + ms / 500), 13, p.meat); disco(t, x, -2, 9, p.meatM); disco(t, x, 319 - 4 * Math.sin(x * 0.3 - ms / 500), 13, p.meat); disco(t, x, 321, 9, p.meatM); }
    for (let y = 40; y < 300; y += 24) { disco(t, -3 + 3 * Math.sin(y * 0.2 + ms / 450), y, 8, p.meat); disco(t, 243 - 3 * Math.sin(y * 0.2 - ms / 450), y, 8, p.meat); }
    if (OPC.chuva) { this.gota(t, 60, 20, ms, 10); this.gota(t, 190, 18, ms, 55); }
  },
  cab(d, t, n, ms) {
    const p = this.pal; this.moldura(d, t, ms);
    const bk = d.botao('voltar', 8, 26, 34, 34); disco(t, 25, 43, 15, p.meatM); disco(t, 25, 43, 12, bk ? '#200308' : '#0b0406'); t.centro('T', '<', 25, 34, bk ? p.meatB : p.bone);
    t.centro('T', TITULO[n], 124, 22, p.bone);
    const o = this.tinte(); olho(t, 196, 14, 1, n === 'nfc' ? 'busca' : 'normal', ms, 4, 1); restauraOlho(o);
  },
  painel(t, x, y, w, h) { t.bloco(x, y, w, h, '#0c0609'); t.ret(x, y, w, h, this.pal.meatD); },
  modulo(d, t, n, ms, dd) { this.cab(d, t, n, ms); if (n === 'wifi') this.wifi(d, t, ms, dd); else if (n === 'nfc') this.nfc(d, t, ms); else if (n === 'ir') this.ir(d, t, ms); else this.ajustes(d, t, dd); },
  wifi(d, t, ms, dd) {
    const p = this.pal, prog = clamp01((ms - d.scanIni) / 2200);
    if (prog < 1) { t.centro('G', 'farejando o ar…', 120, 150, p.bone); for (let k = 0; k < 3; k++) { const ph = (ms / 700 + k / 3) % 1; for (let a = 0; a < 360; a += 7) t.px(120 + Math.cos(a) * (10 + ph * 46), 180 + Math.sin(a) * (10 + ph * 46), rgb(p.meatH), (1 - ph) * 200); } return; }
    const redes = REDES.filter(r => !d.soAbertas || !r[2]);
    t.escreve('G', redes.length + ' presas', 46, 52, p.bone);
    const fr = d.botao('filtro', 150, 50, 76, 20); t.bloco(150, 50, 76, 20, d.soAbertas ? p.meatM : '#1a0a0c'); t.ret(150, 50, 76, 20, p.meatD); t.centro('P', 'abertas', 188, 55, d.soAbertas ? p.bone : p.mu);
    redes.forEach(([nome, sinal, fechada], i) => {
      const y = 78 + i * 31, ap = d.botao('rede' + i, 20, y, 200, 28), sel = d.sel === i, ent = clamp01((dd - i * 55) / 190);
      t.bloco(20, y, 200, 27, (ap || sel) ? p.meat : '#140a0c'); t.bloco(20, y, 3, 27, p.meatH); t.ret(20, y, 200, 27, p.meatD);
      t.escreve('G', nome, 28, y + 6, (ap || sel) ? p.bone : p.tx, 140);
      if (fechada) t.sprite(ICONES.cadeado, 166, y + 8, 1.3, (ap || sel) ? p.bone : p.mu);
      const nb = nivel(sinal); for (let b = 0; b < 4; b++) t.bloco(190 + b * 7, y + 19 - b * 4, 5, 4 + b * 4, b < nb ? p.meatB : '#3a1016');
      if (ent < 1) t.bloco(20, y, 200 * (1 - EASE_OUT(ent)), 28, '#0c0609');
    });
  },
  nfc(d, t, ms) {
    const p = this.pal, cx = 120, abre = 10 + 8 * Math.sin(ms / 500);
    t.centro('G', 'aproxime — será devorado', 120, 54, p.bone);
    const my = 150;                                              // maw grande com dentes
    elipseF(t, cx, my, 70, 50, p.meatM); elipseF(t, cx, my, 64, 44, p.meat); elipseF(t, cx, my, 54, abre + 6, '#120407');
    for (let i = 0; i < 14; i++) { const a = i / 14 * Math.PI, ex = cx + Math.cos(a) * 54, ey = my - Math.sin(a) * (abre + 6); disco(t, ex, ey, 3, p.bone); disco(t, ex, my + Math.sin(a) * (abre + 6), 3, p.bone); }
    for (let k = 0; k < 2; k++) { const ph = (ms / 760 + k / 2) % 1; for (let a = 0; a < 360; a += 10) t.px(cx + Math.cos(a) * (6 + ph * 40), my + Math.sin(a) * (6 + ph * 40) * 0.6, rgb(p.meatB), (1 - ph) * 150); }
    t.sprite(ICONES.nfc, cx - 8, my - 8, 1, p.meatB);
    t.bloco(24, 232, 192, 1, p.meatD); t.escreve('P', 'devorados', 24, 240, p.mu); t.dir('G', '6 / 6', 216, 239, p.meatH);
    const ab = d.botao('clona', 24, 266, 192, 34); t.bloco(24, 266, 192, 34, ab ? p.meatM : '#140a0c'); t.ret(24, 266, 192, 34, p.meatH); t.centro('G', 'DEVORAR', 120, 276, ab ? p.bone : p.meatB);
  },
  ir(d, t, ms) {
    const p = this.pal, cx = 120, cy = 140;
    t.centro('G', 'sentindo o calor', 120, 54, p.bone);
    for (let k = 0; k < 4; k++) { const ph = (ms / 620 + k / 4) % 1; for (let a = -55; a <= 55; a += 3) t.px(cx + Math.cos(a * Math.PI / 180) * (10 + ph * 54), cy - 14 + Math.sin(a * Math.PI / 180) * (10 + ph * 54), rgb(p.meatH), (1 - ph) * 210); }
    disco(t, cx, cy, 14, p.meatM); disco(t, cx, cy, 10, p.meat); t.sprite(ICONES.ir, cx - 8, cy - 8, 1, p.meatB);
    t.bloco(24, 196, 192, 1, p.meatD); t.escreve('P', 'último pulso capturado', 24, 204, p.mu); t.escreve('G', 'NEC · 0x20DF10EF', 24, 218, p.meatH);
    const b1 = d.botao('capturar', 24, 250, 92, 36), b2 = d.botao('reenviar', 124, 250, 92, 36);
    t.bloco(24, 250, 92, 36, b1 ? p.meatM : '#140a0c'); t.ret(24, 250, 92, 36, p.meatH); t.centro('G', 'Capturar', 70, 261, b1 ? p.bone : p.meatB);
    t.bloco(124, 250, 92, 36, b2 ? p.meatM : '#140a0c'); t.ret(124, 250, 92, 36, p.meatD); t.centro('G', 'Cuspir', 170, 261, p.bone);
  },
  ajustes(d, t, dd) {
    const p = this.pal;
    d.cfg.forEach((o, i) => {
      const y = 52 + i * 38, ap = d.botao('cfg' + i, 18, y, 204, 32), ent = clamp01((dd - i * 50) / 190);
      t.bloco(18, y, 204, 32, ap ? p.meat : '#140a0c'); t.bloco(18, y, 3, 32, p.meatH); t.ret(18, y, 204, 32, p.meatD);
      t.escreve('G', o.lab, 28, y + 9, ap ? p.bone : p.tx);
      if (o.t === 'sw') { elipseF(t, o.v ? 200 : 188, y + 16, 9, 9, o.v ? p.meatH : '#2a1216'); disco(t, o.v ? 200 : 188, y + 16, 5, p.bone); if (o.v) for (let k = 0; k < 8; k++) { const a = k / 8 * 6.28; disco(t, 200 + Math.cos(a) * 9, y + 16 + Math.sin(a) * 9, 1.3, p.bone); } }
      else t.dir('P', o.v, 214, y + 10, p.meatH);
      if (ent < 1) t.bloco(18, y, 204 * (1 - EASE_OUT(ent)), 32, '#0c0609');
    });
  },
  compor(d, A, B, p) {
    const o = d.saida.data, a = A.data, b = B.data, ms = d.ms, grow = p < 0.5 ? p * 2 : (1 - p) * 2, base = p < 0.5 ? a : b, R = EASE_OUT(grow) * 240, cx = 120, cy = 182;
    const cD = rgb(this.pal.meatD), cM = rgb(this.pal.meat), cH = rgb(this.pal.meatH);
    for (let y = 0; y < 320; y++) for (let x = 0; x < 240; x++) {
      const s = (y * 240 + x) * 4, dx = x - cx, dy = y - cy, dist = Math.sqrt(dx * dx + dy * dy), ang = Math.atan2(dy, dx), edge = R + Math.sin(ang * 5 + ms / 110) * 11 + Math.sin(ang * 9 - ms / 80) * 5;
      if (dist < edge) { const dd = dist / (edge || 1), c = dd > 0.85 ? cH : dd > 0.5 ? cM : cD; o[s] = c[0]; o[s + 1] = c[1]; o[s + 2] = c[2]; }
      else { o[s] = base[s]; o[s + 1] = base[s + 1]; o[s + 2] = base[s + 2]; } o[s + 3] = 255;
    }
    return d.saida;
  },
  pos(d, im, ms) {
    const data = im.data;
    if (!d._vig) { d._vig = new Float32Array(240 * 320); for (let y = 0; y < 320; y++) for (let x = 0; x < 240; x++) { const dx = (x - 120) / 150, dy = (y - 168) / 205, r = dx * dx + dy * dy; d._vig[y * 240 + x] = Math.max(0.28, 1 - r * 0.9); } }
    const pul = OPC.reduzido ? 1 : 0.97 + 0.03 * Math.sin(ms / 700);
    for (let i = 0, px = 0; i < data.length; i += 4, px++) { const m = d._vig[px] * pul; data[i] *= m; data[i + 1] *= m * 0.97; data[i + 2] *= m * 0.97; }
  },
};
window.MODELOS = [M7];
window.Deck = Deck;
