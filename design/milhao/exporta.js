// Gera firmware/jogos/milhao.txt (conteudo que vai no pendrive) e o gabarito do teste nativo. node exporta.js
const fs = require('fs'), M = require('./regras.js'); global.window = {}; require('./arte.js'); const A = window.Arte, FW = __dirname + '/../../firmware/';
const tela = fs.readFileSync(__dirname + '/tela.js', 'utf8'), LICOES = eval(tela.match(/const LICOES = (\[[^\]]*\])/)[1]);
const l = ['MILHAO|1'], art = a => a.split('|').join('/'), cs = c => c.map(x => x.toString(16).padStart(6, '0'));
M.PRODUTOS.forEach((p, i) => l.push(['P', p.n, p.pl, p.longo || p.n, p.base, ...cs(A.PROD[i].c), art(A.PROD[i].a)].join('|')));
M.EQUIP.forEach((q, i) => l.push(['E', q.n, q.d, q.custo, q.max, q.f, ...cs(A.EQUIP[i].c), art(A.EQUIP[i].a)].join('|')));
M.FONTES.forEach((f, i) => l.push(['F', f.n, f.c, art(A.FONTES[i])].join('|'))); A.ABAS.forEach(a => l.push('A|' + art(a)));
M.GENTE.forEach(g => l.push('G|' + g)); LICOES.forEach(x => l.push('L|' + x));
M.NOTICIAS.forEach(([t, e, d, c]) => l.push(['N', t, e, d, c ?? -1].join('|')));
M.IMPREVISTOS.forEach(([t, ...o]) => l.push(['I', t, ...o.flatMap(([n, x]) => [n, x.p || 0, x.d || 0, x.perde || 0, x.freg || 0, x.custo || 0, x.ruim?.d || 0, x.ruim?.perde || 0, x.ruim?.freg || 0])].join('|')));
fs.writeFileSync(FW + 'jogos/milhao.txt', l.join('\n') + '\n');
// gabarito: um jogador sorteado joga 60 partidas de 160 dias; a cada dia soma o estado inteiro. O teste em C++ repete o mesmo jogador
let r = 1; const al = n => (r = Math.imul(r, 1103515245) + 12345 >>> 0, (r >>> 8) % n); let h; const mist = v => { h = Math.imul(h ^ (v | 0), 16777619) >>> 0; };
const T = { entrega: 1, lucro: 2, freg: 3, var: 4 }, mis = m => { if (!m) return mist(0); mist(T[m.t]); mist(m.p || 0); mist(m.n || 0); mist(m.v || 0); mist(m.tem || 0); mist(m.paga); mist(m.ate); mist(m.quem); mist(m.eq ?? -1); };
function soma(S) { mist(S.s); [S.dia, S.din, S.fase, S.ramo, S.clima, S.vence, S.extra, S.lucroDia, S.melhor, S.feitas, S.quebras, S.atendidos].forEach(mist); [S.est, S.pago, S.preco, S.ontem, S.disp, S.eq].forEach(v => v.forEach(mist)); S.hist.forEach(x => mist(x[x.length - 1])); S.not.forEach(n => { mist(n.i); mist(n.f); mist(+n.certa); }); mis(S.missao); S.ofertas.forEach(mis); S.fontes.flat().forEach(mist); }
const gab = [];
for (let g = 0; g < 60; g++) {
  const S = M.nova(g * 7919 + 5, g % 3); h = 2166136261;
  for (let d = 0; d < 160; d++) {
    for (let k = 0; k < 6; k++) { const p = al(M.nProds(S)), q = 1 + al(30); if (al(5) < 3) M.compra(S, p, q); else M.vende(S, p, q); }
    const e = al(8); if (al(3) === 0) M.equipa(S, e); const o = al(2); if (al(2)) M.aceita(S, o); if (S.missao && al(12) === 0) S.missao = null; M.entrega(S); if (d % 40 === 39) S.din += [900, 12000, 0][S.fase]; const ra = al(3); if (al(3) === 0 && S.fase < 2) M.sobe(S, ra);
    S.aviso = undefined; S.tela = 'DIA'; M.fecha(S); M.segue(S); const b = al(2); if (S.tela === 'IMPREVISTO') M.responde(S, b); S.tela = 'DIA'; soma(S);
  }
  gab.push([h, S.din, S.fase]);
}
fs.writeFileSync(FW + 'test/test_milhao/gabarito.h', '// gerado por design/milhao/exporta.js\nstatic const struct { uint32_t h; int32_t din; int fase; } GABARITO[] = {\n' + gab.map(x => `  {${x[0]}u, ${x[1]}, ${x[2]}},`).join('\n') + '\n};\n');
console.log('milhao.txt', fs.statSync(FW + 'jogos/milhao.txt').size, 'bytes; fases', [0, 1, 2].map(f => gab.filter(x => x[2] === f).length).join('/'));
