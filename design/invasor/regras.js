// Invasor: regras puras, sem tela. Tudo em inteiros e tabelas, para portar direto para C++ no CyberDeck.
// S = estado da partida (JSON puro). opcoes(S) lista as jogadas validas; agir(S, i) executa uma delas.
{
const FORCA = 0, ESCONDER = 1, ISCA = 2, VIRUS = 3, EXPLOIT = 4, FIREWALL = 5, SOBRE = 6, CONGELAR = 7, DRENAR = 8, ROOTKIT = 9,
      CLONAR = 10, DECIFRAR = 11, VERME = 12, LOGS = 13, REFLETIR = 14, BOMBA = 15;
// n nome, k grupo, r ruido (vira alerta), cd turnos de espera, d o que faz, m o que ganha ao melhorar. Os 6 primeiros ja vem liberados.
const PROGS = [
  { n: 'Força bruta', k: 'dano',   r: 5,  cd: 0, d: 'Causa 6 de dano. Nunca precisa esperar.', m: '+2 de dano' },
  { n: 'Esconder',    k: 'defesa', r: 0,  cd: 1, d: 'Se a defesa te procurar, ela não acha. Se ela atacar, corta pela metade.', m: 'também apaga 3 de alerta' },
  { n: 'Isca',        k: 'defesa', r: 0,  cd: 3, d: 'Desvia o próximo golpe e deixa seu ataque seguinte com +4 de dano.', m: '+3 de dano no ataque seguinte' },
  { n: 'Vírus',       k: 'dano',   r: 1,  cd: 0, d: 'Infecta: 2 de dano por turno até o fim. Acumula.', m: '+1 de infecção' },
  { n: 'Exploit',     k: 'dano',   r: 2,  cd: 1, d: 'Causa 12 na defesa aberta (parada, reparando ou carregando), senão 3.', m: '+4 de dano se aberta' },
  { n: 'Firewall',    k: 'defesa', r: 0,  cd: 1, d: 'Escudo que segura 13 de qualquer golpe. Dura até ser gasto.', m: '+5 de escudo' },
  { n: 'Sobrecarga',  k: 'dano',   r: 12, cd: 2, d: 'Causa 16 de dano, mas sobe muito o alerta.', m: '+4 de dano' },
  { n: 'Congelar',    k: 'defesa', r: 2,  cd: 3, d: 'A defesa perde a vez, seja qual for o plano dela.', m: 'também causa 5 de dano' },
  { n: 'Drenar',      k: 'dano',   r: 0,  cd: 1, d: 'Causa 5 de dano e apaga 3 de alerta.', m: '+2 de dano' },
  { n: 'Rootkit',     k: 'dano',   r: 0,  cd: 0, d: 'Causa 2, +2 a cada turno seguido sem programa que sobe alerta (até 10).', m: '+2 de dano' },
  { n: 'Clonar',      k: 'apoio',  r: 0,  cd: 1, d: 'Repete seu último programa, sem subir o alerta.', m: '+3 de dano na cópia' },
  { n: 'Decifrar',    k: 'apoio',  r: 0,  cd: 2, d: 'Tira o escudo da defesa e dobra o dano dos seus 2 próximos ataques.', m: 'também causa 4 de dano' },
  { n: 'Verme',       k: 'dano',   r: 3,  cd: 0, d: 'Causa 3, depois 6, 9 e 12. Volta a 3 na próxima máquina.', m: '+2 de dano' },
  { n: 'Apagar logs', k: 'defesa', r: 0,  cd: 3, d: 'Apaga 10 de alerta.', m: 'apaga mais 4' },
  { n: 'Refletir',    k: 'defesa', r: 0,  cd: 2, d: 'Anula o golpe deste turno e devolve metade dele como dano.', m: '+4 de dano no reflexo' },
  { n: 'Bomba',       k: 'dano',   r: 0,  cd: 2, d: 'Explode em 2 turnos e causa 15 de dano.', m: '+5 de dano' },
];
// Intencoes: [tipo, valor, peso]. scan e rastro sobem o alerta; repara, dorme e carrega deixam a defesa "aberta".
const DEFS = [
  { n: 'Sentinela',   hp: 15, risco: 1, regra: 'sem truques', i: [['scan', 11, 4], ['rastro', 8, 2], ['dorme', 0, 3]] },
  { n: 'Antivírus',   hp: 16, risco: 1, regra: 'ao reparar, limpa vírus e bombas', i: [['scan', 12, 4], ['repara', 5, 3], ['rastro', 8, 2]] },
  { n: 'Muralha',     hp: 13, risco: 2, regra: 'cada golpe seu perde 3 de dano', i: [['blinda', 5, 2], ['scan', 12, 3], ['rastro', 9, 3], ['dorme', 0, 2]] },
  { n: 'Honeypot',    hp: 17, risco: 2, regra: 'programas sobem alerta em dobro', i: [['scan', 10, 3], ['dorme', 0, 4], ['rastro', 9, 2]] },
  { n: 'Cofre',       hp: 13, risco: 2, regra: 'ganha 4 de escudo por turno sem dano', i: [['carrega', 0, 2], ['scan', 11, 3], ['dorme', 0, 2], ['rastro', 9, 2]] },
  { n: 'Rastreador',  hp: 18, risco: 3, regra: 'cada golpe dele vem 2 mais forte', i: [['rastro', 7, 5], ['scan', 9, 2], ['dorme', 0, 2]] },
  { n: 'Espelho',     hp: 17, risco: 2, regra: 'devolve em alerta 1/3 do seu dano', i: [['scan', 10, 3], ['dorme', 0, 3], ['repara', 4, 2]] },
  { n: 'Enxame',      hp: 15, risco: 3, regra: 'nenhum golpe tira mais que 6', i: [['scan', 11, 3], ['rastro', 9, 3], ['carrega', 0, 2]] },
  { n: 'Legado',      hp: 22, risco: 1, regra: 'dorme até você subir o alerta', i: [['scan', 14, 4], ['rastro', 11, 3], ['repara', 5, 2]] },
  { n: 'Adaptativo',  hp: 17, risco: 3, regra: 'imune ao programa que você repetir', i: [['scan', 12, 3], ['trava', 0, 2], ['rastro', 9, 2], ['dorme', 0, 2]] },
];
const CHEFES = [
  { n: 'Núcleo', hp: 40, regra: 'junta força e dá um golpe enorme', i: [['carrega', 0, 4], ['scan', 11, 2], ['repara', 5, 1], ['rastro', 9, 2]] },
  { n: 'Hidra',  hp: 38, regra: 'recupera 2 por turno', i: [['scan', 11, 3], ['rastro', 9, 3], ['dorme', 0, 3]] },
  { n: 'Oráculo', hp: 38, regra: 'enxerga você: esconder não funciona', i: [['scan', 10, 4], ['dorme', 0, 3], ['carrega', 0, 1], ['repara', 5, 2]] },
  { n: 'Kernel', hp: 38, regra: 'trava o último programa que você usou', i: [['scan', 11, 3], ['rastro', 9, 3], ['dorme', 0, 3]] },
];
const HONEYPOT = 3, COFRE = 4, RASTREADOR = 5, ESPELHO = 6, ENXAME = 7, LEGADO = 8, ADAPTATIVO = 9, NUCLEO = 10, HIDRA = 11, ORACULO = 12, KERNEL = 13;
const MURALHA = 2, ANTIVIRUS = 1;
const CONTRATOS = [
  { n: 'Roubo de dados', d: 'chegue ao fim com 100 dados', ok: S => S.dados >= 100, v: S => S.dados + '/100' },
  { n: 'Fantasma', d: 'termine com alerta até 60%', ok: S => S.alerta <= 60, v: S => S.alerta + '%' },
  { n: 'Relâmpago', d: 'termine em até 20 turnos', ok: S => S.turnos <= 20, v: S => S.turnos + '/20' },
  { n: 'Sabotagem', d: 'derrube 4 máquinas no caminho', ok: S => S.vencidas >= 4, v: S => S.vencidas + '/4' },
  { n: 'Assinatura', d: 'não troque nenhum programa', ok: S => !S.trocas, v: S => S.trocas ? 'falhou' : 'ok' },
  { n: 'Alvo difícil', d: 'derrube 3 máquinas de risco 2 ou 3', ok: S => S.dificeis >= 3, v: S => S.dificeis + '/3' },
];
const CONDS = [
  { n: 'Madrugada', d: 'quem te procura sobe 3 a menos, defesas com +15% de vida' },
  { n: 'Admin acordado', d: 'programas que sobem alerta sobem +2, dados +50%' },
  { n: 'Rede antiga', d: 'defesas com -15% de vida, dados -30%' },
  { n: 'Backup ativo', d: 'defesas recuperam 1 por turno, dados +30%' },
  { n: 'Conexão ruim', d: 'esperas +1 turno, seus golpes +2 de dano' },
  { n: 'Auditoria', d: 'começa com 15 de alerta e um programa melhorado' },
  { n: 'Neblina', d: 'o plano da defesa some a cada 3 turnos, dados +50%' },
  { n: 'Superaquecida', d: 'todo dano +2, todo golpe da defesa +2' },
];
const MADRUGADA = 0, ADMIN = 1, ANTIGA = 2, BACKUP = 3, RUIM = 4, AUDITORIA = 5, NEBLINA = 6, QUENTE = 7;
// Eventos: texto e duas saidas [rotulo, efeito]. Efeito: al alerta, da dados, prog/mel ganha programa/melhoria, p chance (%) de ok, senao ruim.
const EVENTOS = [
  ['Um e-mail do RH traz a planilha de senhas anexada.', ['Abrir o anexo', { p: 60, ok: { mel: 1 }, ruim: { al: 12 } }], ['Apagar o rastro', { al: -8 }]],
  ['Outro invasor já está aqui. Ele propõe dividir o que achou.', ['Aceitar', { da: 25, al: 5 }], ['Denunciar ele', { al: -12 }]],
  ['Uma impressora esquecida está ligada em duas redes.', ['Usar como ponte', { prog: 1, al: 6 }], ['Imprimir um susto', { da: 10 }]],
  ['O estagiário deixou a sessão aberta e saiu para o café.', ['Copiar tudo', { p: 55, ok: { da: 45 }, ruim: { da: 10, al: 14 } }], ['Copiar só um pouco', { da: 18 }]],
  ['Um servidor de testes tem a mesma senha do principal.', ['Estudar a falha', { mel: 1, al: 7 }], ['Vender a senha', { da: 28 }]],
  ['O técnico avisa: "vou reiniciar tudo em 5 minutos".', ['Esperar reiniciar', { al: -14 }], ['Aproveitar a pressa', { da: 30, al: 8 }]],
  ['Você acha um programa sem dono, ainda compilando.', ['Levar assim mesmo', { prog: 1 }], ['Usar as peças', { p: 50, ok: { mel: 1 }, ruim: { da: 12 } }]],
  ['A câmera do corredor pode ser controlada daqui.', ['Virar para a parede', { al: -10 }], ['Gravar o cofre', { p: 50, ok: { da: 50 }, ruim: { al: 10 } }]],
  ['Um alarme falso distrai a equipe de segurança.', ['Provocar outro', { p: 65, ok: { al: -20 }, ruim: { al: 10 } }], ['Agir em silêncio', { da: 16 }]],
  ['Há um backup antigo sem senha, mas cheio de lixo.', ['Vasculhar', { p: 40, ok: { prog: 1, da: 15 }, ruim: { al: 6 } }], ['Pegar o que der', { da: 14 }]],
  ['Um robô de atendimento quer conversar com você.', ['Convencer ele', { p: 60, ok: { al: -15 }, ruim: { al: 8 } }], ['Pedir um favor', { da: 15 }]],
  ['O roteador aceita uma atualização enviada por você.', ['Trocar o sistema', { al: 10, mel: 1, da: 10 }], ['Só limpar os logs', { al: -9 }]],
  ['Alguém publicou o mapa da rede em um fórum.', ['Comprar o mapa', { da: -20, al: -18 }], ['Ler a prévia', { da: 8 }]],
  ['Uma conta de administrador nunca foi usada.', ['Entrar com ela', { p: 50, ok: { mel: 1, da: 20 }, ruim: { al: 15 } }], ['Deixar quieta', { al: -5 }]],
  ['O ar-condicionado da sala de servidores é inteligente.', ['Aquecer a sala', { p: 60, ok: { da: 35 }, ruim: { al: 9 } }], ['Esfriar os ânimos', { al: -8 }]],
  ['Um antigo colega reconhece o seu estilo.', ['Pedir ajuda', { prog: 1, da: -10 }], ['Disfarçar', { al: -7 }]],
  ['Há uma aposta entre invasores: quem entra mais rápido?', ['Apostar 15 dados', { p: 50, ok: { da: 35 }, ruim: { da: -15 } }], ['Só assistir', { al: -4 }]],
  ['A senha do cofre é o nome do cachorro do chefe.', ['Tentar "Rex"', { p: 35, ok: { da: 70 }, ruim: { al: 9 } }], ['Pesquisar antes', { da: 15 }]],
  ['O sistema pergunta: "você é humano?"', ['Dizer que não', { p: 50, ok: { al: -22 }, ruim: { al: 11 } }], ['Sair de fininho', { al: -6 }]],
  ['Um cabo solto leva a uma máquina fora do mapa.', ['Seguir o cabo', { p: 60, ok: { prog: 1, mel: 1 }, ruim: { al: 14 } }], ['Religar o cabo', { da: 12 }]],
];
const CAMADAS = 5, NOMES_PREMIO = { dados: 'dados', prog: 'programa', mel: 'melhoria', al: 'limpar logs' };

// ---- sorteio reproduzivel (xorshift32)
function rnd(S, n) { let s = S.s | 0; s ^= s << 13; s ^= s >>> 17; s ^= s << 5; S.s = s | 0; return (s >>> 0) % n; }
function embaralha(S, v) { v = v.slice(); for (let i = v.length - 1; i > 0; i--) { const j = rnd(S, i + 1); [v[i], v[j]] = [v[j], v[i]]; } return v; }
const lim = (v, a, b) => Math.max(a, Math.min(b, v));
const defDe = c => c.d < DEFS.length ? DEFS[c.d] : CHEFES[c.d - DEFS.length];

function nova(semente, liberados, nivel, simples) {              // simples: primeira invasao, sem contrato, condicao nem defesas dificeis
  const S = { s: (semente | 0) || 1, nivel: nivel | 0, lib: liberados, alerta: 0, dados: 0, kit: [], camada: 0, turnos: 0, vencidas: 0, dificeis: 0,
              trocas: 0, tela: 'KIT', fila: [], achados: [], vistos: [], cavou: 0, c: null, fim: '' };
  for (let i = 0; i < 8; i++) rnd(S, 2);
  S.contrato = rnd(S, CONTRATOS.length); S.cond = rnd(S, CONDS.length); S.chefe = DEFS.length + rnd(S, CHEFES.length);
  if (simples) { S.simples = true; S.contrato = S.cond = -1; }
  if (S.cond === AUDITORIA) S.alerta = 15;
  const dano = embaralha(S, liberados.filter(p => PROGS[p].k === 'dano')), def = embaralha(S, liberados.filter(p => PROGS[p].k === 'defesa')), kits = [];
  for (let i = 0; i < 3; i++) {                      // todo kit tem um ataque e uma defesa; o terceiro e' livre
    const a = dano[i % dano.length], b = def[i % def.length], resto = embaralha(S, liberados.filter(p => p !== a && p !== b)); kits.push([a, b, resto[0]]);
  }
  S.kits = kits; return S;
}
function treino() {                                   // luta de treino: roteiro fixo, alterna parada e procura
  const S = nova(1, [FORCA, ESCONDER, EXPLOIT], -2, true); S.treino = true; S.kit = [FORCA, ESCONDER, EXPLOIT].map(id => ({ id, lv: 0, cd: 0 }));
  entra(S, { t: 'chefe', d: 0 }); S.c.hp = S.c.max = 26; planeja(S); return S;
}
function geraMapa(S) {
  S.nos = []; const usados = [];
  if (S.camada >= CAMADAS) { S.nos = [{ t: 'chefe', d: S.chefe }]; S.tela = 'MAPA'; return; }
  const extra = S.camada > 0 && rnd(S, 100) < 75 ? 1 : 0, premios = embaralha(S, ['dados', 'prog', 'mel', 'al']);
  for (let i = 0; i < 3 - extra; i++) {
    let d; do d = rnd(S, DEFS.length); while (usados.includes(d) || S.vistos.includes(d) || ((S.camada < 1 || S.simples) && DEFS[d].risco > 2)); usados.push(d);
    S.nos.push({ t: 'maq', d, pr: premios[i] });
  }
  if (extra) S.nos.splice(rnd(S, 3), 0, { t: ['evento', 'evento', 'mercado', 'proxy'][rnd(S, 4)] });
  S.tela = 'MAPA';
}
// ---- combate
function vidaDe(S, d) {
  let h = d < DEFS.length ? DEFS[d].hp * (90 + S.camada * 14) / 100 : CHEFES[d - DEFS.length].hp;
  h = h * (100 + S.nivel * 5) / 100; if (S.cond === MADRUGADA) h *= 1.15; if (S.cond === ANTIGA) h *= 0.85; return Math.round(h);
}
function entra(S, no) {
  const h = vidaDe(S, no.d);
  S.no = no; S.c = { d: no.d, hp: h, max: h, esc: 0, turno: 0, ven: 0, bombas: [], oculto: 0, escudo: 0, isca: 0, bonus: 0, dobro: 0, gelo: 0, reflete: -1,
                     calma: 0, verme: 0, ult: -1, copia: null, trava: -1, acordado: no.d !== LEGADO, int: null, cres: 0 };
  for (const k of S.kit) k.cd = 0;
  planeja(S); S.tela = 'COMBATE';
}
function planeja(S) {
  const c = S.c, d = defDe(c), ant = c.int; let t, v;
  if (S.treino) { c.int = c.turno % 2 ? { t: 'scan', v: 12 } : { t: 'dorme', v: 0 }; return; }
  if (!c.acordado) { c.int = { t: 'dorme', v: 0 }; return; }
  if (ant && ant.t === 'carrega') { t = 'scan'; v = c.d === NUCLEO ? 27 : 22; }
  else {
    const l = d.i.filter(x => !ant || x[0] !== ant.t || x[0] === 'scan' || (x[0] === 'rastro' && c.d === RASTREADOR)); let q = rnd(S, l.reduce((a, x) => a + x[2], 0)), x;
    for (x of l) { q -= x[2]; if (q < 0) break; }
    t = x[0]; v = x[1];
  }
  if (t === 'scan' || t === 'rastro') {
    v += Math.floor(S.camada * 0.8) + Math.floor(S.nivel / 2) + rnd(S, 4) + c.cres; if (c.d === RASTREADOR) c.cres += 2;
    if (S.cond === MADRUGADA && t === 'scan') v -= 3; if (S.cond === QUENTE) v += 2;
  }
  c.int = { t, v, oculta: S.cond === NEBLINA && c.turno % 3 === 2 };
}
const aberta = c => c.int.t === 'dorme' || c.int.t === 'repara' || c.int.t === 'carrega';
const hostil = c => c.int.t === 'scan' || c.int.t === 'rastro';
function base(S, id, lv) {                           // dano direto antes das regras da defesa
  const c = S.c;
  switch (id) {
    case FORCA: return 6 + 2 * lv; case EXPLOIT: return aberta(c) ? 12 + 4 * lv : 3; case SOBRE: return 16 + 4 * lv; case CONGELAR: return lv ? 5 * lv : 0;
    case DRENAR: return 5 + 2 * lv; case ROOTKIT: return Math.min(10, 2 + 2 * c.calma) + 2 * lv; case VERME: return Math.min(12, 3 + 3 * c.verme) + 2 * lv;
    case DECIFRAR: return lv ? 4 * lv : 0;
  }
  return 0;
}
function calcula(S, b, id) {                         // dano que um golpe direto vai tirar de fato (serve tambem para a previa no botao)
  const c = S.c; if (b <= 0) return 0; if (c.d === ADAPTATIVO && c.ult === id) return 0;
  b += c.bonus; if (S.cond === RUIM || S.cond === QUENTE) b += 2; if (c.dobro > 0 && id !== DECIFRAR) b *= 2;
  return regra(c, b);
}
function regra(c, b) { if (c.d === MURALHA) b = Math.max(0, b - 3); if (c.d === ENXAME) b = Math.min(6, b); return b; }
function ruidoDe(S, id) { let r = PROGS[id].r; if (r && S.cond === ADMIN) r += 2; if (r && S.c && S.c.d === HONEYPOT) r *= 2; return r; }
function tira(S, v, fx, quem) {
  const c = S.c; let e = Math.min(c.esc, v); c.esc -= e; v -= e; c.hp = Math.max(0, c.hp - v); if (v || e) fx.push({ a: 'def', v: -v, e, s: quem, hp: c.hp, al: S.alerta, esc: c.esc }); return v;
}
function alerta(S, v, fx, s) { const a = S.alerta; S.alerta = lim(a + v, 0, 100); if (S.alerta !== a) fx.push({ a: 'al', v: S.alerta - a, s, hp: S.c ? S.c.hp : 0, al: S.alerta, esc: S.c ? S.c.esc : 0 }); }
function podeUsar(S, i) { const k = S.kit[i], c = S.c; return k.cd <= 0 && c.trava !== i && !(k.id === CLONAR && !c.copia); }
function usa(S, i) {
  const c = S.c, k = S.kit[i], fx = []; let id = k.id, lv = k.lv, mudo = false, feito = 0;
  S.turnos++;
  const chave = k.id; let nb = 0;
  if (id === CLONAR) { nb = 3 * lv; lv = c.copia.lv; id = c.copia.id; mudo = true; } else c.copia = { id, lv };
  const r = mudo ? 0 : ruidoDe(S, id), nome = PROGS[id].n;
  let b = base(S, id, lv); if (b > 0) b += nb;
  if (id === DECIFRAR) c.esc = 0;
  if (b > 0) {
    const v = calcula(S, b, chave); if (id !== DECIFRAR) { c.bonus = 0; if (c.dobro > 0) c.dobro--; }
    if (v > 0) feito = tira(S, v, fx, nome); else fx.push({ a: 'txt', s: nome + ': sem efeito', hp: c.hp, al: S.alerta, esc: c.esc });
    if (c.d === ESPELHO && feito >= 3) alerta(S, Math.floor(feito / 3), fx, 'Reflexo do espelho');
  }
  if (r) alerta(S, r, fx, nome);
  switch (id) {
    case ESCONDER: c.oculto = 1; if (lv) alerta(S, -3 * lv, fx, 'Esconder'); break;
    case ISCA: c.isca = 1; c.bonus = 4 + 3 * lv; break;
    case VIRUS: if (!(c.d === ADAPTATIVO && c.ult === chave)) c.ven += 2 + lv; break;
    case FIREWALL: c.escudo += 13 + 5 * lv; break;
    case CONGELAR: c.gelo = 1; break;
    case DRENAR: alerta(S, -3, fx, 'Drenar'); break;
    case DECIFRAR: c.dobro = 2; break;
    case VERME: c.verme++; break;
    case LOGS: alerta(S, -10 - 4 * lv, fx, 'Logs apagados'); break;
    case REFLETIR: c.reflete = 4 * lv; break;
    case BOMBA: c.bombas.push({ t: 2, v: 15 + 5 * lv }); break;
  }
  c.calma = r ? 0 : c.calma + 1; const acorda = r > 0 && !c.acordado;
  for (const q of S.kit) if (q.cd > 0) q.cd--;
  k.cd = PROGS[k.id].cd ? PROGS[k.id].cd + (S.cond === RUIM ? 1 : 0) : 0; const travada = c.trava; c.trava = -1; c.ult = chave;
  // efeitos que correm sozinhos
  if (c.hp > 0 && c.ven) feito += tira(S, regra(c, c.ven), fx, 'Vírus');
  for (const q of c.bombas) if (--q.t < 0 && c.hp > 0) feito += tira(S, regra(c, q.v), fx, 'Bomba');
  c.bombas = c.bombas.filter(q => q.t >= 0);
  if (c.hp <= 0) return ganhou(S, fx);
  if (S.alerta >= 100) return perdeu(S, fx);
  // vez da defesa
  const t = c.int.t, d = defDe(c); let v = c.int.v;
  if (c.gelo) fx.push({ a: 'txt', s: d.n + ' congelou', hp: c.hp, al: S.alerta, esc: c.esc });
  else if (hostil(c)) {
    const nomeG = t === 'scan' ? d.n + ' te achou' : d.n + ' atacou', cego = c.d === ORACULO;
    if (c.reflete >= 0) feito += tira(S, regra(c, (v >> 1) + c.reflete), fx, 'Reflexo');
    else if (c.isca) { c.isca = 0; fx.push({ a: 'txt', s: 'O golpe caiu na isca', hp: c.hp, al: S.alerta, esc: c.esc, bom: 1 }); }
    else {
      if (c.oculto && !cego) v = t === 'scan' ? 0 : v >> 1;
      if (!v) fx.push({ a: 'txt', s: d.n + ' não achou você', hp: c.hp, al: S.alerta, esc: c.esc, bom: 1 });
      else { const e = Math.min(c.escudo, v); c.escudo -= e; v -= e; if (v) alerta(S, v, fx, nomeG); else fx.push({ a: 'txt', s: 'Seu escudo segurou', hp: c.hp, al: S.alerta, esc: c.esc, bom: 1 }); }
    }
  } else if (t === 'repara') { const q = Math.min(v, c.max - c.hp); c.hp += q; if (c.d === ANTIVIRUS) { c.ven = 0; c.bombas = []; } fx.push({ a: 'cura', v: q, s: d.n + ' reparou', hp: c.hp, al: S.alerta, esc: c.esc }); }
  else if (t === 'blinda') { c.esc += v; fx.push({ a: 'cura', v: 0, s: d.n + ' ergueu escudo', hp: c.hp, al: S.alerta, esc: c.esc }); }
  else if (t === 'trava') { c.trava = i; fx.push({ a: 'txt', s: PROGS[k.id].n + ' travado', hp: c.hp, al: S.alerta, esc: c.esc }); }
  if (c.hp <= 0) return ganhou(S, fx);
  if (c.d === KERNEL && !c.gelo && k.cd <= 0) c.trava = i;
  if (c.d === COFRE && !feito) { c.esc += 4; fx.push({ a: 'cura', v: 0, s: 'Cofre ganhou 4 de escudo', hp: c.hp, al: S.alerta, esc: c.esc }); }
  const regen = (c.d === HIDRA ? 2 : 0) + (S.cond === BACKUP ? 1 : 0); if (regen) c.hp = Math.min(c.max, c.hp + regen);
  c.oculto = 0; c.gelo = 0; c.reflete = -1; c.turno++; if (acorda) { c.acordado = true; fx.push({ a: 'txt', s: 'Você acordou o Legado', hp: c.hp, al: S.alerta, esc: c.esc }); }
  if (c.turno > 7) alerta(S, (c.turno - 7) * 2, fx, 'Demora');             // a rede percebe quem enrola
  if (S.alerta >= 100) return perdeu(S, fx);
  planeja(S);
  if (![0, 1, 2].some(q => podeUsar(S, q))) c.presa = true; else c.presa = false;
  return fx;
}
function espera(S) {                                 // so quando nenhum programa esta pronto: passa a vez
  const c = S.c, fx = [], v = c.int.v; S.turnos++;
  for (const q of S.kit) if (q.cd > 0) q.cd--; c.trava = -1; c.calma++;
  if (c.ven) tira(S, regra(c, c.ven), fx, 'Vírus');
  for (const q of c.bombas) if (--q.t < 0 && c.hp > 0) tira(S, regra(c, q.v), fx, 'Bomba'); c.bombas = c.bombas.filter(q => q.t >= 0);
  if (c.hp <= 0) return ganhou(S, fx);
  if (hostil(c)) { if (c.isca) c.isca = 0; else { const e = Math.min(c.escudo, v); c.escudo -= e; if (v - e) alerta(S, v - e, fx, 'Golpe'); } }
  else if (c.int.t === 'repara') { c.hp = Math.min(c.max, c.hp + v); if (c.d === ANTIVIRUS) { c.ven = 0; c.bombas = []; } } else if (c.int.t === 'blinda') c.esc += v;
  c.turno++; if (S.alerta >= 100) return perdeu(S, fx); planeja(S); c.presa = ![0, 1, 2].some(q => podeUsar(S, q)); return fx;
}
function valorDados(S, v) { if (S.cond === ADMIN || S.cond === NEBLINA) v = v * 3 >> 1; if (S.cond === BACKUP) v = v * 13 / 10 | 0; if (S.cond === ANTIGA) v = v * 7 / 10 | 0; return v; }
function ganhou(S, fx) {
  const no = S.no; if (no.t === 'chefe') { S.camada++; return termina(S, fx, 'venceu'); }
  S.vencidas++; const risco = DEFS[no.d].risco; if (risco >= 2) S.dificeis++; S.vistos.push(no.d);
  S.achados = []; S.fila = []; S.cavou = 0; const v = valorDados(S, 6 + risco * 4 + (no.pr === 'dados' ? 14 : 0)); S.dados += v; S.achados.push('+' + v + ' dados');
  if (no.pr === 'prog') { S.fila.push('PROG'); S.achados.push('programa'); } if (no.pr === 'mel') { S.fila.push('MEL'); S.achados.push('melhoria'); }
  if (no.pr === 'al') { S.alerta = Math.max(0, S.alerta - 12); S.achados.push('-12 de alerta'); }
  if (risco === 3) { S.fila.push('MEL'); S.achados.push('melhoria'); }
  S.tela = 'VITORIA'; return fx;
}
function perdeu(S, fx) { return termina(S, fx, 'rastreado'); }
function termina(S, fx, como) {
  S.fim = como; S.cumpriu = como === 'venceu' && !S.simples && CONTRATOS[S.contrato].ok(S); S.pontos = S.dados + S.vencidas * 15 + (como === 'venceu' ? 100 + Math.max(0, S.nivel) * 10 : 0); if (S.cumpriu) S.pontos *= 2;
  S.tela = 'FIM'; return fx;
}
// ---- fora do combate
function proximo(S) {                                // mostra as recompensas pendentes, depois segue no mapa
  const f = S.fila.shift();
  if (f === 'PROG') {
    const tem = S.kit.map(k => k.id), l = embaralha(S, S.lib.filter(p => !tem.includes(p))).slice(0, 2); if (!l.length) return proximo(S);
    S.oferta = l; S.tela = 'PROG'; return;
  }
  if (f === 'MEL') { S.tela = 'MEL'; return; }
  S.camada++; geraMapa(S);
}
function aplica(S, e) {
  let r = e, s = []; if (e.p) { S.sorte = rnd(S, 100) < e.p; r = S.sorte ? e.ok : e.ruim; }
  if (r.al) { S.alerta = lim(S.alerta + r.al, 0, 99); s.push((r.al > 0 ? '+' : '') + r.al + ' de alerta'); }
  if (r.da) { const v = r.da > 0 ? valorDados(S, r.da) : r.da; S.dados = Math.max(0, S.dados + v); s.push((v > 0 ? '+' : '') + v + ' dados'); }
  if (r.prog) { S.fila.push('PROG'); s.push('programa novo'); } if (r.mel) { S.fila.push('MEL'); s.push('melhoria'); }
  return s.join(' · ');
}
const custoCavar = S => 5 + 4 * S.cavou;
function cava(S) {
  S.alerta = Math.min(100, S.alerta + custoCavar(S)); S.cavou++; const q = rnd(S, 100);
  if (S.alerta >= 100) { perdeu(S, []); return; }
  if (q < 50) { const v = valorDados(S, 14 + rnd(S, 15)); S.dados += v; S.achados.push('+' + v + ' dados'); }
  else if (q < 75) { S.fila.push('MEL'); S.achados.push('melhoria'); } else { S.fila.push('PROG'); S.achados.push('programa'); }
}
const MERCADO = [{ n: 'Apagar 15 de alerta', c: 25, f: S => { S.alerta = Math.max(0, S.alerta - 15); } },
                 { n: 'Melhorar um programa', c: 30, f: S => S.fila.push('MEL') }, { n: 'Programa novo', c: 20, f: S => S.fila.push('PROG') }];
function opcoes(S) {                                 // jogadas validas na tela atual
  switch (S.tela) {
    case 'KIT': return [0, 1, 2];
    case 'MAPA': return S.nos.map((_, i) => i);
    case 'COMBATE': { const l = [0, 1, 2].filter(i => podeUsar(S, i)); return (l.length ? l : [9]).concat(S.no.t === 'chefe' ? [] : [8]); }     // 8 foge, 9 espera
    case 'VITORIA': return S.cavou < 3 ? [0, 1] : [0];
    case 'PROG': return S.novo == null ? S.oferta.map((_, i) => i).concat([8]) : [0, 1, 2, 8];
    case 'MEL': return [0, 1, 2];
    case 'EVENTO': return S.ev.r != null ? [0] : [0, 1].filter(i => { const e = EVENTOS[S.ev.i][i + 1][1], g = Math.min(e.da || 0, e.ruim ? e.ruim.da || 0 : 0); return S.dados + g >= 0; });
    case 'MERCADO': return MERCADO.map((_, i) => i).filter(i => S.dados >= MERCADO[i].c && !S.comprou.includes(i)).concat([8]);
    case 'PROXY': return [0];
  }
  return [];
}
function agir(S, i) {                                // devolve a lista de efeitos do turno, para a tela animar
  if (!opcoes(S).includes(i)) return null;
  switch (S.tela) {
    case 'KIT': S.kit = S.kits[i].map(id => ({ id, lv: 0, cd: 0 })); if (S.cond === AUDITORIA) S.kit[0].lv = 1; geraMapa(S); break;
    case 'MAPA': {
      const no = S.nos[i]; S.no = no; S.fila = [];
      if (no.t === 'maq' || no.t === 'chefe') entra(S, no);
      else if (no.t === 'evento') { S.evv = S.evv || []; let e; do e = rnd(S, EVENTOS.length); while (S.evv.includes(e)); S.evv.push(e); S.ev = { i: e, r: null }; S.tela = 'EVENTO'; }
      else if (no.t === 'mercado') { S.comprou = []; S.tela = 'MERCADO'; }
      else { S.alivio = Math.min(S.alerta, 20); S.alerta -= S.alivio; S.tela = 'PROXY'; }
      break; }
    case 'COMBATE':
      if (i === 8) { S.fila = []; S.c = null; const fx = []; S.alerta = Math.min(100, S.alerta + 8); if (S.alerta >= 100) return perdeu(S, fx); S.vistos.push(S.no.d); proximo(S); return fx; }
      return i === 9 ? espera(S) : usa(S, i);
    case 'VITORIA': if (i === 1) cava(S); else { S.c = null; proximo(S); } break;
    case 'PROG':
      if (S.novo == null) { if (i === 8) proximo(S); else S.novo = S.oferta[i]; }
      else { if (i !== 8) { S.kit[i] = { id: S.novo, lv: 0, cd: 0 }; S.trocas++; S.novo = null; proximo(S); } else S.novo = null; }
      break;
    case 'MEL': S.kit[i].lv++; proximo(S); break;
    case 'EVENTO': if (S.ev.r != null) proximo(S); else { S.sorte = null; S.ev.r = aplica(S, EVENTOS[S.ev.i][i + 1][1]); } break;
    case 'MERCADO': if (i === 8) proximo(S); else { S.dados -= MERCADO[i].c; S.comprou.push(i); MERCADO[i].f(S); } break;
    case 'PROXY': proximo(S); break;
  }
  return [];
}
const Invasor = { PROGS, DEFS, CHEFES, CONTRATOS, CONDS, EVENTOS, MERCADO, CAMADAS, NOMES_PREMIO, CLONAR, nova, treino, opcoes, agir, base, calcula, ruidoDe, defDe, aberta, hostil, podeUsar, custoCavar };
if (typeof module !== 'undefined') module.exports = Invasor; else window.Invasor = Invasor;
}
