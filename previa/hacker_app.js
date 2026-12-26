// CyberDeck — modelo "ctOS" (direção Watch Dogs 2 / Legion · DedSec).
// Front novo da TELA do aparelho. Reusa do core (redesign_app.js): Tela, Deck, olho, tingeOlho,
// EASE_OUT/INOUT/DRAWER, clamp01, junta, rgb, REDES, BT_DEV. Não toca no firmware.
// Organização + hacker bonito: status bar fixa, breadcrumb de caminho, nós como "alvos" com
// colchetes de lock-on, reticle de scan, acento ciano coeso + magenta só p/ perigo/aberto.

const HX = 14, HW = 212, HR = 226;              // margem, largura útil, borda direita
const bitsSinal = dbm => dbm > -52 ? 4 : dbm > -66 ? 3 : dbm > -80 ? 2 : 1;
const NFC_SALVOS = [['04:9F:2B:7A', 'MIFARE 1K', 16], ['DE:AD:BE:EF', 'MIFARE 1K', 16], ['A1:B2:C3:D4', 'NTAG215', 0]];
const CANAIS = [6, 1, 11, 6, 9, 1, 3];
const ctos = (ms, i = 0) => `0${Math.floor(ms / 83 + i) % 16 | 0}`.slice(-2).toUpperCase(); // ruído hex "vivo"

const ctOS = {
  nome: 'ctOS', tag: 'watch_dogs', dur: 230, trans: 'ctos',
  pal: {
    bg: '#06080C', card: '#0C131B', line: '#182634', tx: '#E8EEF2', mu: '#5E6E7E',
    ac: '#27E6D0', ac2: '#0F8F86', mg: '#FF3D8A', am: '#FFC53D', glass: '#8FB8C8',
  },
  eyePal: { g: '#07100E', d: '#2E5A51', o: '#CFE6DE', r: '#27E6D0' },
  acc() { return this.pal.ac; },

  // ---------------- helpers de desenho ----------------
  eye(t, x, y, k, humor, ms, div = 1, op = 1) {
    const o = tingeOlho(this.eyePal); olho(t, x, y, k, humor === 'busca' ? 'normal' : humor, ms, div, op); restauraOlho(o);
  },
  cursor(t, x, y, ms, cor) { if (Math.floor(ms / 530) % 2) t.bloco(x, y, 7, 11, cor); },
  // colchetes de alvo ctOS (quatro cantos)
  alvo(t, x, y, w, h, cor, L = 8, g = 1) {
    t.bloco(x, y, L, g, cor); t.bloco(x, y, g, L, cor);
    t.bloco(x + w - L, y, L, g, cor); t.bloco(x + w - g, y, g, L, cor);
    t.bloco(x, y + h - g, L, g, cor); t.bloco(x, y + h - L, g, L, cor);
    t.bloco(x + w - L, y + h - g, L, g, cor); t.bloco(x + w - g, y + h - L, g, L, cor);
  },
  bars(t, x, y, n, on, off) { for (let b = 0; b < 4; b++) t.bloco(x + b * 5, y + 12 - b * 3, 3, 3 + b * 3, b < n ? on : off); },
  // rótulo de seção "// TEXTO" com tick
  secao(t, s, y) { const p = this.pal; t.bloco(HX, y + 2, 2, 8, p.ac); t.escreve('N', s.toUpperCase(), HX + 7, y, p.mu); },
  // marcador quadrado (perfil)
  marca(t, x, y, cor) { t.bloco(x, y, 6, 6, cor); t.bloco(x + 2, y + 2, 2, 2, this.pal.bg); },

  statusbar(d, t, ms) {
    const p = this.pal;
    t.bloco(HX, 6, 6, 6, p.ac); t.bloco(HX + 2, 8, 2, 2, p.bg);
    t.escreve('N', 'ctOS', HX + 11, 5, p.tx);
    t.escreve('N', 'CYBERDECK', HX + 39, 5, p.mu);
    // bateria
    t.dir('N', '82%', HR - 16, 5, p.tx);
    t.ret(HR - 13, 5, 11, 8, p.mu); t.bloco(HR - 2, 7, 1, 4, p.mu); t.bloco(HR - 12, 6, 8, 6, p.ac);
    t.bloco(0, 16, 240, 1, p.line);
  },
  // breadcrumb ctOS//A//B + cursor
  caminho(d, t, segs, ms) {
    const p = this.pal; let x = HX, y = 23;
    const pint = (s, c) => { t.escreve('L', s, x, y, c); x += t.largura('L', s); };
    pint('ctOS', p.ac2);
    segs.forEach((s, i) => { pint('//', p.mu); pint(s.toUpperCase(), i === segs.length - 1 ? p.ac : p.mu); });
    this.cursor(t, x + 2, y - 1, ms, p.ac);
    t.bloco(HX, 39, HW, 1, p.line);
  },
  botao(d, t, id, lab, x, y, w, h, kind) {
    const p = this.pal, col = kind === 'danger' ? p.mg : kind === 'warn' ? p.am : p.ac, ap = d.botao(id, x, y, w, h);
    if (ap) { t.bloco(x, y, w, h, col); t.centro('G', lab, x + w / 2, y + ((h - 11) >> 1), p.bg); }
    else { t.ret(x, y, w, h, junta(p.bg, col, .55)); this.alvo(t, x, y, w, h, col, 7); t.centro('G', lab, x + w / 2, y + ((h - 11) >> 1), col); }
  },
  reticle(t, cx, cy, ms, humor) {
    const p = this.pal, C = rgb(p.ac);
    for (let i = 0; i < 44; i++) { const a = i / 44 * 6.283, on = ((i + Math.floor(ms / 45)) % 6) < 3; if (on) t.px(cx + Math.cos(a) * 36, cy + Math.sin(a) * 36, C); }
    for (let i = 0; i < 44; i++) { const a = -i / 44 * 6.283, on = ((i + Math.floor(ms / 70)) % 7) < 2; if (on) t.px(cx + Math.cos(a) * 44, cy + Math.sin(a) * 44, C); }
    const br = 30 + Math.round(Math.sin(ms / 260) * 3);
    this.alvo(t, cx - br, cy - br, br * 2, br * 2, p.ac, 9);
    this.eye(t, cx - 30, cy - 15, 1, humor || 'normal', ms, 2, 1);
  },
  varredura(d, t, ms, label) {
    const p = this.pal, dt = ms - d.scanIni;
    this.reticle(t, 120, 112, ms, 'normal');
    const base = 182, sweep = (dt / 1100) % 1, sx = HX + HW * sweep;
    for (let i = 0; i < 26; i++) { const x = HX + i * (HW / 26), h = 5 + ((i * 41) % 16), near = Math.abs(x - sx) < 13; t.bloco(x, base - h, 3, h, near ? p.ac : junta(p.bg, p.ac, .2)); }
    t.bloco(sx, base - 26, 1, 32, p.ac);
    t.centro('L', label + '.'.repeat(1 + Math.floor(dt / 380) % 3), 120, base + 20, p.tx);
    t.centro('N', 'ESCUTANDO O ESPECTRO // ' + ctos(ms) + ':' + ctos(ms, 5), 120, base + 38, p.mu);
  },

  // ---------------- dispatch ----------------
  render(d, t, n, ms, dd) {
    const p = this.pal; t.limpa(p.bg);
    this.statusbar(d, t, ms);
    if (n === 'inicio') return this.inicio(d, t, ms, dd);
    this[n] ? this[n](d, t, ms, dd) : this.generica(d, t, n);
  },
  generica(d, t, n) { const p = this.pal; this.caminho(d, t, [n], 0); t.centro('G', n, 120, 150, p.mu); },

  // ---------------- telas ----------------
  inicio(d, t, ms, dd) {
    const p = this.pal;
    // herói: eye com colchetes + identidade
    this.alvo(t, HX, 24, 54, 44, p.ac2, 9);
    this.eye(t, HX + 11, 36, 1, 'normal', ms, 3, 1);
    t.escreve('T', 'CYBERDECK', 80, 28, p.tx);
    t.escreve('L', 'ctOS v0.9.3 // ', 80, 50, p.mu);
    t.escreve('L', 'ocioso', 80 + t.largura('L', 'ctOS v0.9.3 // '), 50, p.ac);
    this.cursor(t, 80 + t.largura('L', 'ctOS v0.9.3 // ocioso') + 3, 49, ms, p.ac);
    t.bloco(HX, 78, HW, 1, p.line);

    // readout de sistema
    this.secao(t, '// enlace', 86);
    t.escreve('G', 'São João', HX, 100, p.tx); t.dir('L', '-66 dBm', HR - 26, 101, p.mu);
    this.bars(t, HR - 18, 100, 3, p.ac, p.line);
    t.escreve('L', '192.168.0.17 // canal 06', HX, 118, p.mu);
    t.bloco(HX, 134, HW, 1, p.line);

    // módulos como alvos
    this.secao(t, '// módulos', 142);
    const MODS = [['rede', 'REDE', 'wi-fi · bt · deauth', 1], ['nfc', 'NFC', 'ler · clonar · emular', 1], ['ir', 'INFRAVERMELHO', 'peça não conectada', 0], ['ajustes', 'AJUSTES', 'sistema · toque · energia', 1]];
    MODS.forEach((m, i) => {
      const y = 158 + i * 38, ent = clamp01((dd - i * 55) / 220), ex = EASE_OUT(ent), xx = HX + (1 - ex) * 18;
      const ap = d.botao(m[0], HX, y, HW, 34), on = m[3], col = on ? p.ac : p.mg;
      const tc = junta(p.bg, on ? p.tx : p.mu, ex), mc = junta(p.bg, p.mu, ex);
      if (ap) { t.bloco(HX, y, HW, 34, p.card); this.alvo(t, HX, y, HW, 34, col, 8); }
      this.marca(t, xx, y + 7, junta(p.bg, col, ex));
      t.escreve('N', `0${i + 1}`, xx + 13, y + 5, mc);
      t.escreve('G', m[1], xx + 13 + t.largura('N', `0${i + 1}`) + 8, y + 3, tc);
      t.escreve('L', m[2], xx + 13, y + 19, mc);
      t.dir('G', on ? '>' : '×', HR - 4, y + 11, junta(p.bg, col, ex));
      t.bloco(HX, y + 34, HW, 1, junta(p.bg, p.line, ex));
    });
  },

  rede(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['rede'], ms);
    this.secao(t, '// vetores', 50);
    const V = [['scan', 'SCANNER WI-FI', 'mapear e perfilar nós', p.ac], ['bt', 'BLUETOOTH', 'rastrear dispositivos', p.ac], ['deauth', 'DESAUTENTICAÇÃO', 'derrubar clientes', p.mg]];
    V.forEach((v, i) => {
      const y = 66 + i * 54, ent = clamp01((dd - i * 60) / 220), ex = EASE_OUT(ent), xx = HX + (1 - ex) * 20;
      const ap = d.botao(v[0], HX, y, HW, 46);
      if (ap) { t.bloco(HX, y, HW, 46, p.card); this.alvo(t, HX, y, HW, 46, v[3], 9); }
      this.marca(t, xx, y + 8, junta(p.bg, v[3], ex));
      t.escreve('G', v[1], xx + 14, y + 7, junta(p.bg, p.tx, ex));
      t.escreve('L', v[2], xx + 14, y + 25, junta(p.bg, p.mu, ex));
      t.dir('G', '>', HR - 2, y + 16, junta(p.bg, v[3], ex));
      t.bloco(HX, y + 46, HW, 1, junta(p.bg, p.line, ex));
    });
  },

  scan(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['rede', 'scan'], ms);
    if (ms - d.scanIni < 1800) return this.varredura(d, t, ms, 'perfilando nós');
    const lista = (d.soAbertas ? REDES.filter(r => !r[2]) : REDES), tot = lista.length;
    this.secao(t, `// ${tot} nós detectados`, 48);
    const atualiza = d.botao('atualiza', HR - 18, 43, 18, 15); t.icone('atualiza', HR - 16, 44, 1, atualiza ? p.ac : p.mu);
    lista.slice(d.pag * 4, d.pag * 4 + 4).forEach((e, i) => {
      const y = 64 + i * 48, ent = clamp01((dd - i * 55) / 220), ex = EASE_OUT(ent);
      const idx = d.pag * 4 + i, ap = d.botao('rede' + idx, HX, y, HW, 44), aberta = !e[2];
      if (ap) { t.bloco(HX, y, HW, 44, p.card); this.alvo(t, HX, y, HW, 44, aberta ? p.mg : p.ac, 8); }
      this.marca(t, HX, y + 6, aberta ? p.mg : p.ac);
      t.escreve('G', e[0], HX + 12, y + 4, p.tx, 150);
      t.escreve('N', aberta ? 'ABERTA' : 'WPA2', HX + 12, y + 23, aberta ? p.mg : p.mu);
      t.dir('L', e[1] + ' dBm', HR - 24, y + 22, p.mu);
      this.bars(t, HR - 18, y + 20, bitsSinal(e[1]), aberta ? p.mg : p.ac, p.line);
      if (ap) t.dir('G', '>', HR - 2, y + 4, aberta ? p.mg : p.ac);
      t.bloco(HX, y + 44, HW, 1, p.line);
      if (ex < 1) t.bloco(HX + HW * ex, y, HW * (1 - ex), 44, p.bg);   // reveal esquerda→direita
    });
    this.botao(d, t, 'filtro', d.soAbertas ? 'TODAS' : 'SÓ ABERTAS', HX, 262, 100, 28, d.soAbertas ? 'warn' : null);
    this.botao(d, t, 'mais', `PÁG ${d.pag + 1}/${Math.ceil(tot / 4)}`, HX + 108, 262, HW - 108, 28);
  },

  detalhe(d, t, ms, dd) {
    const p = this.pal, e = REDES[d.redeEscolhida] || REDES[0], aberta = !e[2];
    this.caminho(d, t, ['rede', 'scan', e[0].length > 9 ? e[0].slice(0, 8) + '…' : e[0]], ms);
    // cartão de perfil do alvo
    this.alvo(t, HX, 48, HW, 52, aberta ? p.mg : p.ac, 10);
    this.eye(t, HX + 8, 60, 1, 'normal', ms, 3, .9);
    t.escreve('G', e[0], HX + 48, 54, p.tx, 150);
    t.escreve('N', aberta ? 'REDE ABERTA // ALVO FÁCIL' : 'WPA2-PSK // PROTEGIDA', HX + 48, 72, aberta ? p.mg : p.ac2);
    t.escreve('L', 'BSSID A4:2B:' + ctos(ms) + ':' + ctos(ms, 3) + ':8C:' + ctos(ms, 7), HX + 48, 86, p.mu);

    const kv = (y, k, v, c) => { t.escreve('N', k.toUpperCase(), HX, y, p.mu); t.dir('G', v, HR, y - 1, c || p.tx); t.bloco(HX, y + 18, HW, 1, p.line); };
    kv(112, 'sinal', e[1] + ' dBm', p.tx); this.bars(t, HX + 64, 112, bitsSinal(e[1]), aberta ? p.mg : p.ac, p.line);
    kv(138, 'canal', String(CANAIS[d.redeEscolhida % CANAIS.length]));
    kv(164, 'segurança', aberta ? 'nenhuma' : 'WPA2', aberta ? p.mg : p.tx);
    kv(190, 'clientes', String(2 + (d.redeEscolhida % 4)));

    this.botao(d, t, 'evil', 'EVIL TWIN', HX, 222, HW, 30);
    this.botao(d, t, 'deauth', 'DEAUTH', HX, 258, 100, 30, 'danger');
    this.botao(d, t, 'conectar', 'CONECTAR', HX + 108, 258, HW - 108, 30);
  },

  evil(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['rede', 'evil_twin'], ms);
    this.secao(t, '// ponto de acesso falso', 50);
    t.escreve('G', d.ssidAp, HX, 68, p.tx);
    t.escreve('N', 'PORTAL ' + ['PADRÃO', 'TP-LINK', 'INTELBRAS', 'GOOGLE'][d.temaPortal % 4], HX, 86, p.ac2);
    const on = d.apAtivo, anim = on && ms - d.apAnim < 1200;
    this.alvo(t, HX, 104, HW, 56, on ? p.ac : p.line, 10);
    t.escreve('N', 'ESTADO', HX + 10, 114, p.mu);
    t.escreve('T', anim ? 'SUBINDO' + '.'.repeat(1 + Math.floor((ms - d.apAnim) / 300) % 3) : on ? 'NO AR' : 'PARADO', HX + 10, 128, on ? p.ac : p.mu);
    t.dir('N', 'CLIENTES', HR - 10, 114, p.mu); t.dir('D', on ? String(d.clientes) : '0', HR - 10, 122, on ? p.ac : p.mu);
    this.secao(t, '// credenciais capturadas', 172);
    if (on && d.clientes) CREDS.slice(0, 2).forEach((c, i) => { const y = 188 + i * 22; t.escreve('G', c[0], HX, y, p.tx); t.dir('L', c[1], HR, y, p.mu); t.bloco(HX, y + 17, HW, 1, p.line); });
    else t.escreve('L', on ? 'aguardando vítimas…' : 'inicie o AP para capturar', HX, 190, p.mu);
    this.botao(d, t, 'apliga', on ? 'DERRUBAR AP' : 'SUBIR AP', HX, 262, HW, 28, on ? 'danger' : null);
  },

  deauth(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['rede', 'deauth'], ms);
    this.secao(t, '// desautenticação', 50);
    t.escreve('L', 'expulsa clientes do ponto de acesso', HX, 68, p.mu);
    const on = d.deauth;
    this.reticle(t, 120, 136, ms, on ? 'normal' : 'falta');
    t.centro('T', on ? 'ATACANDO' : 'ARMADO', 120, 190, on ? p.mg : p.mu);
    t.centro('N', on ? 'PACOTES ' + (120 + Math.floor((ms - d.deauthIni) / 40)) : 'alvo: broadcast', 120, 210, p.mu);
    this.botao(d, t, 'armar', on ? 'PARAR' : 'DISPARAR', HX, 262, HW, 28, 'danger');
  },

  bt(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['rede', 'bluetooth'], ms);
    if (ms - d.scanIni < 1600) return this.varredura(d, t, ms, 'farejando BLE');
    this.secao(t, `// ${BT_DEV.length} dispositivos`, 48);
    const atualiza = d.botao('atualiza', HR - 18, 43, 18, 15); t.icone('atualiza', HR - 16, 44, 1, atualiza ? p.ac : p.mu);
    BT_DEV.slice(0, 4).forEach((e, i) => {
      const y = 64 + i * 48, ent = clamp01((dd - i * 55) / 220), ex = EASE_OUT(ent);
      const ap = d.botao('bt' + i, HX, y, HW, 44);
      if (ap) { t.bloco(HX, y, HW, 44, p.card); this.alvo(t, HX, y, HW, 44, p.ac, 8); }
      this.marca(t, HX, y + 6, p.ac);
      t.escreve('G', e[0], HX + 12, y + 4, p.tx, 150);
      t.escreve('N', e[3], HX + 12, y + 23, p.mu);
      t.dir('L', e[1] + ' dBm', HR - 24, y + 22, p.mu);
      this.bars(t, HR - 18, y + 20, bitsSinal(e[1]), p.ac, p.line);
      t.bloco(HX, y + 44, HW, 1, p.line);
      if (ex < 1) t.bloco(HX + HW * ex, y, HW * (1 - ex), 44, p.bg);
    });
  },

  nfc(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['nfc'], ms);
    this.reticle(t, 120, 96, ms, 'normal');
    t.centro('L', 'aproxime um cartão', 120, 150, p.mu);
    this.secao(t, '// cartões salvos', 170);
    NFC_SALVOS.forEach((c, i) => {
      const y = 186 + i * 32, ent = clamp01((dd - i * 55) / 220), ex = EASE_OUT(ent), xx = HX + (1 - ex) * 16;
      const ap = d.botao('nfc' + i, HX, y, HW, 28);
      if (ap) { t.bloco(HX, y, HW, 28, p.card); this.alvo(t, HX, y, HW, 28, p.ac, 7); }
      this.marca(t, xx, y + 4, junta(p.bg, p.ac, ex));
      t.escreve('G', c[0], xx + 12, y + 1, junta(p.bg, p.tx, ex), 108);
      t.dir('N', c[1], HR - 2, y + 3, p.mu);
      t.bloco(HX, y + 28, HW, 1, junta(p.bg, p.line, ex));
    });
  },

  ir(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['ir'], ms);
    this.eye(t, 96, 70, 1, 'falta', ms, 2, 1);
    t.centro('T', 'SEM PEÇA', 120, 128, p.mu);
    t.centro('L', 'falta conectar o módulo IR', 120, 150, p.mu);
    this.alvo(t, HX, 176, HW, 64, p.line, 9);
    const kv = (y, k, v) => { t.escreve('N', k, HX + 12, y, p.mu); t.dir('L', v, HR - 12, y, p.tx); };
    kv(188, 'RECEPTOR', 'IO39 (S)');
    kv(206, 'EMISSOR', 'IO38 (S)');
    kv(224, 'RESISTOR', '51 ohm · série');
  },

  ajustes(d, t, ms, dd) {
    const p = this.pal; this.caminho(d, t, ['ajustes'], ms);
    this.secao(t, '// sistema', 50);
    d.cfg.forEach((o, i) => {
      const y = 66 + i * 36, ent = clamp01((dd - i * 45) / 200), ex = EASE_OUT(ent), xx = HX + (1 - ex) * 14;
      const ap = d.botao('cfg' + i, HX, y, HW, 32);
      if (ap) { t.bloco(HX, y, HW, 32, p.card); this.alvo(t, HX, y, HW, 32, p.ac, 7); }
      t.escreve('G', o.lab, xx + 2, y + 9, junta(p.bg, p.tx, ex));
      if (o.t === 'sw') {
        const on = o.v, sw = HR - 34; t.ret(sw, y + 7, 30, 16, on ? p.ac : p.mu);
        t.bloco(on ? sw + 16 : sw + 3, y + 10, 11, 10, on ? p.ac : p.mu);
        t.dir('N', on ? 'ON' : 'OFF', HR, y + 22, p.mu);
      } else t.dir('G', String(o.v), HR - 2, y + 8, p.ac);
      t.bloco(HX, y + 32, HW, 1, junta(p.bg, p.line, ex));
    });
  },

  // ---------------- navegação ----------------
  acao(d, id) {
    if (id === 'voltar') { d.voltar(); return true; }
    if (['rede', 'nfc', 'ir', 'ajustes', 'scan', 'bt', 'deauth', 'evil'].includes(id)) {
      d.vai(id); if (id === 'scan' || id === 'bt' || id === 'nfc') d.scanIni = d.ms; return true;
    }
    if (id === 'atualiza') { d.scanIni = d.ms; d.listaIni = d.ms; d.pag = 0; return true; }
    if (id === 'filtro') { d.soAbertas = !d.soAbertas; d.pag = 0; d.listaIni = d.ms; return true; }
    if (id === 'mais') { const tot = (d.soAbertas ? REDES.filter(r => !r[2]) : REDES).length; d.pag = (d.pag + 1) % Math.ceil(tot / 4); d.listaIni = d.ms; return true; }
    if (id.startsWith('rede')) { d.redeEscolhida = +id.slice(4); d.vai('detalhe'); return true; }
    if (id === 'conectar') { d.vai('evil'); return true; }   // atalho de demo
    if (id === 'apliga') { d.apAtivo = !d.apAtivo; d.apAnim = d.ms; d.clientes = d.apAtivo ? 2 : 0; return true; }
    if (id === 'armar') { d.deauth = !d.deauth; d.deauthIni = d.ms; return true; }
    if (id.startsWith('bt') && id !== 'bt') return true;
    if (id.startsWith('nfc') && id !== 'nfc') return true;
    if (id.startsWith('cfg')) { const o = d.cfg[+id.slice(3)]; if (o.t === 'sw') { o.v = !o.v; if (o.lab === 'Movimento') OPC.reduzido = !o.v; } else if (o.lab === 'Reiniciar') { d.reinicia(); } return true; }
    return true;
  },

  // transição "scan ctOS": linha ciano varrendo + glitch leve nas bordas
  compor(d, A, B, p) {
    const o = d.saida.data, a = A.data, b = B.data;
    if (OPC.reduzido) { const ez = EASE_OUT(p); for (let i = 0; i < 320 * 240 * 4; i += 4) { for (let k = 0; k < 3; k++) o[i + k] = a[i + k] + (b[i + k] - a[i + k]) * ez; o[i + 3] = 255; } return d.saida; }
    const ez = EASE_INOUT(p), front = Math.round(ez * 332) - 6, C = rgb(this.pal.ac);
    for (let y = 0; y < 320; y++) {
      const useB = y < front, near = Math.abs(y - front) < 2;
      const sh = near ? (((y * 13) % 5) - 2) * 3 : 0;
      for (let x = 0; x < 240; x++) {
        const s = (y * 240 + x) * 4;
        if (near) { o[s] = C[0]; o[s + 1] = C[1]; o[s + 2] = C[2]; o[s + 3] = 255; continue; }
        let sx = x - sh; if (sx < 0) sx = 0; else if (sx > 239) sx = 239;
        const src = useB ? b : a, si = (y * 240 + sx) * 4;
        o[s] = src[si]; o[s + 1] = src[si + 1]; o[s + 2] = src[si + 2]; o[s + 3] = 255;
      }
    }
    return d.saida;
  },
};

window.MODELOS = [ctOS];
window.Deck = Deck;
