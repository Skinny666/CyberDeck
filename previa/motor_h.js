// Motor PAISAGEM 320x240 para o modelo Painel (base: redesign_app.js, adaptado p/ landscape).
// Fornece Tela, Deck, EASE_*, clamp01, nivel, cloneIm, OPC. rgb/junta/ICONES vêm do REUSO (desenho.js).
window.OPC = window.OPC || { chuva: false, reduzido: false };
const WID = 320, HEI = 240;

class Tela {
  constructor() { this.im = new ImageData(WID, HEI); }
  limpa(c) { c = rgb(c); const d = this.im.data; for (let i = 0; i < d.length; i += 4) { d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255; } }
  px(x, y, c, a = 255) { x = Math.round(x); y = Math.round(y); if (x < 0 || y < 0 || x >= WID || y >= HEI || !a) return; const i = (y * WID + x) * 4, d = this.im.data; for (let k = 0; k < 3; k++) d[i + k] = d[i + k] + (c[k] - d[i + k]) * a / 255; d[i + 3] = 255; }
  bloco(x, y, w, h, c) { c = typeof c === 'string' ? rgb(c) : c; x = Math.round(x); y = Math.round(y); w = Math.round(w); h = Math.round(h); for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) this.px(i, j, c); }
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
  cantos(x, y, w, h, c, L = 7, g = 1) { this.bloco(x, y, L, g, c); this.bloco(x, y, g, L, c); this.bloco(x + w - L, y, L, g, c); this.bloco(x + w - g, y, g, L, c); this.bloco(x, y + h - g, L, g, c); this.bloco(x, y + h - L, g, L, c); this.bloco(x + w - L, y + h - g, L, g, c); this.bloco(x + w - g, y + h - L, g, L, c); }
}

function solveBez(p1x, p1y, p2x, p2y) {
  const A = (a, b) => 1 - 3 * b + 3 * a, B = (a, b) => 3 * b - 6 * a, C = a => 3 * a;
  const bx = t => ((A(p1x, p2x) * t + B(p1x, p2x)) * t + C(p1x)) * t;
  const by = t => ((A(p1y, p2y) * t + B(p1y, p2y)) * t + C(p1y)) * t;
  return x => { let t = x; for (let i = 0; i < 6; i++) { const e = bx(t) - x; const d = (3 * A(p1x, p2x) * t + 2 * B(p1x, p2x)) * t + C(p1x) || 1e-6; t -= e / d; } return by(Math.max(0, Math.min(1, t))); };
}
const EASE_OUT = solveBez(.23, 1, .32, 1), EASE_INOUT = solveBez(.77, 0, .175, 1), EASE_DRAWER = solveBez(.32, .72, 0, 1);
const clamp01 = v => v < 0 ? 0 : v > 1 ? 1 : v;
const nivel = s => s >= -55 ? 4 : s >= -67 ? 3 : s >= -78 ? 2 : s >= -86 ? 1 : 0;
const cloneIm = im => new ImageData(new Uint8ClampedArray(im.data), WID, HEI);

class Deck {
  constructor(sk) { this.sk = sk; this.t = new Tela(); this.saida = new ImageData(WID, HEI); this.reinicia(); }
  reinicia() {
    this.tela = 'inicio'; this.pilha = ['inicio']; this.ini = -9999; this.listaIni = -9999; this.ms = 0;
    this.b = []; this.press = null; this.pressDown = false; this.acao = null; this.acaoMs = 0;
    this.from = null; this.transIni = -9999; this.dir = 1;
    this.scanIni = 0; this.sel = -1; this.pag = 0; this.catSel = 0; this.atkSel = 0; this.execIni = 0;
    this.filtro = 0; this.pausado = false; this.ptr = null; this.foco = -1;
    this.rowSel = 0; this.portal = 0; this.revela = false; this.msg = '';
    this.cfg = [{ lab: 'Movimento', t: 'sw', v: true }, { lab: 'Brilho', t: 'v', v: 'alto' },
      { lab: 'Calibrar toque', t: 'v', v: '>' }, { lab: 'Energia', t: 'v', v: '>' },
      { lab: 'Reiniciar', t: 'v', v: '>' }, { lab: 'Versão', t: 'v', v: '0.9.3' }];
  }
  botao(id, x, y, w, h) { this.b.push([id, x, y, w, h]); return this.press === id; }
  em(x, y) { const b = this.b.find(([, bx, by, w, h]) => x >= bx && x < bx + w && y >= by && y < by + h); return b ? b[0] : null; }
  vai(n) { this.from = cloneIm(this.t.im); this.dir = 1; this.pilha.push(n); this.tela = n; this.ini = this.ms; this.listaIni = this.ms; this.transIni = this.ms; this.sel = -1; this.pag = 0; this.foco = -1; }
  troca(n) { this.tela = n; this.ini = this.ms; this.listaIni = this.ms; this.from = null; this.foco = -1; }
  voltar() { if (this.pilha.length <= 1) return; this.from = cloneIm(this.t.im); this.dir = -1; this.pilha.pop(); this.tela = this.pilha[this.pilha.length - 1]; this.ini = this.ms; this.listaIni = this.ms; this.transIni = this.ms; this.foco = -1; }
  exec(id, espelho = false) { if (this.sk.acao && this.sk.acao(this, id)) return; if (id === 'voltar') this.voltar(); }
  tap(x, y) { this.foco = -1; this.ptr = [x, y]; const id = this.em(x, y); if (id) { this.press = id; this.pressDown = true; } }
  next() { const n = this.b.length; if (!n) return; this.foco = this.foco < 0 ? 0 : (this.foco + 1) % n; }    // NEXT: revela/avança o foco
  ok() { if (this.foco >= 0 && this.b[this.foco]) this.exec(this.b[this.foco][0]); }                           // OK: aciona o foco
  mover(x, y) { this.ptr = [x, y]; if (this.pressDown && this.em(x, y) !== this.press) { this.press = null; this.pressDown = false; } }
  up() { if (this.pressDown && this.press) { this.acao = this.press; this.acaoMs = this.ms + (OPC.reduzido ? 30 : 90); } this.pressDown = false; }
  cancela() { this.press = null; this.pressDown = false; this.acao = null; }
  desenha(ms) {
    this.ms = ms;
    if (this.acao && ms >= this.acaoMs) { const a = this.acao; this.acao = null; this.press = null; this.exec(a); }
    this.b = [];
    const dd = ms - this.listaIni;
    this.sk.render(this, this.t, this.tela, ms, dd);
    if (this.foco >= 0 && this.b[this.foco]) {                 // moldura de foco (navegação NEXT/OK)
      const [, x, y, w, h] = this.b[this.foco], c = (this.sk.pal && this.sk.pal.hi) || '#F0F2F4';
      this.t.ret(x - 2, y - 2, w + 4, h + 4, c); this.t.cantos(x - 2, y - 2, w + 4, h + 4, c, 6);
    }
    let im = this.t.im;
    if (this.from) { const dur = OPC.reduzido ? 90 : (this.sk.dur || 150), p = clamp01((ms - this.transIni) / dur); if (p >= 1) this.from = null; else im = this.compor(this.from, this.t.im, p); }
    if (this.sk.pos) this.sk.pos(this, im, ms);
    return im;
  }
  compor(A, B, p) { const o = this.saida.data, a = A.data, b = B.data, ez = EASE_OUT(p); for (let i = 0; i < WID * HEI * 4; i += 4) { for (let k = 0; k < 3; k++) o[i + k] = a[i + k] + (b[i + k] - a[i + k]) * ez; o[i + 3] = 255; } return this.saida; }
}
window.Deck = Deck;
