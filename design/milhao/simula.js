// Mede o ritmo de cada jeito de jogar. node simula.js [partidas]
const M = require('./regras.js'), N = +process.argv[2] || 300; let r = 99; const al = n => (r = Math.imul(r, 1103515245) + 12345 >>> 0, (r >>> 8) % n);
const med = v => v.length ? v.sort((a, b) => a - b)[v.length >> 1] : '-', B = p => M.PRODUTOS[p].base;
const sinal = (S, p, conf) => { let s = 0; for (const n of S.not) for (const [q, d] of M.efeitos(n.i)) if (q === p) s += d * (conf ? (M.FONTES[n.f].c - 30) / 60 : 1); return s; };
const todos = S => [...Array(M.nProds(S)).keys()];
function melhora(S, l) { if (S.din >= M.FASES[S.fase].proxima * (S.fase === 2 ? 1 : 1.25)) { M.sobe(S); if (S.tela === 'FASE') S.tela = 'DIA'; if (S.tela === 'FIM') return; } for (const e of l) if (M.podeEquip(S, e) && M.custo(S, e) < S.din * 0.4) M.equipa(S, e); }
const val = (S, p, conf) => { const s = sinal(S, p, conf); return s > 0.3 ? (1.55 * B(p) - S.preco[p]) * Math.min(1, s) : s < -0.3 ? -1 : (B(p) - S.preco[p]) * 0.45; };
function gira(S, conf) { for (const p of todos(S)) if (S.est[p] && val(S, p, conf) <= 0 && !(S.missao && S.missao.p === p)) M.vende(S, p, 999); todos(S).sort((a, b) => val(S, b, conf) - val(S, a, conf)).forEach(p => { if (val(S, p, conf) > 0) M.compra(S, p, 999); }); }
function variedade(S) { const n = Math.ceil(M.fregueses(S) / M.nProds(S)) + 1; for (const p of todos(S)) if (S.est[p] < n && S.preco[p] < B(p) * 1.3) M.compra(S, p, n - S.est[p]); }
const E = {
  acaso: S => { for (let k = 0; k < 3; k++) { const p = al(M.nProds(S)); al(2) ? M.compra(S, p, 1 + al(5)) : M.vende(S, p, 1 + al(5)); } if (al(3) === 0) M.equipa(S, al(8)); if (al(2)) { M.sobe(S); if (S.tela === 'FASE') S.tela = 'DIA'; } },
  'só fregueses': S => { variedade(S); melhora(S, [1, 2, 4, 7, 0]); },
  'só notícias': S => { gira(S, false); melhora(S, [0]); },
  'nota as fontes': S => { gira(S, true); melhora(S, [0]); },
  'joga tudo': S => {
    const m = S.missao; if (m && m.t === 'entrega') { if (S.est[m.p] < m.n && S.preco[m.p] < B(m.p) * 1.25) M.compra(S, m.p, m.n - S.est[m.p]); }
    for (const p of todos(S)) if (S.est[p] && val(S, p, true) <= 0) { const g = (S.missao && S.missao.p === p) ? S.missao.n : S.preco[p] > B(p) * 1.25 ? 0 : 2; if (S.est[p] > g) M.vende(S, p, S.est[p] - g); }
    for (const p of [1, 2]) if (M.vence(S, p) > 3) M.vende(S, p, M.vence(S, p) - 3);
    if (!S.missao && S.ofertas.length && S.dia > 4) M.aceita(S, S.ofertas[0].paga >= S.ofertas[1].paga ? 0 : 1); melhora(S, [0, 1, 4, 6, 7, 2, 5]); if (S.tela !== 'FIM') variedade(S);
    if (S.tela === 'FIM') return; todos(S).sort((a, b) => val(S, b, true) - val(S, a, true)).forEach(p => { if (val(S, p, true) > B(p) * 0.12) M.compra(S, p, 999); }); },
};
for (let ramo = 0; ramo < 3; ramo++) for (const [n, f] of Object.entries(E)) { const dF = [[], [], []], d20 = []; let q = 0, mis = 0;
  for (let g = 0; g < N; g++) { const S = M.nova(g * 7919 + 5, ramo); const v = [0, 0, 0]; while (S.dia < 250) { f(S); if (S.fase > 0 && !v[0]) v[0] = S.dia; if (S.fase > 1 && !v[1]) v[1] = S.dia; if (S.tela === 'FIM') { v[2] = S.dia; break; } delete S.aviso; M.fecha(S); M.segue(S); if (S.tela === 'IMPREVISTO') M.responde(S, al(2)); S.tela = 'DIA'; delete S.aviso;
      if (S.dia === 20) d20.push(M.patrimonio(S)); if (S.din < 0 || !Number.isInteger(S.din) || S.est.some(x => x < 0) || S.pago.some(x => x < 0 || !Number.isInteger(x))) throw Error('estado ruim ' + JSON.stringify(S)); } v.forEach((x, i) => x && dF[i].push(x)); q += S.quebras; mis += S.feitas; }
  console.log(M.RAMOS[ramo].n[0].padEnd(9), n.padEnd(15), 'dia 20:', String(med(d20)).padStart(5), ...['loja', 'fábrica', 'fim'].map((t, i) => ` ${t}: ${(100 * dF[i].length / N).toFixed(0)}% dia ${med(dF[i])}`), ' quebras', (q / N).toFixed(1), ' missões', (mis / N).toFixed(0)); }
