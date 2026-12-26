// A rua: cada equipamento, o clima, o estoque e os fregueses aparecem desenhados. 320x92, chao em y = CH.
{
const M = window.Milhao, A = window.Arte, { cor, FUNDO, TEXTO, OURO, OLHO, bloco, centro, largura, px, mistura } = window.D, CH = 118, TOPO = 38, FIM = 130;
const corta = (x, y, w, h, c) => { const y1 = Math.max(TOPO, y), y2 = Math.min(FIM, y + h); if (y2 > y1) bloco(x, y1, w, y2 - y1, c); };
function arte(d, x, y, e = 1) { const c = { '#': cor(d.c[0]), o: cor(d.c[1]), x: cor(d.c[2]), '+': cor(d.c[0] >> 1 & 0x7F7F7F) }; d.a.split('|').forEach((l, j) => { for (let i = 0; i < l.length; i++) { const k = c[l[i]]; if (k !== undefined) bloco(x + i * e, y + j * e, e, e, k); } }); }
function mono(s, x, y, c, e = 1) { s.split('|').forEach((l, j) => { for (let i = 0; i < l.length; i++) if (l[i] === '#') bloco(x + i * e, y + j * e, e, e, c); }); }
const TOLDOS = [0xD6414D, 0x2F8F6B, 0x3E6FC4, 0xE08A2E, 0x8E5BC0], PELE = [0xF0C8A0, 0xC68A5C, 0x8A5A3A, 0xE0AC80], ROUPA = [0x4C8FD6, 0xE08A2E, 0x5FA05A, 0xC05B9A, 0x7A6AC8, 0xD8C04A], CABELO = [0x2A1A12, 0x5E3B20, 0xC89A4A, 0x3A3A44];
const CEU = [[0x6FB7E0, 0x93CDE8, 0xBFE2EE], [0x8CA3B8, 0xA9BBCA, 0xC8D4DC], [0xE8964A, 0xF0B060, 0xF6CF8A], [0x46525E, 0x596672, 0x6D7A85]], PREDIO = [0x5C93B4, 0x788C9C, 0xC07A48, 0x38434D];
function gente(x, k, chuva) {
  const y = CH - 17, p = cor(PELE[k * 7 % 4]), r = cor(ROUPA[k * 5 % 6]); if (chuva) { bloco(x - 4, y - 6, 15, 3, cor(ROUPA[k * 3 % 6])); bloco(x - 1, y - 8, 9, 2, cor(ROUPA[k * 3 % 6])); bloco(x + 8, y - 3, 1, 12, cor(0x3A3A44)); }
  bloco(x + 1, y, 5, 2, cor(CABELO[k * 3 % 4])); bloco(x + 1, y + 2, 5, 4, p); bloco(x + 4, y + 3, 1, 1, cor(0x201510)); bloco(x, y + 6, 7, 6, r); bloco(x - 1, y + 7, 1, 4, p); bloco(x + 7, y + 7, 1, 4, p); bloco(x + 1, y + 12, 2, 5, cor(0x33364A)); bloco(x + 4, y + 12, 2, 5, cor(0x33364A));
}
function poste(x, aceso) { bloco(x, 62, 2, CH - 62, cor(0x3A3E48)); bloco(x - 4, 60, 10, 3, cor(0x3A3E48)); bloco(x - 3, 63, 8, 4, aceso ? cor(0xFFE88A) : cor(0x8C8C92)); }
function letreiro(cx, y, s, lv) {                    // papelao, madeira, dourado, neon
  if (!lv) return null; const f = lv > 1 ? 'G' : 'P', w = largura(f, s) + 12, h = lv > 1 ? 17 : 13, [bg, bd, tx] = [[0xC9A06A, 0x8A6A40, 0x3A2412], [0x6E4526, 0x3E2412, 0xF7E3B0], [0xF0B83A, 0x8A5E10, 0x2A1A08], [0x1A1018, 0xFF3B47, 0xFF7A84]][lv - 1];
  bloco(cx - (w >> 1) - 1, y - 1, w + 2, h + 2, cor(bd)); bloco(cx - (w >> 1), y, w, h, cor(bg)); centro(f, s, cx, y + (lv > 1 ? 0 : 0), cor(tx)); return [cx - (w >> 1) - 1, y - 1, w + 2, h + 2];
}
function toldo(x, y, w, h, c) { const a = cor(c), b = cor(0xF2EADC); for (let i = 0; i * 8 < w; i++) { const l = Math.min(8, w - i * 8), k = i & 1 ? b : a; bloco(x + i * 8, y, l, h, k); bloco(x + i * 8 + 1, y + h, Math.max(1, l - 2), 2, k); } }
function varal(x1, x2, y, lv) { const n = lv * 5; for (let i = 0; i <= n * 4; i++) { const t = i / (n * 4), X = Math.round(x1 + (x2 - x1) * t), Y = Math.round(y + 7 * 4 * t * (1 - t)); px(X, Y, cor(0x2A2A30)); if (i % 4 === 2) { bloco(X - 1, Y + 1, 3, 3, cor([0xFFE88A, 0xFF9A6A, 0x9AE0A8][i % 3])); } } }
function tamanho(S) { const t = S.eq.reduce((a, b) => a + b, 0); return S.fase === 0 ? (t < 1 ? 0 : t < 4 ? 1 : t < 8 ? 2 : 3) : S.fase === 1 ? (t < 7 ? 0 : t < 13 ? 1 : 2) : (t < 18 ? 0 : 1); }
function trailer(x, w, c, itens, lv, pos) {           // carroceria com janela de atendimento; x = esquerda, w = largura
  const y = 78, corpo = cor(c), claro = cor(0xF2EADC); bloco(x + 2, y - 2, w - 4, 2, claro); bloco(x, y, w, 30, corpo); bloco(x, y + 24, w, 3, claro); bloco(x + w, CH - 13, 9, 2, cor(0x3A3E48)); bloco(x + w + 7, CH - 13, 2, 9, cor(0x3A3E48));
  for (const r of [14, w - 22]) { bloco(x + r - 4, CH - 12, 9, 12, cor(0x201F24)); bloco(x + r - 6, CH - 10, 13, 8, cor(0x201F24)); bloco(x + r - 2, CH - 8, 5, 4, cor(0xB8BEC8)); }
  const vw = w - 26; bloco(x + 5, y + 5, vw, 18, cor(lv[4] || lv[2] ? 0xFFE6A0 : 0x5A4632)); if (lv[4]) { bloco(x + 4, y + 22, vw + 2, 2, OURO); pos[4] = [x + 4, y + 2, vw + 2, 22]; }
  itens.slice(0, Math.floor(vw / 17)).forEach((p, i) => arte(A.PROD[p], x + 6 + i * 17, y + 7)); toldo(x + 3, y, vw + 4, 4, 0xD6414D); bloco(x + w - 17, y + 6, 12, 22, cor(0x3A3E48)); bloco(x + w - 15, y + 8, 8, 8, cor(0xBFE2EE));
}
function rodaGigante(cx, cy, r) { const f = cor(0xE8E0D4); for (let k = 0; k < 64; k++) { const a = k * Math.PI / 32; bloco(cx + Math.round(Math.cos(a) * r), cy + Math.round(Math.sin(a) * r), 2, 2, f); } for (let k = 0; k < 8; k++) { const a = k * Math.PI / 4 + 0.2, dx = Math.cos(a), dy = Math.sin(a); for (let t = 0; t < r; t += 2) bloco(cx + Math.round(dx * t), cy + Math.round(dy * t), 1, 1, f); bloco(cx + Math.round(dx * r) - 3, cy + Math.round(dy * r) - 1, 7, 6, cor(TOLDOS[k % 5])); } for (let t = 0; t < CH - cy; t++) { bloco(cx - (t >> 1), cy + t, 2, 1, cor(0x3A3E48)); bloco(cx + (t >> 1), cy + t, 2, 1, cor(0x3A3E48)); } bloco(cx - 2, cy - 2, 5, 5, OURO); }
function andares(x, w, topo, base, passo, parede, lv, pula) { bloco(x, topo, w, base - topo, cor(parede)); const n = Math.floor((w - 6) / 15), m = (w - n * 15 + 6) >> 1; for (let a = 0, y = topo + 3; y + passo - 3 <= base; a++, y += passo) for (let i = 0; i < n; i++) if (!pula || !pula(x + m + i * 15, y)) { bloco(x + m + i * 15, y, 9, passo - 5, cor(lv[2] * 2 + 1 > (i * 3 + a * 5) % 8 ? 0xFFE08A : 0x4E6A80)); bloco(x + m + i * 15, y + passo - 5, 9, 1, cor(0xF2EADC)); } }
function cena(S, novo) {
  const cl = S.clima, pos = {}, T = TOLDOS[S.cor % 5], tam = tamanho(S), lv = S.eq, chuva = cl === 3, M1 = cor(0x9A6538), M2 = cor(0x6A4122), M3 = cor(0x4A2C16);
  CEU[cl].forEach((c, i) => corta(0, TOPO + i * 26, 320, 30, cor(c)));
  if (cl === 0) { bloco(34, 46, 14, 14, cor(0xFFE48A)); bloco(32, 48, 18, 10, cor(0xFFE48A)); } if (cl === 2) { bloco(30, 42, 22, 22, cor(0xFFF0B0)); bloco(27, 46, 28, 14, cor(0xFFF0B0)); }
  const nuv = (x, y, c) => { bloco(x, y + 4, 34, 7, cor(c)); bloco(x + 6, y, 16, 5, cor(c)); }; if (cl === 0) nuv(250, 48, 0xEAF6FA); if (cl === 1) { nuv(30, 44, 0xDCE4EA); nuv(240, 50, 0xDCE4EA); nuv(120, 42, 0xD0DAE2); } if (chuva) for (let i = 0; i < 7; i++) nuv(i * 48 - 8, 38 + (i & 1) * 4, 0x7C8791);
  const pr = cor(PREDIO[cl]), jan = cor(cl === 3 || cl === 1 ? 0xE8D08A : 0xD8E8EE), alt = [30, 44, 26, 52, 36, 24, 48, 32, 40, 28]; alt.forEach((h, i) => { h -= S.fase ? 0 : 10; const x = i * 33 - 4; bloco(x, CH - h - 6, 28, h + 6, pr); for (let a = 0; a < 3; a++) for (let b = 0; b * 9 < h - 8; b++) if ((a * 3 + b * 5 + i) % 4 < 2) bloco(x + 5 + a * 7, CH - h + b * 9, 3, 4, jan); });
  bloco(0, CH, 320, 4, cor(0xB9B2A6)); bloco(0, CH + 4, 320, FIM - CH - 4, cor(0x55565E)); for (let i = 0; i < 10; i++) bloco(i * 34 + 6, CH + 8, 16, 1, cor(0xD8C36A));
  const itens = S.est.map((q, p) => [q, p]).filter(([q]) => q > 0).sort((a, b) => b[0] - a[0]).map(([, p]) => p); let E, D;           // E, D: bordas do negocio
  if (S.ramo === 1) {
    if (S.fase === 0) { const w = [66, 78, 92, 104][tam]; E = 160 - (w >> 1); D = E + w + 10; trailer(E, w, TOLDOS[S.cor % 5] === 0xD6414D ? 0x3FA7A0 : TOLDOS[S.cor % 5], itens, lv, pos); if (tam > 1) { bloco(E + 8, 70, 14, 7, cor(0xB8BEC8)); bloco(E + 10, 67, 10, 3, cor(0x8C8C98)); } if (lv[1]) pos[1] = letreiro(160 + (tam > 1 ? 10 : 0), lv[1] > 1 ? 58 : 62, lv[1] > 1 ? 'TRAILER' : 'ABERTO', lv[1]); }
    else if (S.fase === 1) { E = 84; D = 242; trailer(E, 72, 0x3FA7A0, itens.slice(0, 2), lv, pos); trailer(E + 80, 68, 0xE08A2E, itens.slice(2, 4), lv, {}); if (tam) varal(E - 2, D, 64, tam + 1); if (tam > 1) { bloco(E + 86, 62, 40, 14, cor(0x8E5BC0)); toldo(E + 84, 58, 44, 5, 0xD6414D); } pos[1] = letreiro(tam > 1 ? 118 : 160, lv[1] > 1 ? 42 : 48, 'CARAVANA', Math.max(1, lv[1])); }
    else { E = 74; D = 246; rodaGigante(E + 36, 77, 30 + tam * 3); trailer(E + 88, 72, TOLDOS[S.cor % 5], itens.slice(0, 2), lv, pos); pos[1] = letreiro(E + 124, 50, 'PARQUE', Math.max(1, lv[1])); if (tam) varal(E + 72, D, 70, 3); if (lv[6]) { for (let i = 0; i < lv[6]; i++) arte(A.EQUIP[6], E + 86 + i * 17, 60 + 8); pos[6] = [E + 85, 67, lv[6] * 17, 17]; } }
  } else if (S.ramo === 2) {
    const f = S.fase, w = [72, 100, 156][f], base = CH - 24, topo = f === 0 ? base - 13 * (1 + tam) : f === 1 ? base - 10 * (3 + tam) : base - 24; E = 160 - (w >> 1); D = E + w; const pc = [0xC98F5A, 0x7F8FB0, 0x6A7690][f], ls = Math.max(1, lv[1]), sy = base - (ls > 1 ? 17 : 13), nm = ['PREDINHO', 'PRÉDIO', 'ARRANHA-CÉU'][f], sw = (largura(ls > 1 ? 'G' : 'P', nm) >> 1) + 8, tem = f || lv[1], pula = (x, y) => tem && y + 9 > sy && Math.abs(x + 4 - 160) < sw + 4;
    if (f === 2) { const tw = 74 + tam * 10; andares(160 - (tw >> 1), tw, TOPO + 6, base, 11, 0x4F7FA8, lv, pula); bloco(160 - (tw >> 1) - 2, TOPO + 4, tw + 4, 3, cor(0xE8F0F6)); bloco(159, TOPO, 2, 5, OLHO); }
    andares(E, w, topo, base, [13, 10, 11][f], pc, lv, f === 2 ? (x, y) => pula(x, y) || Math.abs(x + 4 - 160) < 48 : pula); if (f < 2) { bloco(E - 3, topo - 3, w + 6, 3, cor(0x4A4650)); if (tam && topo > TOPO + 14) { bloco(E + 8, topo - 12, 12, 9, cor(0x8A5A34)); bloco(E + 7, topo - 14, 14, 2, cor(0x4A4650)); } }
    if (f === 2) andares(160 - 37, 74, topo, base, 11, 0x4F7FA8, lv, pula);
    bloco(E, base, w, 24, cor([0x8A5A34, 0x4E5A78, 0x3E4A62][f])); const vw = w - 30; bloco(E + 5, base + 6, vw, 17, cor(lv[4] || lv[2] ? 0xFFE6A0 : 0xA8C0CC)); if (lv[4]) { bloco(E + 4, base + 22, vw + 2, 2, OURO); pos[4] = [E + 4, base + 5, vw + 2, 19]; } itens.slice(0, Math.min(5, Math.floor(vw / 18))).forEach((p, i) => arte(A.PROD[p], E + 7 + i * 18, base + 7)); bloco(D - 20, base + 6, 14, 18, cor(0x2A2430)); bloco(D - 18, base + 8, 10, 9, cor(0xFFE6A0)); toldo(E, base, w, 4, T);
    if (tem) pos[1] = letreiro(160, sy, nm, ls);
    if (lv[6]) { for (let i = 0; i < lv[6]; i++) { const x = i & 1 ? D - 20 - (i >> 1) * 17 : E + 3 + (i >> 1) * 17; arte(A.EQUIP[6], x, topo - 17); } pos[6] = [E + 2, topo - 18, lv[6] > 2 ? 35 : 18, 18]; }
  } else if (S.fase === 0) {
    const w = [56, 76, 100, 124][tam]; E = 160 - (w >> 1); D = E + w; const mesa = 98;
    if (tam === 3) { bloco(E + 4, 58, w - 8, CH - 58, cor(0xE2C89A)); for (let i = 0; i < 7; i++) bloco(E + 4, 62 + i * 8, w - 8, 1, cor(0xC4A674)); bloco(E + 10, 76, w - 20, 1, M2); }
    gente(150, 1, false);
    if (tam) { bloco(E + 3, 66, 3, CH - 66, M3); bloco(D - 6, 66, 3, CH - 66, M3); toldo(E - 3, tam === 3 ? 58 : 62, w + 6, tam === 1 ? 9 : 13, T); if (tam === 3) { bloco(E - 5, 54, w + 10, 4, OURO); } }
    else { bloco(E + 4, mesa, 2, 20, M3); bloco(D - 6, mesa, 2, 20, M3); }
    bloco(E, mesa, w, 4, M1); if (tam) { bloco(E + 3, mesa + 4, w - 6, CH - mesa - 4, M2); for (let i = 0; i * 14 < w - 12; i++) bloco(E + 6 + i * 14, mesa + 7, 10, 10, M1); } else { bloco(E, mesa + 4, w, 6, cor(T)); for (let i = 0; i * 8 < w; i++) bloco(E + i * 8, mesa + 10, 5, 3, cor(T)); }
    itens.slice(0, tam ? 4 : 2).forEach((p, i, l) => { const X = l.length < 2 ? E + 8 : E + 4 + Math.round(i * (w - 24) / Math.max(1, l.length - 1)); arte(A.PROD[p], X, mesa - 16); });
    const r = lv[1] ? letreiro(160, lv[1] === 1 ? 104 : tam === 3 ? 40 : 43, ['BARATO!', 'BARRACA', 'BARRACA TOP', 'BARRACA TOP'][lv[1] - 1], lv[1]) : null; if (r) pos[1] = r;
  } else if (S.fase === 1) {
    const and = tam, w = 132, base = CH - 42, topo = base - and * 15; E = 94; D = E + w; bloco(E, topo, w, CH - topo, cor(0x9A4A4A)); for (let j = topo + 3; j < CH; j += 5) for (let i = 0; i < 9; i++) bloco(E + 1 + i * 15 - (j % 2 ? 0 : 6) + (j % 2 ? 0 : 6), j, 12, 3, cor(0xAE5A56));
    for (let a = 0; a < and; a++) for (let i = 0; i < 5; i++) { if (and === 2 && !a && lv[1] > 1 && i % 4) continue; bloco(E + 9 + i * 25, topo + 3 + a * 15, 14, 9, cor(0xF2EADC)); bloco(E + 11 + i * 25, topo + 5 + a * 15, 10, 6, cor(lv[2] > (i + a) % 4 ? 0xFFE08A : 0x5A7A90)); }
    bloco(E - 3, topo - 3, w + 6, 4, cor(0x5E2C2E)); const vw = 56 + lv[4] * 8; bloco(E + 6, base + 13, vw, 26, cor(0x3A2020)); bloco(E + 8, base + 15, vw - 4, 22, cor(lv[4] ? 0xFFE6A0 : 0xA8C0CC)); if (lv[4]) { pos[4] = [E + 6, base + 13, vw, 26]; if (lv[4] > 2) { bloco(E + 6, base + 13, vw, 2, OURO); bloco(E + 6, base + 37, vw, 2, OURO); } }
    const cab = Math.min(itens.length, Math.floor((vw - 4) / 18)); itens.slice(0, cab).forEach((p, i) => arte(A.PROD[p], E + 9 + i * 18, base + 20)); bloco(D - 32, base + 14, 22, 28, M3); bloco(D - 29, base + 17, 16, 14, cor(0xFFE6A0)); bloco(D - 14, base + 30, 2, 3, OURO); toldo(E + 2, base + 4, w - 4, 8, T);
    pos[1] = letreiro(160, Math.max(TOPO + 3, topo - (lv[1] > 1 ? 16 : 12)), ['LOJA', 'LOJA', 'SUPER LOJA', 'SUPER LOJA'][Math.max(1, lv[1]) - 1], Math.max(1, lv[1]));
  } else {
    const w = 168; E = 70; D = E + w; const base = tam ? 72 : 80; const ch = 1 + lv[6]; for (let i = 0; i < ch; i++) { const x = E + 14 + i * 22; bloco(x, base - 24, 9, 30, cor(0x8A4A40)); bloco(x - 1, base - 26, 11, 3, cor(0x5E3028)); bloco(x, base - 16, 9, 2, cor(0xE8E0D4)); if (lv[6]) { corta(x + 4, base - 32, 12, 5, cor(0xD8DCE0)); corta(x + 10, base - 36, 12, 5, cor(0xE8ECF0)); } } if (lv[6]) pos[6] = [E + 12, base - 26, ch * 22 - 8, 26];
    for (let i = 0; i < 6; i++) for (let k = 0; k < 10; k++) bloco(E + i * 28 + k * 28 / 10, base - k, Math.ceil(28 - k * 2.8), 1, cor(k > 6 ? 0xB8C4CE : 0x8494A4)); bloco(E, base, w, CH - base, cor(0x7A8896)); for (let j = base + 4; j < CH; j += 6) bloco(E, j, w, 1, cor(0x6C7A88));
    for (let i = 0; i < 6; i++) { bloco(E + 8 + i * 18, CH - 26, 13, 10, cor(0x3A4450)); bloco(E + 9 + i * 18, CH - 25, 11, 8, cor(i < lv[2] + 2 ? 0xFFE08A : 0x5A7A90)); } bloco(D - 44, CH - 30, 36, 30, cor(0x3A4450)); for (let j = 0; j < 6; j++) bloco(D - 42, CH - 28 + j * 5, 32, 3, cor(T));
    pos[1] = letreiro(154, base + 1, 'FÁBRICA', Math.max(1, lv[1]));
  }
  if (lv[0]) { const n = lv[0], x0 = E - 8 - Math.min(3, n) * 15; [[0, 0], [1, 0], [2, 0], [0.5, 1], [1.5, 1]].slice(0, n).forEach(([a, b]) => { const x = Math.round(E - 20 - a * 15), y = CH - 13 - b * 13; bloco(x, y, 14, 13, cor(0xB07B45)); bloco(x, y, 14, 1, cor(0xE0B070)); bloco(x + 1, y + 6, 12, 1, cor(0x6E4722)); bloco(x + 6, y + 1, 2, 12, cor(0x8A5C30)); }); pos[0] = [E - 6 - Math.min(3, n) * 15, CH - (n > 3 ? 26 : 13), Math.min(3, n) * 15, n > 3 ? 26 : 13]; }
  if (lv[3]) { const x = D + 5, y = CH - 24; bloco(x + 2, y, 2, 24, M3); bloco(x + 14, y, 2, 24, M3); bloco(x, y, 18, 15, M1); bloco(x + 1, y + 1, 16, 13, cor(0x24382E)); [9, 7, 8, 4, 5, 2].forEach((h, i) => bloco(x + 3 + i * 2, y + h + 1, 2, 2, cor(lv[3] > 1 ? 0xF7D048 : 0xE8F0E8))); pos[3] = [x, y, 18, 24]; }
  if (lv[2]) { if (S.fase < 1) varal(Math.max(4, E - 46), Math.min(314, D + 46), 48, lv[2]); poste(Math.max(6, E - 56), true); if (lv[2] > 1) poste(Math.min(312, D + 58), true); pos[2] = S.fase ? [Math.max(2, E - 62), 58, 14, 60] : [Math.max(4, E - 46), 46, D - E + 92, 14]; }
  let livre = D + (lv[3] ? 28 : 8);
  if (S.fase > 0 && lv[5]) { for (let i = 0; i < lv[5]; i++) arte(A.EQUIP[5], 4 + i * 19, CH - 10); pos[5] = [3, CH - 11, lv[5] * 19, 18]; }
  if (S.fase === 2 && lv[7]) { for (let i = 0; i < lv[7]; i++) arte(A.EQUIP[7], 300 - i * 22, CH - 9); pos[7] = [300 - (lv[7] - 1) * 22 - 1, CH - 10, lv[7] * 22 - 2, 17]; }
  const n = Math.min(8, Math.ceil(M.fregueses(S) / [1.6, 3, 9][S.fase])); for (let i = 0; i < n && livre + i * 12 < 312; i++) gente(livre + 2 + i * 12, S.dia * 3 + i * 5 + 2, chuva);
  if (chuva) for (let i = 0; i < 70; i++) { const x = i * 47 % 320, y = TOPO + 8 + i * 29 % 76; bloco(x, y, 1, 4, cor(0xA8C4DC)); }
  if (novo != null && pos[novo]) { let [x, y, w, h] = pos[novo]; x -= 3; y = Math.max(TOPO, y - 3); w += 6; h = Math.min(FIM - y, h + 6); const b = (a, c, d, e) => bloco(a, c, d, e, OURO); b(x, y, 8, 2); b(x, y, 2, 8); b(x + w - 8, y, 8, 2); b(x + w - 2, y, 2, 8); b(x, y + h - 2, 8, 2); b(x, y + h - 8, 2, 8); b(x + w - 8, y + h - 2, 8, 2); b(x + w - 2, y + h - 8, 2, 8); }
}
window.Cena = { cena, arte, mono, tamanho, TOLDOS };
}
