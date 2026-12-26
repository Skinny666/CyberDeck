// Primitivas do firmware em 320x240 (bloco, escreve, chapa) com cor RGB565 sem a vinheta do sistema: nos cantos ela escurecia o dinheiro e os botoes.
{
const F = window.FONTE, LARG = 320, ALT = 240, $ = id => document.getElementById(id);
const cor = c => (c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F);
const FUNDO = cor(0x0B0B0D), PAINEL = cor(0x161618), BORDA = cor(0x2A2A2E), TEXTO = cor(0xF2EDE8), MUDO = cor(0x8C8C92), APAGADO = cor(0x55555B),
      OURO = cor(0xE0A53A), OLHO = cor(0xFF3B47), CARMIM = cor(0xCF3540), OSSO_D = cor(0xA39D8C), PRETO = cor(0x050506), VERDE = cor(0x7FB08A);
const cv = $('tela'), cx = cv.getContext('2d'), img = cx.createImageData(LARG, ALT), fb = new Uint16Array(LARG * ALT), MAPA = Uint8Array.from(atob(F.m), c => c.charCodeAt(0));
function mistura(d, p, a) { a += a >> 7; const r = (d >> 11) + (((p >> 11) - (d >> 11)) * a >> 8), g = (d >> 5 & 63) + (((p >> 5 & 63) - (d >> 5 & 63)) * a >> 8), b = (d & 31) + (((p & 31) - (d & 31)) * a >> 8); return r << 11 | g << 5 | b; }
function px(x, y, c, a = 255) { if (x < 0 || y < 0 || x >= LARG || y >= ALT || !a) return; const i = y * LARG + x; fb[i] = a === 255 ? c : mistura(fb[i], c, a); }
function bloco(x, y, w, h, c) { x |= 0; y |= 0; const x2 = Math.min(x + w, LARG) | 0, y2 = Math.min(y + h, ALT) | 0; for (let j = Math.max(0, y); j < y2; j++) fb.fill(c, j * LARG + Math.max(0, x), j * LARG + Math.max(0, x2)); }
const glifo = c => c >= 32 && c < 127 ? c - 32 : c >= 0xA0 && c < 0x100 ? c - 0xA0 + 95 : c === 0x2026 ? 191 : 31;
const ACENTO = { 'ô': ['o', 1], 'â': ['a', 1], 'Á': ['A', 0], 'É': ['E', 0] };   // letras que a fonte do aparelho nao tem: letra base + acento desenhado
const largura = (f, s) => (s.length * F[f].av + 32) >> 6;
function escreve(f, s, x, y, c, maxw = 999) {
  s = String(s); const { av, g } = F[f]; if (largura(f, s) > maxw) s = s.slice(0, Math.floor(maxw * 64 / av) - 1) + '…';
  for (let i = 0; i < s.length; i++) { const ac = ACENTO[s[i]], k = glifo((ac ? ac[0] : s[i]).charCodeAt(0)) * 5, X = (x | 0) + ((i * av + 32) >> 6) + g[k + 3], Y = (y | 0) + g[k + 4]; let p = g[k]; for (let b = 0; b < g[k + 2]; b++) for (let a = 0; a < g[k + 1]; a++) px(X + a, Y + b, c, MAPA[p++]);
    if (ac) { const m = X + (g[k + 1] >> 1), t = Y - 3; if (ac[1]) { px(m, t, c); px(m - 1, t, c); px(m - 2, t + 1, c); px(m + 1, t + 1, c); } else { px(m, t, c); px(m + 1, t, c); px(m - 1, t + 1, c); px(m, t + 1, c); } } }
}
const centro = (f, s, X, y, c) => escreve(f, s, X - (largura(f, String(s)) >> 1), y, c), direita = (f, s, x2, y, c) => escreve(f, s, x2 - largura(f, String(s)), y, c);
function linhas(f, s, w) { const n = Math.floor(w * 64 / F[f].av), o = []; let l = ''; for (const p of s.split(' ')) { if (l && l.length + 1 + p.length > n) { o.push(l); l = p; } else l = l ? l + ' ' + p : p; } o.push(l); return o; }
function paragrafo(f, s, x, y, w, passo, c, meio) { for (const l of linhas(f, s, w)) { meio ? centro(f, l, x + (w >> 1), y, c) : escreve(f, l, x, y, c); y += passo; } return y; }
function chapa(x, y, w, h, dentro, borda, n = 10) {
  for (let j = 0; j < h; j++) { const e = Math.max(0, j - (h - 1 - n)), d = Math.max(0, n - j); bloco(x + e, y + j, w - e - d, 1, borda); }
  for (let j = 1; j < h - 1; j++) { const e = Math.max(1, j - (h - 1 - n) + 1), d = Math.max(1, n - j + 1); bloco(x + e, y + j, w - e - d, 1, dentro); }
}
function mostra() { const d = img.data; for (let i = 0, j = 0; i < fb.length; i++, j += 4) { const c = fb[i]; d[j] = (c >> 11) * 255 / 31; d[j + 1] = (c >> 5 & 63) * 255 / 63; d[j + 2] = (c & 31) * 255 / 31; d[j + 3] = 255; } cx.putImageData(img, 0, 0); }
window.D = { LARG, ALT, cor, FUNDO, PAINEL, BORDA, TEXTO, MUDO, APAGADO, OURO, OLHO, CARMIM, OSSO_D, PRETO, VERDE, cv, fb, mistura, px, bloco, largura, escreve, centro, direita, linhas, paragrafo, chapa, mostra };
}
