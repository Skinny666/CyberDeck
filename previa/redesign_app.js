// CyberDeck — 3 modelos de interface. Motor único (Tela) + 3 skins + Deck (navegação/toque/transições).
// Fiel à placa: 240x320, RGB565 na prática, fonte bitmap, blocos e sprites. Reusa olho()/ICONES/dados.
window.OPC = { chuva: true, reduzido: false };

// ---------- motor de desenho (mesma API da placa) ----------
class Tela {
  constructor() { this.im = new ImageData(240, 320); }
  limpa(c) { c = rgb(c); const d = this.im.data; for (let i = 0; i < d.length; i += 4) { d[i] = c[0]; d[i+1] = c[1]; d[i+2] = c[2]; d[i+3] = 255; } }
  px(x, y, c, a = 255) {
    x = Math.round(x); y = Math.round(y);
    if (x < 0 || y < 0 || x >= 240 || y >= 320 || !a) return;
    const i = (y * 240 + x) * 4, d = this.im.data;
    for (let k = 0; k < 3; k++) d[i + k] = d[i + k] + (c[k] - d[i + k]) * a / 255;
    d[i + 3] = 255;
  }
  bloco(x, y, w, h, c) { c = typeof c === 'string' ? rgb(c) : c; x = Math.round(x); y = Math.round(y); w = Math.round(w); h = Math.round(h);
    for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) this.px(i, j, c); }
  sprite(s, x, y, k, cor) { s.split('\n').forEach((l, j) => [...l].forEach((ch, i) => { const c = typeof cor === 'string' ? (ch === 'o' ? cor : 0) : cor[ch]; if (c) this.bloco(x + i * k, y + j * k, k, k, c); })); }
  largura(f, s) { return Math.round([...s].reduce((w, c) => w + (FONTES[f].g[c] || FONTES[f].g['?'])[5], 0)); }
  escreve(f, s, x, y, cor, max = 999) {
    const F = FONTES[f], c0 = rgb(cor); let t = [...s];
    if (this.largura(f, s) > max) { while (t.length && this.largura(f, t.join('') + '…') > max) t.pop(); t.push('…'); }
    let xx = Math.round(x);
    for (const ch of t) { const [p, w, h, dx, dy, av] = F.g[ch] || F.g['?']; for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) this.px(xx + dx + i, y + dy + j, c0, MAPAS[p + j * w + i]); xx += Math.round(av); }
    return xx;
  }
  centro(f, s, cx, y, c, max) { this.escreve(f, s, Math.round(cx - Math.min(this.largura(f, s), max || 1e9) / 2), y, c, max); }
  dir(f, s, x2, y, c) { this.escreve(f, s, Math.round(x2 - this.largura(f, s)), y, c); }
  icone(n, x, y, k, c) { this.sprite(ICONES[n], x, y, k, c); }
  ret(x, y, w, h, c, g = 1) { this.bloco(x, y, w, g, c); this.bloco(x, y + h - g, w, g, c); this.bloco(x, y, g, h, c); this.bloco(x + w - g, y, g, h, c); }
  chapa(x, y, w, h, dentro, borda, n = 8) {            // dois cantos cortados (NO/SE), estilo "tag"
    for (let j = 0; j < h; j++) { const e = Math.max(0, n - j), d2 = Math.max(0, n - (h - 1 - j));
      if (borda) this.bloco(x + e, y + j, w - e - d2, 1, borda); }
    for (let j = 1; j < h - 1; j++) { const e = Math.max(1, n - j + 1), d2 = Math.max(1, n - (h - 1 - j) + 1);
      if (dentro) this.bloco(x + e, y + j, w - e - d2, 1, dentro); }
  }
  cantos(x, y, w, h, c, L = 7, g = 1) {                // colchetes de HUD nos 4 cantos
    this.bloco(x, y, L, g, c); this.bloco(x, y, g, L, c);
    this.bloco(x + w - L, y, L, g, c); this.bloco(x + w - g, y, g, L, c);
    this.bloco(x, y + h - g, L, g, c); this.bloco(x, y + h - L, g, L, c);
    this.bloco(x + w - L, y + h - g, L, g, c); this.bloco(x + w - g, y + h - L, g, L, c);
  }
}

// ---------- utilidades ----------
function solveBez(p1x, p1y, p2x, p2y) {                 // amostra y para dado x (0..1)
  const A = (a, b) => 1 - 3 * b + 3 * a, B = (a, b) => 3 * b - 6 * a, C = a => 3 * a;
  const bx = t => ((A(p1x, p2x) * t + B(p1x, p2x)) * t + C(p1x)) * t;
  const by = t => ((A(p1y, p2y) * t + B(p1y, p2y)) * t + C(p1y)) * t;
  return x => { let t = x; for (let i = 0; i < 6; i++) { const e = bx(t) - x; const d = (3 * A(p1x, p2x) * t + 2 * B(p1x, p2x)) * t + C(p1x) || 1e-6; t -= e / d; } return by(Math.max(0, Math.min(1, t))); };
}
const EASE_OUT = solveBez(.23, 1, .32, 1), EASE_INOUT = solveBez(.77, 0, .175, 1), EASE_DRAWER = solveBez(.32, .72, 0, 1);
const clamp01 = v => v < 0 ? 0 : v > 1 ? 1 : v;
const nivel = s => s >= -55 ? 4 : s >= -67 ? 3 : s >= -78 ? 2 : s >= -86 ? 1 : 0;
const cloneIm = im => new ImageData(new Uint8ClampedArray(im.data), 240, 320);
function rainha(t, pal, ms, dim) {                      // chuva de código discreta
  if (!OPC.chuva) return;
  const G = 'ABCDEF0123456789$#%&XYZ', cor = junta(pal.bg, dim, 0.5);
  for (let c = 0; c < 10; c++) {
    const x = 6 + c * 24, spd = 0.012 + (c % 4) * 0.004, base = ((ms * spd + c * 53) % 360);
    for (let k = 0; k < 4; k++) { const y = ((base - k * 22) % 360 + 360) % 360 - 14;
      if (y > 118 && y < 300) t.escreve('L', G[(c * 7 + k + ((ms / 140) | 0)) % G.length], x, y, k === 0 ? dim : cor); }
  }
}

// ---------- paletas base (tom escuro mantido) ----------
const COMUM = { tx: '#F2EFE6', mu: '#9AA1AD', apag: '#4A505C', ok: '#5CF2A0' };
const MOD = [['wifi', 'Wi-Fi', 'wifi'], ['nfc', 'NFC', 'nfc'], ['ir', 'IR', 'ir'], ['ajustes', 'Ajustes', 'ajustes']];
const TITULO = { wifi: 'Wi-Fi', nfc: 'NFC', ir: 'Infravermelho', ajustes: 'Ajustes' };

// humor/eye: tom osso+vermelho é a identidade; M3 tinge de verde. set/restore.
function tingeOlho(p) { const o = { ...OLHO_PAL }; if (p) Object.assign(OLHO_PAL, p); return o; }
function restauraOlho(o) { Object.assign(OLHO_PAL, o); }

// =====================================================================
// MODELO 1 — TERMINAL : evolução do atual. Uma cor por função, cantos
// cortados, hairlines, olho no canto, chuva de código. Transição: fade+subida.
// =====================================================================
const M1 = {
  nome: 'Terminal', tag: 'uma cor por função', trans: 'fade',
  pal: { bg: '#07080B', card: '#14171D', linha: '#232832', ...COMUM },
  acCor: { wifi: '#38D6FF', nfc: '#B58CFF', ir: '#FF9A3D', ajustes: '#5CF2A0' },
  acc(k) { return this.acCor[k] || '#5CF2A0'; },
  render(d, t, n, ms, dd) {
    const p = this.pal; t.limpa(p.bg);
    if (n === 'inicio') rainha(t, p, ms, '#1b2733');
    n === 'inicio' ? this.inicio(d, t, ms, dd) : this.modulo(d, t, n, ms, dd);
  },
  cab(d, t, n) {                                        // cabeçalho hairline + voltar
    const p = this.pal, ac = this.acc(n), ap = d.botao('voltar', 0, 0, 44, 40);
    if (ap) t.bloco(0, 0, 44, 40, junta(p.bg, ac, .22));
    t.icone('volta', 16, 16, 1.4, ap ? ac : p.mu);
    t.escreve('T', TITULO[n], 50, 11, p.tx);
    t.icone(n, 214, 12, 1, ac);
    t.bloco(12, 40, 216, 1, p.linha);
  },
  inicio(d, t, ms, dd) {
    const p = this.pal;
    t.escreve('T', 'CYBERDECK', 14, 12, p.tx); t.escreve('P', 'v0.9.3', 162, 17, p.mu);
    t.bloco(14, 35, 212, 1, p.linha);
    const o = tingeOlho(); olho(t, 88, 44, 1, 'normal', ms, 2, 1); restauraOlho(o);
    t.centro('P', 'tela de testes · uso autorizado', 120, 112, p.mu);
    MOD.forEach(([id, lab, ic], i) => {
      const y = 134 + i * 42, ac = this.acc(id), ap = d.botao(id, 14, y, 212, 36);
      const ent = clamp01((dd - i * 55) / 220), ey = EASE_OUT(ent);               // stagger de entrada
      const yy = y + (1 - ey) * 10;
      t.chapa(14, yy, 212, 36, ap ? ac : p.card, ap ? ac : p.linha, 8);
      t.icone(ic, 24, yy + 10, 1, ap ? p.bg : ac);
      t.escreve('G', lab, 48, yy + 11, ap ? p.bg : p.tx);
      t.bloco(210, yy + 14, 6, 6, ap ? p.bg : ac);
      if (ent < 1) t.bloco(14, yy, 212, 36, [7, 8, 11]);                           // máscara de fade sobe
    });
  },
  modulo(d, t, n, ms, dd) {
    const p = this.pal, ac = this.acc(n); this.cab(d, t, n);
    const corpo = () => { };
    if (n === 'wifi') this.wifi(d, t, ms, dd, ac);
    else if (n === 'nfc') this.nfc(d, t, ms, ac);
    else if (n === 'ir') this.ir(d, t, ms, ac);
    else this.ajustes(d, t, dd, ac);
  },
  wifi(d, t, ms, dd, ac) {
    const p = this.pal, prog = clamp01((ms - d.scanIni) / 2200);
    const ap = d.botao('atualiza', 188, 48, 40, 26); t.chapa(188, 48, 40, 26, ap ? ac : p.card, p.linha, 5); t.icone('atualiza', 202, 56, 1.4, ap ? p.bg : ac);
    if (prog < 1) {
      t.escreve('G', 'procurando redes', 14, 54, p.tx);
      const w = 168 * EASE_OUT(prog); t.bloco(14, 76, 168, 3, p.linha); t.bloco(14, 76, w, 3, ac);
      t.escreve('P', (prog * 27 | 0) + ' encontradas', 14, 86, p.mu); return;
    }
    const redes = REDES.filter(r => !d.soAbertas || !r[2]);
    t.escreve('P', redes.length + ' redes', 14, 52, p.mu);
    const fap = d.botao('filtro', 128, 48, 54, 24); t.chapa(128, 48, 54, 24, d.soAbertas ? ac : p.card, p.linha, 5);
    t.escreve('P', 'abertas', 138, 54, d.soAbertas ? p.bg : p.mu);
    redes.forEach(([nome, sinal, fechada], i) => {
      const y = 80 + i * 32, sel = d.sel === i, apr = d.botao('rede' + i, 12, y, 216, 30);
      const ent = clamp01((dd - i * 45) / 200), ey = EASE_OUT(ent), yy = y + (1 - ey) * 8;
      if (apr || sel) t.chapa(12, yy, 216, 30, junta(p.bg, ac, apr ? .22 : .10), 0, 6);
      t.escreve('G', nome, 16, yy + 6, sel ? ac : p.tx, 150);
      if (fechada) t.sprite(ICONES.cadeado, 170, yy + 9, 1.4, p.mu);
      const nb = nivel(sinal);
      for (let b = 0; b < 4; b++) t.bloco(196 + b * 7, yy + 20 - b * 4, 5, 4 + b * 4, b < nb ? ac : p.apag);
      if (ent < 1) t.bloco(12, yy, 216, 30, [7, 8, 11]);
    });
  },
  nfc(d, t, ms, ac) {
    const p = this.pal;
    const o = tingeOlho(); olho(t, 88, 58, 1, 'busca', ms, 2, 1); restauraOlho(o);
    t.centro('G', 'Aproxime um cartão', 120, 120, p.tx);
    const r = 26 + 6 * Math.sin(ms / 400), ox = 120, oy = 170;                   // anel pulsante
    for (let a = 0; a < 360; a += 6) { const rr = r + (a / 360) * 8; t.px(ox + Math.cos(a * Math.PI / 180) * rr, oy + Math.sin(a * Math.PI / 180) * rr, rgb(ac), 180); }
    t.icone('nfc', ox - 8, oy - 8, 1, ac);
    t.chapa(14, 214, 212, 30, p.card, p.linha, 8);
    t.escreve('P', 'cartões guardados', 24, 222, p.mu); t.dir('G', '6 / 6', 214, 221, ac);
    const ab = d.botao('clona', 14, 252, 212, 34); t.chapa(14, 252, 212, 34, ab ? ac : p.card, ab ? ac : p.linha, 8);
    t.centro('G', 'Clonar cartão', 120, 262, ab ? p.bg : p.apag);
  },
  ir(d, t, ms, ac) {
    const p = this.pal, ox = 120, oy = 112;
    for (let k = 0; k < 3; k++) { const ph = ((ms / 700 + k / 3) % 1), rr = 10 + ph * 46;
      for (let a = -40; a <= 40; a += 4) t.px(ox + Math.cos(a * Math.PI / 180) * rr, oy - 20 + Math.sin(a * Math.PI / 180) * rr, rgb(ac), (1 - ph) * 200); }
    t.icone('ir', ox - 8, oy + 6, 1, ac);
    t.centro('G', 'Aguardando sinal IR', 120, 150, p.tx);
    t.chapa(14, 180, 212, 46, p.card, p.linha, 8);
    t.escreve('P', 'último capturado', 24, 188, p.mu);
    t.escreve('G', 'NEC · 0x20DF10EF', 24, 202, ac);
    const b1 = d.botao('capturar', 14, 238, 103, 34), b2 = d.botao('reenviar', 123, 238, 103, 34);
    t.chapa(14, 238, 103, 34, b1 ? ac : p.card, b1 ? ac : p.linha, 8); t.centro('G', 'Capturar', 65, 248, b1 ? p.bg : p.tx);
    t.chapa(123, 238, 103, 34, b2 ? ac : p.card, b2 ? ac : p.linha, 8); t.centro('G', 'Reenviar', 174, 248, b2 ? p.bg : p.tx);
  },
  ajustes(d, t, dd, ac) {
    const p = this.pal;
    d.cfg.forEach((o, i) => {
      const y = 52 + i * 38, ap = d.botao('cfg' + i, 12, y, 216, 32);
      const ent = clamp01((dd - i * 45) / 200), yy = y + (1 - EASE_OUT(ent)) * 8;
      if (ap) t.chapa(12, yy, 216, 32, junta(p.bg, ac, .12), 0, 6);
      t.escreve('G', o.lab, 18, yy + 8, p.tx);
      if (o.t === 'sw') { const on = o.v; t.chapa(188, yy + 7, 34, 18, on ? ac : p.apag, 0, 4); t.bloco(on ? 206 : 190, yy + 9, 14, 14, p.bg); }
      else t.dir('P', o.v, 222, yy + 9, ac);
      if (ent < 1) t.bloco(12, yy, 216, 32, [7, 8, 11]);
    });
  },
};

// =====================================================================
// MODELO 2 — VAULT : brutalista, um vermelho só sobre osso/grafite.
// Tipografia grande, blocos duros 2px, índice 01/02. Olho grande vigia.
// Transição: push/pop horizontal (ease-drawer).
// =====================================================================
const M2 = {
  nome: 'Vault', tag: 'um vermelho só', trans: 'slide',
  pal: { bg: '#0A0A0C', card: '#17171B', linha: '#34353C', tx: '#ECE7DB', mu: '#86827A', apag: '#3A3B42', ac: '#FF3B30', ok: '#FF3B30' },
  acc() { return this.pal.ac; },
  render(d, t, n, ms, dd) { const p = this.pal; t.limpa(p.bg); n === 'inicio' ? this.inicio(d, t, ms, dd) : this.modulo(d, t, n, ms, dd); },
  cab(d, t, n) {
    const p = this.pal, ap = d.botao('voltar', 0, 0, 240, 52);
    t.bloco(0, 0, 240, 52, ap ? p.ac : p.bg); t.bloco(0, 52, 240, 2, ap ? p.ac : p.tx);
    t.icone('volta', 16, 22, 1.6, ap ? p.bg : p.ac);
    t.escreve('T', TITULO[n].toUpperCase(), 44, 17, ap ? p.bg : p.tx);
  },
  inicio(d, t, ms, dd) {
    const p = this.pal;
    t.escreve('D', 'VAULT', 14, 10, p.tx); t.bloco(14, 42, 212, 2, p.tx);
    t.dir('N', 'CYBERDECK 0.9.3', 226, 16, p.mu);
    const o = tingeOlho({ r: p.ac, o: p.tx, d: '#6b675c' }); olho(t, 56, 50, 1, 'normal', ms, 1, 1); restauraOlho(o);
    MOD.forEach(([id, lab, ic], i) => {
      const y = 128 + i * 44, ap = d.botao(id, 14, y, 212, 38);
      const ent = clamp01((dd - i * 50) / 200), ex = EASE_DRAWER(ent), xx = 14 + (1 - ex) * 26;
      if (ex < 1) { } // entrada por deslize+fade via máscara
      t.bloco(xx, y, 212, 38, ap ? p.ac : p.card); t.ret(xx, y, 212, 38, ap ? p.ac : p.linha, 2);
      t.escreve('T', String(i + 1).padStart(2, '0'), xx + 10, y + 11, ap ? p.bg : p.ac);
      t.bloco(xx + 36, y + 7, 2, 24, ap ? p.bg : p.linha);
      t.icone(ic, xx + 48, y + 11, 1, ap ? p.bg : p.tx);
      t.escreve('T', lab, xx + 74, y + 10, ap ? p.bg : p.tx);
      if (ent < 1) { t.bloco(14, y, Math.round((1 - ex) * 26) + 2, 38, p.bg); t.bloco(xx + 210, y, 14, 38, p.bg); }
    });
  },
  modulo(d, t, n, ms, dd) {
    const p = this.pal; this.cab(d, t, n);
    if (n === 'wifi') this.wifi(d, t, ms, dd);
    else if (n === 'nfc') this.nfc(d, t, ms);
    else if (n === 'ir') this.ir(d, t, ms);
    else this.ajustes(d, t, dd);
  },
  wifi(d, t, ms, dd) {
    const p = this.pal, prog = clamp01((ms - d.scanIni) / 2200);
    if (prog < 1) {
      t.escreve('D', (prog * 27 | 0).toString().padStart(2, '0'), 14, 70, p.ac);
      t.escreve('T', 'REDES', 70, 80, p.tx); t.escreve('N', 'VARRENDO…', 70, 100, p.mu);
      t.bloco(14, 128, 212, 4, p.linha); t.bloco(14, 128, 212 * EASE_OUT(prog), 4, p.ac); return;
    }
    const redes = REDES.filter(r => !d.soAbertas || !r[2]);
    t.escreve('D', redes.length.toString().padStart(2, '0'), 14, 60, p.ac); t.escreve('N', 'REDES', 56, 72, p.mu);
    const fap = d.botao('filtro', 150, 62, 76, 22); t.bloco(150, 62, 76, 22, d.soAbertas ? p.ac : p.bg); t.ret(150, 62, 76, 22, p.linha, 1);
    t.escreve('N', 'ABERTAS', 162, 68, d.soAbertas ? p.bg : p.mu);
    redes.forEach(([nome, sinal, fechada], i) => {
      const y = 94 + i * 34, ap = d.botao('rede' + i, 14, y, 212, 30), sel = d.sel === i;
      const ent = clamp01((dd - i * 48) / 200), ex = EASE_DRAWER(ent), xx = 14 + (1 - ex) * 22;
      t.bloco(xx, y, 212, 30, (ap || sel) ? p.ac : p.card); t.bloco(xx, y, 3, 30, (ap || sel) ? p.tx : p.ac);
      t.escreve('T', nome, xx + 12, y + 7, (ap || sel) ? p.bg : p.tx, 150);
      if (fechada) t.sprite(ICONES.cadeado, xx + 168, y + 10, 1.4, (ap || sel) ? p.bg : p.mu);
      const nb = nivel(sinal); for (let b = 0; b < 4; b++) t.bloco(xx + 190 + b * 6, y + 20 - b * 4, 4, 4 + b * 4, b < nb ? ((ap || sel) ? p.bg : p.ac) : p.apag);
      if (ent < 1) { t.bloco(14, y, Math.round((1 - ex) * 22), 30, p.bg); t.bloco(xx + 210, y, 14, 30, p.bg); }
    });
  },
  nfc(d, t, ms) {
    const p = this.pal;
    const o = tingeOlho({ r: p.ac, o: p.tx, d: '#6b675c' }); olho(t, 56, 66, 1, 'busca', ms, 1, 1); restauraOlho(o);
    t.centro('T', 'APROXIME O CARTÃO', 120, 150, p.tx);
    const w = 150 + 30 * Math.sin(ms / 450); t.bloco(120 - w / 2, 176, w, 3, p.ac);
    t.bloco(14, 200, 212, 2, p.linha);
    t.escreve('N', 'GUARDADOS', 16, 210, p.mu); t.dir('D', '06', 226, 204, p.ac);
    const ab = d.botao('clona', 14, 250, 212, 40); t.bloco(14, 250, 212, 40, ab ? p.ac : p.card); t.ret(14, 250, 212, 40, p.ac, 2);
    t.centro('T', 'CLONAR', 120, 260, ab ? p.bg : p.ac);
  },
  ir(d, t, ms) {
    const p = this.pal, ox = 120, oy = 120;
    for (let k = 0; k < 3; k++) { const ph = ((ms / 650 + k / 3) % 1); t.ret(ox - 10 - ph * 50, oy - 10 - ph * 50, 20 + ph * 100, 20 + ph * 100, junta(p.bg, p.ac, (1 - ph)), 2); }
    t.icone('ir', ox - 8, oy - 8, 1, p.ac);
    t.centro('T', 'AGUARDANDO IR', 120, 168, p.tx);
    t.bloco(14, 198, 212, 2, p.linha); t.escreve('N', 'ÚLTIMO', 16, 206, p.mu); t.escreve('T', '0x20DF10EF', 16, 220, p.ac);
    const b1 = d.botao('capturar', 14, 256, 103, 38), b2 = d.botao('reenviar', 123, 256, 103, 38);
    t.bloco(14, 256, 103, 38, b1 ? p.ac : p.card); t.ret(14, 256, 103, 38, p.linha, 2); t.centro('G', 'CAPTURAR', 65, 268, b1 ? p.bg : p.tx);
    t.bloco(123, 256, 103, 38, b2 ? p.ac : p.card); t.ret(123, 256, 103, 38, p.linha, 2); t.centro('G', 'REENVIAR', 174, 268, b2 ? p.bg : p.tx);
  },
  ajustes(d, t, dd) {
    const p = this.pal;
    d.cfg.forEach((o, i) => {
      const y = 64 + i * 40, ap = d.botao('cfg' + i, 14, y, 212, 34);
      const ex = EASE_DRAWER(clamp01((dd - i * 48) / 200)), xx = 14 + (1 - ex) * 22;
      t.bloco(xx, y, 212, 34, ap ? p.ac : p.card); t.bloco(xx, y, 3, 34, p.ac);
      t.escreve('G', o.lab.toUpperCase(), xx + 12, y + 9, ap ? p.bg : p.tx);
      if (o.t === 'sw') { t.ret(xx + 176, y + 9, 24, 16, o.v ? p.ac : p.apag, 2); if (o.v) t.bloco(xx + 180, y + 13, 16, 8, p.ac); }
      else t.dir('N', o.v.toUpperCase(), xx + 202, y + 12, p.ac);
      if (dd < 999 && ex < 1) { t.bloco(14, y, Math.round((1 - ex) * 22), 34, p.bg); t.bloco(xx + 210, y, 14, 34, p.bg); }
    });
  },
};

// =====================================================================
// MODELO 3 — HUD : grade/estética aeroespacial, verde ácido. Colchetes de
// canto, micro-rótulos, Início em grade 2x2. Transição: clip-wipe (ease-in-out).
// =====================================================================
const M3 = {
  nome: 'HUD', tag: 'verde ácido', trans: 'clip',
  pal: { bg: '#06090A', card: '#0D1512', linha: '#1E3A2A', tx: '#D7F0DD', mu: '#6E8A76', apag: '#2A3B30', ac: '#A6F23C', ac2: '#39D98A', ok: '#39D98A' },
  acc() { return this.pal.ac; },
  grade(t) { const p = this.pal; for (let x = 0; x < 240; x += 20) t.bloco(x, 0, 1, 320, junta(p.bg, p.linha, .5)); for (let y = 0; y < 320; y += 20) t.bloco(0, y, 240, 1, junta(p.bg, p.linha, .5)); },
  render(d, t, n, ms, dd) { const p = this.pal; t.limpa(p.bg); if (OPC.chuva) this.grade(t); n === 'inicio' ? this.inicio(d, t, ms, dd) : this.modulo(d, t, n, ms, dd); },
  cab(d, t, n) {
    const p = this.pal, ap = d.botao('voltar', 8, 8, 40, 32);
    t.cantos(8, 8, 40, 32, ap ? p.ac : p.mu, 6); t.icone('volta', 20, 16, 1.4, ap ? p.ac : p.mu);
    t.escreve('T', TITULO[n], 58, 12, p.tx); t.escreve('N', '// ' + n.toUpperCase(), 58, 30, p.ac2);
    t.bloco(8, 46, 224, 1, p.linha);
  },
  inicio(d, t, ms, dd) {
    const p = this.pal;
    t.escreve('N', '[ SYS ]', 10, 10, p.ac2); t.escreve('T', 'CYBERDECK', 10, 20, p.tx); t.dir('N', 'v0.9.3 · OK', 230, 14, p.ac);
    t.bloco(10, 44, 220, 1, p.linha);
    const o = tingeOlho({ r: p.ac, o: p.tx, d: p.mu, g: p.linha }); olho(t, 88, 50, 1, 'normal', ms, 2, 1); restauraOlho(o);
    t.cantos(86, 50, 68, 36, p.ac2, 6);
    MOD.forEach(([id, lab, ic], i) => {
      const cx = 14 + (i % 2) * 110, cy = 108 + ((i / 2) | 0) * 98, ap = d.botao(id, cx, cy, 102, 88);
      const ent = clamp01((dd - i * 55) / 240), ey = EASE_INOUT(ent);
      t.bloco(cx, cy, 102, 88, ap ? junta(p.bg, p.ac, .14) : p.card); t.cantos(cx, cy, 102, 88, ap ? p.ac : p.linha, 9);
      t.icone(ic, cx + 43, cy + 24, 1, ap ? p.ac : p.ac2);
      t.escreve('G', lab, cx + 10, cy + 62, p.tx, 86); t.escreve('N', '0' + (i + 1), cx + 10, cy + 10, p.mu);
      if (ey < 1) t.bloco(cx, cy + 88 * ey, 102, 88 * (1 - ey) + 1, p.bg);          // revela de cima
    });
  },
  modulo(d, t, n, ms, dd) {
    const p = this.pal; this.cab(d, t, n);
    if (n === 'wifi') this.wifi(d, t, ms, dd);
    else if (n === 'nfc') this.nfc(d, t, ms);
    else if (n === 'ir') this.ir(d, t, ms);
    else this.ajustes(d, t, dd);
  },
  wifi(d, t, ms, dd) {
    const p = this.pal, prog = clamp01((ms - d.scanIni) / 2200);
    const ap = d.botao('atualiza', 196, 54, 34, 26); t.cantos(196, 54, 34, 26, ap ? p.ac : p.linha, 6); t.icone('atualiza', 208, 60, 1.4, ap ? p.ac : p.ac2);
    if (prog < 1) {
      t.escreve('N', 'SCAN', 10, 58, p.ac2); t.escreve('T', 'varrendo 2.4GHz', 10, 72, p.tx);
      for (let i = 0; i < 27; i++) { const on = i < prog * 27; t.bloco(10 + i * 8, 100, 6, 12, on ? p.ac : p.apag); } return;
    }
    const redes = REDES.filter(r => !d.soAbertas || !r[2]);
    t.escreve('N', 'FOUND', 10, 56, p.ac2); t.escreve('T', redes.length + ' redes', 10, 68, p.tx);
    const fap = d.botao('filtro', 130, 56, 58, 20); t.cantos(130, 56, 58, 20, d.soAbertas ? p.ac : p.linha, 5); t.escreve('N', 'ABERTAS', 138, 60, d.soAbertas ? p.ac : p.mu);
    redes.forEach(([nome, sinal, fechada], i) => {
      const y = 94 + i * 31, ap = d.botao('rede' + i, 8, y, 224, 28), sel = d.sel === i;
      const ent = clamp01((dd - i * 42) / 220), ey = EASE_INOUT(ent);
      t.bloco(8, y, 224, 28, (ap || sel) ? junta(p.bg, p.ac, .12) : p.card); t.cantos(8, y, 224, 28, (ap || sel) ? p.ac : p.linha, 6);
      t.escreve('G', nome, 16, y + 7, (ap || sel) ? p.ac : p.tx, 150);
      if (fechada) t.sprite(ICONES.cadeado, 172, y + 9, 1.3, p.mu);
      const nb = nivel(sinal); for (let b = 0; b < 4; b++) t.bloco(198 + b * 7, y + 19 - b * 4, 5, 4 + b * 4, b < nb ? p.ac : p.apag);
      if (ey < 1) t.bloco(8, y, 224 * ey, 28, p.bg);                               // wipe lateral
    });
  },
  nfc(d, t, ms) {
    const p = this.pal, ox = 120, oy = 150;
    const o = tingeOlho({ r: p.ac, o: p.tx, d: p.mu, g: p.linha }); olho(t, 88, 60, 1, 'busca', ms, 2, 1); restauraOlho(o);
    t.cantos(84, 58, 72, 40, p.ac2, 7);
    t.centro('T', 'alvo: cartão', 120, 112, p.tx);
    for (let k = 0; k < 2; k++) { const ph = ((ms / 800 + k / 2) % 1); t.cantos(ox - 18 - ph * 40, oy - 18 - ph * 40, 36 + ph * 80, 36 + ph * 80, junta(p.bg, p.ac, (1 - ph) * .9), 9); }
    t.icone('nfc', ox - 8, oy - 8, 1, p.ac);
    t.bloco(8, 224, 224, 1, p.linha);
    t.escreve('N', 'STORE', 14, 232, p.ac2); t.dir('T', '06/06', 226, 228, p.ac);
    const ab = d.botao('clona', 14, 262, 212, 34); t.bloco(14, 262, 212, 34, ab ? junta(p.bg, p.ac, .2) : p.card); t.cantos(14, 262, 212, 34, p.ac, 9);
    t.centro('G', '> CLONAR', 120, 272, p.ac);
  },
  ir(d, t, ms) {
    const p = this.pal, ox = 120, oy = 112;
    for (let k = 0; k < 4; k++) { const ph = ((ms / 600 + k / 4) % 1); for (let a = -45; a <= 45; a += 3) t.px(ox + Math.cos(a * Math.PI / 180) * (8 + ph * 48), oy - 16 + Math.sin(a * Math.PI / 180) * (8 + ph * 48), rgb(p.ac), (1 - ph) * 210); }
    t.icone('ir', ox - 8, oy + 2, 1, p.ac);
    t.centro('T', 'escutando IR', 120, 150, p.tx);
    t.bloco(14, 178, 212, 44, p.card); t.cantos(14, 178, 212, 44, p.linha, 9);
    t.escreve('N', 'LAST // NEC', 24, 186, p.ac2); t.escreve('T', '0x20DF10EF', 24, 200, p.ac);
    const b1 = d.botao('capturar', 14, 236, 103, 34), b2 = d.botao('reenviar', 123, 236, 103, 34);
    t.bloco(14, 236, 103, 34, b1 ? junta(p.bg, p.ac, .2) : p.card); t.cantos(14, 236, 103, 34, p.ac, 8); t.centro('G', 'CAPTURAR', 65, 246, p.ac);
    t.bloco(123, 236, 103, 34, b2 ? junta(p.bg, p.ac, .2) : p.card); t.cantos(123, 236, 103, 34, p.linha, 8); t.centro('G', 'REENVIAR', 174, 246, p.tx);
  },
  ajustes(d, t, dd) {
    const p = this.pal;
    d.cfg.forEach((o, i) => {
      const y = 56 + i * 38, ap = d.botao('cfg' + i, 8, y, 224, 32), ey = EASE_INOUT(clamp01((dd - i * 42) / 220));
      t.bloco(8, y, 224, 32, ap ? junta(p.bg, p.ac, .12) : p.card); t.cantos(8, y, 224, 32, ap ? p.ac : p.linha, 6);
      t.escreve('G', o.lab, 16, y + 8, p.tx);
      if (o.t === 'sw') { t.cantos(192, y + 8, 30, 16, o.v ? p.ac : p.apag, 5); t.bloco(o.v ? 208 : 194, y + 11, 12, 10, o.v ? p.ac : p.mu); }
      else t.dir('N', o.v.toUpperCase(), 224, y + 12, p.ac);
      if (ey < 1) t.bloco(8, y, 224 * ey, 32, p.bg);
    });
  },
};

// ---------- controlador: navegação, toque com commit, transições ----------
const TELAS = new Set(['inicio', 'rede', 'scan', 'evilap', 'portal', 'bt', 'deauth', 'nfc', 'ir', 'ajustes', 'wifi']);
class Deck {
  constructor(sk) {
    this.sk = sk; this.t = new Tela(); this.saida = new ImageData(240, 320);
    this.reinicia();
  }
  reinicia() {
    this.tela = 'inicio'; this.pilha = ['inicio']; this.ini = -9999; this.listaIni = -9999; this.ms = 0;
    this.b = []; this.press = null; this.pressDown = false; this.acao = null; this.acaoMs = 0;
    this.from = null; this.transIni = -9999; this.dir = 1;
    this.scanIni = 0; this.sel = -1; this.soAbertas = false;
    this.pag = 0; this.redeEscolhida = 0; this.apAtivo = false; this.clientes = 0; this.apAnim = -9999;
    this.ultimoEvento = 'nenhum'; this.deauth = false; this.deauthDisp = false; this.deauthIni = -9999;
    this.canalAp = 1; this.temaPortal = 0; this.ssidAp = 'CyberDeck_Lab'; this.btEscolhido = 0;
    this.nfcSel = 0; this.nfcIni = 0; this.nfcRes = null; this.ptr = null;
    this.cfg = [{ lab: 'Movimento', t: 'sw', v: true }, { lab: 'Chuva de código', t: 'sw', v: true },
      { lab: 'Brilho', t: 'v', v: 'alto' }, { lab: 'Calibrar toque', t: 'v', v: '>' },
      { lab: 'Reiniciar', t: 'v', v: '>' }, { lab: 'Versão', t: 'v', v: '0.9.3' }];
  }
  botao(id, x, y, w, h) { this.b.push([id, x, y, w, h]); return this.press === id; }
  em(x, y) { const b = this.b.find(([, bx, by, w, h]) => x >= bx && x < bx + w && y >= by && y < by + h); return b ? b[0] : null; }
  vai(n) {
    this.from = cloneIm(this.t.im); this.dir = 1; this.pilha.push(n); this.tela = n;
    this.ini = this.ms; this.listaIni = this.ms; this.transIni = this.ms;
    this.sel = -1; this.pag = 0; if (n === 'wifi' || n === 'scan') this.scanIni = this.ms;
  }
  troca(n) { this.tela = n; this.ini = this.ms; this.listaIni = this.ms; this.from = null; this.sel = -1; this.pag = 0; }
  voltar() {
    if (this.pilha.length <= 1) return;
    this.from = cloneIm(this.t.im); this.dir = -1; this.pilha.pop(); this.tela = this.pilha[this.pilha.length - 1];
    this.ini = this.ms; this.listaIni = this.ms; this.transIni = this.ms; this.sel = -1;
  }
  exec(id, espelho = false) {
    if (this.sk.acao && this.sk.acao(this, id)) { if (!espelho && this.onExec) this.onExec(id); return; }  // skin controla a navegação
    if (id === 'voltar') this.voltar();
    else if (TELAS.has(id)) this.vai(id);
    else if (id === 'atualiza') { this.scanIni = this.ms; this.listaIni = this.ms; }
    else if (id === 'filtro') { this.soAbertas = !this.soAbertas; this.listaIni = this.ms; }
    else if (id.startsWith('rede')) this.sel = +id.slice(4);
    else if (id.startsWith('cfg')) { const o = this.cfg[+id.slice(3)]; if (o.t === 'sw') { o.v = !o.v; if (o.lab === 'Chuva de código') OPC.chuva = o.v; if (o.lab === 'Movimento') OPC.reduzido = !o.v; } else if (o.lab === 'Reiniciar') this.vai('inicio'); }
    if (!espelho && this.onExec) this.onExec(id);
  }
  tap(x, y) { this.ptr = [x, y]; const id = this.em(x, y); if (id) { this.press = id; this.pressDown = true; } }
  mover(x, y) { this.ptr = [x, y]; if (this.pressDown && this.em(x, y) !== this.press) { this.press = null; this.pressDown = false; } }
  up() { if (this.pressDown && this.press) { this.acao = this.press; this.acaoMs = this.ms + (OPC.reduzido ? 30 : 90); } this.pressDown = false; }
  cancela() { this.press = null; this.pressDown = false; this.acao = null; }
  desenha(ms) {
    this.ms = ms;
    if (this.acao && ms >= this.acaoMs) { const a = this.acao; this.acao = null; this.press = null; this.exec(a); }
    this.b = [];
    const dd = ms - this.listaIni;
    this.sk.render(this, this.t, this.tela, ms, dd);
    let im = this.t.im;
    if (this.from) {
      const dur = OPC.reduzido ? 120 : (this.sk.dur || 210), p = clamp01((ms - this.transIni) / dur);
      if (p >= 1) this.from = null; else im = this.compor(this.from, this.t.im, p);
    }
    if (this.sk.pos) this.sk.pos(this, im, ms);              // pós-processo opcional da skin (ex.: CRT)
    return im;
  }
  compor(A, B, p) {
    if (this.sk.compor) return this.sk.compor(this, A, B, p); // transição própria da skin (ex.: íris)
    const o = this.saida.data, a = A.data, b = B.data, modo = OPC.reduzido ? 'fade' : this.sk.trans;
    const ez = modo === 'clip' ? EASE_INOUT(p) : modo === 'slide' ? EASE_DRAWER(p) : EASE_OUT(p);
    if (modo === 'fade') {
      const rise = Math.round((1 - ez) * 10) * 240;
      for (let i = 0; i < 320 * 240; i++) { const s = i * 4, bs = s - rise * 4;
        const bv = bs >= 0 ? b : a, bi = bs >= 0 ? bs : s;
        for (let k = 0; k < 3; k++) o[s + k] = a[s + k] + (bv[bi + k] - a[s + k]) * ez; o[s + 3] = 255; }
    } else if (modo === 'slide') {
      const offB = Math.round(this.dir * (1 - ez) * 240), offA = Math.round(-this.dir * ez * 240);
      for (let y = 0; y < 320; y++) for (let x = 0; x < 240; x++) {
        const s = (y * 240 + x) * 4, bx = x - offB, ax = x - offA; let src = null, si = 0;
        if (bx >= 0 && bx < 240) { src = b; si = (y * 240 + bx) * 4; } else if (ax >= 0 && ax < 240) { src = a; si = (y * 240 + ax) * 4; }
        if (src) { o[s] = src[si]; o[s + 1] = src[si + 1]; o[s + 2] = src[si + 2]; } else { o[s] = 6; o[s + 1] = 8; o[s + 2] = 11; } o[s + 3] = 255;
      }
    } else { // clip wipe (respeita direção)
      const front = Math.round(ez * 320), topo = this.dir > 0;
      for (let y = 0; y < 320; y++) { const usaB = topo ? y < front : y > 320 - front; const src = usaB ? b : a;
        for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4; o[s] = src[s]; o[s + 1] = src[s + 1]; o[s + 2] = src[s + 2]; o[s + 3] = 255; }
        const fy = topo ? front : 320 - front; if (Math.abs(y - fy) < 2) for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4; const c = rgb(this.sk.pal.ac); o[s] = c[0]; o[s + 1] = c[1]; o[s + 2] = c[2]; } }
    }
    return this.saida;
  }
}
window.MODELOS = [M1, M2, M3];
window.Deck = Deck;
