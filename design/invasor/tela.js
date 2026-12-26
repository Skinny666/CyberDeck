// Telas do Invasor em 320x240, com as mesmas primitivas do firmware (bloco, escreve, chapa, acao, cabeca) e cor RGB565.
{
const I = window.Invasor, F = window.FONTE, LARG = 320, ALT = 240, $ = id => document.getElementById(id);
const cor = c => (c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F);
const FUNDO = cor(0x0B0B0D), PAINEL = cor(0x161618), BORDA = cor(0x2A2A2E), TEXTO = cor(0xF2EDE8), MUDO = cor(0x8C8C92), APAGADO = cor(0x55555B),
      OURO = cor(0xE0A53A), OLHO = cor(0xFF3B47), CARMIM = cor(0xCF3540), OSSO_D = cor(0xA39D8C), PRETO = cor(0x050506), VERDE = cor(0x7FB08A);
const cv = $('tela'), cx = cv.getContext('2d'), img = cx.createImageData(LARG, ALT), fb = new Uint16Array(LARG * ALT), MAPA = Uint8Array.from(atob(F.m), c => c.charCodeAt(0));
const vig = new Uint8Array(LARG * ALT); for (let y = 0; y < ALT; y++) for (let x = 0; x < LARG; x++) { const dx = (x - 160) / 213, dy = (y - 120) / 160; vig[y * LARG + x] = Math.round((1 - Math.max(0.46, 1 - (dx * dx + dy * dy) * 0.7)) * 255); }
function mistura(d, p, a) { a += a >> 7; const r = (d >> 11) + (((p >> 11) - (d >> 11)) * a >> 8), g = (d >> 5 & 63) + (((p >> 5 & 63) - (d >> 5 & 63)) * a >> 8), b = (d & 31) + (((p & 31) - (d & 31)) * a >> 8); return r << 11 | g << 5 | b; }
function px(x, y, c, a = 255) { if (x < 0 || y < 0 || x >= LARG || y >= ALT || !a) return; const i = y * LARG + x; fb[i] = a === 255 ? c : mistura(fb[i], c, a); }
function bloco(x, y, w, h, c) { x |= 0; y |= 0; const x2 = Math.min(x + w, LARG) | 0, y2 = Math.min(y + h, ALT) | 0; for (let j = Math.max(0, y); j < y2; j++) fb.fill(c, j * LARG + Math.max(0, x), j * LARG + Math.max(0, x2)); }
const glifo = c => c >= 32 && c < 127 ? c - 32 : c >= 0xA0 && c < 0x100 ? c - 0xA0 + 95 : c === 0x2026 ? 191 : 31;
const largura = (f, s) => (s.length * F[f].av + 32) >> 6;
function escreve(f, s, x, y, c, maxw = 999) {
  s = String(s); const { av, g } = F[f]; if (largura(f, s) > maxw) s = s.slice(0, Math.floor(maxw * 64 / av) - 1) + '…';
  for (let i = 0; i < s.length; i++) { const k = glifo(s.charCodeAt(i)) * 5, X = (x | 0) + ((i * av + 32) >> 6) + g[k + 3], Y = (y | 0) + g[k + 4]; let p = g[k]; for (let b = 0; b < g[k + 2]; b++) for (let a = 0; a < g[k + 1]; a++) px(X + a, Y + b, c, MAPA[p++]); }
}
const centro = (f, s, X, y, c) => escreve(f, s, X - (largura(f, String(s)) >> 1), y, c), direita = (f, s, x2, y, c) => escreve(f, s, x2 - largura(f, String(s)), y, c);
function linhas(f, s, w) { const n = Math.floor(w * 64 / F[f].av), o = []; let l = ''; for (const p of s.split(' ')) { if (l && l.length + 1 + p.length > n) { o.push(l); l = p; } else l = l ? l + ' ' + p : p; } o.push(l); return o; }
function paragrafo(f, s, x, y, w, passo, c, meio) { for (const l of linhas(f, s, w)) { meio ? centro(f, l, x + (w >> 1), y, c) : escreve(f, l, x, y, c); y += passo; } return y; }
function chapa(x, y, w, h, dentro, borda, n = 10) {
  for (let j = 0; j < h; j++) { const e = Math.max(0, j - (h - 1 - n)), d = Math.max(0, n - j); bloco(x + e, y + j, w - e - d, 1, borda); }
  for (let j = 1; j < h - 1; j++) { const e = Math.max(1, j - (h - 1 - n) + 1), d = Math.max(1, n - j + 1); bloco(x + e, y + j, w - e - d, 1, dentro); }
}
// ---- figuras: metade esquerda de 8x16, espelhada na tela (32 bytes cada no aparelho). # corpo, o destaque, + sombra
const FIG = [
  '............#.......##.....####...##.####..#####o.#####oo.####oo+.####oo+.#####oo.######o..######...####...##.##..#...#..#....#.', // Sentinela
  '........###..###.#######.#######.######o.######o.######o.####ooo.####ooo.######o.######o..#####o..######...#####....####......##', // Antivirus
  '..............................#.##.##.##.#######.#######++++++++###+#######+####++++++++#o####+##oo###+#++++++++###+#######+####', // Muralha
  '..............#####...#######..++++++...#######..########.####o##.###ooo#.##ooooo.##ooooo.###oooo..###ooo..####oo...######......', // Honeypot
  '.########+++++++#+++++++#++++####+++##oo#+++#ooo#+++#oo##+++#oo##+++#ooo#+++##oo#++++####+++++++#+++++++.#######.##......##.....', // Cofre
  '........#......#.#.....#..#..###...#.######.#####o#..####o#..#######..#.#####.#..#####.#...####.#....##.#.....#.#.....#..#......', // Rastreador
  '.....###....####...##+++..##++++..##+o++..##+oo+..##++o+..##++++..##++++..##+++o...##+oo....####.....###......##....####...#####', // Espelho
  '.#.....#..#...#..####..#.##o##.#.#####.#..###..##.#.#.####...##o#....##.#....####.#...##..#...#..####....##o##...#####....###...', // Enxame
  '.........#######.#++++++.#++++++.#+oo+++.#++++++.#+++++o.#+++++o.#++++++.#######....####....####..######.#######.##o####.#######', // Legado
  '.......#.....###..#.####.#o#####.####o##.#######..##o####.######.#o#####.####o####.######.####o#..######..##.###..#..##..#...#..', // Adaptativo
  '......##....####...##+++..##++oo.##++ooo.#++oooo##+oo+++##+oo+++##+oo+++##+oo+++.#++oooo.##++ooo..##++oo...##+++....####......##', // Nucleo
  '.##...######.####o##.#o####..####.##..##..#..##...##.##....#####....####...#####..######..######.#######.#######.##.####.#..####', // Hidra
  '......#...#...#....#..#.......##....####..######.####+++###++ooo##++oo++###++ooo.####+++..######....####...#..##..#..#....#...#.', // Oraculo
  '..#..#..#.#..#.#.#############+++++.##++++++##+oo+++##+oo+++##++++++##++++++##+o+o+o##++o+o+###+++++.#######.#.#..#.#.#..#......' ]; // Kernel
function figura(d, x, y, e, c = TEXTO, o = OLHO) { const s = FIG[d]; for (let j = 0; j < 16; j++) for (let i = 0; i < 8; i++) { const q = s[j * 8 + i]; if (!q || q === '.') continue; const k = q === '#' ? c : q === 'o' ? o : mistura(c, FUNDO, 190); bloco(x + i * e, y + j * e, e, e, k); bloco(x + (15 - i) * e, y + j * e, e, e, k); } }
// ---- estado da tela
let S = null, local = 'INICIO', botoes = [], apertado = -1, foco = 0, usouBotao = false, verKit = 0, fila = [], antes = null, fx = null, fxT = 0, fugindo = false;
const CHAVE = 'invasor-1', NOVO = { nivel: 0, recorde: 0, partidas: 0, vitorias: 0, guia: false, lib: [0, 1, 2, 3, 4, 5], salvo: null };
let M = { ...NOVO }; try { M = { ...NOVO, ...JSON.parse(localStorage.getItem(CHAVE) || '{}') }; } catch { }
function grava() { try { localStorage.setItem(CHAVE, JSON.stringify(M)); } catch { } }
const suave = matchMedia('(prefers-reduced-motion: reduce)').matches, RITMO = 620;
function caixa(r, id, ativo = true) { const ap = ativo && apertado === id; chapa(r[0], r[1], r[2], r[3], ap ? TEXTO : PAINEL, ap ? TEXTO : ativo ? MUDO : BORDA); if (ativo) botoes.push({ r, id }); return ap; }
function acao(r, s, id, ativo = true) { const ap = caixa(r, id, ativo); centro('G', s, r[0] + (r[2] >> 1), r[1] + ((r[3] - 17) >> 1), ap ? FUNDO : ativo ? TEXTO : APAGADO); }
function linha(r, a, b, id, ativo = true, cb = MUDO) { const ap = caixa(r, id, ativo); escreve('G', a, r[0] + 10, r[1] + 5, ap ? FUNDO : ativo ? TEXTO : APAGADO, r[2] - 20); let y = r[1] + 22; for (const l of linhas('P', b, r[2] - 18)) { escreve('P', l, r[0] + 10, y, ap ? FUNDO : ativo ? cb : APAGADO); y += 13; } }
function cabeca(s, volta, al) {                        // volta: id do botao do cabecalho, ou null; al: alerta a mostrar
  const ap = volta != null && apertado === volta; bloco(0, 0, 320, 46, ap ? CARMIM : PAINEL); let x = 12;
  if (volta != null) { x = 32; [12, 24, 48, 96, 96, 48, 24, 12].forEach((l, j) => { for (let i = 0; i < 8; i++) if (l >> (7 - i) & 1) bloco(8 + i * 2, 15 + j * 2, 2, 2, ap ? FUNDO : MUDO); }); }
  escreve('T', s, x, 12, ap ? FUNDO : TEXTO, al == null ? 280 : 172); bloco(0, 44, 320, 2, BORDA); bloco(0, 44, 72, 2, MUDO);
  if (al != null) { const c = al >= 70 ? OLHO : al >= 40 ? OURO : OSSO_D; escreve('P', 'seu alerta', 212, 8, MUDO); direita('G', al + '%', 312, 6, c); bloco(212, 28, 100, 8, FUNDO); bloco(212, 28, al, 8, c); for (let i = 1; i < 10; i++) bloco(212 + i * 10, 28, 1, 8, PAINEL); }
  if (volta != null) botoes.push({ r: [0, 0, 210, 46], id: volta });
}
const contratoDe = () => I.CONTRATOS[S.contrato] || { n: 'Escolha a próxima parada', d: '', ok: () => false, v: () => '' };
function efeito(e) { const a = []; if (e.prog) a.push('programa'); if (e.mel) a.push('melhoria'); if (e.da) a.push((e.da > 0 ? '+' : '') + e.da + ' dados'); if (e.al) a.push((e.al > 0 ? '+' : '') + e.al + ' alerta'); return a.join(' '); }
const descreve = e => e.p ? e.p + '%: ' + efeito(e.ok) + ', ou ' + efeito(e.ruim) : efeito(e);
const PREMIO = { dados: 'mais dados', prog: 'programa', mel: 'melhoria', al: '-12 alerta' };
const FORA = { evento: ['Evento', 'algo inesperado, sem luta', '?'], mercado: ['Mercado', 'troque dados por vantagens', '$'], proxy: ['Proxy', 'descanse e apague 20 de alerta', '-'] };

function telaInicio() {
  cabeca('Invasor'); figura(5, 24, 60, 3, OSSO_D); figura(12, 124, 52, 4); figura(3, 248, 60, 3, OSSO_D);
  centro('G', 'nível ' + M.nivel + ' · recorde ' + M.recorde, 160, 126, OURO); centro('P', 'programas liberados: ' + M.lib.length + ' de 16', 160, 146, MUDO);
  if (M.salvo) { acao([8, 168, 148, 30], 'continuar', 20); acao([164, 168, 148, 30], 'nova invasão', 21); acao([8, 204, 304, 30], 'como jogar', 22); }
  else { acao([8, 168, 304, 32], 'nova invasão', 21); acao([8, 204, 304, 32], 'como jogar', 22); }
}
const GUIA = [
  ['Isto é uma defesa', 'Ela protege uma máquina. Tire toda a vida dela e a máquina é sua.', 'próximo'],
  ['Seu alerta', 'Ele sobe quando a defesa te acerta. Se chegar a 100%, você perde.', 'próximo'],
  ['Ela avisa antes', 'Vai te procurar? Use Esconder. Está parada? Ataque!', 'treinar'],
  ['Você derrubou!', 'Uma invasão tem 5 paradas e um servidor no fim. O alerta não zera entre elas.', 'primeira invasão'],
  ['Você foi pego', 'O alerta chegou a 100%. Siga as dicas em verde e tente de novo.', 'tentar de novo'] ];
let passo = 0;
function telaGuia() {
  const [t, d, b] = GUIA[passo]; cabeca(t, 23, passo === 1 ? 60 : passo === 4 ? 100 : null);
  if (passo === 2) { chapa(20, 60, 280, 28, PAINEL, OLHO, 6); centro('G', 'vai te procurar: +12 alerta', 160, 65, OLHO); chapa(20, 94, 280, 28, PAINEL, OURO, 6); centro('G', 'aberta: está parada', 160, 99, OURO); }
  else if (passo === 1) { bloco(40, 84, 240, 18, BORDA); bloco(40, 84, 144, 18, OURO); bloco(278, 78, 2, 30, OLHO); direita('P', '100%', 280, 62, OLHO); }
  else figura(0, 128, 54, 4, passo === 3 ? APAGADO : TEXTO, passo === 3 ? APAGADO : OLHO);
  paragrafo('G', d, 14, 134, 292, 18, TEXTO, true); acao([8, 194, 304, 40], b, 26);
}
function telaKit() {
  if (S.simples) { cabeca('Primeira invasão', 23); centro('G', 'Escolha 3 programas para levar.', 160, 62, TEXTO); centro('P', 'toque para ver o que cada um faz', 160, 90, MUDO); }
  else { cabeca('Novo contrato', 23); const k = contratoDe(), c = I.CONDS[S.cond];
  escreve('G', k.n, 12, 50, OURO); escreve('P', k.d, 12, 67, TEXTO); escreve('G', 'Rede: ' + c.n, 12, 84, CARMIM); paragrafo('P', c.d, 12, 101, 296, 12, TEXTO); }
  S.kits.forEach((q, i) => { const r = [8, 130 + i * 36, 304, 33], ap = caixa(r, i); centro('P', q.map(p => I.PROGS[p].n).join(' · '), 160, r[1] + 10, ap ? FUNDO : TEXTO); });
}
function telaVerKit() {
  cabeca('Seus programas', 24); S.kits[verKit].forEach((p, i) => { const y = 51 + i * 48, q = I.PROGS[p]; escreve('G', q.n, 12, y, TEXTO); direita('P', q.r ? '+' + q.r + ' alerta' : 'sem alerta', 308, y + 2, q.r ? CARMIM : VERDE); paragrafo('P', q.d, 12, y + 17, 296, 13, MUDO); });
  acao([8, 200, 304, 34], 'levar este kit', 25);
}
function telaMapa() {
  cabeca('Rede', 23, S.alerta); const fim = S.nos[0].t === 'chefe';
  for (let i = 0; i <= I.CAMADAS; i++) { bloco(12 + i * 14, 54, 10, 6, i < S.camada ? CARMIM : i === S.camada ? TEXTO : BORDA); } escreve('P', S.camada + 1 + ' de 6', 102, 50, MUDO); direita('P', S.dados + ' dados', 308, 50, OURO);
  escreve('P', contratoDe().n, 12, 66, MUDO); direita('P', contratoDe().v(S), 308, 66, contratoDe().ok(S) ? VERDE : MUDO);
  if (fim) { const d = I.CHEFES[S.nos[0].d - 10], ap = caixa([8, 84, 304, 150], 0); figura(S.nos[0].d, 26, 104, 5, ap ? FUNDO : TEXTO); escreve('P', 'servidor principal', 122, 102, ap ? FUNDO : OURO); escreve('T', d.n, 122, 118, ap ? FUNDO : TEXTO); paragrafo('P', d.regra, 122, 144, 180, 14, ap ? FUNDO : MUDO); escreve('G', 'invadir', 122, 200, ap ? FUNDO : OLHO); return; }
  S.nos.forEach((n, i) => {
    const x = 8 + i * 103, ap = caixa([x, 84, 98, 150], i), f = ap ? FUNDO : TEXTO, m = ap ? FUNDO : MUDO, X = x + 49;
    if (n.t === 'maq') { const d = I.DEFS[n.d]; figura(n.d, x + 33, 91, 2, f); centro('L', d.n, X, 126, f); paragrafo('P', d.regra, x + 3, 141, 92, 12, m, true);
      for (let q = 0; q < 3; q++) bloco(x + 31 + q * 13, 195, 10, 5, q < d.risco ? (ap ? FUNDO : OLHO) : BORDA); centro('P', PREMIO[n.pr], X, 203, ap ? FUNDO : OURO); if (d.risco === 3) centro('P', '+ melhoria', X, 216, ap ? FUNDO : OURO); }
    else { const e = FORA[n.t]; centro('T', e[2], X, 99, ap ? FUNDO : OURO); centro('L', e[0], X, 126, f); paragrafo('P', e[1], x + 3, 143, 92, 13, m, true); }
  });
}
const PLANO = { scan: v => ['vai te procurar: +' + v + ' alerta', OLHO], rastro: v => ['vai te atacar: +' + v + ' alerta', OLHO], repara: v => ['aberta: vai recuperar ' + v, OURO], dorme: () => ['aberta: está parada', OURO], carrega: () => ['aberta: juntando força', OURO], blinda: v => ['vai erguer escudo de ' + v, TEXTO], trava: () => ['vai travar o programa que você usar', TEXTO] };
function rotulo(T, k) {                                // o que o programa faz agora, ja com as regras da defesa
  let id = k.id, lv = k.lv, nb = 0; const c = T.c; if (id === I.CLONAR) { if (!c.copia) return ['nada a repetir', APAGADO]; id = c.copia.id; nb = 3 * lv; lv = c.copia.lv; }
  let b = I.base(T, id, lv); if (b > 0) { const v = I.calcula(T, b + nb, k.id); if (id !== 7 && id !== 11) return v ? ['dano ' + v + (id === 8 ? ', -3' : ''), v >= c.hp + c.esc || (id === 4 && I.aberta(c)) ? OURO : TEXTO] : ['sem efeito', APAGADO]; }
  const t = c.int.oculta ? '' : c.int.t;
  return [{ 1: c.d === 12 ? 'não funciona' : t === 'rastro' ? 'corta metade' : 'não te acham', 2: 'desvia golpe', 3: 'infecta +' + (2 + lv), 5: 'escudo +' + (13 + 5 * lv), 7: 'pula a vez', 11: 'dano x2', 13: 'alerta -' + (10 + 4 * lv), 14: I.hostil(c) && t ? 'devolve ' + ((c.int.v >> 1) + 4 * lv) : 'anula golpe', 15: (15 + 5 * lv) + ' em 2 t' }[id], TEXTO];
}
function dica(T) {                                     // sugestao para quem esta aprendendo: [indice do programa, texto]
  const c = T.c, t = c.int.t, pode = i => I.podeUsar(T, i), n = i => I.PROGS[T.kit[i].id].n, ids = [0, 1, 2].filter(pode); if (!ids.length) return [-1, 'espere um turno'];
  const dano = i => { const k = T.kit[i], b = I.base(T, k.id, k.lv); return b > 0 ? I.calcula(T, b, k.id) : 0; }, forte = ids.slice().sort((a, b) => dano(b) - dano(a))[0];
  if (dano(forte) >= c.hp + c.esc) return [forte, n(forte) + ' derruba agora'];
  if (c.int.oculta) return null;
  if (I.hostil(c)) {
    if (c.escudo >= c.int.v || c.isca) return dano(forte) ? [forte, 'está protegido, ataque'] : null;
    for (const id of [t === 'scan' && c.d !== 12 ? 1 : 5, 14, 2, 5, 7, 1]) { const i = ids.find(q => T.kit[q].id === id); if (i != null && !(id === 1 && c.d === 12)) return [i, 'use ' + n(i)]; }
    return dano(forte) ? [forte, 'sem defesa, então ataque'] : null;
  }
  if (dano(forte)) return [forte, (I.aberta(c) ? 'ela está aberta, ' : '') + 'use ' + n(forte)];
  const v = ids.find(i => [3, 15, 11].includes(T.kit[i].id)); return v != null ? [v, 'use ' + n(v)] : null;
}
function telaCombate(T, anima) {
  const c = T.c, d = I.defDe(c), hp = fx ? fx.hp : c.hp, al = fx ? fx.al : T.alerta, esc = fx ? fx.esc : c.esc, p = anima ? Math.min(1, (performance.now() - fxT) / RITMO) : 1;
  cabeca(T.treino ? 'Treino' : d.n, T.no.t === 'chefe' ? null : 8, al);
  const bate = fx && fx.a === 'def' && p < 0.5 && !suave, dx = bate ? Math.round(Math.sin(p * 50) * 4) : 0, dorme = c.int.t === 'dorme' && !c.int.oculta && !fx;
  figura(c.d, 12 + dx, 50, 4, bate ? OLHO : hp <= 0 ? APAGADO : TEXTO, hp <= 0 ? APAGADO : bate ? TEXTO : dorme ? MUDO : OLHO);
  escreve('P', 'vida dela', 90, 51, MUDO); escreve('G', hp + '/' + c.max, 160, 49, TEXTO); if (esc) direita('P', 'escudo ' + esc, 308, 51, OURO);
  bloco(90, 68, 218, 7, BORDA); bloco(90, 68, Math.ceil(218 * hp / c.max), 7, CARMIM); if (esc) bloco(90, 76, Math.min(218, esc * 8), 2, OURO);
  paragrafo('P', d.regra, 90, 82, 218, 13, OSSO_D);
  if (fx && fx.a === 'def' && fx.v) escreve('T', String(fx.v), 34, 60 - (suave ? 0 : Math.round(p * 14)), OURO);
  const [pt, pc] = c.int.oculta ? ['plano escondido pela neblina', MUDO] : PLANO[c.int.t](c.int.v);
  if (fx) { const bom = fx.a === 'def' || fx.bom || (fx.a === 'al' && fx.v < 0); chapa(8, 118, 304, 24, bom ? cor(0x2A2010) : fx.a === 'al' ? cor(0x3A1118) : PAINEL, bom ? OURO : fx.a === 'al' ? OLHO : BORDA, 6);
    centro('G', fx.s + (fx.a === 'al' ? ': ' + (fx.v > 0 ? '+' : '') + fx.v + ' de alerta' : fx.a === 'def' ? ': ' + (fx.v ? -fx.v + ' de dano' : 'escudo absorveu') : ''), 160, 121, TEXTO); }
  else { chapa(8, 118, 304, 24, PAINEL, fugindo ? OLHO : pc, 6); centro('G', fugindo ? 'toque de novo para fugir (+8)' : pt, 160, 121, fugindo ? OLHO : pc); }
  const e = []; if (c.escudo) e.push('escudo ' + c.escudo); if (c.isca) e.push('isca'); if (c.bonus) e.push('ataque +' + c.bonus); if (c.dobro) e.push('dobro ' + c.dobro); if (c.ven) e.push('infecção ' + c.ven); for (const b of c.bombas) e.push('bomba em ' + (b.t + 1));
  if (c.turno >= 6) e.push('demora!'); const dc = !anima && (T.treino || !M.vitorias) ? dica(T) : null; if (dc) centro('G', 'Dica: ' + dc[1], 160, 144, VERDE); else centro('P', e.join(' · ') || 'turno ' + (c.turno + 1), 160, 146, e.length ? OURO : APAGADO);
  T.kit.forEach((k, i) => {
    const r = [8 + i * 103, 163, 98, 73], pode = !anima && I.podeUsar(T, i), ap = caixa(r, i, pode), X = r[0] + 49, viva = pode || anima, sug = dc && dc[0] === i && !ap, f = ap ? FUNDO : viva ? TEXTO : APAGADO, [t, ct] = rotulo(T, k), ru = k.id === I.CLONAR ? 0 : I.ruidoDe(T, k.id);
    if (sug) { bloco(r[0], r[1], 88, 3, VERDE); bloco(r[0], r[1], 3, 63, VERDE); }
    centro('L', I.PROGS[k.id].n, X, 168, f); centro('P', t, X, 185, ap ? FUNDO : viva ? ct : APAGADO); centro('P', ru ? '+' + ru + ' alerta' : 'sem alerta', X, 201, ap ? FUNDO : viva ? (ru ? CARMIM : VERDE) : APAGADO);
    centro('P', c.trava === i ? 'travado' : k.cd ? 'espera ' + k.cd : k.lv ? 'nível ' + (k.lv + 1) : '', X, 217, ap ? FUNDO : c.trava === i || k.cd ? OURO : MUDO);
  });
  if (!anima && I.opcoes(T).includes(9)) acao([60, 180, 200, 40], 'esperar', 9);
}
function telaVitoria() {
  cabeca('Acesso obtido', null, S.alerta); figura(S.no.d, 16, 56, 4, APAGADO, APAGADO); let y = 54;
  for (const a of S.achados.slice(-5)) { escreve('G', a, 100, y, OURO); y += 18; }
  centro('P', S.cavou < 3 ? 'cavar traz dados, melhoria ou programa' : 'não sobrou nada aqui', 160, 150, MUDO);
  acao([8, 172, 148, 60], 'sair', 0); const r = [164, 172, 148, 60], pode = S.cavou < 3, ap = caixa(r, 1, pode), risco = S.alerta + I.custoCavar(S) >= 100;
  centro('G', 'cavar mais', 238, 184, ap ? FUNDO : pode ? TEXTO : APAGADO); if (pode) centro('P', risco ? 'você será pego!' : '+' + I.custoCavar(S) + ' de alerta', 238, 206, ap ? FUNDO : OLHO);
}
function telaProg() {
  if (S.novo == null) { cabeca('Programa novo', null, S.alerta); S.oferta.forEach((p, i) => { const q = I.PROGS[p]; linha([8, 54 + i * 70, 304, 64], q.n + (q.r ? ' · +' + q.r + ' alerta' : ''), q.d, i); }); acao([8, 198, 304, 36], 'deixar', 8); }
  else { cabeca('Trocar qual?', 8, S.alerta); centro('P', 'entra ' + I.PROGS[S.novo].n, 160, 52, OURO); S.kit.forEach((k, i) => linha([8, 70 + i * 56, 304, 52], I.PROGS[k.id].n + (k.lv ? ' · nível ' + (k.lv + 1) : ''), I.PROGS[k.id].d, i)); }
}
function telaMel() { cabeca('Melhorar qual?', null, S.alerta); S.kit.forEach((k, i) => linha([8, 56 + i * 60, 304, 52], I.PROGS[k.id].n + ' · nível ' + (k.lv + 1), I.PROGS[k.id].m, i, true, OURO)); }
function telaEvento() {
  cabeca('Evento', null, S.alerta); const e = I.EVENTOS[S.ev.i]; paragrafo('G', e[0], 14, 58, 292, 18, TEXTO); direita('P', S.dados + ' dados', 308, 118, OURO);
  if (S.ev.r != null) { if (S.sorte != null) centro('G', S.sorte ? 'Deu certo!' : 'Deu errado.', 160, 134, S.sorte ? OURO : OLHO); centro('G', S.ev.r || 'nada aconteceu', 160, 158, TEXTO); acao([8, 196, 304, 38], 'seguir', 0); return; }
  const o = I.opcoes(S); [0, 1].forEach(i => { const [n, f] = e[i + 1]; linha([8, 134 + i * 52, 304, 46], n, descreve(f), i, o.includes(i), f.p ? OLHO : MUDO); });
}
function telaMercado() { cabeca('Mercado', null, S.alerta); centro('G', 'você tem ' + S.dados + ' dados', 160, 54, OURO); const o = I.opcoes(S); I.MERCADO.forEach((m, i) => { const r = [8, 78 + i * 39, 304, 35], at = o.includes(i), ap = caixa(r, i, at), c = ap ? FUNDO : at ? TEXTO : APAGADO; escreve('G', m.n, 18, r[1] + 9, c); direita('G', S.comprou.includes(i) ? 'ok' : m.c, 300, r[1] + 9, ap ? FUNDO : at ? OURO : APAGADO); }); acao([8, 198, 304, 36], 'sair', 8); }
function telaProxy() { cabeca('Proxy', null, S.alerta); figura(6, 128, 62, 4, OSSO_D, OURO); centro('G', 'Você some por um tempo.', 160, 140, TEXTO); centro('G', '-' + S.alivio + ' de alerta', 160, 162, VERDE); acao([8, 196, 304, 38], 'seguir', 0); }
function telaFim() {
  const v = S.fim === 'venceu'; cabeca(v ? 'Invasão completa' : 'Rastreado', null); figura(S.c ? S.c.d : S.chefe, 14, 54, 4, v ? APAGADO : TEXTO, v ? APAGADO : OLHO);
  escreve('T', S.pontos + ' pontos', 96, 52, TEXTO); escreve('P', S.novoRecorde ? 'novo recorde!' : 'recorde: ' + M.recorde, 96, 72, S.novoRecorde ? OURO : MUDO);
  escreve('P', contratoDe().n, 96, 90, MUDO); escreve('P', S.simples ? (v ? 'agora os contratos valem!' : 'escolha golpes na hora certa') : !v ? 'derrube o servidor para valer' : S.cumpriu ? 'cumprido: pontos em dobro' : 'não cumprido', 96, 104, S.cumpriu ? OURO : MUDO);
  if (S.ganho != null) { const q = I.PROGS[S.ganho]; bloco(12, 124, 296, 1, BORDA); escreve('G', 'Liberado: ' + q.n, 12, 131, OURO); paragrafo('P', q.d, 12, 149, 296, 13, TEXTO); } else if (v) centro('P', 'próxima invasão no nível ' + M.nivel, 160, 146, MUDO);
  acao([8, 196, 148, 38], 'nova invasão', 21); acao([164, 196, 148, 38], 'início', 23);
}
const TELAS = { KIT: telaKit, MAPA: telaMapa, VITORIA: telaVitoria, PROG: telaProg, MEL: telaMel, EVENTO: telaEvento, MERCADO: telaMercado, PROXY: telaProxy, FIM: telaFim };
function desenha() {
  botoes = []; fb.fill(FUNDO);
  if (antes) telaCombate(antes, true); else if (local === 'INICIO') telaInicio(); else if (local === 'GUIA') telaGuia(); else if (local === 'VERKIT') telaVerKit(); else if (S.tela === 'COMBATE') telaCombate(S, false); else TELAS[S.tela]();
  if (usouBotao && botoes.length) {                    // no aparelho o "voltar" fica por ultimo, para o OK cair na jogada
    botoes.sort((a, b) => (a.r[1] === 0) - (b.r[1] === 0)); if (foco >= botoes.length) foco = 0; const [x, y, w, h] = botoes[foco].r; bloco(x, y, w, 2, OLHO); bloco(x, y + h - 2, w, 2, OLHO); bloco(x, y, 2, h, OLHO); bloco(x + w - 2, y, 2, h, OLHO);
  }
  const d = img.data; for (let i = 0, j = 0; i < fb.length; i++, j += 4) { const c = mistura(fb[i], PRETO, vig[i]); d[j] = (c >> 11) * 255 / 31; d[j + 1] = (c >> 5 & 63) * 255 / 63; d[j + 2] = (c & 31) * 255 / 31; d[j + 3] = 255; }
  cx.putImageData(img, 0, 0); cv.setAttribute('aria-label', 'Tela do jogo: ' + (local === 'JOGO' ? S.tela : local).toLowerCase());
}
function roda() {                                      // mostra os efeitos do turno um a um
  if (!antes) return; const t = performance.now();
  if (t - fxT >= RITMO) { fx = fila.shift() || null; fxT = t; if (!fx) { antes = null; assenta(); desenha(); return; } }
  desenha(); requestAnimationFrame(roda);
}
function assenta() {
  if (S.treino) { if (S.tela !== 'COMBATE') { passo = S.fim === 'venceu' ? 3 : 4; if (passo === 3) { M.guia = true; grava(); } local = 'GUIA'; } return; }
  // depois de cada jogada: fecha a partida ou salva
  if (S.tela === 'FIM' && !S.contada) {
    S.contada = true; M.partidas++; S.novoRecorde = S.pontos > M.recorde; if (S.novoRecorde) M.recorde = S.pontos; if (S.fim === 'venceu') { M.nivel++; M.vitorias++; }
    const falta = I.PROGS.map((_, i) => i).filter(i => !M.lib.includes(i)); S.ganho = falta.length && S.vencidas > 0 ? falta[0] : null; if (S.ganho != null) M.lib = [...M.lib, S.ganho]; M.salvo = null;
  } else if (S.tela !== 'COMBATE' && S.tela !== 'FIM') M.salvo = JSON.parse(JSON.stringify(S));
  grava(); placar();
}
function comeca() { const simples = !M.vitorias; S = I.nova(Math.random() * 2 ** 31 | 0, M.lib, simples ? -8 : M.nivel, simples); local = 'JOGO'; }
function executa(id) {
  if (id !== 8) fugindo = false;
  if (id === 20) { S = JSON.parse(JSON.stringify(M.salvo)); local = 'JOGO'; }
  else if (id === 21 && !M.guia) { local = 'GUIA'; passo = 0; }
  else if (id === 21) comeca();
  else if (id === 26) { if (passo < 2) passo++; else if (passo === 3) comeca(); else { S = I.treino(); local = 'JOGO'; } }
  else if (id === 22) { local = 'GUIA'; passo = 0; } else if (id === 23) local = 'INICIO'; else if (id === 24) local = 'JOGO';
  else if (id === 25) { local = 'JOGO'; I.agir(S, verKit); assenta(); }
  else if (S.tela === 'KIT') { verKit = id; local = 'VERKIT'; }
  else if (S.tela === 'COMBATE' && id === 8 && !fugindo) fugindo = true;
  else {
    fugindo = false; const era = S.tela === 'COMBATE' ? JSON.parse(JSON.stringify(S)) : null, l = I.agir(S, id); if (l === null) return;
    if (era && l.length) { antes = era; fila = l; fx = fila.shift(); fxT = performance.now(); foco = 0; requestAnimationFrame(roda); return; }
    assenta();
  }
  foco = 0; desenha();
}
// ---- entrada: toque na tela, NEXT/OK e teclado
function acha(e) { const q = cv.getBoundingClientRect(), x = (e.clientX - q.left) * LARG / q.width, y = (e.clientY - q.top) * ALT / q.height; for (const b of botoes) if (x >= b.r[0] && x < b.r[0] + b.r[2] && y >= b.r[1] && y < b.r[1] + b.r[3]) return b.id; return -1; }
cv.addEventListener('pointerdown', e => { if (antes) { fxT = 0; return; } usouBotao = false; apertado = acha(e); cv.setPointerCapture(e.pointerId); desenha(); });
cv.addEventListener('pointerup', e => { const a = apertado; apertado = -1; if (a >= 0 && acha(e) === a) executa(a); else if (!antes) desenha(); });
cv.addEventListener('pointercancel', () => { apertado = -1; desenha(); });
function next() { if (antes) { fxT = 0; return; } if (usouBotao) foco = (foco + 1) % Math.max(1, botoes.length); usouBotao = true; desenha(); }
function ok() { if (antes) { fxT = 0; return; } if (!usouBotao) { usouBotao = true; desenha(); return; } if (botoes[foco]) executa(botoes[foco].id); }
$('next').onclick = next; $('ok').onclick = ok;
addEventListener('keydown', e => { if (e.target.closest && e.target.closest('button,summary,a')) return; if (e.key === 'ArrowRight' || e.key === 'n') { next(); e.preventDefault(); } else if (e.key === 'Enter' || e.key === ' ') { ok(); e.preventDefault(); } });
// ---- pagina em volta
function placar() { $('estado').textContent = `${M.partidas} partidas, ${M.vitorias} vencidas, ${M.lib.length} de 16 programas liberados`; $('todos').disabled = M.lib.length === 16; }
$('todos').onclick = () => { M.lib = I.PROGS.map((_, i) => i); grava(); placar(); if (local === 'INICIO') desenha(); $('aviso').textContent = 'Os 16 programas valem a partir da próxima invasão.'; };
let certeza = 0; $('zera').onclick = () => { if (Date.now() - certeza > 4000) { certeza = Date.now(); $('aviso').textContent = 'Isso apaga recorde, nível e partida salva. Clique de novo para confirmar.'; return; } certeza = 0; M = { ...NOVO }; grava(); placar(); S = null; antes = null; local = 'INICIO'; foco = 0; desenha(); $('aviso').textContent = 'Progresso zerado.'; };
const lista = (id, l) => { for (const [a, b] of l) { const d = document.createElement('div'), t = document.createElement('dt'), x = document.createElement('dd'); t.textContent = a; x.textContent = b; d.append(t, x); $(id).append(d); } };
lista('progs', I.PROGS.map(p => [p.n, p.d])); lista('defs', [...I.DEFS, ...I.CHEFES.map(c => ({ ...c, n: c.n + ' (servidor)' }))].map(d => [d.n, d.regra])); lista('conts', I.CONTRATOS.map(c => [c.n, c.d])); lista('conds', I.CONDS.map(c => [c.n, c.d]));
window.jogo = { dica, get S() { return S; }, get botoes() { return botoes; }, executa, get ocupado() { return !!antes; }, pula() { fxT = 0; }, FIG };
placar(); desenha();
}
