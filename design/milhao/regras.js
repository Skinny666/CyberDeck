// Do Zero ao Milhao: regras puras, sem tela. Inteiros e tabelas, para portar para C++ no CyberDeck.
// S = jogo salvo (JSON puro). Um turno = um dia; nada depende de relogio.
{
// dura: quantos fechamentos de dia o produto aguenta; sem dura = nunca estraga
const PRODUTOS = [
  { n: 'Café', pl: 'cafés', base: 8 }, { n: 'Sorvete', pl: 'sorvetes', base: 12, dura: 4 }, { n: 'Flores', pl: 'flores', base: 20, dura: 3 }, { n: 'Capa', pl: 'capas', base: 30, longo: 'Capa de chuva' },
  { n: 'Livro', pl: 'livros', base: 45 }, { n: 'Camiseta', pl: 'camisetas', base: 60 }, { n: 'Brinquedo', pl: 'brinquedos', base: 90 }, { n: 'Fone', pl: 'fones', base: 140 },
];
const FASES = [
  { n: 'Barraca', art: 'a', prods: 4, espaco: 12, mais: 6, freg: 4, aluguel: 40, proxima: 900, k: 1 },
  { n: 'Loja', art: 'a', prods: 8, espaco: 26, mais: 9, freg: 9, aluguel: 300, proxima: 12000, k: 8 },
  { n: 'Fábrica', art: 'a', prods: 8, espaco: 80, mais: 25, freg: 24, aluguel: 2500, proxima: 90000, k: 50 },
];
// Ramos: o jogador escolhe no comeco e a cada fase. freg e espaco em %, renda por dia (moradores), aluguel 0 = nao paga
const RAMOS = [
  { n: ['Barraca', 'Loja', 'Fábrica'], freg: 115, espaco: 100, paga: 1, renda: [0, 0, 0], seco: 0 },
  { n: ['Trailer', 'Caravana', 'Parque'], freg: 100, espaco: 80, paga: 0, renda: [0, 0, 0], seco: 1 },
  { n: ['Predinho', 'Prédio', 'Arranha-céu'], freg: 70, espaco: 100, paga: 1, renda: [9, 70, 480], seco: 0 },
];
// Equipamentos: o preco dobra a cada nivel; todos aparecem desenhados na rua. f: fase em que entram
const EQUIP = [
  { n: 'Estoque', d: 'Mais espaço para mercadoria.', custo: 45, max: 5, f: 0 }, { n: 'Placa', d: 'Mais fregueses veem você.', custo: 60, max: 4, f: 0 },
  { n: 'Luzes', d: 'Fregueses pagam mais caro.', custo: 70, max: 4, f: 0 }, { n: 'Caderno', d: 'Anota preços e quem acerta as notícias.', custo: 50, max: 2, f: 0 },
  { n: 'Vitrine', d: 'Atrai muito mais fregueses.', custo: 450, max: 4, f: 1 }, { n: 'Moto', d: 'Missões pagam mais.', custo: 400, max: 3, f: 1 },
  { n: 'Máquina', d: 'Fabrica camisetas de graça.', custo: 4000, max: 4, f: 2 }, { n: 'Caminhão', d: 'Traz fregueses de outras cidades.', custo: 3500, max: 3, f: 2 },
];
const ESTOQUE = 0, PLACA = 1, LUZES = 2, CADERNO = 3, VITRINE = 4, MOTO = 5, MAQUINA = 6, CAMINHAO = 7;
const FONTES = [{ n: 'Jornal', c: 92 }, { n: 'Rádio', c: 76 }, { n: 'Vizinho', c: 55 }];         // o jogador descobre sozinho em quem confiar
const SOL = 0, FRIO = 1, CALOR = 2, CHUVA = 3;
// Noticias: [pista, efeitos "produto sinal", dias, clima]. A pista nunca diz o produto; '' = nao muda nada (distracao).
const NOTICIAS = [
  ['Frente fria chega amanhã.', '0+1-', 2, FRIO], ['Termômetros vão despencar.', '0+1-3+', 1, FRIO], ['Onda de calor a caminho.', '1+0-', 2, CALOR], ['Praias devem lotar amanhã.', '1+4-', 1, CALOR],
  ['Temporal previsto para amanhã.', '3+1-', 1, CHUVA], ['Nuvens carregadas no horizonte.', '3+2-', 2, CHUVA], ['Tempo firme a semana toda.', '3-1+', 2, SOL], ['Meteorologia cancela o alerta.', '3-', 1, SOL],
  ['Escritórios fazem hora extra.', '0+', 1], ['Semana de provas na faculdade.', '0+4+', 2], ['Feriado prolongado vem aí.', '0-6+', 1], ['Geada destrói plantações no sul.', '0+2+', 3], ['Safra recorde no campo.', '0-2-', 2],
  ['Padaria nova dá brinde a todos.', '0-', 1], ['Médicos alertam sobre açúcar.', '1-', 2], ['Festa junina na escola.', '1+6+', 1], ['Ar do shopping quebrou.', '1+', 1], ['Falta leite nos mercados.', '1+0+', 2],
  ['Dia das Mães é amanhã.', '2+4+', 1], ['Casamento coletivo na praça.', '2+', 1], ['Muita gente apaixonada na cidade.', '2+', 2], ['Greve dos floristas acabou.', '2-', 1], ['Baile de formatura é amanhã.', '2+5-', 1], ['Pólen causa alergia em massa.', '2-', 2],
  ['Show ao ar livre com céu fechado.', '3+5+', 1, CHUVA], ['Goteiras no terminal de ônibus.', '3+', 1], ['Prefeitura distribui guarda-chuvas.', '3-', 1],
  ['Autor famoso visita a cidade.', '4+', 1], ['Volta às aulas na segunda.', '4+5+', 2], ['Biblioteca doa parte do acervo.', '4-', 1], ['Série baseada em romance estreia.', '4+', 2], ['Internet grátis na praça.', '4-7+', 2],
  ['Final do campeonato é amanhã.', '5+', 1], ['Time da cidade foi eliminado.', '5-', 2], ['Turistas chegam de excursão.', '5+0+', 1], ['Brechó abre com tudo barato.', '5-', 1], ['Cantora lança turnê na cidade.', '5+7+', 2], ['Moda agora é usar terno.', '5-2+', 2],
  ['Dia das Crianças chegando.', '6+1+', 2], ['Desenho animado novo vira febre.', '6+5+', 2], ['Bonecos com defeito são recolhidos.', '6-', 2], ['Parque inaugura área infantil.', '6+', 1], ['Férias escolares acabaram.', '6-4+', 1],
  ['Aulas agora pelo computador.', '7+4-', 2], ['Navio com eletrônicos atrasou.', '7+', 3], ['Celular novo já vem com fone.', '7-', 2], ['Contêiner chega cheio ao porto.', '7-6-', 1], ['Obra barulhenta no centro.', '7+', 2], ['Loja grande liquida eletrônicos.', '7-', 1],
  ['Prefeito inaugura uma rotatória.', '', 1], ['Gato resgatado de um telhado.', '', 1], ['Novo sinal de trânsito na avenida.', '', 1], ['Vizinho venceu o torneio de xadrez.', '', 1], ['Eleição do síndico foi adiada.', '', 1], ['Praça ganha um banco de madeira.', '', 1],
];
// Imprevistos: d dinheiro (vezes k da fase), perde itens, p chance de dar certo (senao "ruim"), custo pago antes, freg fregueses extras amanha
const IMPREVISTOS = [
  ['O fiscal pede para ver a licença.', ['Pagar a taxa', { d: -20 }], ['Conversar', { p: 50, d: 0, ruim: { d: -45 } }]],
  ['Um turista esqueceu a carteira aqui.', ['Devolver', { p: 60, d: 35, ruim: { d: 0 } }], ['Ficar com ela', { p: 40, d: 50, ruim: { d: -40 } }]],
  ['O vizinho oferece dividir um anúncio.', ['Pagar metade', { p: 75, freg: 5, custo: 15, ruim: { d: 0 } }], ['Recusar', { d: 0 }]],
  ['Entrou água no estoque.', ['Consertar já', { d: -18 }], ['Deixar secar', { p: 50, d: 0, ruim: { perde: 3 } }]],
  ['Um cliente quer comprar fiado.', ['Confiar', { p: 65, d: 30, ruim: { d: -20 } }], ['Só à vista', { d: 5 }]],
  ['Uma influenciadora quer uma foto aqui.', ['Dar um brinde', { p: 70, freg: 6, custo: 10, ruim: { d: 0 } }], ['Cobrar pela foto', { d: 12 }]],
  ['Greve de ônibus: a rua está vazia.', ['Vender na praça', { p: 55, d: 28, ruim: { d: -10 } }], ['Esperar', { freg: -2 }]],
  ['Um golpista passou uma nota falsa.', ['Chamar a polícia', { p: 60, d: 25, ruim: { d: 0 } }], ['Deixar para lá', { d: -8 }]],
  ['O fornecedor mandou uma caixa a mais.', ['Avisar', { d: 15 }], ['Ficar quieto', { p: 50, d: 45, ruim: { d: -30 } }]],
  ['Seu primo quer ajudar por um dia.', ['Aceitar', { p: 55, freg: 5, ruim: { perde: 2 } }], ['Hoje não', { d: 0 }]],
  ['Um cachorro dorme na sua porta.', ['Adotar', { p: 80, freg: 4, custo: 8, ruim: { d: -5 } }], ['Espantar', { freg: -1 }]],
  ['Um concorrente abriu do outro lado.', ['Fazer promoção', { freg: 5, custo: 18 }], ['Ignorar', { p: 50, d: 0, ruim: { freg: -3 } }]],
  ['Um poeta quer escrever na sua placa.', ['Deixar', { p: 60, freg: 4, ruim: { freg: -1 } }], ['Recusar', { d: 0 }]],
  ['A luz da rua acabou.', ['Comprar velas', { d: -10, freg: 2 }], ['Fechar mais cedo', { freg: -2 }]],
  ['Uma escola pede doação para a rifa.', ['Doar', { d: -15, freg: 4 }], ['Agora não posso', { d: 0 }]],
  ['Um senhor vende bilhetes de loteria.', ['Comprar um', { p: 12, d: 250, custo: 20, ruim: { d: 0 } }], ['Rir e recusar', { d: 0 }]],
  ['A TV local quer entrevistar você.', ['Dar entrevista', { p: 70, freg: 7, ruim: { freg: -2 } }], ['Fica para outro dia', { d: 0 }]],
  ['Ladrões rondam o bairro.', ['Pagar um vigia', { d: -16 }], ['Arriscar', { p: 65, d: 0, ruim: { perde: 4 } }]],
];
const GENTE = ['Dona Rita', 'Seu Jorge', 'Bia', 'Professor Ivo', 'Dra. Lúcia', 'Tião', 'Nina', 'Padre Omar', 'Chef Ana', 'Beto'];
function rnd(S, n) { let s = S.s | 0; s ^= s << 13; s ^= s >>> 17; s ^= s << 5; S.s = s | 0; return (s >>> 0) % n; }
const F = S => FASES[S.fase], R = S => RAMOS[S.ramo], nome = (S, f = S.fase, r = S.ramo) => RAMOS[r].n[f], aluguel = S => F(S).aluguel * R(S).paga, renda = S => Math.round(R(S).renda[S.fase] * (10 + S.eq.reduce((a, b) => a + b, 0)) / 10);
const nProds = S => F(S).prods, espaco = (S, lv = S.eq[ESTOQUE]) => Math.round((F(S).espaco + F(S).mais * lv) * R(S).espaco / 100), carga = S => S.est.reduce((a, b) => a + b, 0), livre = S => Math.max(0, espaco(S) - carga(S));
const custo = (S, e) => EQUIP[e].custo * 2 ** S.eq[e], semana = S => (S.dia - 1) % 7;                    // dia 1 = segunda; 5 e 6 = fim de semana
const FREG = { 1: [2, 3, 8], 4: [0, 5, 12], 7: [0, 0, 18] };
const fregBase = (S, eq = S.eq) => Math.round((F(S).freg + eq[1] * FREG[1][S.fase] + eq[4] * FREG[4][S.fase] + eq[7] * FREG[7][S.fase]) * R(S).freg / 100);
const margem = (S, x = 0) => 40 + 12 * (S.eq[LUZES] + x);
function fregueses(S) { let n = fregBase(S); if (semana(S) >= 5) n = n * 3 >> 1; if (S.clima === CHUVA && !R(S).seco) n = Math.ceil(n * 0.6); return Math.max(1, n + S.extra); }
const patrimonio = S => S.din + S.est.reduce((a, q, i) => a + q * S.preco[i], 0);
function efeito(S, e, lv) {                          // texto do efeito em um nivel, para comparar antes e depois
  const m = S.eq.slice(); m[e] = lv; switch (e) {
    case ESTOQUE: return espaco(S, lv) + ' lugares'; case PLACA: case VITRINE: case CAMINHAO: return fregBase(S, m) + ' fregueses'; case LUZES: return '+' + (40 + 12 * lv) + '% no preço';
    case CADERNO: return ['nada anotado', 'preços', 'preços e fontes'][lv]; case MOTO: return '+' + 20 * lv + '%'; case MAQUINA: return 6 * lv + ' por dia'; }
}
function nova(semente, ramo = 0) {
  const z = () => PRODUTOS.map(() => 0);
  const S = { s: (semente | 0) || 1, ramo, linha: [[1, 0, ramo]], melhor: 0, dia: 1, fase: 0, din: 100, est: z(), pago: z(), preco: PRODUTOS.map(p => p.base), ontem: PRODUTOS.map(p => p.base), hist: PRODUTOS.map(p => [p.base]), eq: EQUIP.map(() => 0),
              not: [], ult: [], fx: [], clima: SOL, extra: 0, fontes: [[0, 0], [0, 0], [0, 0]], missao: null, ofertas: [], lucroDia: 0, feitas: 0, quebras: 0, atendidos: 0, vence: 10, cor: 0, visto: 0, disp: [12, 6, 5, 4, 0, 0, 0, 0], lote: z().map((_, p) => Array(PRODUTOS[p].dura || 0).fill(0)), oferta: null, viu: 0, tela: 'DIA', rel: null, imp: null, ultImp: [], venceu: false };
  for (let i = 0; i < 8; i++) rnd(S, 2);
  S.not = [{ i: 0, f: 0, certa: true }]; return S;   // dia 1 e' a aula: frio, cafe sobe de verdade
}
function atualiza(S) { if (S.ramo == null) { S.ramo = 0; S.linha = [[1, S.fase, 0]]; S.melhor = 0; }
  if (!S.lote) { S.oferta = null; S.viu = 0; S.lote = PRODUTOS.map((x, p) => { const l = Array(x.dura || 0).fill(0); if (x.dura) l[x.dura - 1] = S.est[p]; return l; }); } return S; }   // e antes de os produtos estragarem   // jogo salvo antes de existirem os ramos
const marcaFase = S => { S.linha = [...S.linha, [S.dia, S.fase, S.ramo]].slice(-4); };   // [dia em que abriu, fase, ramo]
const efeitos = i => { const s = NOTICIAS[i][1], o = []; for (let k = 0; k < s.length; k += 2) o.push([+s[k], s[k + 1] === '+' ? 1 : -1]); return o; };
function sorteiaNoticias(S) {
  S.not = []; const quantas = S.fase ? 2 : 1;
  for (let k = 0; k < quantas; k++) {
    let i, t = 0; do { i = rnd(S, NOTICIAS.length); const ef = efeitos(i); t++; if (S.ult.includes(i)) continue; if (!ef.length) { if (S.dia > 3 && !k) break; continue; } if (ef.some(([p]) => p < nProds(S)) && ef[0][0] < nProds(S)) break; } while (t < 300);
    const f = S.dia <= 2 ? 0 : [0, 0, 1, 1, 2][rnd(S, 5)]; S.ult = [i, ...S.ult].slice(0, 16); S.not.push({ i, f, certa: S.dia <= 2 || rnd(S, 100) < FONTES[f].c });
  }
}
function mexePrecos(S) {
  let clima = S.clima; if (rnd(S, 100) < 45) clima = SOL;
  S.fx = S.fx.filter(x => --x.dias > 0);
  for (const n of S.not) { const [, , dias, cl] = NOTICIAS[n.i], ef = efeitos(n.i); if (!ef.length) continue; S.fontes[n.f][1]++;
    if (!n.certa) { const [p, d] = ef[0]; if (rnd(S, 100) < 45) { S.fx = S.fx.filter(x => x.p !== p); S.fx.push({ p, dias: 1, m: d > 0 ? 62 + rnd(S, 15) : 125 + rnd(S, 20) }); } continue; }   // boato as vezes sai pela culatra
    S.fontes[n.f][0]++; if (cl != null) clima = cl;
    ef.forEach(([p, d], k) => { S.fx = S.fx.filter(x => x.p !== p); S.fx.push({ p, dias, m: d > 0 ? (k ? 122 : 150) + rnd(S, 40) : (k ? 66 : 48) + rnd(S, 18) }); }); }
  S.clima = clima; S.ontem = S.preco.slice();
  for (let p = 0; p < PRODUTOS.length; p++) {
    const b = PRODUTOS[p].base, x = S.fx.find(q => q.p === p); let v = S.preco[p]; v = x ? b * x.m / 100 * (95 + rnd(S, 11)) / 100 : (v + (b - v) * 0.5) * (88 + rnd(S, 25)) / 100;
    S.preco[p] = Math.max(Math.ceil(b * 0.4), Math.min(b * 2, Math.round(v))); S.hist[p] = [...S.hist[p], S.preco[p]].slice(-10);
  }
}
function semOferta(S) { if (S.oferta) { S.preco[S.oferta.p] = S.oferta.cheio; S.oferta = null; } }
function repoe(S) {                                  // o fornecedor nao tem tudo; as vezes um produto vem em oferta, so hoje e em pouca quantidade
  semOferta(S); S.disp = PRODUTOS.map((_, p) => p < nProds(S) ? Math.max(3, Math.round(espaco(S) * (22 + rnd(S, 34)) / 100)) : 0);
  if (S.dia < 4 || rnd(S, 100) >= 30) return; const p = rnd(S, nProds(S)), cheio = S.preco[p]; if (cheio > PRODUTOS[p].base * 1.3) return;
  S.oferta = { p, cheio }; S.preco[p] = Math.max(1, Math.round(cheio * (68 + rnd(S, 10)) / 100)); S.disp[p] = Math.max(2, Math.round(espaco(S) * (10 + rnd(S, 11)) / 100));   // vale para comprar e vender: nao da para lucrar no mesmo dia
}
function compra(S, p, q) { q = Math.min(q, S.disp[p], livre(S), Math.floor(S.din / S.preco[p])); if (q <= 0) return 0; S.pago[p] += q * S.preco[p]; S.din -= q * S.preco[p]; S.est[p] += q; S.disp[p] -= q; if (S.lote[p].length) S.lote[p][S.lote[p].length - 1] += q; confere(S); return q; }
const custoDe = (S, p, q) => S.est[p] ? Math.round(S.pago[p] * q / S.est[p]) : 0, lucroDe = (S, p, q) => q * S.preco[p] - custoDe(S, p, q);
function tira(S, p, q) { S.pago[p] -= custoDe(S, p, q); S.est[p] -= q; for (let i = 0, l = S.lote[p]; i < l.length && q; i++) { const k = Math.min(q, l[i]); l[i] -= k; q -= k; } }   // sai primeiro o mais velho
const vence = (S, p) => S.lote[p][0] || 0;           // estragam ao fechar o dia de hoje
function estraga(S, r) { r.estragou = []; PRODUTOS.forEach((x, p) => { if (!x.dura) return; let n = 0; for (let v = p === 1 && S.clima === CALOR ? 2 : 1; v; v--) { const k = S.lote[p][0]; if (k) tira(S, p, k); n += k; S.lote[p] = [...S.lote[p].slice(1), 0]; } if (n) r.estragou.push([p, n]); }); }   // no calor o sorvete dura metade
function vende(S, p, q) { q = Math.min(q, S.est[p]); if (q <= 0) return null; const l = lucroDe(S, p, q); S.din += q * S.preco[p]; tira(S, p, q); S.lucroDia += l; confere(S); return l; }
function atende(S, r) {                              // cada fregues quer uma coisa; produto em alta e' mais procurado
  const n = fregueses(S), peso = [...Array(nProds(S)).keys()].map(p => S.fx.some(x => x.p === p && x.m > 100) ? 3 : 1), tot = peso.reduce((a, b) => a + b, 0), falta = {}; r.freg = n; r.vend = 0; r.ganho = 0;
  for (let k = 0; k < n; k++) { let q = rnd(S, tot), p = 0; while ((q -= peso[p]) >= 0) p++; if (!S.est[p]) { falta[p] = (falta[p] || 0) + 1; continue; } const v = Math.round(S.preco[p] * (100 + margem(S)) / 100); S.lucroDia += v - custoDe(S, p, 1); S.din += v; tira(S, p, 1); r.vend++; r.ganho += v; }
  const f = Object.entries(falta).sort((a, b) => b[1] - a[1])[0]; r.falta = f ? +f[0] : -1; S.atendidos += r.vend; if (S.missao && S.missao.t === 'freg') S.missao.tem += r.vend;
}
// ---- missoes: entrega (p, n), lucro (v num dia), freg (n atendidos no prazo), var (n de cada produto no estoque)
const arred = v => v >= 1000 ? Math.round(v / 50) * 50 : v >= 100 ? Math.round(v / 10) * 10 : Math.max(5, Math.round(v / 5) * 5);
function criaOfertas(S) {
  S.ofertas = []; const extra = 1 + 0.2 * S.eq[MOTO], media = PRODUTOS.slice(0, nProds(S)).reduce((a, p) => a + p.base, 0) / nProds(S);
  for (let i = 0; i < 2; i++) {
    const dias = 3 + rnd(S, 3), tipo = i ? ['lucro', 'freg', 'var', 'entrega'][rnd(S, 4)] : 'entrega'; let m;
    if (tipo === 'entrega') { let p = rnd(S, nProds(S)); if (i && S.ofertas[0].p === p) p = (p + 1) % nProds(S); const n = Math.max(3, Math.round(espaco(S) * (30 + rnd(S, 35)) / 100)); m = { p, n, paga: PRODUTOS[p].base * n * (190 + rnd(S, 50)) / 100 }; }
    else if (tipo === 'lucro') { const v = arred(espaco(S) * media * (28 + rnd(S, 20)) / 100); m = { v, paga: v * 0.8 }; }
    else if (tipo === 'freg') { const n = Math.max(4, Math.round(fregBase(S) * dias * 0.65)); m = { n, tem: 0, paga: n * media * 0.55 }; }
    else { const n = Math.max(1, Math.round(espaco(S) * 0.55 / nProds(S))); m = { n, paga: n * nProds(S) * media * 0.45 }; }
    m.t = tipo; m.paga = arred(m.paga * extra); m.quem = rnd(S, GENTE.length); m.ate = S.dia + dias;
    if (S.dia > 8 && rnd(S, 100) < 18) { const l = EQUIP.map((_, e) => e).filter(e => EQUIP[e].f <= S.fase && S.eq[e] < EQUIP[e].max && custo(S, e) <= m.paga * 2.5); if (l.length) { m.eq = l[rnd(S, l.length)]; m.paga = 0; } }
    S.ofertas.push(m);
  }
}
function paga(S, m) { S.din += m.paga; if (m.eq != null && S.eq[m.eq] < EQUIP[m.eq].max) S.eq[m.eq]++; S.feitas++; S.aviso = { m }; S.missao = null; S.ofertas = []; }
function pronta(S) { const m = S.missao; if (!m) return false; return m.t === 'entrega' ? S.est[m.p] >= m.n : m.t === 'lucro' ? S.lucroDia >= m.v : m.t === 'freg' ? m.tem >= m.n : S.est.slice(0, nProds(S)).every(q => q >= m.n); }
function confere(S) { if (!pronta(S)) return; if (S.missao.t === 'entrega') tira(S, S.missao.p, S.missao.n); paga(S, S.missao); }   // o premio vem sozinho
function aceita(S, i) { if (S.missao || !S.ofertas[i]) return false; S.missao = S.ofertas[i]; S.ofertas = []; confere(S); return true; }
// ---- equipamentos e fases
const temEquip = (S, e) => EQUIP[e].f <= S.fase, podeEquip = (S, e) => temEquip(S, e) && S.eq[e] < EQUIP[e].max && S.din >= custo(S, e);
function equipa(S, e) { if (!podeEquip(S, e)) return false; S.din -= custo(S, e); S.eq[e]++; return true; }
function sobe(S, ramo = S.ramo) {
  if (S.din < F(S).proxima) return false; if (S.fase === 2) { S.venceu = true; S.tela = 'FIM'; return true; }
  S.din -= F(S).proxima; S.fase++; S.ramo = ramo; marcaFase(S); S.vence = S.dia + 5; S.ofertas = []; S.missao = null; repoe(S); S.tela = 'FASE'; return true;
}
// ---- fim do dia
function fecha(S) {
  const r = { dia: S.dia, antes: S.preco.slice(), not: S.not, din: S.din, fase: S.fase, aluguel: 0 }; semOferta(S); mexePrecos(S); r.clima = S.clima; atende(S, r); S.extra = 0;
  if (S.eq[MAQUINA] && S.fase === 2) { r.feito = Math.min(livre(S), 6 * S.eq[MAQUINA]); S.est[5] += r.feito; }
  estraga(S, r); r.renda = renda(S); S.din += r.renda; S.lucroDia += r.renda;
  confere(S); if (S.missao && S.missao.ate <= S.dia) { r.falhou = true; S.missao = null; }
  if (S.dia >= S.vence) {
    const a = aluguel(S); r.aluguel = a; S.vence += 5;
    if (S.din < a) for (let p = PRODUTOS.length - 1; p >= 0 && S.din < a; p--) if (S.est[p]) { const q = Math.min(S.est[p], Math.ceil((a - S.din) / S.preco[p])); S.din += q * S.preco[p]; tira(S, p, q); r.vendeu = (r.vendeu || 0) + q; }
    if (S.din < a) { r.quebrou = true; S.quebras++; if (S.fase) { S.fase--; marcaFase(S); } S.din = Math.max(S.din, S.fase ? 600 : 100); S.missao = null; S.ofertas = []; } else S.din -= a;
  }
  S.dia++; r.saldo = S.din - r.din; r.lucro = S.lucroDia; S.melhor = Math.max(S.melhor, S.lucroDia); S.lucroDia = 0; S.rel = r; sorteiaNoticias(S); repoe(S);
  if (!S.missao && (S.ofertas.length < 2 || S.ofertas.some(o => o.ate <= S.dia))) criaOfertas(S);
  S.tela = 'RELATORIO';
}
function segue(S) { if (S.tela === 'RELATORIO' && S.dia >= 6 && rnd(S, 100) < 25) { let i; do i = rnd(S, IMPREVISTOS.length); while (S.ultImp.includes(i)); S.ultImp = [i, ...S.ultImp].slice(0, 8); S.imp = { i, r: null }; S.tela = 'IMPREVISTO'; } else S.tela = 'DIA'; }
function responde(S, b) {
  const e = IMPREVISTOS[S.imp.i][b + 1][1], k = F(S).k; let v = -(e.custo || 0) * k, r = e, bom = true; if (e.p) { bom = rnd(S, 100) < e.p; if (!bom) r = e.ruim; } v += (r.d || 0) * k;
  let perdeu = 0; if (r.perde) for (let q = r.perde * (1 + 2 * S.fase); q > 0; q--) { const l = S.est.map((n, p) => n ? p : -1).filter(p => p >= 0); if (!l.length) break; tira(S, l[rnd(S, l.length)], 1); perdeu++; }
  const fr = (r.freg || 0) * (1 + S.fase); S.extra += fr; v = Math.max(-S.din, v); S.din += v; S.imp.r = { v, perdeu, freg: fr, bom: e.p ? bom : null };
}
const Milhao = { RAMOS, nome, aluguel, renda, atualiza, PRODUTOS, FASES, EQUIP, FONTES, NOTICIAS, IMPREVISTOS, GENTE, nova, nProds, espaco, carga, livre, custo, semana, fregBase, fregueses, margem, efeito, efeitos, patrimonio, compra, vende, lucroDe, custoDe, pronta, vence, aceita, temEquip, podeEquip, equipa, sobe, fecha, segue, responde };
if (typeof module !== 'undefined') module.exports = Milhao; else window.Milhao = Milhao;
}
