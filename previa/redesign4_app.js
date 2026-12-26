// CyberDeck — modelo 01 "Atrás do vidro": port COMPLETO do dispositivo de hoje, só com o front novo.
// Reorg pedida: Rede → [Scanner Wi-Fi, Bluetooth, Desautenticação]. Demais fluxos iguais ao de hoje.
// Reusa do redesign_app.js: Tela, Deck, olho(), ICONES, rgb/junta, EASE_*, clamp01, nivel, REDES, BT_DEV, CREDS, tingeOlho.

const NFC_CARDS = [['DE:AD:BE:EF', 'MIFARE Classic 1K', 16, 16], ['E4:3A:8C:21', 'MIFARE Classic 1K', 16, 16], ['04:9F:2B:7A:11:22:33', 'chip ISO 14443-4', 0, 0], ['A1:B2:C3:D4', 'MIFARE Classic 1K', 9, 16]];
const TEMAS_PORTAL = ['Padrão', 'TP-Link', 'Intelbras', 'Huawei', 'ZTE', 'D-Link', 'Tenda'];
const olhoLargo = (sk, t, ms, yTop, k, op, humor) => { const o = sk.tinte(); olho(t, 120 - 60 * k, yTop, k, humor, ms, 1, op); restauraOlho(o); };
const bars4 = (t, x, y, nb, on, off) => { for (let b = 0; b < 4; b++) t.bloco(x + b * 6, y + 12 - b * 4, 4, 4 + b * 4, b < nb ? on : off); };
function temaDo(ssid) { const n = ssid.toLowerCase(), r = [['tplink', 1], ['tp-link', 1], ['intelbras', 2], ['iwr', 2], ['huawei', 3], ['vivo', 3], ['zte', 4], ['claro', 4], ['d-link', 5], ['dlink', 5], ['tenda', 6]]; for (const [p, i] of r) if (n.includes(p)) return i; return 0; }
function quebra(t, f, s, x, y, maxw, passo, cor) { let l = '', yy = y; for (const ch of s) { if (t.largura(f, l + ch) > maxw && l) { t.escreve(f, l, x, yy, cor); l = ''; yy += passo; } l += ch; } if (l) t.escreve(f, l, x, yy, cor); }

const M8 = {
  nome: 'Atrás do vidro', tag: 'o olho é a tela', dur: 420,
  pal: { bg: '#06070B', card: '#121620', tx: '#ECE6DC', mu: '#7C8696', ac: '#FF3347', ok: '#5CF2A0', glass: '#9FB7CC', lid: '#180608' },
  acc() { return this.pal.ac; },
  tinte() { return tingeOlho({ r: '#FF3344', o: '#E6D6D0', d: '#7E2028', g: '#0A0608' }); },
  ico: {
    nfc: '................\n.oooooooo.......\n.o......o..o....\n.o......o.o.o...\n.o.oo...o.o.o.o.\n.o.oo...oo.o.o.o\n.o......oo.o.o.o\n.o......oo.o.o.o\n.o......oo.o.o.o\n.o.oo...oo.o.o.o\n.o.oo...o.o.o.o.\n.o......o.o.o...\n.o......o..o....\n.oooooooo.......\n................\n................',
    ajustes: '................\n.......oo.......\n....o..oo..o....\n....oooooooo....\n...ooo....ooo...\n.o.oo......oo.o.\n.ooo..oooo..ooo.\n.ooo.oo..oo.ooo.\n.ooo.oo..oo.ooo.\n.ooo..oooo..ooo.\n.o.oo......oo.o.\n...ooo....ooo...\n....oooooooo....\n....o..oo..o....\n.......oo.......\n................',
    bt: '................\n......oo........\n......ooo.......\n..o...oo.o......\n..oo..oo..o.....\n...oo.oo.oo.....\n....oooooo......\n.....oooo.......\n.....oooo.......\n....oooooo......\n...oo.oo.oo.....\n..oo..oo..o.....\n..o...oo.o......\n......ooo.......\n......oo........\n................',
  },
  tit: { rede: 'Rede', scan: 'Scanner Wi-Fi', detalhe: 'Rede', evilap: 'Evil Twin', temas: 'Portal', creds: 'Credenciais', bt: 'Bluetooth', btdetalhe: 'Dispositivo', deauth: 'Deauth', nfc: 'NFC', nfc_escanea: 'Escanear', nfc_confirma: 'Clonar', nfc_alvo: 'Clonar', nfc_fim: 'Resultado', ir: 'Infravermelho', ajustes: 'Ajustes', toque: 'Testar toque' },
  dicon(id) { return id === 'rede' ? ICONES.wifi : (this.ico[id] || ICONES[id] || ICONES.wifi); },
  render(d, t, n, ms, dd) {
    t.limpa(this.pal.bg);
    if (n === 'inicio') return this.inicio(d, t, ms, dd);
    this.header(d, t, n, ms);
    const f = this[n]; if (f) f.call(this, d, t, ms, dd);
  },
  // ---------- helpers de UI ----------
  header(d, t, n, ms) {
    const p = this.pal, bk = d.botao('voltar', 4, 4, 72, 28);
    t.escreve('G', '<', 10, 6, bk ? p.ac : p.tx); t.escreve('P', 'voltar', 24, 9, bk ? p.ac : p.mu);
    t.escreve('G', this.tit[n] || n, 92, 8, p.tx, 136);
    t.bloco(12, 40, 216, 1, junta(p.bg, p.glass, .25));
  },
  kv(t, y, k, v, cor) { const p = this.pal; t.escreve('P', k, 16, y, p.mu); t.dir('G', v, 224, y - 1, cor || p.tx, 150); t.bloco(16, y + 20, 208, 1, junta(p.bg, p.glass, .12)); },
  grande(d, t, id, lab, x, y, w, h, on) {
    const p = this.pal; x = x ?? 16; y = y ?? 272; w = w ?? 208; h = h ?? 32; on = on !== false;
    const ap = on && d.botao(id, x, y, w, h);
    t.ret(x, y, w, h, ap ? p.ac : on ? p.ac : junta(p.bg, p.glass, .3)); if (ap) t.bloco(x + 1, y + 1, w - 2, h - 2, junta(p.bg, p.ac, .2));
    t.centro('G', lab, x + w / 2, y + ((h - 13) >> 1), on ? (ap ? p.tx : p.ac) : p.mu);
  },
  radar(d, t, ms, label) {
    const p = this.pal, dt = ms - d.scanIni;
    for (let q = 0; q < 3; q++) { const r = (dt / 16 + q * 34) % 102 + 20; for (let a = 0; a < 6.283; a += 1 / r) { const X = 120 + r * Math.cos(a), Y = 172 + r * Math.sin(a); if (Y > 60 && Y < 250) t.px(X, Y, rgb(p.ac), 70 + r); } }
    const o = this.tinte(); olho(t, 60, 70, 1, 'busca', ms, 1, 0.7); restauraOlho(o);
    t.centro('G', label, 120, 258, p.tx);
  },
  listaBusca(d, t, ms, dados, idpfx, sub, dd) {   // lista paginada (scan/bt/creds)
    const p = this.pal;
    dados.slice(d.pag * 5, d.pag * 5 + 5).forEach((e, i) => {
      const y = 60 + i * 40, ap = d.botao(idpfx + i, 8, y, 224, 40), ent = clamp01((dd - i * 45) / 190);
      if (ap) t.bloco(8, y, 224, 39, p.card);
      t.escreve('G', e[0], 14, y + 3, p.tx, 168);
      t.escreve('P', sub(e), 14, y + 21, e[2] ? p.mu : p.ac);
      t.escreve('P', e[1] + ' dBm', 150, y + 21, p.mu);
      bars4(t, 204, y + 16, nivel(e[1]), p.tx, junta(p.bg, p.glass, .25));
      t.bloco(12, y + 39, 216, 1, junta(p.bg, p.glass, .12));
      if (ent < 1) t.bloco(8, y, 224 * (1 - EASE_OUT(ent)), 40, p.bg);
    });
  },
  // ---------- Início ----------
  inicio(d, t, ms, dd) {
    const p = this.pal;
    olhoLargo(this, t, ms, 16, 1, 0.95, 'normal');                 // olho menor no topo
    [['rede', 'Rede', 'pronto', 1], ['nfc', 'NFC', 'pronto', 1], ['ir', 'IR', 'sem peça', 0], ['ajustes', 'Ajustes', 'pronto', 1]].forEach(([id, lab, st, ok], i) => {
      const x = 14 + (i % 2) * 112, y0 = 98 + ((i / 2) | 0) * 92, w = 100, h = 80;
      const ap = d.botao(id, x, y0, w, h), ey = EASE_OUT(clamp01((dd - i * 60) / 240)), y = y0 + (1 - ey) * 12;
      if (ey <= 0) return;
      if (ap) { t.bloco(x, y, w, h, junta(p.bg, p.ac, .16)); t.ret(x, y, w, h, p.ac); t.bloco(x, y, w, 3, p.ac); }
      else { t.bloco(x, y, w, h, p.card); t.ret(x, y, w, h, junta(p.bg, p.glass, .18)); }
      t.sprite(this.dicon(id), x + 37, y + 14, 1.6, ap ? p.ac : p.tx);
      t.centro('G', lab, x + 50, y + 46, ap ? p.ac : p.tx);
      t.bloco(x + 16, y + 65, 6, 6, ok ? p.ac : junta(p.bg, p.glass, .35));
      t.escreve('P', st, x + 27, y + 61, p.mu, w - 34);
    });
  },
  // ---------- Rede (categoria) ----------
  rede(d, t, ms, dd) {
    const p = this.pal, it = [['scan', 'Scanner Wi-Fi', ICONES.wifi], ['bt', 'Bluetooth', this.ico.bt], ['deauth', 'Desautenticação', ICONES.deauth]];
    it.forEach(([id, lab, ic], i) => {
      const y = 64 + i * 58, ap = d.botao(id, 12, y, 216, 48), ent = clamp01((dd - i * 60) / 220);
      if (ap) { t.bloco(12, y, 216, 48, junta(p.bg, p.ac, .12)); t.bloco(12, y, 3, 48, p.ac); } else t.ret(12, y, 216, 48, junta(p.bg, p.glass, .18));
      t.sprite(ic, 24, y + 16, 1, ap ? p.ac : p.tx);
      t.escreve('G', lab, 52, y + 17, ap ? p.ac : p.tx);
      t.dir('G', '>', 216, y + 17, ap ? p.ac : p.mu);
      if (ent < 1) t.bloco(12, y, 216 * (1 - EASE_OUT(ent)), 48, p.bg);
    });
  },
  // ---------- Scanner Wi-Fi ----------
  scan(d, t, ms, dd) {
    const p = this.pal, vis = REDES.filter(r => !d.soAbertas || !r[2]), buscando = ms - d.scanIni < 2600;
    if (buscando) { this.radar(d, t, ms, 'farejando redes…'); this.grande(d, t, 'x', 'buscando', 8, 268, 110, 46, false); this.grande(d, t, 'x', '— —', 122, 268, 110, 46, false); return; }
    t.escreve('P', vis.length + ' redes', 14, 48, p.mu);
    const rb = d.botao('rescan', 196, 40, 32, 22); if (rb) t.bloco(196, 40, 32, 22, junta(p.bg, p.ac, .14)); t.sprite(ICONES.atualiza, 204, 44, 2, rb ? p.ac : p.mu);
    this.listaBusca(d, t, ms, vis, 'rede', e => e[2] ? 'com senha' : 'aberta', dd);
    this.grande(d, t, 'filtro', d.soAbertas ? 'abertas' : 'todas', 8, 268, 110, 46);
    this.grande(d, t, 'mais', 'mais ' + (d.pag + 1) + '/' + Math.max(1, Math.ceil(vis.length / 5)), 122, 268, 110, 46, vis.length > 5);
  },
  detalhe(d, t, ms) {
    const p = this.pal, vis = REDES.filter(r => !d.soAbertas || !r[2]), r = vis[d.redeEscolhida] || ['-', 0, 1];
    t.escreve('P', 'SSID', 16, 54, p.mu); t.escreve('G', r[0], 16, 72, p.tx, 208); t.bloco(16, 94, 208, 1, junta(p.bg, p.glass, .12));
    this.kv(t, 108, 'sinal', r[1] + ' dBm'); this.kv(t, 140, 'segurança', r[2] ? 'com senha' : 'aberta', r[2] ? p.tx : p.ac); this.kv(t, 172, 'canal', String(d.redeEscolhida % 11 + 1));
    t.centro('P', 'O Evil Twin será aberto com este alvo', 120, 212, p.mu);
    this.grande(d, t, 'clona', 'usar no Evil Twin', 16, 262, 208, 40);
  },
  // ---------- Evil Twin ----------
  evilap(d, t, ms) {
    const p = this.pal;
    this.kv(t, 54, 'estado', d.apAtivo ? 'ativo' : 'parado', d.apAtivo ? p.ok : p.mu);
    t.escreve('P', 'SSID', 16, 80, p.mu); t.dir('G', d.ssidAp, 224, 79, p.tx, 150); t.bloco(16, 100, 208, 1, junta(p.bg, p.glass, .12));
    this.kv(t, 108, 'canal', String(d.canalAp)); this.kv(t, 136, 'IP', d.apAtivo ? '192.168.4.1' : '-');
    this.kv(t, 164, 'portal/clientes', (d.apAtivo ? 'ativo' : 'parado') + ' / ' + (d.apAtivo ? d.clientes : 0));
    if (d.apAtivo && ms - d.apAnim < 1200) { t.escreve('P', 'iniciando', 16, 194, p.mu); const f = Math.floor((ms - d.apAnim) / 120) % 4; for (let i = 0; i < 3; i++) t.bloco(92 + i * 12, 196, 6, 6, i === f ? p.tx : junta(p.bg, p.glass, .3)); }
    else t.escreve('P', 'último: ' + d.ultimoEvento, 16, 194, p.mu, 208);
    t.escreve('P', 'deautenticar', 16, 216, p.mu);
    const dt = d.botao('deauthtog', 150, 212, 74, 20); t.ret(150, 212, 74, 20, d.deauth ? p.ac : junta(p.bg, p.glass, .25)); t.centro('P', d.deauth ? 'ligado' : 'desl.', 187, 216, d.deauth ? p.ac : p.mu);
    this.grande(d, t, 'tema', TEMAS_PORTAL[d.temaPortal] + ' >', 16, 238, 100, 30);
    this.grande(d, t, 'creds', 'Credenciais', 124, 238, 100, 30);
    this.grande(d, t, 'apliga', d.apAtivo ? 'parar' : 'iniciar', 16, 272, 208, 32);
  },
  temas(d, t, ms, dd) {
    const p = this.pal;
    TEMAS_PORTAL.forEach((nome, i) => {
      const y = 50 + i * 33, on = d.deauthDisp || i === 0, ap = on && d.botao('tema' + i, 12, y, 216, 28);
      if (ap) t.bloco(12, y, 216, 28, junta(p.bg, p.ac, .12)); if (i === d.temaPortal) t.bloco(12, y, 3, 28, p.ac);
      t.escreve('G', nome, 22, y + 6, on ? (ap || i === d.temaPortal ? p.ac : p.tx) : junta(p.bg, p.glass, .4));
      t.bloco(12, y + 30, 216, 1, junta(p.bg, p.glass, .1));
    });
  },
  creds(d, t, ms, dd) {
    const p = this.pal;
    CREDS.forEach(([site, ssid], i) => {
      const y = 50 + i * 42, ap = d.botao('cred' + i, 8, y, 224, 40); if (ap) t.bloco(8, y, 224, 40, p.card);
      t.escreve('G', site, 14, y + 5, p.tx, 180); t.escreve('P', ssid, 14, y + 23, p.mu, 200);
      t.bloco(12, y + 40, 216, 1, junta(p.bg, p.glass, .12));
    });
    t.escreve('P', CREDS.length + ' guardadas', 16, 290, p.mu);
  },
  // ---------- Bluetooth ----------
  bt(d, t, ms, dd) {
    const p = this.pal, buscando = ms - d.scanIni < 2600;
    if (buscando) { this.radar(d, t, ms, 'procurando dispositivos…'); return; }
    t.escreve('P', BT_DEV.length + ' disp.', 14, 48, p.mu);
    const rb = d.botao('rescan', 196, 40, 32, 22); if (rb) t.bloco(196, 40, 32, 22, junta(p.bg, p.ac, .14)); t.sprite(ICONES.atualiza, 204, 44, 2, rb ? p.ac : p.mu);
    this.listaBusca(d, t, ms, BT_DEV, 'btitem', e => e[2] ? 'conectável' : 'beacon', dd);
    this.grande(d, t, 'mais', 'mais ' + (d.pag + 1) + '/' + Math.max(1, Math.ceil(BT_DEV.length / 5)), 122, 268, 110, 46, BT_DEV.length > 5);
  },
  btdetalhe(d, t, ms) {
    const p = this.pal, b = BT_DEV[d.btEscolhido] || BT_DEV[0];
    t.escreve('P', 'nome', 16, 54, p.mu); t.escreve('G', b[0], 16, 72, p.tx, 208); t.bloco(16, 94, 208, 1, junta(p.bg, p.glass, .12));
    this.kv(t, 108, 'endereço', b[3]); this.kv(t, 138, 'tipo', b[4]); this.kv(t, 168, 'sinal', b[1] + ' dBm');
    this.kv(t, 198, 'anúncio', b[2] ? 'conectável' : 'só beacon'); this.kv(t, 228, 'fabricante', b[5] || '-');
  },
  // ---------- Desautenticação ----------
  deauth(d, t, ms) {
    const p = this.pal, armado = d.deauth && d.deauthDisp, pac = armado ? Math.floor((ms - d.deauthIni) / 120) : 0;
    this.kv(t, 56, 'alvo', d.deauthDisp ? d.ssidAp : 'nenhum', d.deauthDisp ? p.tx : p.mu);
    this.kv(t, 88, 'estado', armado ? 'armado' : 'parado', armado ? p.ac : p.mu);
    this.kv(t, 120, 'pacotes', String(pac));
    t.sprite(ICONES.deauth, 108, 158, 2, d.deauthDisp ? p.ac : junta(p.bg, p.glass, .4));
    if (!d.deauthDisp) t.centro('P', 'escolha um alvo no Scanner primeiro', 120, 220, p.mu);
    this.grande(d, t, 'armar', armado ? 'parar' : 'armar deauth', 16, 266, 208, 36, d.deauthDisp);
  },
  // ---------- NFC ----------
  nfc(d, t, ms, dd) {
    const p = this.pal;
    t.dir('P', NFC_CARDS.length + ' guardados', 224, 50, p.mu);
    NFC_CARDS.slice(0, 4).forEach(([uid, tipo, ok, tot], i) => {
      const y = 70 + i * 44, ap = d.botao('nfc' + i, 8, y, 224, 42), ent = clamp01((dd - i * 45) / 190);
      if (ap) t.bloco(8, y, 224, 42, p.card);
      t.escreve('G', uid, 14, y + 4, p.tx, 150); t.escreve('P', tipo, 14, y + 22, p.mu, 150);
      const st = tot ? ok + '/' + tot + ' set.' : 'só UID'; t.dir('P', st, 224, y + 15, tot ? (ok === tot ? p.ok : p.ac) : p.mu);
      t.bloco(12, y + 42, 216, 1, junta(p.bg, p.glass, .12));
      if (ent < 1) t.bloco(8, y, 224 * (1 - EASE_OUT(ent)), 42, p.bg);
    });
    this.grande(d, t, 'escanear', 'escanear', 16, 266, 208, 36);
  },
  nfc_escanea(d, t, ms) {
    const p = this.pal; const o = this.tinte(); olho(t, 60, 52, 1, 'busca', ms, 1, 1); restauraOlho(o);
    if (!d.nfcIni) {
      d.botao('nfc_le', 40, 118, 160, 110);
      t.centro('G', 'encoste o cartão no leitor', 120, 150, p.tx);
      t.centro('P', 'busca 14443-A e B · dados guardados', 120, 176, p.mu);
    } else {
      const dt = ms - d.nfcIni; if (dt > 7000) { d.troca('nfc'); return; }
      let l1, l2, set = 0;
      if (dt < 600) { l1 = 'testando chaves públicas'; l2 = '0 de 16 setores'; }
      else if (dt < 2000) { l1 = 'ataque Darkside · chave A'; l2 = 'coletando nonces'; }
      else if (dt < 3400) { l1 = 'ataque Darkside · chave A'; l2 = 'calculando candidatas…'; }
      else if (dt < 4800) { l1 = 'ataque Darkside · chave A'; l2 = 'testando candidata 3/24'; }
      else { l1 = 'lendo setor 2 de 16'; l2 = '1 de 16 setores'; set = 1; }
      t.centro('G', 'DE:AD:BE:EF', 120, 142, p.tx); t.centro('P', l1, 120, 166, p.mu);
      t.bloco(24, 190, 192, 10, junta(p.bg, p.glass, .2)); if (set) t.bloco(24, 190, 192 * set / 16, 10, p.ac);
      t.centro('P', l2, 120, 210, p.mu);
    }
    this.grande(d, t, 'cancelar', 'cancelar', 16, 266, 208, 36);
  },
  nfc_confirma(d, t, ms) {
    const p = this.pal, [uid, tipo, ok, tot] = NFC_CARDS[d.nfcSel] || NFC_CARDS[0], completo = tot > 0 && ok === tot;
    t.centro('G', completo ? 'Clonar este cartão?' : 'Não dá para clonar', 120, 56, p.tx);
    t.escreve('P', 'UID', 16, 84, p.mu); t.escreve('G', uid, 16, 100, p.tx, 208); t.bloco(16, 122, 208, 1, junta(p.bg, p.glass, .12));
    this.kv(t, 130, 'tipo', tipo); this.kv(t, 160, 'setores', tot ? ok + '/' + tot + ' lidos' : 'só UID');
    if (completo) {
      t.centro('P', 'Gen1a copia UID+dados; comum só dados.', 120, 206, p.mu);
      this.grande(d, t, 'nfc_nao', 'não', 16, 258, 100, 48); this.grande(d, t, 'nfc_clonar', 'clonar', 124, 258, 100, 48);
    } else {
      t.centro('P', tot ? 'Leitura parcial: faltam chaves.' : 'Este cartão não lê a memória.', 120, 206, p.mu);
      this.grande(d, t, 'nfc_nao', 'voltar', 16, 262, 208, 40);
    }
  },
  nfc_alvo(d, t, ms) {
    const p = this.pal, [uid] = NFC_CARDS[d.nfcSel] || NFC_CARDS[0], comum = d.nfcSel === 1;
    const o = this.tinte(); olho(t, 60, 52, 1, 'busca', ms, 1, 1); restauraOlho(o);
    if (!d.nfcIni) {
      d.botao('nfc_dest', 40, 118, 160, 110);
      t.centro('G', 'encoste o cartão de destino', 120, 150, p.tx);
      t.centro('P', 'clonar ' + uid, 120, 176, p.mu);
      this.grande(d, t, 'cancelar', 'cancelar', 16, 266, 208, 36);
    } else {
      const dt = ms - d.nfcIni;
      if (dt > 5600) { d.nfcRes = comum ? ['Clone comum (dados)', 'Dados copiados; o UID ficou o do destino. Gen1a copiaria o UID.', false] : ['Clone Gen1a completo', 'UID, chaves e dados copiados e conferidos (64 blocos).', true]; d.troca('nfc_fim'); return; }
      let tit, sub, bl = 0;
      if (dt < 1000) { tit = 'testando Gen1a…'; sub = comum ? 'comum: só dados (UID fica)' : 'Gen1a: UID + dados'; }
      else if (comum) { tit = dt < 3800 ? 'gravando comum' : 'conferindo…'; sub = 'comum: só dados (UID fica)'; bl = Math.min(64, Math.floor((dt - 1800) / 2000 * 64)); }
      else if (dt < 4000) { tit = 'gravando Gen1a'; sub = 'Gen1a: UID + dados'; bl = Math.min(64, Math.floor((dt - 1000) / 3000 * 64)); }
      else { tit = 'conferindo…'; sub = 'Gen1a: UID + dados'; bl = 64; }
      t.centro('G', tit, 120, 142, p.tx);
      t.bloco(24, 176, 192, 10, junta(p.bg, p.glass, .2)); if (bl) t.bloco(24, 176, Math.round(192 * bl / 64), 10, p.ac);
      t.centro('P', Math.max(0, bl) + ' de 64 blocos', 120, 196, p.mu); t.centro('P', sub, 120, 216, p.mu);
    }
  },
  nfc_fim(d, t, ms) {
    const p = this.pal; const o = this.tinte(); olho(t, 60, 50, 1, 'feliz', ms, 1, 1); restauraOlho(o);
    const r = d.nfcRes || ['Clone Gen1a completo', 'UID, chaves e dados copiados e conferidos.', true];
    t.centro('G', r[0], 120, 134, p.tx); quebra(t, 'P', r[1], 16, 164, 208, 16, p.mu);
    this.grande(d, t, 'nfc_ok', 'ok', 16, 266, 208, 36);
  },
  // ---------- IR / Ajustes / Toque ----------
  ir(d, t, ms) {
    const p = this.pal; const o = this.tinte(); olho(t, 60, 72, 1, 'falta', ms, 1, 1); restauraOlho(o);
    t.centro('G', 'Falta conectar a peça', 120, 170, p.tx);
    this.kv(t, 206, 'receptor (S)', 'IO39'); this.kv(t, 238, 'emissor (S)', 'IO38');
    t.centro('P', 'o emissor pede resistor', 120, 284, p.mu);
  },
  ajustes(d, t, ms) {
    const p = this.pal, s = Math.floor(ms / 1000);
    [['versão', '0.9.3'], ['placa', 'ESP32-S3'], ['memória livre', '7.8 MB'], ['ligado há', '0:' + String(Math.floor(s / 60)).padStart(2, '0') + ':' + String(s % 60).padStart(2, '0')]].forEach(([a, b], i) => this.kv(t, 58 + i * 30, a, b));
    this.grande(d, t, 'testar', 'testar o toque', 16, 196, 208, 44);
    this.grande(d, t, 'reinicia', 'reiniciar', 16, 250, 208, 44);
  },
  toque(d, t, ms) {
    const p = this.pal; d.botao('toquepad', 0, 46, 240, 274);
    const q = d.ptr && d.ptr[1] > 46 ? d.ptr : null;
    if (q) { t.bloco(0, q[1], 240, 1, junta(p.bg, p.glass, .3)); t.bloco(q[0], 46, 1, 274, junta(p.bg, p.glass, .3)); t.bloco(q[0] - 4, q[1] - 4, 9, 9, p.ac); t.escreve('G', q[0] + ', ' + q[1], 16, 296, p.tx); }
    else t.centro('G', 'aperte em qualquer lugar', 120, 180, p.mu);
  },
  // ---------- navegação (igual ao dispositivo) ----------
  acao(d, id) {
    if (id === 'voltar') {
      if (d.tela === 'nfc_alvo' && d.nfcIni) return true;
      const bk = d.tela === 'toque' ? 'ajustes' : d.tela === 'detalhe' ? 'scan' : d.tela === 'temas' || d.tela === 'creds' ? 'evilap' : d.tela === 'btdetalhe' ? 'bt' : ['nfc_escanea', 'nfc_confirma', 'nfc_alvo', 'nfc_fim'].includes(d.tela) ? 'nfc' : ['scan', 'evilap', 'bt', 'deauth'].includes(d.tela) ? 'rede' : 'inicio';
      d.vai(bk); return true;
    }
    if (['rede', 'nfc', 'ir', 'ajustes', 'scan', 'bt', 'deauth'].includes(id)) { if (id === 'scan' || id === 'bt') d.scanIni = d.ms; d.vai(id); return true; }
    if (id === 'rescan') { d.scanIni = d.ms; d.pag = 0; return true; }
    if (/^rede\d$/.test(id)) { d.redeEscolhida = d.pag * 5 + +id.slice(4); d.vai('detalhe'); return true; }
    if (/^btitem\d$/.test(id)) { d.btEscolhido = d.pag * 5 + +id.slice(6); d.vai('btdetalhe'); return true; }
    if (id === 'clona') { const vis = REDES.filter(r => !d.soAbertas || !r[2]); d.ssidAp = (vis[d.redeEscolhida] || vis[0])[0]; d.canalAp = d.redeEscolhida % 11 + 1; d.deauthDisp = true; d.deauth = true; d.temaPortal = temaDo(d.ssidAp); d.vai('evilap'); return true; }
    if (id === 'tema') { d.vai('temas'); return true; }
    if (/^tema\d$/.test(id)) { d.temaPortal = +id.slice(4); d.vai('evilap'); return true; }
    if (id === 'creds') { d.vai('creds'); return true; }
    if (id === 'deauthtog') { d.deauth = !d.deauth; return true; }
    if (id === 'armar') { d.deauth = !d.deauth; d.deauthIni = d.ms; return true; }
    if (id === 'apliga') { d.apAtivo = !d.apAtivo; d.apAnim = d.ms; d.clientes = 0; return true; }
    if (id === 'filtro') { d.soAbertas = !d.soAbertas; d.pag = 0; return true; }
    if (id === 'mais') { d.pag ^= 1; return true; }
    if (id === 'escanear') { d.nfcIni = 0; d.vai('nfc_escanea'); return true; }
    if (/^nfc\d$/.test(id)) { d.nfcSel = +id.slice(3); d.vai('nfc_confirma'); return true; }
    if (id === 'nfc_clonar') { d.nfcIni = 0; d.vai('nfc_alvo'); return true; }
    if (id === 'nfc_nao' || id === 'nfc_ok' || id === 'cancelar') { d.nfcIni = 0; d.vai('nfc'); return true; }
    if (id === 'nfc_le' || id === 'nfc_dest') { d.nfcIni = Math.max(1, d.ms); return true; }
    if (id === 'testar') { d.vai('toque'); return true; }
    if (id === 'reinicia') { d.apAtivo = false; d.vai('inicio'); return true; }
    return true;                                  // M8 controla tudo; nada cai no genérico
  },
  compor(d, A, B, p) {
    const o = d.saida.data, a = A.data, b = B.data, c = p < 0.5 ? p * 2 : (1 - p) * 2, base = p < 0.5 ? a : b;
    const lid = Math.round(EASE_OUT(c) * 172), L = rgb(this.pal.lid), lash = rgb(this.pal.ac);
    for (let y = 0; y < 320; y++) { const useLid = y < lid || y > 320 - lid; for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4; if (useLid) { o[s] = L[0]; o[s + 1] = L[1]; o[s + 2] = L[2]; } else { o[s] = base[s]; o[s + 1] = base[s + 1]; o[s + 2] = base[s + 2]; } o[s + 3] = 255; } if (y === lid - 1 || y === 320 - lid) for (let x = 0; x < 240; x++) { const s = (y * 240 + x) * 4; o[s] = lash[0]; o[s + 1] = lash[1]; o[s + 2] = lash[2]; } }
    return d.saida;
  },
  pos(d, im, ms) {                                           // vignette "assado": só re-vignette o pixel que mudou
    const data = im.data, n = data.length;
    if (!d._v) { d._v = new Float32Array(240 * 320); for (let y = 0; y < 320; y++) for (let x = 0; x < 240; x++) { const dx = (x - 120) / 160, dy = (y - 150) / 200, r = dx * dx + dy * dy; d._v[y * 240 + x] = Math.max(0.46, 1 - r * 0.7); } }
    if (!d._baked || d._baked.length !== n) { d._baked = new Uint8ClampedArray(n); d._raw = new Uint8ClampedArray(n); d._vg1 = true; }
    const V = d._v, bk = d._baked, rw = d._raw, first = d._vg1;
    for (let i = 0, px = 0; i < n; i += 4, px++) {
      const r = data[i], g = data[i + 1], b = data[i + 2];
      if (first || r !== rw[i] || g !== rw[i + 1] || b !== rw[i + 2]) {   // pixel mudou -> assa de novo
        const m = V[px]; bk[i] = r * m; bk[i + 1] = g * m; bk[i + 2] = b * m; bk[i + 3] = 255;
        rw[i] = r; rw[i + 1] = g; rw[i + 2] = b;
      }
      data[i] = bk[i]; data[i + 1] = bk[i + 1]; data[i + 2] = bk[i + 2]; data[i + 3] = 255;
    }
    d._vg1 = false;
  },
};
window.MODELOS = [M8];
window.Deck = Deck;
