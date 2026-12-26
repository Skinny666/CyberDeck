// Telas do Do Zero ao Milhao. Quatro abas fixas embaixo; faixa de contexto (ou dica) em y 38..54; conteudo em 57..197.
{
const M = window.Milhao, A = window.Arte, { cena, arte, mono, TOLDOS } = window.Cena, { LARG, ALT, cor, FUNDO, PAINEL, BORDA, TEXTO, MUDO, APAGADO, OURO, OLHO, CARMIM, VERDE, cv, fb, bloco, largura, escreve, centro, direita, paragrafo, chapa, mostra } = window.D, $ = id => document.getElementById(id);
let S = null, local = 'INICIO', guarda = true, escolha = 0, nasce = false, sel = 0, novo = null, botoes = [], apertado = -1, foco = 0, novoFoco = true, usouBotao = false, andou = false;
const semMovimento = matchMedia('(prefers-reduced-motion: reduce)').matches, CHAVE = 'milhao-2'; let salvo = null; try { salvo = JSON.parse(localStorage.getItem(CHAVE) || 'null'); if (salvo) M.atualiza(salvo); localStorage.setItem(CHAVE + '-teste', '1'); localStorage.removeItem(CHAVE + '-teste'); } catch { guarda = false; }
function grava() { salvo = JSON.parse(JSON.stringify(S)); try { localStorage.setItem(CHAVE, JSON.stringify(S)); } catch { } }
const mil = v => String(Math.abs(v)).replace(/\B(?=(\d{3})+$)/g, '.'), rs = v => (v < 0 ? '-' : '') + 'R$ ' + mil(v), sinal = v => (v < 0 ? '-' : '+') + 'R$ ' + mil(v), P = M.PRODUTOS;
const V = 100, FECHA = 101, FASE = 120, COR = 121, COMPRA = 122, NOVO = 130, CONT = 131, SIM = 132, LARGA = 141, RAMO = 150, EMPRESA = 160, ABA = 200;
const TELAS = ['DIA', 'MERCADO', 'MELHORA', 'MISSAO'], NOMES = ['rua', 'mercado', 'melhorar', 'missões'], LIBERA = [1, 1, 3, 5], PAI = { EQUIP: 2, EMPRESA: 0 }, SEM = ['segunda', 'terça', 'quarta', 'quinta', 'sexta', 'sábado', 'domingo'], dias = n => n === 1 ? '1 dia' : n + ' dias';
const LICOES = ['Freguês paga mais que o mercado.', 'Sem produto, o freguês vai embora.', 'Produtos variados vendem para mais gente.', 'Nem toda notícia muda os preços.', 'Sábado e domingo passa mais gente.', 'Chuva afasta os fregueses.', 'Jornal, rádio e vizinho também erram.', 'Sorvete derrete e flor murcha.'];   // uma por relatorio, no comeco
const conta = (n, um, varios) => `${n} ${Math.abs(n) === 1 ? um : varios}`, aberta = i => S.fase > 0 || S.quebras > 0 || S.dia >= LIBERA[i];
// ---- pecas
function caixa(r, id, ativo = true, borda) { const ap = ativo && apertado === id; chapa(r[0], r[1], r[2], r[3], ap ? TEXTO : PAINEL, ap ? TEXTO : ativo ? borda || MUDO : BORDA, Math.min(8, r[3] >> 2)); if (ativo) botoes.push({ r, id }); return ap; }
function acao(r, a, id, { ativo = true, borda, sub, cs } = {}) { const ap = caixa(r, id, ativo, borda), X = r[0] + (r[2] >> 1), y = r[1] + ((r[3] - (sub ? 33 : 17)) >> 1); centro('G', a, X, y, ap ? FUNDO : ativo ? TEXTO : APAGADO); if (sub) centro('P', sub, X, y + 16, ap ? FUNDO : ativo ? cs || MUDO : APAGADO); }
function cabeca(s, sub, volta) {
  const ap = volta && apertado === V; bloco(0, 0, 320, 37, ap ? CARMIM : PAINEL); let x = 10;
  if (volta) { x = 26; for (let j = 0; j < 7; j++) bloco(8 + Math.abs(3 - j) * 2, 12 + j * 2, 4, 2, ap ? FUNDO : TEXTO); botoes.push({ r: [0, 0, 200, 37], id: V }); }
  escreve('T', s, x, sub ? 1 : 9, ap ? FUNDO : TEXTO, S && local !== 'INICIO' && !(local === 'ESCOLHA' && nasce) ? 208 - x : 300); if (sub) escreve('P', sub, x, 21, ap ? FUNDO : MUDO); bloco(0, 37, 320, 1, BORDA);
  if (S && local !== 'INICIO' && local !== 'CERTEZA' && !(local === 'ESCOLHA' && nasce)) { const meta = M.FASES[S.fase].proxima; direita('T', rs(S.din), 312, 1, OURO); bloco(220, 26, 92, 5, FUNDO); bloco(220, 26, Math.min(92, Math.floor(92 * S.din / meta)), 5, S.din >= meta ? VERDE : OURO); }
}
function faixa(s, d, c = MUDO) { if (d) { bloco(0, 38, 320, 17, VERDE); centro('G', d[1], 160, 38, FUNDO); } else if (s) centro('P', s, 160, 41, c); }
function abas(d) {
  const at = PAI[local] ?? TELAS.indexOf(local); bloco(0, 200, 320, 40, PAINEL); bloco(0, 200, 320, 1, BORDA);
  TELAS.forEach((_, i) => { const x = i * 80, ok = aberta(i), ap = ok && apertado === ABA + i, on = i === at, dica = d && d[0] === ABA + i; if (ap) bloco(x, 200, 80, 40, TEXTO); else if (on) { bloco(x, 200, 80, 40, FUNDO); bloco(x, 200, 80, 3, OURO); } else if (dica) { bloco(x, 200, 80, 3, VERDE); bloco(x, 237, 80, 3, VERDE); bloco(x, 200, 3, 40, VERDE); bloco(x + 77, 200, 3, 40, VERDE); }
    const c = ap ? FUNDO : !ok ? APAGADO : on ? OURO : dica ? VERDE : TEXTO; mono(A.ABAS[i], x + 32, 206, c); centro('P', ok ? NOMES[i] : 'dia ' + LIBERA[i], x + 40, 221, c); if (ok) botoes.push({ r: [x, 200, 80, 40], id: ABA + i });
    if (ok && !on && i === 2 && !S.venceu && S.din >= M.FASES[S.fase].proxima) bloco(x + 52, 204, 6, 6, OLHO); });
}
function varia(p, x, y, ap) { const d = S.preco[p] - S.ontem[p]; if (!d) { bloco(x, y + 3, 6, 2, ap ? FUNDO : MUDO); return; } for (let j = 0; j < 4; j++) bloco(x + 3 - j, d > 0 ? y + j : y + 7 - j, j * 2 + 1, 1, ap ? FUNDO : d > 0 ? OURO : VERDE); }
// ---- dicas: so ensinam os botoes (dias 1 e 2) e avisam o que e' novo; depois ninguem entrega a resposta
function dica() {
  if (!S || S.fase || S.quebras) return null; const tem = S.est.findIndex(q => q > 0), at = PAI[local] ?? TELAS.indexOf(local);
  if (S.dia === 1) {
    if (tem < 0) return local === 'DIA' ? [ABA + 1, 'Vai esfriar. O que vende bem?'] : local === 'MERCADO' ? [0, 'Toque no café para comprar'] : null;
    if (local === 'MERCADO' && S.est[0] < 6 && S.disp[0] && S.din >= S.preco[0]) return [0, 'Segure o dedo: compra mais'];
    return local === 'DIA' ? [FECHA, 'Feche o dia e veja o que muda'] : [ABA, 'Pronto! Volte para a rua'];
  }
  if (S.dia === 2 && S.est[0] && M.lucroDe(S, 0, 1) > 0) return local === 'MERCADO' ? [VENDE, 'Subiu! Segure aqui e venda'] : [ABA + 1, 'Deu certo? Veja no mercado'];
  if (S.dia === 2 && local === 'DIA' && tem < 0) return [ABA + 1, 'Agora é com você: leia e pense'];
  if (S.dia >= 3 && S.dia <= 6 && !S.eq.some(x => x) && at !== 2 && [0, 1, 2, 3].some(e => M.podeEquip(S, e))) return [ABA + 2, 'Novo: melhore o negócio'];
  if (S.dia >= 5 && S.dia <= 7 && local === 'DIA' && !S.missao && !S.feitas && S.ofertas.length) return [ABA + 3, 'Novo: gente com pedidos']; return null;
}
const marca = (d, id) => d && d[0] === id ? VERDE : null;
// ---- fora do jogo
function telaInicio() {
  cabeca('Do Zero ao Milhão'); const s = S; S = salvo || M.nova(1, 0); cena(S); S = s;
  if (salvo) { centro('G', `${M.nome(salvo)} · há ${dias(salvo.dia)} · ${rs(salvo.din)}`, 160, 134, OURO); centro('P', guarda ? 'jogo salvo, pode sair quando quiser' : 'este navegador não deixa salvar', 160, 153, guarda ? VERDE : OLHO); acao([8, 172, 180, 60], 'continuar', CONT); acao([194, 172, 118, 60], 'novo jogo', NOVO); }
  else { centro('G', 'Comece pequeno, escolha seu negócio.', 160, 138, TEXTO); centro('G', 'Termine na bolsa de valores.', 160, 155, TEXTO); acao([8, 182, 304, 50], 'começar com R$ 100', SIM); }
}
function telaCerteza() { cabeca('Novo jogo'); centro('G', 'Isso apaga o jogo atual:', 160, 84, TEXTO); centro('G', `${M.nome(salvo)} · há ${dias(salvo.dia)} · ${rs(salvo.din)}`, 160, 106, OURO); acao([8, 172, 148, 60], 'voltar', V); acao([164, 172, 148, 60], 'apagar', SIM, { borda: OLHO }); }
// ---- abas
function telaDia(d) {
  const falta = S.vence - S.dia; cabeca(M.nome(S), (S.dia === 1 ? 'abriu hoje' : 'há ' + dias(S.dia)) + (S.dia < 6 && !S.fase ? '' : !M.aluguel(S) ? ' · sem aluguel' : falta ? ' · aluguel em ' + falta : ' · aluguel hoje'), true); cena(S); if (d) faixa('', d);
  else { const ap = apertado === EMPRESA; bloco(4, 42, 13, 13, ap ? TEXTO : FUNDO); centro('P', 'i', 11, 41, ap ? FUNDO : OURO); }
  const f = n => { const [a, t] = S.fontes[n]; return S.eq[3] > 1 && t ? Math.round(100 * a / t) + '%' : ''; };
  if (S.not.length === 1) { const n = S.not[0]; mono(A.FONTES[n.f], 10, 134, OURO); escreve('P', M.FONTES[n.f].n + (f(n.f) ? ` · acerta ${f(n.f)}` : ''), 28, 132, OURO); escreve('P', M.NOTICIAS[n.i][0], 28, 146, TEXTO, 286); }
  else S.not.forEach((n, i) => { mono(A.FONTES[n.f], 10, 133 + i * 15, OURO); escreve('P', M.NOTICIAS[n.i][0], 28, 132 + i * 15, TEXTO, 262); direita('P', f(n.f), 314, 132 + i * 15, OURO); });
  const vazio = !M.carga(S); acao([8, 162, 304, 35], 'fechar o dia', FECHA, { borda: marca(d, FECHA), sub: vazio ? 'você não tem nada para vender' : (M.fregueses(S) === 1 ? 'quase ninguém na rua hoje' : `${SEM[M.semana(S)]} · uns ${M.fregueses(S)} fregueses`), cs: vazio ? OLHO : MUDO }); botoes.push({ r: [0, 38, 320, 92], id: EMPRESA }); abas(d);
}
// mercado: o caminhao do fornecedor em cima, a sua prateleira embaixo. Tocou em cima compra, embaixo vende; segurar repete.
// Entre os dois fica a faixa das etiquetas, que nao e' botao: o toque do aparelho erra na vertical.
const VENDE = 20, CREME = cor(0xF2EADC), ESCURO = cor(0x2A1A08), MURCHO = { 1: [0xB99AA0, 0xCDBFB4, 0x7A6248], 2: [0x8A6A4A, 0xB09A6A, 0x6A6438] };
const ENSINA = [[1, 'Oferta: só hoje e são poucos'], [2, 'Vence hoje: venda ou perde'], [4, 'A sombra é o pedido da missão']];
let recado = null, cai = null, ensinando = 0;
const pede = p => { const m = S.missao; return !m ? 0 : m.t === 'entrega' ? (m.p === p ? m.n : 0) : m.t === 'var' ? m.n : 0; };
function sombra(d, x, y, e) { d.a.split('|').forEach((l, j) => { for (let i = 0; i < l.length; i++) if (l[i] !== '.') bloco(x + i * e, y + j * e, e, e, cor(0x6A4E3A)); }); }
function etiqueta(s, x, y, fundo, c) { const w = largura('P', s) + 5; bloco(x, y, w, 13, fundo); escreve('P', s, x + 3, y, c); return w; }
// n produtos lado a lado (barraca, 32 px) ou em quadradinhos (loja, 16 px); velhos vem murchos; falta = sombras da missao
function monte(p, x, w, chao, n, velhos, falta, linhas) {
  const L = w < 60, tot = L ? 2 * linhas : 3, q = Math.min(tot - (falta > 0 ? 1 : 0), L ? Math.ceil(n / 2) : n), v = velhos ? Math.max(1, Math.round(q * velhos / n)) : 0, f = falta > 0 ? Math.max(1, Math.min(tot - q, L ? Math.ceil(falta / 2) : falta)) : 0, m = Math.min(tot, q + f);
  for (let k = m - 1; k >= 0; k--) { const X = L ? x + 3 + (k & 1) * 18 : x + 3 + k * 17, Y = L ? chao - 16 - (k >> 1) * 17 : chao - 32 - (k & 1) * 4, e = L ? 1 : 2; if (k >= q) sombra(A.PROD[p], X, Y, e); else arte(k < v ? { a: A.PROD[p].a, c: MURCHO[p] } : A.PROD[p], X, Y, e); }
}
function telaMercado(d) {
  const n = M.nProds(S), w = 320 / n, L = n > 4, cad = S.eq[3] > 0, tem = b => b === 1 ? S.oferta : b === 2 ? [1, 2].some(p => M.vence(S, p)) : S.missao && [...Array(n).keys()].some(p => pede(p) > S.est[p]);
  if (!d && !ensinando) { const e = ENSINA.find(([b]) => !(S.viu & b) && tem(b)); if (e) { ensinando = e[0]; S.viu |= e[0]; } } const licao = !d && ensinando ? ENSINA.find(e => e[0] === ensinando)[1] : null;
  cabeca('Mercado', recado || (L && licao) || `espaço ${M.carga(S)} de ${M.espaco(S)}`); if (recado || (L && licao)) { bloco(10, 21, 206, 15, PAINEL); escreve('P', recado || licao, 10, 21, recado ? OLHO : VERDE); }
  bloco(0, 38, 320, 54, cor(0x7A8896)); for (let i = 0; i < 40; i++) bloco(i * 8, 45, 1, 45, cor(0x6C7A88)); bloco(0, 134, 320, 47, cor(0x3A2618)); for (let i = 0; i < 4; i++) bloco(0, 143 + i * 11, 320, 1, cor(0x2E1D12)); bloco(0, 185, 320, 15, cor(0x6A4122));
  for (let p = 0; p < n; p++) {
    const x = p * w, cx = x + (w >> 1), q = S.est[p], v = S.disp[p], pr = S.preco[p], of = S.oferta && S.oferta.p === p, vc = M.vence(S, p), qr = pede(p), falta = Math.max(0, qr - q);
    if (apertado === p) bloco(x, 45, w, 47, cor(0xA8B6C4)); if (apertado === VENDE + p) bloco(x, 134, w, 47, cor(0x6A4A30)); if (p) { bloco(x, 45, 1, 47, cor(0x55636F)); bloco(x, 134, 1, 47, cor(0x24170D)); }
    if (v) { monte(p, x, w, 90, v, 0, 0, 1); if (L) monte(p, x, w, 90, v, 0, 0, 2); const s = String(v), l = largura('P', s) + 5; etiqueta(s, L ? x + 2 : x + w - l - 2, L ? 45 : 77, cor(0x20262E), CREME); } else centro('P', L ? '-' : 'acabou', cx, 64, cor(0x3A4450));
    if (q || falta) { const dois = L && (vc || falta); monte(p, x, w, 183, q, vc, falta, dois ? 1 : 2); }
    if (L) { let y = 134; if (q) { etiqueta(String(q), x + 2, y, OURO, FUNDO); y += 15; } if (vc) etiqueta(vc + '!', x + 2, y, OLHO, TEXTO); else if (falta) etiqueta('+' + falta, x + 2, y, cor(0x24170D), OURO); }
    else { if (vc) etiqueta('vence hoje', x + 2, 134, OLHO, TEXTO); const s = qr ? `${q}/${qr}` : String(q); if (q || qr) etiqueta(s, x + w - largura('P', s) - 7, 168, falta ? cor(0x24170D) : OURO, falta ? OURO : FUNDO); }
    // etiqueta de preco, pendurada entre o caminhao e a prateleira
    const tw = L ? 36 : 64, tx = cx - (tw >> 1), ty = L ? 104 : 110, s = (L ? '' : 'R$ ') + pr, fd = of ? cor(0xC23A2E) : CREME, c = of ? CREME : ESCURO, dl = pr - S.ontem[p]; if (!L) centro('P', of ? 'oferta!' : P[p].n, cx, 95, of ? OLHO : MUDO); else bloco(cx, 95, 1, 9, MUDO);
    chapa(tx, ty, tw, 19, fd, fd, 4); centro(L ? 'P' : 'G', s, L ? cx : cx - 4, ty + (L ? 1 : 1), c); if (dl && !of) { const k = dl > 0 ? cor(0xC23A2E) : cor(0x2F7D4F); if (L) for (let j = 0; j < 3; j++) bloco(cx - j, ty + (dl > 0 ? 14 + j : 16 - j), j * 2 + 1, 1, k); else for (let j = 0; j < 4; j++) bloco(cx + (largura('G', s) >> 1) + 3 - j, dl > 0 ? ty + 7 + j : ty + 10 - j, j * 2 + 1, 1, k); }
    if (cad) { const X = tx + 2, W = tw - 4, pos = Math.max(0, Math.min(W - 3, Math.round((pr / P[p].base - 0.4) / 1.6 * (W - 3)))); bloco(X, 131, W, 1, APAGADO); bloco(X + Math.round(0.375 * (W - 3)) + 1, 130, 1, 3, MUDO); bloco(X + pos, 129, 3, 4, OURO); }   // caderno: barato a esquerda, normal no risco, caro a direita
    if (q) { const l = M.lucroDe(S, p, 1); centro('P', L ? (l > 0 ? '+' : '') + l : l < 0 ? 'perde ' + -l : l ? 'lucro ' + l : 'sem lucro', cx, 186, l < 0 ? cor(0xFF9AA0) : l ? cor(0xB4E8BE) : cor(0xC9B8A4)); }
    botoes.push({ r: [x, 38, w, 56], id: p, t: !v }); botoes.push({ r: [x, 134, w, 66], id: VENDE + p, t: !q });
    const m = marca(d, p) || marca(d, VENDE + p); if (m) { const [y, h] = d[0] < VENDE ? [55, 37] : [134, 66]; bloco(x, y, w, 2, m); bloco(x, y + h - 2, w, 2, m); bloco(x, y, 2, h, m); bloco(x + w - 2, y, 2, h, m); }
  }
  bloco(0, 183, 320, 3, cor(0x9A6538)); bloco(0, 90, 320, 4, cor(0x3A4450));
  for (let i = 0; i < 32; i++) { bloco(i * 10, 38, 10, 5, i & 1 ? CREME : cor(0xD6414D)); bloco(i * 10 + 1, 43, 8, 2, i & 1 ? CREME : cor(0xD6414D)); }
  if (cai) { const f = Math.min(1, (performance.now() - cai.t) / 170), a = 60, b = L ? 162 : 148, y = Math.round(cai.d > 0 ? a + (b - a) * f * f : b - (b - a) * f * (2 - f)), e = L ? 1 : 2, x = cai.p * w + (w >> 1) - 8 * e; arte(A.PROD[cai.p], x, y, e); }
  if (d) faixa('', d); else if (licao && !L) faixa('', [0, licao]); abas(d);
}
function quadro() { if (!cai) return; if (performance.now() - cai.t >= 170) cai = null; desenha(); if (cai) requestAnimationFrame(quadro); }
function mexe(id, q) {                                  // compra ou vende; devolve se deu
  const p = id % VENDE, compra = id < VENDE, ok = compra ? M.compra(S, p, q) > 0 : M.vende(S, p, q) != null;
  recado = ok ? null : !compra ? 'você não tem ' + P[p].pl : !S.disp[p] ? 'acabou por hoje' : !M.livre(S) ? 'prateleira cheia' : 'falta dinheiro';
  if (ok && !semMovimento) { const parado = !cai; cai = { p, d: compra ? 1 : -1, t: performance.now() }; if (parado) requestAnimationFrame(quadro); } return ok;
}
const curto = v => v >= 10000 ? Math.round(v / 1000) + ' mil' : rs(v), SOBE = ['Abrir algo maior', 'Virar gigante', 'Entrar na bolsa'];
function pinos(x, y, e, ap) { for (let i = 0; i < M.EQUIP[e].max; i++) bloco(x + i * 7, y, 5, 3, i < S.eq[e] ? (ap ? FUNDO : OURO) : BORDA); }
function telaMelhora(d) {
  cabeca('Melhorar', 'tudo aparece na rua'); faixa('toque para ver o que muda', d); const l = M.EQUIP.map((_, e) => e).filter(e => M.temEquip(S, e)), k = l.length / 2, w = Math.floor((304 - (k - 1) * 4) / k), meta = M.FASES[S.fase].proxima, ok = S.din >= meta && !S.venceu;
  l.forEach((e, i) => { const x = 8 + (i % k) * (w + 4), y = 57 + Math.floor(i / k) * 53, q = M.EQUIP[e], cheio = S.eq[e] >= q.max, pode = M.podeEquip(S, e), ap = caixa([x, y, w, 51], e, true, pode ? OURO : BORDA), pre = cheio ? 'máximo' : curto(M.custo(S, e)), cp = ap ? FUNDO : cheio ? VERDE : pode ? OURO : MUDO;
    if (k < 4) { arte(A.EQUIP[e], x + 4, y + 9, 2); escreve('P', q.n, x + 40, y + 5, ap ? FUNDO : TEXTO); escreve('P', pre, x + 40, y + 20, cp); pinos(x + 40, y + 39, e, ap); } else { arte(A.EQUIP[e], x + 20, y + 2, 2); centro('P', pre, x + 37, y + 35, cp); } });
  const ap = caixa([8, 163, 252, 34], FASE, ok, VERDE), c = ap ? FUNDO : ok ? TEXTO : MUDO; escreve('G', S.venceu ? 'Você chegou lá!' : SOBE[S.fase], 18, 171, c); if (!S.venceu) direita('G', rs(meta), 250, 171, ap ? FUNDO : ok ? VERDE : MUDO);
  const a2 = caixa([264, 163, 48, 34], COR); centro('P', 'cor', 288, 164, a2 ? FUNDO : TEXTO); bloco(274, 180, 28, 10, cor(TOLDOS[S.cor % 5])); abas(d);
}
function telaEquip(d) {
  const e = sel, q = M.EQUIP[e], n = S.eq[e], cheio = n >= q.max, pode = M.podeEquip(S, e); cabeca(q.n, `nível ${n} de ${q.max}`, true); arte(A.EQUIP[e], 14, 50, 4); paragrafo('G', q.d, 92, 48, 218, 17, TEXTO);
  if (cheio) escreve('G', M.efeito(S, e, n), 92, 100, VERDE); else { escreve('P', 'agora', 92, 86, MUDO); escreve('G', M.efeito(S, e, n), 146, 85, MUDO); escreve('P', 'depois', 92, 106, OURO); escreve('G', M.efeito(S, e, n + 1), 146, 105, OURO); }
  acao([8, 140, 304, 55], cheio ? 'já está no máximo' : 'comprar por ' + rs(M.custo(S, e)), COMPRA, { ativo: pode, borda: OURO, sub: cheio ? '' : pode ? 'aparece na rua na hora' : 'faltam ' + rs(M.custo(S, e) - S.din) }); abas(d);
}
function telaNovo() { cabeca(M.EQUIP[novo].n + '!', 'nível ' + S.eq[novo]); cena(S, novo); centro('G', M.efeito(S, novo, S.eq[novo] - 1) + ' > ' + M.efeito(S, novo, S.eq[novo]), 160, 140, OURO); centro('P', M.EQUIP[novo].d, 160, 160, MUDO); acao([8, 184, 304, 50], 'ficou ótimo', SIM); }
const prazo = m => S.dia >= m.ate ? 'último dia!' : `faltam ${dias(m.ate - S.dia + 1)}`, premio = m => m.eq != null ? 'ganhe: ' + M.EQUIP[m.eq].n + ' +1' : 'ganhe ' + rs(m.paga), pedido = m => m.t === 'entrega' ? `Levar ${m.n} ${P[m.p].pl}` : m.t === 'lucro' ? `Lucrar ${rs(m.v)} num dia` : m.t === 'freg' ? `Atender ${m.n} fregueses` : `Ter ${m.n} de cada produto`;
const feito = m => m.t === 'entrega' ? `você tem ${S.est[m.p]} de ${m.n}` : m.t === 'lucro' ? `lucro de hoje: ${rs(S.lucroDia)}` : m.t === 'freg' ? `já atendeu ${m.tem} de ${m.n}` : (n => (n === 1 ? 'falta ' : 'faltam ') + conta(n, 'produto', 'produtos'))(S.est.slice(0, M.nProds(S)).filter(q => q < m.n).length);
const figura = (m, x, y, e) => arte(m.t === 'entrega' ? A.PROD[m.p] : A.EQUIP[{ lucro: 3, freg: 1, var: 0 }[m.t]], x, y, e);
function telaMissao(d) {
  const m = S.missao; cabeca('Missões', S.feitas ? conta(S.feitas, 'cumprida', 'cumpridas') : 'nenhuma cumprida ainda');
  if (m) { figura(m, 14, 54, 4); escreve('P', M.GENTE[m.quem] + ' pediu:', 92, 50, MUDO); paragrafo('G', pedido(m), 92, 66, 218, 17, TEXTO); escreve('P', prazo(m), 92, 86, S.dia === m.ate ? OLHO : MUDO); escreve('G', premio(m), 92, 102, OURO);
    centro('G', feito(m), 108, 150, TEXTO); centro('P', 'o prêmio vem sozinho', 108, 170, MUDO); acao([212, 144, 100, 52], 'desistir', LARGA); }
  else { faixa(S.ofertas.length ? 'escolha uma · não tem multa' : 'novos pedidos amanhã', d); S.ofertas.forEach((o, i) => { const y = 57 + i * 71, ap = caixa([8, y, 304, 69], i), f = c => ap ? FUNDO : c; figura(o, 16, y + 10, 3); escreve('P', M.GENTE[o.quem] + ` · ${o.ate - S.dia + 1} dias`, 76, y + 7, f(MUDO)); escreve('G', pedido(o), 76, y + 23, f(TEXTO), 230); escreve('G', premio(o), 76, y + 43, f(OURO), 230); }); }
  abas(d);
}
// ---- entre um dia e outro
function telaRelatorio() {
  const r = S.rel, n = r.fase ? 8 : 4; cabeca('Fim do dia ' + r.dia, ['fez sol', 'fez frio', 'fez calor', 'choveu'][r.clima]);
  for (let p = 0; p < n; p++) { const x = 8 + (p & 3) * 78, y = 42 + (p >> 2) * 21; arte(A.PROD[p], x, y, 1); escreve('G', String(S.preco[p]), x + 21, y, TEXTO); varia(p, x + 26 + largura('G', String(S.preco[p])), y + 5); }
  let y = 42 + (n >> 2) * 21 + 3; bloco(8, y, 304, 1, BORDA); y += 4; const l = [];
  if (r.quebrou) l.push(['Faltou dinheiro para o aluguel.', '', OLHO], [r.fase ? 'Você volta para um lugar menor.' : 'Você recomeça com o que restou.', '', TEXTO]);
  for (const k of r.not) { const nada = !M.efeitos(k.i).length; l.push([M.FONTES[k.f].n + (nada ? ': a notícia não mudou nada' : k.certa ? ': a notícia se confirmou' : ': a notícia era furada'), '', nada ? MUDO : k.certa ? VERDE : OLHO]); }
  l.push([r.vend ? `${r.vend} de ${r.freg} fregueses ${r.vend === 1 ? 'comprou' : 'compraram'}` : `nenhum dos ${r.freg} fregueses comprou`, r.ganho ? sinal(r.ganho) : '', r.vend ? VERDE : MUDO]); for (const [p, n] of r.estragou || []) l.push([p === 1 ? conta(n, 'sorvete derreteu', 'sorvetes derreteram') : conta(n, 'flor murchou', 'flores murcharam'), '', OLHO]);
  if (r.falta >= 0 && l.length < 6) l.push([`queriam ${P[r.falta].pl} e não tinha`, '', OURO]); if (r.feito) l.push([`a máquina fez ${r.feito} camisetas`, '', VERDE]);
  if (r.renda) l.push(['os moradores pagaram', sinal(r.renda), VERDE]); if (r.aluguel && !r.quebrou) l.push(['aluguel' + (r.vendeu ? ` (vendeu ${conta(r.vendeu, 'item', 'itens')})` : ''), sinal(-r.aluguel), OLHO]); if (r.falhou) l.push(['o prazo da missão acabou', '', OLHO]);
  const pas = Math.min(18, Math.floor((192 - y) / l.length)); for (const [a, b, c] of l) { escreve('P', a, 10, y, b ? TEXTO : c, b ? 225 : 304); if (b) direita('G', b, 312, y - 1, c); y += pas; }
  const li = !r.fase && !S.quebras && LICOES[r.dia - 1]; if (li && y < 160) { chapa(8, 162, 304, 28, PAINEL, BORDA, 6); centro('P', li, 160, 169, VERDE); }
  acao([8, 196, 304, 38], `começar o dia ${S.dia}`, SIM);
}
function telaImprevisto() {
  const e = M.IMPREVISTOS[S.imp.i], k = M.FASES[S.fase].k, r = S.imp.r; cabeca('Imprevisto', 'dia ' + S.dia); paragrafo('G', e[0], 12, 48, 296, 18, TEXTO);
  if (r) { const l = []; if (r.v) l.push([sinal(r.v), r.v < 0 ? OLHO : OURO]); if (r.perdeu) l.push([`perdeu ${r.perdeu} ${r.perdeu === 1 ? 'item' : 'itens'}`, OLHO]); if (r.freg) l.push([`${r.freg > 0 ? '+' : ''}${conta(r.freg, 'freguês', 'fregueses')} hoje`, r.freg > 0 ? VERDE : OLHO]); if (!l.length) l.push(['nada mudou', MUDO]); if (r.bom != null) centro('G', r.bom ? 'Deu certo!' : 'Deu errado.', 160, 100, r.bom ? VERDE : OLHO); l.forEach(([t, c], i) => centro('T', t, 160, 124 + i * 24, c)); acao([8, 184, 304, 50], 'seguir', SIM); return; }
  const ds = x => { const l = []; if (x.custo) l.push('custa ' + rs(x.custo * k)); if (x.p) l.push(x.custo ? 'pode não funcionar' : 'pode dar certo ou errado'); else { if (x.d) l.push(sinal(x.d * k)); if (x.freg) l.push(x.freg > 0 ? 'atrai gente' : 'afasta gente'); } return l.join(' · ') || 'nada acontece'; };
  [0, 1].forEach(i => { const [n, x] = e[i + 1], y = 100 + i * 69, ap = caixa([8, y, 304, 65], i); escreve('G', n, 22, y + 14, ap ? FUNDO : TEXTO); escreve('P', ds(x), 22, y + 35, ap ? FUNDO : x.p ? OURO : MUDO, 284); });
}
function telaAviso() { const m = S.aviso.m; cabeca('Missão cumprida!'); figura(m, 128, 48, 4); centro('P', M.GENTE[m.quem] + ' agradece', 160, 120, MUDO); centro('G', pedido(m), 160, 136, TEXTO); centro('T', m.eq != null ? M.EQUIP[m.eq].n + ' subiu!' : sinal(m.paga), 160, 156, OURO); acao([8, 184, 304, 50], 'obrigado', SIM); }
function telaFase() { const f = S.fase, al = M.aluguel(S); cabeca(M.nome(S) + '!', 'você cresceu em ' + dias(S.dia)); cena(S); centro('G', f === 1 ? 'Livro, camiseta, brinquedo e fone' : 'Máquina que faz camisetas', 160, 134, TEXTO); centro('G', f === 1 ? 'Vitrine e moto para comprar' : 'Caminhão para outras cidades', 160, 150, TEXTO); centro('P', al ? `aluguel de ${rs(al)} a cada 5 dias` : 'aqui não tem aluguel', 160, 168, OURO); acao([8, 188, 304, 46], 'abrir as portas', SIM); }
function telaFim() { cabeca('Você chegou lá!'); cena(S); centro('T', 'Sua empresa vale R$ 1 milhão', 160, 133, OURO); centro('P', `${S.dia} dias · ${S.atendidos} fregueses · ${S.feitas} missões`, 160, 158, MUDO); acao([8, 184, 148, 50], 'continuar', SIM); acao([164, 184, 148, 50], 'início', V); }
// ---- motor
// escolha do ramo: no comeco e a cada fase. A rua mostra a previa do que foi tocado
function telaEscolha() {
  const f = nasce ? 0 : S.fase + 1, base = nasce ? M.nova(1) : S, X = { ...base, fase: f, ramo: escolha, clima: 0, est: base.est.some(q => q) ? base.est : [1, 1, 1, 1, 0, 0, 0, 0] }, al = M.aluguel(X), re = M.renda(X);
  cabeca(nasce ? 'Qual vai ser o negócio?' : 'O que abrir?', nasce ? 'toque para ver cada um' : 'custa ' + rs(M.FASES[S.fase].proxima), true); cena(X);
  M.RAMOS.forEach((r, i) => { const x = 8 + i * 102, on = i === escolha, ap = caixa([x, 133, 100, 32], RAMO + i, true, on ? OURO : BORDA); centro('G', r.n[f], x + 50, 140, ap ? FUNDO : on ? OURO : TEXTO); });
  const [bom, ruim] = [['Passa mais gente na porta.', `Aluguel de ${rs(al)} a cada 5 dias.`], ['Sem aluguel e a chuva não atrapalha.', 'Cabe menos mercadoria.'], [`Moradores pagam ${rs(re)} todo dia.`, `Passa menos gente. Aluguel de ${rs(al)}.`]][escolha];
  centro('P', bom, 160, 167, VERDE); centro('P', ruim, 160, 181, OURO); acao([8, 198, 304, 38], (nasce ? 'começar: ' : 'abrir: ') + M.RAMOS[escolha].n[f], SIM);
}
function telaEmpresa(d) {                               // a historia: ha quantos dias existe e quanto durou cada fase
  cabeca('Sua empresa', M.nome(S), true); centro('T', S.dia === 1 ? 'Abriu hoje' : 'Aberta há ' + dias(S.dia), 160, 42, OURO); const L = S.linha, larg = 304 / S.dia; let x = 8;
  L.forEach(([ini, f, r], i) => { const fim = i + 1 < L.length ? L[i + 1][0] : S.dia + 1, w = i + 1 < L.length ? Math.max(4, Math.round((fim - ini) * larg)) : 312 - x; bloco(x, 68, w - 2, 9, cor(TOLDOS[(f * 2 + r + 1) % 5])); x += w; const X = 8 + (i & 1) * 154, y = 83 + (i >> 1) * 16; bloco(X, y + 3, 7, 7, cor(TOLDOS[(f * 2 + r + 1) % 5])); escreve('P', `${M.nome(S, f, r)}: ${dias(fim - ini)}`, X + 12, y, TEXTO, 140); });
  [['fregueses atendidos', mil(S.atendidos)], ['missões cumpridas', mil(S.feitas)], ['melhor dia', rs(S.melhor)], ['tudo vale hoje', rs(M.patrimonio(S))]].forEach(([a, b], i) => { const y = 120 + i * 19; escreve('P', a, 10, y, MUDO); direita('G', b, 310, y - 2, i === 3 ? OURO : TEXTO); bloco(8, y + 15, 304, 1, BORDA); }); abas(d);
}
const fora = () => local === 'INICIO' || local === 'CERTEZA' || (local === 'ESCOLHA' && nasce), noDia = () => S && !fora() && local !== 'NOVO' && local !== 'ESCOLHA' && S.tela === 'DIA' && !S.aviso;
function desenha() {
  const eraFoco = botoes[foco]?.id; botoes = []; fb.fill(FUNDO); const d = noDia() ? dica() : null;
  if (local === 'INICIO') telaInicio(); else if (local === 'CERTEZA') telaCerteza(); else if (local === 'ESCOLHA') telaEscolha(); else if (S.aviso) telaAviso(); else if (S.tela !== 'DIA') ({ RELATORIO: telaRelatorio, IMPREVISTO: telaImprevisto, FASE: telaFase, FIM: telaFim })[S.tela](); else ({ DIA: telaDia, MERCADO: telaMercado, MELHORA: telaMelhora, EQUIP: telaEquip, EMPRESA: telaEmpresa, MISSAO: telaMissao, NOVO: telaNovo })[local](d);
  if (usouBotao && botoes.length) {                   // ordem do NEXT: conteudo, abas, rua, voltar; zona vazia do mercado so responde a toque
    botoes = botoes.filter(b => !b.t || (!novoFoco && b.id === eraFoco)); if (local === 'MERCADO') botoes.sort((a, b) => a.id - b.id);
    const o = b => b.id >= ABA ? 1 : b.id === V && !b.r[1] ? 3 : b.id === EMPRESA ? 2 : 0; botoes.sort((a, b) => o(a) - o(b)); if (novoFoco) { foco = d ? Math.max(0, botoes.findIndex(b => b.id === d[0])) : 0; novoFoco = false; } else { const k = botoes.findIndex(b => b.id === eraFoco); if (k >= 0 && !andou) foco = k; } andou = false; if (foco >= botoes.length) foco = 0;
    const [x, y, w, h] = botoes[foco].r; bloco(x, y, w, 2, OLHO); bloco(x, y + h - 2, w, 2, OLHO); bloco(x, y, 2, h, OLHO); bloco(x + w - 2, y, 2, h, OLHO);
  }
  mostra();
}
function executa(id) {
  const onde = () => local + (S ? S.tela + !!S.aviso : ''), antes = onde(), t = S && S.tela, comeca = () => { nasce = true; escolha = 0; local = 'ESCOLHA'; };
  recado = null; if (local === 'MERCADO' && id >= ABA) ensinando = 0;
  if (local === 'INICIO') { if (id === CONT) { S = JSON.parse(JSON.stringify(salvo)); local = 'DIA'; } else if (id === NOVO) local = 'CERTEZA'; else comeca(); }
  else if (local === 'CERTEZA') { if (id === V) local = 'INICIO'; else comeca(); }
  else if (local === 'ESCOLHA') { if (id >= RAMO) escolha = id - RAMO; else if (id === V) local = nasce ? 'INICIO' : 'MELHORA'; else if (nasce) { S = M.nova(Math.random() * 2 ** 31 | 0, escolha); nasce = false; local = 'DIA'; } else { M.sobe(S, escolha); local = 'DIA'; } }
  else if (S.aviso) { delete S.aviso; if (S.tela === 'DIA') local = 'DIA'; }
  else if (t === 'RELATORIO') { M.segue(S); local = 'DIA'; } else if (t === 'FASE') { S.tela = 'DIA'; local = 'DIA'; } else if (t === 'FIM') { S.tela = 'DIA'; local = id === V ? 'INICIO' : 'DIA'; if (id === V) grava(); }
  else if (t === 'IMPREVISTO') { if (S.imp.r) S.tela = 'DIA'; else M.responde(S, id); }
  else if (local === 'NOVO') { novo = null; local = 'MELHORA'; }
  else if (id >= ABA) { if (aberta(id - ABA)) local = TELAS[id - ABA]; }
  else if (id === V) { if (local === 'DIA') { grava(); local = 'INICIO'; } else local = TELAS[PAI[local] ?? 0]; }
  else if (id === EMPRESA) local = 'EMPRESA';
  else if (id === FECHA) M.fecha(S);
  else if (local === 'MERCADO') mexe(id, 1);
  else if (local === 'MELHORA') { if (id === FASE) { if (S.fase === 2) M.sobe(S); else { nasce = false; escolha = S.ramo; local = 'ESCOLHA'; } } else if (id === COR) S.cor = (S.cor + 1) % 5; else { sel = id; local = 'EQUIP'; } }
  else if (local === 'EQUIP') { if (id === COMPRA && M.equipa(S, sel)) { novo = sel; local = 'NOVO'; } }
  else if (local === 'MISSAO') { if (id === LARGA) S.missao = null; else M.aceita(S, id); }
  if (S && !fora()) grava(); if (antes !== onde() || (S && !fora() && S.dia <= 2 && local === 'MERCADO' && usouBotao && dica()?.[0] !== botoes[foco]?.id)) novoFoco = true; desenha();
}
function acha(e) { const q = cv.getBoundingClientRect(), x = (e.clientX - q.left) * LARG / q.width, y = (e.clientY - q.top) * ALT / q.height; for (const b of botoes) if (x >= b.r[0] && x < b.r[0] + b.r[2] && y >= b.r[1] && y < b.r[1] + b.r[3]) return b.id; return -1; }
// segurar no mercado: repete e acelera; para sozinho quando acaba, enche, falta dinheiro ou a missao se cumpre
let relogio = 0, repetiu = 0;
function solta() { clearTimeout(relogio); relogio = 0; const r = repetiu; repetiu = 0; return r; }
function segura(id) { solta(); if (local !== 'MERCADO' || id < 0 || id >= VENDE + 8) return; const passo = () => { if (local !== 'MERCADO' || S.aviso) return; repetiu++; const q = repetiu < 6 ? 1 : repetiu < 14 ? 1 + 2 * S.fase : 2 + 6 * S.fase, ok = mexe(id, q); if (ok) grava(); if (S.aviso) { apertado = -1; novoFoco = true; } desenha(); if (ok && !S.aviso) relogio = setTimeout(passo, 120); }; relogio = setTimeout(passo, 380); }
cv.addEventListener('pointerdown', e => { if (usouBotao) { usouBotao = false; desenha(); } apertado = acha(e); cv.setPointerCapture(e.pointerId); segura(apertado); desenha(); });
cv.addEventListener('pointerup', e => { const a = apertado, r = solta(); apertado = -1; if (!r && a >= 0 && acha(e) === a) executa(a); else desenha(); });
cv.addEventListener('pointercancel', () => { solta(); apertado = -1; desenha(); });
cv.addEventListener('contextmenu', e => e.preventDefault());
function next() { andou = true; if (usouBotao) foco = (foco + 1) % Math.max(1, botoes.length); usouBotao = true; desenha(); }
function ok() { if (!usouBotao) { usouBotao = true; novoFoco = true; desenha(); return; } if (botoes[foco]) executa(botoes[foco].id); }
$('next').onclick = next; $('ok').onclick = () => { if (!segurouOk) ok(); segurouOk = false; };
let segurouOk = false; $('ok').addEventListener('pointerdown', () => { segurouOk = false; if (usouBotao && botoes[foco]) segura(botoes[foco].id); }); for (const ev of ['pointerup', 'pointercancel', 'pointerleave']) $('ok').addEventListener(ev, () => { if (solta()) segurouOk = true; });
addEventListener('keydown', e => { if (e.target.closest && e.target.closest('button,a')) return; if (e.key === 'ArrowRight' || e.key === 'n') { next(); e.preventDefault(); } else if (e.key === 'Enter' || e.key === ' ') { ok(); e.preventDefault(); } });
window.jogo = { get S() { return S; }, set S(v) { S = v; }, get local() { return local; }, set local(v) { local = v; }, set sel(v) { sel = v; }, set novo(v) { novo = v; }, get botoes() { return botoes; }, executa, desenha, dica };
desenha();
}
