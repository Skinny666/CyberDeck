// Joga milhares de partidas com estilos diferentes para achar tatica ou programa que ganha sempre.
// node simula.js [partidas por estilo] [semente] [nivel]
const I = require('./regras.js'), N = +process.argv[2] || 400, BASE = +process.argv[3] || 1, NIVEL = +process.argv[4] || 0;
const TODOS = I.PROGS.map((_, i) => i), INICIAIS = TODOS.slice(0, 6), copia = S => ({ ...S, c: S.c && { ...S.c, bombas: S.c.bombas.map(b => ({ ...b })) }, kit: S.kit.map(k => ({ ...k })), fila: [...S.fila], achados: [...S.achados], vistos: [...S.vistos] });
let r = 12345; const al = n => (r = Math.imul(r, 1103515245) + 12345 >>> 0, (r >>> 8) % n);
function nota(S, a0) {
  if (S.fim === 'rastreado') return -1e4; if (S.fim === 'venceu') return 1e4 - S.alerta; if (S.tela !== 'COMBATE') return 100 - S.alerta;
  const c = S.c; return -S.alerta - (c.hp + c.esc) * 0.9 + Math.min(c.escudo, 20) * 0.6 + c.isca * 8 + c.bonus * 0.5 + c.dobro * 5 + c.ven * 3 + c.bombas.reduce((s, b) => s + b.v * 0.75, 0) + Math.min(c.calma, 4) * (S.kit.some(k => k.id === 9) ? 2 : 0) + Math.min(c.verme, 3) * (S.kit.some(k => k.id === 12) ? 3 : 0) - S.kit.reduce((s, k) => s + k.cd, 0) * 0.8;
}
function pensa(S, prof) {                      // olha 2 jogadas a frente, sorteando o futuro (nao espia o dado real)
  let m = -1e9, q = 0; for (const o of I.opcoes(S)) { if (o === 8) continue; let t = 0; const V = prof > 1 ? 3 : 1;
    for (let v = 0; v < V; v++) { const K = copia(S); K.s = al(2 ** 31) + 1; I.agir(K, o); t += K.tela === 'COMBATE' && prof > 1 ? pensa(K, prof - 1).m : nota(K); }
    if (t / V > m) { m = t / V; q = o; } } return { m, q };
}
const FORA = {                                 // escolhas fora do combate, iguais para todos menos o "acaso"
  VITORIA: S => S.alerta + I.custoCavar(S) < 45 ? 1 : 0, MEL: S => { const i = S.kit.findIndex(k => I.PROGS[k.id].k === 'dano'); return i < 0 ? 0 : i; },
  PROG: S => S.novo == null ? al(2) && S.oferta.length > 1 ? 1 : 0 : (() => { const k = I.PROGS[S.novo].k, i = S.kit.findIndex(q => I.PROGS[q.id].k === k && !q.lv); return i < 0 ? S.kit.reduce((m, q, j) => q.lv < S.kit[m].lv ? j : m, 0) : i; })(),
  MAPA: S => { let m = -99, q = 0; S.nos.forEach((n, i) => { const v = n.t === 'maq' ? 6 - 2 * I.DEFS[n.d].risco * (S.alerta > 45 ? 2 : 1) + (n.pr === 'al' && S.alerta > 20 ? 5 : 0) + (n.pr === 'mel' ? 3 : 0) + (S.contrato === 5 && S.alerta < 50 ? 5 * I.DEFS[n.d].risco : 0) : n.t === 'proxy' ? S.alerta / 8 : 2; if (v > m) { m = v; q = i; } }); return q; },
  EVENTO: () => 1, MERCADO: S => { const o = I.opcoes(S); return S.alerta > 20 && o.includes(0) ? 0 : o.includes(1) ? 1 : 8; }, KIT: () => al(3), PROXY: () => 0 };
const um = (S, f) => { const o = I.opcoes(S).filter(x => x !== 8); return f(o); };
const ESTILOS = {
  acaso: S => S.tela === 'COMBATE' ? um(S, o => o[al(o.length)]) : (o => o[al(o.length)])(I.opcoes(S)),
  'só ataca': S => S.tela === 'COMBATE' ? um(S, o => o.slice().sort((a, b) => (a > 2 ? -1 : I.calcula(S, I.base(S, S.kit[a].id, S.kit[a].lv), S.kit[a].id)) - (b > 2 ? -1 : I.calcula(S, I.base(S, S.kit[b].id, S.kit[b].lv), S.kit[b].id))).pop()) : null,
  'só 1º botão': S => S.tela === 'COMBATE' ? um(S, o => o[0]) : null,
  'pensa 1': S => S.tela === 'COMBATE' ? pensa(S, 1).q : null, 'pensa 2': S => S.tela === 'COMBATE' ? pensa(S, 2).q : null };
const pct = (a, b) => b ? (100 * a / b).toFixed(0).padStart(3) + '%' : '  -';
for (const [grupo, lib] of [['iniciais', INICIAIS], ['todos', TODOS]]) for (const [nome, f] of Object.entries(ESTILOS)) {
  let v = 0, cump = 0, turnos = 0, jog = 0, cam = 0; const P = {}, D = {}, C = {}, K = {}, J = {}; let rep = 0, us = 0;
  for (let g = 0; g < N; g++) {
    const S = I.nova(BASE * 7919 + g * 104729, lib, NIVEL); let n = 0, ult = -1;
    while (S.tela !== 'FIM') { if (++n > 600) throw Error('partida travou em ' + S.tela); let o = f(S); if (o == null) o = FORA[S.tela](S); if (!I.opcoes(S).includes(o)) o = I.opcoes(S).at(-1);
      const antes = S.alerta, eraC = S.tela === 'COMBATE', id = eraC && o < 3 ? S.kit[o].id : -1, d = eraC ? S.c.d : -1; if (id >= 0) { J[id] = (J[id] || 0) + 1; us++; if (id === ult) rep++; ult = id; }
      if (I.agir(S, o) === null) throw Error('jogada invalida ' + S.tela + o);
      if (eraC) { (D[d] = D[d] || [0, 0, 0])[0] += S.alerta - antes; D[d][1]++; if (S.tela !== 'COMBATE') { D[d][2]++; ult = -1; } }
      if (!(S.alerta >= 0 && S.alerta <= 100) || !Number.isInteger(S.alerta) || S.dados < 0) throw Error('estado ruim'); }
    const w = S.fim === 'venceu'; v += w; cump += S.cumpriu ? 1 : 0; turnos += S.turnos; cam += S.camada; jog += n;
    for (const k of S.kit) { (P[k.id] = P[k.id] || [0, 0])[1]++; P[k.id][0] += w; } (C[S.cond] = C[S.cond] || [0, 0])[1]++; C[S.cond][0] += w; (K[S.contrato] = K[S.contrato] || [0, 0])[1] += w; K[S.contrato][0] += S.cumpriu ? 1 : 0;
  }
  console.log(`${grupo.padEnd(9)}${nome.padEnd(13)} vence ${pct(v, N)}  contrato ${pct(cump, N)}  turnos ${(turnos / N).toFixed(0)}  toques ${(jog / N).toFixed(0)}  camada ${(cam / N).toFixed(1)}  repete ${pct(rep, us)}`);
  if (nome === 'pensa 2') {
    const l = (t, o, ns) => console.log('  ' + t + ': ' + Object.entries(o).sort((a, b) => b[1][0] / b[1][1] - a[1][0] / a[1][1]).map(([k, x]) => ns[k].n + pct(...x)).join(', '));
    l('vitória com o programa no fim', P, I.PROGS); l('por condição', C, I.CONDS); l('contrato cumprido nas vitórias', K, I.CONTRATOS);
    console.log('  uso: ' + Object.entries(J).sort((a, b) => b[1] - a[1]).map(([k, x]) => I.PROGS[k].n + pct(x, us)).join(', '));
    console.log('  alerta ganho/turnos por defesa: ' + Object.entries(D).map(([k, x]) => (k < 10 ? I.DEFS[k] : I.CHEFES[k - 10]).n + ' ' + (x[0] / x[2]).toFixed(0) + '/' + (x[1] / x[2]).toFixed(1)).join(', '));
  }
}
