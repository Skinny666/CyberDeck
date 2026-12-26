/* ============================================================================
   parts/c.js  —  Power bank + adaptador USB + espuma + NFC + IR RX/TX
   Escala 1:1 (1 unidade = 1 mm). Y para cima. X = comprimento, Z = largura.
   Cada build*() retorna um THREE.Group com origem (0,0,0) no centro da planta
   e y = 0 na base da peca.
   Helpers assumidos em escopo: mk, rbox, cyl, hex, tube, canvasTex, MAT, header, reg
   ========================================================================== */


/* ---------------------------------------------------------------------------
   POWER BANK PINENG PN-952  —  127 x 68 x 9 mm
   group.userData.cable = subgrupo (cabo verde achatado + plug USB-A macho)
   ------------------------------------------------------------------------ */
/* verde-limao da foto; ponto de saida do cabo [lx, ly] na lateral -Z */
const PB_VERDE = 0x9ccc12;
const PB_CABO = [55.5, 4.5];

function buildPowerBank() {
  const g = new THREE.Group();
  const L = 127, W = 68, H = 9;
  const halfL = L / 2, halfW = W / 2;

  /* --- textura procedural do topo: diamond pattern + logo PINENG ---------- */
  const topTex = canvasTex(L, W, function (ctx, PW, PH) {
    // base
    ctx.fillStyle = '#17171a';
    ctx.fillRect(0, 0, PW, PH);

    // brilho suave diagonal (anodizado fosco)
    const sheen = ctx.createLinearGradient(0, 0, PW, PH);
    sheen.addColorStop(0.00, 'rgba(255,255,255,0.035)');
    sheen.addColorStop(0.35, 'rgba(255,255,255,0.010)');
    sheen.addColorStop(0.62, 'rgba(255,255,255,0.045)');
    sheen.addColorStop(1.00, 'rgba(0,0,0,0.12)');
    ctx.fillStyle = sheen;
    ctx.fillRect(0, 0, PW, PH);

    // trama xadrez tipo fibra de carbono (celula ~2,4 x 1,7 mm, foto PN-952)
    const cw = 24, ch = 17;
    for (let j = 0; j * ch < PH; j++) {
      for (let i = -1; i * cw < PW; i++) {
        ctx.fillStyle = ((i + j) & 1) ? 'rgba(255,255,255,0.07)' : 'rgba(0,0,0,0.22)';
        ctx.beginPath();
        ctx.moveTo(i * cw + 3, j * ch);
        ctx.lineTo((i + 1) * cw + 3, j * ch);
        ctx.lineTo((i + 1) * cw - 3, (j + 1) * ch);
        ctx.lineTo(i * cw - 3, (j + 1) * ch);
        ctx.fill();
      }
    }

    // micro-grao
    for (let i = 0; i < 2600; i++) {
      const x = Math.random() * PW, y = Math.random() * PH;
      ctx.fillStyle = Math.random() < 0.5
        ? 'rgba(255,255,255,0.05)' : 'rgba(0,0,0,0.12)';
      ctx.fillRect(x, y, 1.4, 1.4);
    }

    // helper: texto com espacamento entre letras
    function spaced(txt, cx, cy, sp) {
      let total = 0;
      for (const ch of txt) total += ctx.measureText(ch).width + sp;
      total -= sp;
      let x = cx - total / 2;
      for (const ch of txt) {
        const w = ctx.measureText(ch).width;
        ctx.fillText(ch, x + w / 2, cy);
        x += w + sp;
      }
    }

    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';

    // logo na ponta OPOSTA as portas, ao longo do comprimento, perto da
    // lateral do cabo (posicao medida na foto: lx -46..-19, lz -18)
    ctx.fillStyle = '#f4f4f6';
    ctx.font = 'italic 800 54px "Helvetica Neue", Helvetica, Arial, sans-serif';
    spaced('PINENG', PW / 2 - 325, PH / 2 - 180, 4);
  });

  /* --- corpo --------------------------------------------------------------
     Planta com cantos R6,5. O painel de portas entra num rebaixo de 7 mm, e
     as entradas sao furos de verdade com fundo escuro. O canto +Z do lado das
     portas tem o recorte que aparece na foto (guarda o plug/adaptador).    */
  const bodyMat = MAT.plastic(0x1b1b1e, 0.7);
  const PANEL_T = 7, panelX = halfL - PANEL_T, PW2 = 27.0, RC = 6.5;
  function planta(notch) {                // Shape: sx = x, sy = -z
    const s = new THREE.Shape();
    s.moveTo(-halfL + RC, -halfW);
    if (notch) {
      s.lineTo(51, -halfW); s.lineTo(51, -PW2 - 0.4); s.lineTo(panelX, -PW2 - 0.4);
    } else {
      s.lineTo(halfL - RC, -halfW);
      s.quadraticCurveTo(halfL, -halfW, halfL, -halfW + RC);
      s.lineTo(halfL, -PW2);
    }
    s.lineTo(panelX, -PW2); s.lineTo(panelX, PW2); s.lineTo(halfL, PW2);
    s.lineTo(halfL, halfW - RC);
    s.quadraticCurveTo(halfL, halfW, halfL - RC, halfW);
    s.lineTo(-halfL + RC, halfW);
    s.quadraticCurveTo(-halfL, halfW, -halfL, halfW - RC);
    s.lineTo(-halfL, -halfW + RC);
    s.quadraticCurveTo(-halfL, -halfW, -halfL + RC, -halfW);
    return s;
  }
  function camada(notch, y0, h) {
    const e = new THREE.ExtrudeGeometry(planta(notch), { depth: h, bevelEnabled: false, curveSegments: 10 });
    e.rotateX(-Math.PI / 2);
    e.translate(0, y0, 0);
    return e;
  }
  const body = new THREE.Group();
  body.add(mk(camada(true, 0, 6.2), bodyMat));
  body.add(mk(camada(false, 6.2, H - 6.2), bodyMat));
  g.add(body);

  // tampo texturizado, com cantos arredondados e friso em volta
  function tampo(l, w, r) {
    const s = _aRoundRectPath(new THREE.Shape(), -l / 2, -w / 2, l, w, r);
    const pg = new THREE.ShapeGeometry(s, 10);
    const p = pg.attributes.position, uv = pg.attributes.uv;
    for (let i = 0; i < p.count; i++) uv.setXY(i, p.getX(i) / L + 0.5, p.getY(i) / W + 0.5);
    pg.rotateX(-Math.PI / 2);
    return pg;
  }
  const friso = mk(tampo(L - 1.6, W - 1.6, 5.8), MAT.plastic(0x070708, 0.5));
  friso.position.y = H + 0.02;
  friso.castShadow = false;
  g.add(friso);
  const topMat = MAT.plastic(0xffffff, 0.55);
  topMat.map = topTex;
  topMat.color.setHex(0x8c8c8e);
  topMat.needsUpdate = true;
  const top = mk(tampo(L - 3.4, W - 3.4, 5.0), topMat);
  top.position.y = H + 0.05;
  top.castShadow = false;
  g.add(top);

  /* --- 4 LEDs, em fila PARALELA a face das portas (foto) ----------------- */
  const ledMat = MAT.emis(0xffffff, 1.2);
  for (let i = 0; i < 4; i++) {
    const led = mk(cyl(0.45, 0.12, 16), ledMat);
    led.position.set(45, H + 0.08, 0.8 - i * 2.9);
    led.castShadow = false;
    g.add(led);
  }

  /* --- simbolo de liga/desliga gravado na lateral +Z (foto, lx ~ -12) ---- */
  {
    const t = canvasTex(8, 5, function (ctx, PW, PH) {
      ctx.fillStyle = '#1b1b1e'; ctx.fillRect(0, 0, PW, PH);
      ctx.strokeStyle = '#5a5c62'; ctx.lineWidth = 2;
      ctx.strokeRect(6, 5, PW - 12, PH - 10);
      ctx.beginPath(); ctx.arc(PW / 2, PH / 2 + 1, 10, -Math.PI * 0.3, Math.PI * 1.3); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(PW / 2, PH / 2 - 13); ctx.lineTo(PW / 2, PH / 2); ctx.stroke();
    });
    const m = MAT.plastic(0xffffff, 0.6); m.map = t;
    const p = mk(new THREE.PlaneGeometry(8, 5), m);
    p.position.set(-12, H / 2, halfW + 0.03);
    p.castShadow = false;
    g.add(p);
    reg(p, 'Símbolo de liga/desliga (lateral)', 'visto na foto · confirmar se é botão');
  }

  /* --- painel de portas (extremidade X positivo) -------------------------- */
  const portDark = MAT.plastic(0x050506, 0.95);
  const USBZ = 19.5, MUZ = 0.0, muY = H / 2 - 0.3;
  {
    const sh = _aRoundRectPath(new THREE.Shape(), -PW2, 0, PW2 * 2, H, 0.3);
    function furo(zc, w, h, yc, r) {
      sh.holes.push(_aRoundRectPath(new THREE.Path(), -zc - w / 2, yc - h / 2, w, h, r));
    }
    furo(-USBZ, 13.2, 5.7, H / 2, 0.4);     // USB-A de saida
    furo(USBZ, 13.2, 5.7, H / 2, 0.4);      // USB-A de saida
    furo(MUZ, 8.0, 3.0, muY, 1.0);          // micro-USB de entrada
    const pg = new THREE.ExtrudeGeometry(sh, { depth: PANEL_T - 0.02,
                 bevelEnabled: false, curveSegments: 6 });
    pg.rotateY(Math.PI / 2);
    pg.translate(panelX, 0, 0);
    g.add(mk(pg, MAT.plastic(0x131316, 0.55)));
    const fundo = mk(rbox(0.3, H - 1.6, PW2 * 2 - 2, 0.1), portDark);
    fundo.position.set(panelX + 0.2, H / 2, 0);
    fundo.castShadow = false;
    g.add(fundo);
  }
  // luva metalica (4 chapas) forrando a boca, como o contorno prateado da foto
  function luva(zc, yc, w, h, d, mat) {
    const x = halfL - 0.25 - d / 2;
    [[0, h / 2, w, 0.3], [0, -h / 2, w, 0.3], [w / 2, 0, 0.3, h], [-w / 2, 0, 0.3, h]]
      .forEach(function (s) {
        const m = mk(new THREE.BoxGeometry(d, s[3], s[2]), mat);
        m.position.set(x, yc + s[1], zc + s[0]);
        m.castShadow = false;
        g.add(m);
      });
  }
  /* interior escuro; so a borda da boca brilha, como na foto */
  const shellMat = MAT.plastic(0x1c1d20, 0.85);
  const bordaMat = MAT.metal(0xb4b8be, 0.35);
  function borda(zc, yc, w, h) {
    [[0, h / 2, w, 0.25], [0, -h / 2, w, 0.25], [w / 2, 0, 0.25, h], [-w / 2, 0, 0.25, h]]
      .forEach(function (s) {
        const m = mk(new THREE.BoxGeometry(0.3, s[3], s[2]), bordaMat);
        m.position.set(halfL - 0.35, yc + s[1], zc + s[0]);
        m.castShadow = false;
        g.add(m);
      });
  }
  borda(-USBZ, H / 2, 12.4, 4.9); borda(USBZ, H / 2, 12.4, 4.9); borda(MUZ, muY, 7.2, 2.2);
  [-USBZ, USBZ].forEach(function (zc) {
    luva(zc, H / 2, 12.8, 5.3, 6.2, shellMat);
    const tongue = mk(rbox(5.4, 1.8, 11.0, 0.15), MAT.plastic(0x18181b, 0.6));
    tongue.position.set(halfL - 4.0, H / 2 + 1.0, zc);
    tongue.castShadow = false;
    g.add(tongue);
    for (let i = 0; i < 4; i++) {
      const p = mk(rbox(4.6, 0.16, 1.0, 0.05), MAT.gold());
      p.position.set(halfL - 3.9, H / 2 + 0.05, zc - 3.75 + i * 2.5);
      p.castShadow = false;
      g.add(p);
    }
  });
  luva(MUZ, muY, 7.4, 2.4, 5.4, shellMat);
  const muTongue = mk(rbox(4.6, 0.6, 4.8, 0.12), MAT.plastic(0x18181b, 0.5));
  muTongue.position.set(halfL - 3.6, muY + 0.35, MUZ);
  muTongue.castShadow = false;
  g.add(muTongue);

  /* --- CABO VERDE FIXO ----------------------------------------------------
     Sai pela lateral -Z, junto do canto das portas (foto). O trajeto e
     desenhado na montagem; aqui ficam o alivio e o plug em angulo reto.    */
  const cable = new THREE.Group();
  const greenMat = MAT.rubber(PB_VERDE);
  const relief = mk(rbox(6.4, 3.2, 1.6, 0.5), greenMat);
  relief.position.set(PB_CABO[0], PB_CABO[1], -halfW - 0.3);
  cable.add(relief);

  // plug USB-A macho: carcaca quadrada ~22 x 22 x 8 (medida na foto, +-2 mm)
  const plug = new THREE.Group();
  {
    const s = _aRoundRectPath(new THREE.Shape(), -11, -11, 22, 22, 4);
    const pg = new THREE.ExtrudeGeometry(s, { depth: 7, bevelEnabled: true,
      bevelThickness: 0.5, bevelSize: 0.5, bevelOffset: -0.5, bevelSegments: 3, curveSegments: 10 });
    pg.rotateX(-Math.PI / 2);
    pg.translate(0, -3.5, 0);
    plug.add(mk(pg, greenMat));
  }
  const shell = mk(rbox(12.0, 4.5, 12.0, 0.3), MAT.metal(0xc3c8ce, 0.22));
  shell.position.x = -17;
  plug.add(shell);
  for (let s = -1; s <= 1; s += 2) {
    const win = mk(rbox(2.4, 0.2, 2.2, 0.05), portDark);
    win.position.set(-17.5, 2.2, s * 2.6);
    win.castShadow = false;
    plug.add(win);
  }
  const pRelief = mk(rbox(6.4, 3.4, 2.0, 0.6), greenMat);
  pRelief.position.set(7.0, 0, -11.6);       // saida do cabo: 90 graus do plug
  plug.add(pRelief);
  cable.add(plug);
  g.userData.plug = plug;

  g.add(cable);
  g.userData.cable = cable;

  reg(body, 'Power bank Pineng PN-952', '127 × 68 × 9 mm · 2 USB-A + micro-USB');
  return g;
}


/* ---------------------------------------------------------------------------
   ADAPTADOR USB-A FEMEA -> USB-C MACHO  —  15 x 10 x 6 mm
   ------------------------------------------------------------------------ */
function buildUsbAdapter() {
  const g = new THREE.Group();
  /* o plug USB-A macho tem 12 mm de largura: um femea nao cabe em 10 mm.
     Mantido o comprimento de 15; largura e altura sao o minimo viavel.    */
  const L = 15, W = 14, H = 7;

  const tex = canvasTex(L, W, function (ctx, PW, PH) {
    ctx.fillStyle = '#17171a';
    ctx.fillRect(0, 0, PW, PH);
    for (let i = 0; i < 700; i++) {
      ctx.fillStyle = Math.random() < 0.5 ? 'rgba(255,255,255,0.05)' : 'rgba(0,0,0,0.12)';
      ctx.fillRect(Math.random() * PW, Math.random() * PH, 1.3, 1.3);
    }
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillStyle = 'rgba(240,240,245,0.62)';
    ctx.font = '600 15px "Helvetica Neue", Helvetica, Arial, sans-serif';
    ctx.fillText('USB 3.0', PW / 2, PH / 2 - 10);
    ctx.fillStyle = 'rgba(240,240,245,0.34)';
    ctx.font = '400 11px "Helvetica Neue", Helvetica, Arial, sans-serif';
    ctx.fillText('A-F  ›  C-M', PW / 2, PH / 2 + 10);
  });

  const body = mk(rbox(L, H, W, 0.9), MAT.plastic(0x1a1a1d, 0.52));
  body.position.y = H / 2;
  g.add(body);

  // chanfro/faixa de divisao da carcaca
  const seam = mk(rbox(L - 0.4, 0.45, W - 0.4, 0.2), MAT.plastic(0x08080a, 0.45));
  seam.position.y = H / 2;
  seam.castShadow = false;
  g.add(seam);

  const topMat = MAT.plastic(0xffffff, 0.5);
  topMat.map = tex;
  topMat.needsUpdate = true;
  const top = mk(new THREE.PlaneGeometry(L - 1.4, W - 1.4), topMat);
  top.rotation.x = -Math.PI / 2;
  top.position.y = H + 0.02;
  top.castShadow = false;
  g.add(top);

  /* --- face traseira (X negativo): USB-A femea ---------------------------- */
  const cav = mk(rbox(6.0, 4.9, 12.4, 0.2), MAT.plastic(0x08080a, 0.9));
  cav.position.set(-L / 2 + 3.2, H / 2, 0);
  cav.castShadow = false;
  g.add(cav);
  const tongue = mk(rbox(4.4, 1.6, 10.6, 0.18), MAT.plastic(0xf0f0f0, 0.45));
  tongue.position.set(-L / 2 + 3.6, H / 2 - 0.85, 0);
  tongue.castShadow = false;
  g.add(tongue);
  for (let i = 0; i < 4; i++) {
    const c = mk(rbox(3.2, 0.14, 0.9, 0.05), MAT.gold());
    c.position.set(-L / 2 + 3.7, H / 2 - 0.02, -3.75 + i * 2.5);
    c.castShadow = false;
    g.add(c);
  }
  const bez = mk(rbox(0.5, 5.7, 13.2, 0.25), MAT.metal(0x6e7177, 0.4));
  bez.position.set(-L / 2 + 0.35, H / 2, 0);
  bez.castShadow = false;
  g.add(bez);

  /* --- face dianteira (X positivo): USB-C macho --------------------------- */
  // casca metalica oval 8,3 x 2,5 projetando 6 mm
  const cShell = mk(rbox(6.4, 2.5, 8.3, 1.2), MAT.metal(0xcfd4da, 0.18));
  cShell.position.set(L / 2 + 2.9, H / 2, 0);
  g.add(cShell);
  // colar na base do conector
  const collar = mk(rbox(1.2, 3.4, 9.4, 1.2), MAT.metal(0x9aa0a6, 0.3));
  collar.position.set(L / 2 + 0.4, H / 2, 0);
  collar.castShadow = false;
  g.add(collar);
  // miolo preto
  const cCore = mk(rbox(5.8, 1.05, 6.6, 0.4), MAT.plastic(0x0d0d0f, 0.5));
  cCore.position.set(L / 2 + 3.3, H / 2, 0);
  cCore.castShadow = false;
  g.add(cCore);
  // contatos dourados no miolo
  for (let s = -1; s <= 1; s += 2) {
    for (let i = 0; i < 6; i++) {
      const c = mk(rbox(4.2, 0.1, 0.4, 0.03), MAT.gold());
      c.position.set(L / 2 + 3.5, H / 2 + s * 0.5, -2.5 + i * 1.0);
      c.castShadow = false;
      g.add(c);
    }
  }

  reg(body, 'Adaptador USB-A fêmea → USB-C macho', '15 × 14 × 7 mm (estimado — medir)');
  return g;
}


/* ---------------------------------------------------------------------------
   ESPUMA SEPARADORA EVA  —  70 x 60 x 3 mm
   ------------------------------------------------------------------------ */
function buildFoam() {
  const g = new THREE.Group();
  const L = 70, W = 60, H = 3;

  const tex = canvasTex(L, W, function (ctx, PW, PH) {
    ctx.fillStyle = '#3a3c41';
    ctx.fillRect(0, 0, PW, PH);

    // manchas grandes (celulas da espuma)
    for (let i = 0; i < 520; i++) {
      const x = Math.random() * PW, y = Math.random() * PH;
      const r = 6 + Math.random() * 20;
      const a = 0.03 + Math.random() * 0.06;
      ctx.fillStyle = Math.random() < 0.5
        ? 'rgba(0,0,0,' + a.toFixed(3) + ')'
        : 'rgba(255,255,255,' + (a * 0.7).toFixed(3) + ')';
      ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
    }
    // grao fino
    for (let i = 0; i < 9000; i++) {
      const x = Math.random() * PW, y = Math.random() * PH;
      const r = 0.5 + Math.random() * 2.0;
      ctx.fillStyle = Math.random() < 0.55
        ? 'rgba(0,0,0,' + (0.10 + Math.random() * 0.22).toFixed(3) + ')'
        : 'rgba(255,255,255,' + (0.04 + Math.random() * 0.08).toFixed(3) + ')';
      ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
    }
    // poros escuros
    for (let i = 0; i < 1400; i++) {
      const x = Math.random() * PW, y = Math.random() * PH;
      ctx.fillStyle = 'rgba(0,0,0,0.32)';
      ctx.beginPath(); ctx.arc(x, y, 0.8 + Math.random() * 1.1, 0, Math.PI * 2); ctx.fill();
    }
  });

  const mat = MAT.plastic(0xffffff, 0.95);
  mat.map = tex;
  mat.roughness = 0.95;
  mat.metalness = 0.0;
  mat.needsUpdate = true;

  const body = mk(rbox(L, H, W, 1.0), mat);
  body.position.y = H / 2;
  g.add(body);

  // arestas levemente irregulares: pequenas "mordidas" arredondadas na borda
  const edgeMat = MAT.plastic(0x3a3c41, 0.95);
  edgeMat.metalness = 0.0;
  const bites = [
    [-L / 2 + 4, 0, 1.6], [-L / 2 + 22, 0, 1.1], [L / 2 - 9, 0, 1.4],
    [L / 2 - 28, 0, 1.0], [0, 0, 0]
  ];
  bites.forEach(function (b, i) {
    if (i === 4) return;
    const side = (i % 2 === 0) ? 1 : -1;
    const nub = mk(cyl(b[2], H * 0.96, 14), edgeMat);
    nub.position.set(b[0], H / 2, side * (W / 2 - 0.3));
    nub.castShadow = false;
    g.add(nub);
  });
  for (let i = 0; i < 4; i++) {
    const nub = mk(cyl(0.9 + Math.random() * 0.8, H * 0.96, 14), edgeMat);
    nub.position.set((i % 2 ? 1 : -1) * (L / 2 - 0.3), H / 2, -18 + i * 12);
    nub.castShadow = false;
    g.add(nub);
  }

  reg(body, 'Espuma separadora EVA', '70 × 60 × 3 mm');
  return g;
}


/* ---------------------------------------------------------------------------
   MODULO NFC PN532 V3  —  PCB 45 x 45 x 1,6 mm (total ~3 mm com componentes)
   Face "bonita" = face de cima. Base y = 0 na face inferior do PCB.
   ------------------------------------------------------------------------ */
function buildNfc() {
  const g = new THREE.Group();
  const S = 45, T = 1.6;
  const mm = 10;                  // px por mm no canvasTex
  const px = function (v) { return v * mm; };

  /* --- textura da face superior ------------------------------------------ */
  const tex = canvasTex(S, S, function (ctx, PW, PH) {
    function rr(x, y, w, h, r) {
      ctx.beginPath();
      ctx.moveTo(x + r, y);
      ctx.arcTo(x + w, y, x + w, y + h, r);
      ctx.arcTo(x + w, y + h, x, y + h, r);
      ctx.arcTo(x, y + h, x, y, r);
      ctx.arcTo(x, y, x + w, y, r);
      ctx.closePath();
    }
    function spaced(txt, cx, cy, sp) {
      let total = 0;
      for (const ch of txt) total += ctx.measureText(ch).width + sp;
      total -= sp;
      let x = cx - total / 2;
      for (const ch of txt) {
        const w = ctx.measureText(ch).width;
        ctx.fillText(ch, x + w / 2, cy);
        x += w + sp;
      }
    }

    // mascara de solda vermelha + mottling
    ctx.fillStyle = '#a81419';
    ctx.fillRect(0, 0, PW, PH);
    for (let i = 0; i < 900; i++) {
      const r = 4 + Math.random() * 26;
      ctx.fillStyle = Math.random() < 0.5 ? 'rgba(0,0,0,0.05)' : 'rgba(255,120,110,0.05)';
      ctx.beginPath();
      ctx.arc(Math.random() * PW, Math.random() * PH, r, 0, Math.PI * 2);
      ctx.fill();
    }
    for (let i = 0; i < 2600; i++) {
      ctx.fillStyle = Math.random() < 0.5 ? 'rgba(0,0,0,0.10)' : 'rgba(255,255,255,0.05)';
      ctx.fillRect(Math.random() * PW, Math.random() * PH, 1.4, 1.4);
    }

    // ---- moldura branca da foto: faixa larga com dois cantos chanfrados ---
    {
      const a = px(2.6), z = PW - px(2.6), k = px(6.4), m = px(1.4);
      ctx.strokeStyle = '#f3f1ee';
      ctx.lineWidth = px(2.3);
      ctx.lineJoin = 'miter';
      ctx.beginPath();
      ctx.moveTo(a + k, a); ctx.lineTo(z - m, a); ctx.lineTo(z, a + m);
      ctx.lineTo(z, z - k); ctx.lineTo(z - k, z); ctx.lineTo(a + m, z);
      ctx.lineTo(a, z - m); ctx.lineTo(a, a + k); ctx.closePath();
      ctx.stroke();
    }

    // ---- pistas finas / roteamento ----------------------------------------
    ctx.strokeStyle = 'rgba(205,165,70,0.85)';
    ctx.lineWidth = px(0.35);
    const traces = [
      [[px(18), px(5.5)], [px(18), px(14)], [px(21), px(17)]],
      [[px(20.5), px(5.5)], [px(20.5), px(13)], [px(23), px(16)]],
      [[px(23), px(5.5)], [px(23), px(16)]],
      [[px(25.5), px(5.5)], [px(25.5), px(12)], [px(27), px(16)]],
      [[px(29), px(22)], [px(36), px(22)], [px(38), px(26)]],
      [[px(16), px(26)], [px(9), px(26)], [px(7), px(30)]],
      [[px(22), px(29)], [px(22), px(37)], [px(17), px(40)]]
    ];
    traces.forEach(function (tp) {
      ctx.beginPath();
      ctx.moveTo(tp[0][0], tp[0][1]);
      for (let i = 1; i < tp.length; i++) ctx.lineTo(tp[i][0], tp[i][1]);
      ctx.stroke();
    });

    // ---- vias --------------------------------------------------------------
    const vias = [
      [8, 8], [37, 8], [8, 37], [37, 37], [14, 20], [31, 20],
      [20, 34], [26, 34], [12, 29], [33, 29], [17, 12], [28, 12]
    ];
    vias.forEach(function (v) {
      ctx.fillStyle = '#d4af37';
      ctx.beginPath(); ctx.arc(px(v[0]), px(v[1]), px(0.55), 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = '#20100c';
      ctx.beginPath(); ctx.arc(px(v[0]), px(v[1]), px(0.26), 0, Math.PI * 2); ctx.fill();
    });

    // ---- furos de montagem (cantos opostos) --------------------------------
    [[3.6, 3.6], [S - 3.6, S - 3.6]].forEach(function (h) {
      ctx.fillStyle = '#cfd3d8';
      ctx.beginPath(); ctx.arc(px(h[0]), px(h[1]), px(2.5), 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = '#0b0b0d';
      ctx.beginPath(); ctx.arc(px(h[0]), px(h[1]), px(1.5), 0, Math.PI * 2); ctx.fill();
    });

    // ---- pads do header (borda canvas-topo = Z negativo) -------------------
    ctx.fillStyle = '#e2c069';
    for (let i = 0; i < 4; i++) {
      const cx = PW / 2 + px(-3.81 + i * 2.54);
      rr(cx - px(0.8), px(1.1), px(1.6), px(2.2), px(0.4));
      ctx.fill();
    }

    // ---- serigrafia branca --------------------------------------------------
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillStyle = '#f2f2f2';
    ctx.font = '700 17px "Helvetica Neue", Helvetica, Arial, sans-serif';
    spaced('PN532 NFC MODULE', PW / 2, PH * 0.555, 1.2);
    ctx.font = '700 14px "Helvetica Neue", Helvetica, Arial, sans-serif';
    spaced('V3', PW / 2, PH * 0.555 + 20, 1.2);

    // marcacoes de pinos
    ctx.font = '600 12px "Helvetica Neue", Helvetica, Arial, sans-serif';
    const labels = ['GND', 'VCC', 'SDA', 'SCL'];
    for (let i = 0; i < 4; i++) {
      ctx.fillText(labels[i], PW / 2 + px(-3.81 + i * 2.54), px(5.6));
    }

    // referencias de componentes
    ctx.font = '500 10px "Helvetica Neue", Helvetica, Arial, sans-serif';
    ctx.fillStyle = 'rgba(245,245,245,0.80)';
    ctx.fillText('U1', PW / 2 - px(7.2), PH / 2 - px(0.4));
    ctx.fillText('SW1', px(13.0), px(10.4));
    ctx.fillText('Y1', px(33.0), px(16.0));
    ctx.fillText('D1', px(12.0), px(34.0));
    ctx.fillText('ANT', px(22.5), px(2.0) + px(39.0));

    // contorno de serigrafia do chip
    ctx.strokeStyle = 'rgba(245,245,245,0.55)';
    ctx.lineWidth = 1.6;
    ctx.strokeRect(PW / 2 - px(3.9), PH / 2 - px(3.9), px(7.8), px(7.8));
    ctx.beginPath();
    ctx.arc(PW / 2 - px(6.4), PH / 2 - px(6.4), px(0.6), 0, Math.PI * 2);
    ctx.fill();
  });

  /* --- PCB ----------------------------------------------------------------- */
  const pcb = mk(rbox(S, T, S, 0.6), MAT.pcb(0x8f1116));
  pcb.position.y = T / 2;
  g.add(pcb);

  const faceMat = MAT.pcb(0xffffff, tex);
  const face = mk(new THREE.PlaneGeometry(S - 0.3, S - 0.3), faceMat);
  face.rotation.x = -Math.PI / 2;
  face.position.y = T + 0.02;
  face.castShadow = false;
  g.add(face);

  /* --- chip QFN 10 x 10 x 1 ------------------------------------------------ */
  const chip = mk(rbox(6.4, 1.0, 6.4, 0.2), MAT.plastic(0x15151a, 0.42));
  chip.position.y = T + 0.5;
  g.add(chip);
  // chanfro superior do encapsulamento
  const chipTop = mk(rbox(9.2, 0.12, 9.2, 0.2), MAT.plastic(0x202026, 0.35));
  chipTop.position.y = T + 1.03;
  chipTop.castShadow = false;
  g.add(chipTop);
  // pontinho de orientacao
  const dot = mk(cyl(0.6, 0.1, 16), MAT.plastic(0x707076, 0.4));
  dot.position.set(-2.3, T + 1.06, -2.3);
  dot.castShadow = false;
  g.add(dot);
  // pads laterais do QFN
  for (let i = 0; i < 8; i++) {
    const off = -3.5 + i * 1.0;
    [[off, -5.1, 0], [off, 5.1, 0], [-5.1, off, 1], [5.1, off, 1]].forEach(function (p) {
      const side = p[2] === 1;
      const pad = mk(rbox(side ? 0.9 : 0.5, 0.3, side ? 0.5 : 0.9, 0.05), MAT.metal(0xb9bec4, 0.3));
      pad.position.set(p[0], T + 0.16, p[1]);
      pad.castShadow = false;
      g.add(pad);
    });
  }

  /* --- 2 DIP switches amarelos (bloco 6 x 3 x 2) --------------------------- */
  const dip = new THREE.Group();
  const dipBody = mk(rbox(6.0, 2.0, 3.0, 0.25), MAT.plastic(0xe6c21c, 0.42));
  dipBody.position.y = 1.0;
  dip.add(dipBody);
  // base preta
  const dipBase = mk(rbox(6.2, 0.4, 3.2, 0.15), MAT.plastic(0x141417, 0.5));
  dipBase.position.y = 0.2;
  dipBase.castShadow = false;
  dip.add(dipBase);
  // 2 alavancas brancas
  for (let i = 0; i < 2; i++) {
    const lev = mk(rbox(1.3, 0.6, 1.5, 0.12), MAT.plastic(0xf5f5f5, 0.35));
    lev.position.set(-1.4 + i * 2.8, 2.0, i === 0 ? -0.5 : 0.5);
    lev.castShadow = false;
    dip.add(lev);
    const slot = mk(rbox(2.1, 0.12, 1.9, 0.05), MAT.plastic(0x7a6410, 0.5));
    slot.position.set(-1.4 + i * 2.8, 1.98, 0);
    slot.castShadow = false;
    dip.add(slot);
  }
  // terminais
  for (let i = 0; i < 4; i++) {
    const t2 = mk(rbox(0.7, 0.2, 1.0, 0.05), MAT.metal(0xc7ccd2, 0.3));
    t2.position.set(-2.1 + i * 1.4, 0.1, (i % 2 ? 1.8 : -1.8));
    t2.castShadow = false;
    dip.add(t2);
  }
  dip.position.set(-13.0, T, -15.0);
  g.add(dip);

  /* --- header 4 pinos MACHO dourados em "L" (90 graus) --------------------- */
  const hdr = new THREE.Group();
  const blockZ = -S / 2 + 2.2;                   // centro do bloco plastico
  const block = mk(rbox(4 * 2.54, 2.5, 2.54, 0.2), MAT.plastic(0x121214, 0.45));
  block.position.set(0, T + 1.25, blockZ);
  hdr.add(block);
  // nervuras do bloco entre pinos
  for (let i = 0; i < 5; i++) {
    const rib = mk(rbox(0.25, 2.6, 2.7, 0.08), MAT.plastic(0x08080a, 0.45));
    rib.position.set(-5.08 + i * 2.54, T + 1.25, blockZ);
    rib.castShadow = false;
    hdr.add(rib);
  }
  // pinos dourados Ø0,64 dobrados em L (tube com joelho real)
  for (let i = 0; i < 4; i++) {
    const x = -3.81 + i * 2.54;
    const pts = [
      [x, T + 1.25, blockZ + 3.6],
      [x, T + 1.25, blockZ - 1.4],
      [x, T + 1.25, blockZ - 5.2],
      [x, T + 1.25, blockZ - 6.4],
      [x, T + 0.55, blockZ - 7.1],
      [x, T - 1.60, blockZ - 7.35],
      [x, T - 5.40, blockZ - 7.40]
    ];
    const pin = mk(tube(pts, 0.32, 48), MAT.gold());
    hdr.add(pin);
    // solda na entrada do pino no PCB
    const fillet = mk(cyl(0.72, 0.5, 14), MAT.metal(0x9fa6ad, 0.35));
    fillet.position.set(x, T + 0.2, blockZ + 2.2);
    fillet.castShadow = false;
    hdr.add(fillet);
  }
  g.add(hdr);

  /* --- furos de montagem Ø3 com aneis prateados ---------------------------- */
  [[-S / 2 + 3.6, -S / 2 + 3.6], [S / 2 - 3.6, S / 2 - 3.6]].forEach(function (h) {
    const ringGeo = new THREE.RingGeometry(1.5, 2.6, 32);
    const ringMat = MAT.metal(0xc6cad0, 0.28);
    ringMat.side = THREE.DoubleSide;
    const up = mk(ringGeo, ringMat);
    up.rotation.x = -Math.PI / 2;
    up.position.set(h[0], T + 0.05, h[1]);
    up.castShadow = false;
    g.add(up);
    const dn = mk(ringGeo, ringMat);
    dn.rotation.x = Math.PI / 2;
    dn.position.set(h[0], -0.03, h[1]);
    dn.castShadow = false;
    g.add(dn);
    // barril do furo
    const barrel = mk(cyl(1.5, T + 0.2, 24), MAT.plastic(0x0b0b0d, 0.85));
    barrel.position.set(h[0], T / 2, h[1]);
    barrel.castShadow = false;
    g.add(barrel);
  });

  /* --- SMD: cristal, capacitores, LED -------------------------------------- */
  // cristal (lata metalica)
  const xtal = mk(rbox(3.2, 0.85, 2.5, 0.35), MAT.metal(0xb6bbc1, 0.22));
  xtal.position.set(10.5, T + 0.43, -13.0);
  g.add(xtal);
  const xtalPad1 = mk(rbox(0.9, 0.12, 2.3, 0.04), MAT.metal(0xaab0b6, 0.3));
  xtalPad1.position.set(8.8, T + 0.06, -13.0);
  xtalPad1.castShadow = false;
  g.add(xtalPad1);
  const xtalPad2 = xtalPad1.clone();
  xtalPad2.position.set(12.2, T + 0.06, -13.0);
  g.add(xtalPad2);

  // capacitores / resistores 0805
  const capMat = MAT.plastic(0x2b2b30, 0.45);
  const capTan = MAT.plastic(0xa9793f, 0.5);
  const smd = [
    [6.0, -13.0, capMat], [3.0, -13.0, capMat], [-6.0, -12.0, capTan],
    [12.0, 6.0, capMat], [12.0, 9.0, capTan], [-12.0, 7.5, capMat],
    [-9.0, 12.5, capMat], [5.0, 14.5, capTan], [-2.0, -16.0, capMat]
  ];
  smd.forEach(function (c) {
    const b = mk(rbox(2.0, 0.85, 1.25, 0.15), c[2]);
    b.position.set(c[0], T + 0.43, c[1]);
    g.add(b);
    for (let s = -1; s <= 1; s += 2) {
      const cap = mk(rbox(0.5, 0.9, 1.3, 0.1), MAT.metal(0xc3c8ce, 0.3));
      cap.position.set(c[0] + s * 0.85, T + 0.45, c[1]);
      cap.castShadow = false;
      g.add(cap);
    }
  });

  // LED SMD (vermelho) com pads
  const led = mk(rbox(1.6, 0.7, 0.8, 0.12), MAT.emis(0xff3326, 1.1));
  led.position.set(-11.5, T + 0.35, 14.5);
  g.add(led);
  for (let s = -1; s <= 1; s += 2) {
    const p = mk(rbox(0.5, 0.2, 0.9, 0.05), MAT.metal(0xc3c8ce, 0.3));
    p.position.set(-11.5 + s * 0.95, T + 0.1, 14.5);
    p.castShadow = false;
    g.add(p);
  }

  reg(pcb, 'Módulo NFC PN532 V3', '45 × 45 × 3 mm');
  return g;
}


/* ---------------------------------------------------------------------------
   MODULOS IR (refeitos pelas fotos)
   Placa 19 x 15 x 1,6. +X = para onde o componente olha; header em L na
   ponta oposta, com os pinos no plano da placa, saindo para -X.
   ------------------------------------------------------------------------ */
function _irPlaca(nome, sZ, extra) {
  const L = 19, W = 15, T = 1.6;
  const g = new THREE.Group();
  const s = _aRoundRectPath(new THREE.Shape(), -L / 2, -W / 2, L, W, 0.4);
  const furos = extra.furos || [];
  furos.forEach(function (f) {
    const p = new THREE.Path();
    p.absarc(f[0], -f[1], f[2], 0, Math.PI * 2, true);
    s.holes.push(p);
  });
  const bg = new THREE.ExtrudeGeometry(s, { depth: T, bevelEnabled: false, curveSegments: 16 });
  bg.rotateX(-Math.PI / 2);
  const pcb = mk(bg, MAT.pcb(0x101013));
  g.add(pcb);
  const tex = canvasTex(L, W, function (ctx, PW, PH) {
    const X = function (x) { return PW / 2 + x * 10; }, Z = function (z) { return PH / 2 + z * 10; };
    ctx.fillStyle = '#121215'; ctx.fillRect(0, 0, PW, PH);
    ctx.strokeStyle = '#ecebe8'; ctx.lineWidth = 2;
    ctx.strokeRect(X(-8.9), Z(-4.1), 28, 82);
    extra.silk(ctx, X, Z);
    ctx.fillStyle = '#ecebe8'; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
    ctx.font = '700 22px Arial, sans-serif';
    ctx.fillText('S', X(-7.4), Z(sZ * 2.35));
    ctx.fillText('–', X(-7.4), Z(-sZ * 2.35));
    furos.forEach(function (f) {
      ctx.fillStyle = '#c8c0a0';
      ctx.beginPath(); ctx.arc(X(f[0]), Z(f[1]), f[2] * 10 + 3, 0, 7); ctx.fill();
    });
  });
  const m = MAT.pcb(0xffffff, tex);
  const fg = new THREE.ShapeGeometry(s, 16);
  const p = fg.attributes.position, uv = fg.attributes.uv;
  for (let i = 0; i < p.count; i++) uv.setXY(i, p.getX(i) / L + 0.5, p.getY(i) / W + 0.5);
  fg.rotateX(-Math.PI / 2);
  const face = mk(fg, m);
  face.position.y = T + 0.02; face.castShadow = false;
  g.add(face);
  // header 1x3 em L
  const hb = mk(rbox(2.5, 2.5, 7.6, 0.2), MAT.plastic(0x121214, 0.6));
  hb.position.set(-7.6, T + 1.25, 0);
  g.add(hb);
  g.userData.pins = {};
  [['S', sZ], ['V', 0], ['-', -sZ]].forEach(function (q) {
    const pin = mk(rbox(8.6, 0.64, 0.64, 0.08), MAT.metal(0xc9ccd0, 0.28));
    pin.position.set(-10.9, T + 1.25, q[1]);     // ponta em x = -15,2
    g.add(pin);
    g.userData.pins[q[0]] = [-15.2, T + 1.25, q[1]];
  });
  reg(pcb, nome, extra.dims);
  return g;
}

function buildIrReceiver() {
  const T = 1.6;
  const g = _irPlaca('Módulo receptor IR KY-022 (VS1838B)', 2.54, {
    dims: '19 × 15 mm · sensor 5 × 4 × 6 mm',
    furos: [[7.2, -4.4, 1.5], [7.2, 4.4, 1.5]],
    silk: function (ctx, X, Z) {
      ctx.strokeRect(X(-3.4), Z(-3.6), 62, 72);
      ctx.fillStyle = '#ecebe8'; ctx.font = '600 14px Arial, sans-serif';
      ctx.fillText('R1', X(-5.6), Z(-5.8)); ctx.fillText('L', X(3.6), Z(-5.8));
    }
  });
  /* sensor blindado no MEIO da placa, janela virada para +X */
  const tin = MAT.metal(0xb9bdc2, 0.34);
  const s = new THREE.Group();
  const can = mk(rbox(3.4, 6.4, 5.4, 0.35), tin);
  can.position.y = 3.2;
  s.add(can);
  const lens = mk(new THREE.SphereGeometry(2.1, 28, 18), MAT.gloss(0x0c0c0f));
  lens.scale.set(0.75, 1.05, 1);
  lens.position.set(1.7, 3.0, 0);
  s.add(lens);
  const ring = mk(new THREE.TorusGeometry(2.3, 0.28, 8, 32), tin);
  ring.rotation.y = Math.PI / 2;
  ring.position.set(1.75, 3.0, 0);
  s.add(ring);
  for (let k = -1; k <= 1; k += 2) {           // grade em X sobre a lente
    const arc = [];
    for (let i = 0; i <= 8; i++) {
      const u = -1 + i / 4;
      arc.push([1.75 + 1.75 * Math.sqrt(1 - u * u * 0.98), 3.0 + u * 1.65 * k, u * 1.65]);
    }
    s.add(mk(tube(arc, 0.2, 24), tin));
  }
  for (let i = -1; i <= 1; i++) {
    const leg = mk(cyl(0.3, 1.0, 10), tin);
    leg.position.set(-0.6, -0.3, i * 1.27);
    s.add(leg);
  }
  s.position.set(0, T + 0.4, 0);
  g.add(s);
  const led = mk(rbox(1.2, 0.7, 2.0, 0.12), MAT.plastic(0xbfe3cf, 0.4));
  led.position.set(1.6, T + 0.35, -5.8);
  g.add(led);
  const r1 = mk(rbox(1.2, 0.6, 2.0, 0.12), MAT.plastic(0x1f1f24, 0.45));
  r1.position.set(-2.6, T + 0.3, -5.8);
  g.add(r1);
  g.userData.eixo = T + 3.4;                   // altura do eixo optico
  return g;
}

function buildIrEmitter() {
  const T = 1.6;
  const g = _irPlaca('Módulo emissor IR KY-005', -2.54, {
    dims: '19 × 15 mm · LED Ø5 × 8,6 mm',
    silk: function (ctx, X, Z) {
      ctx.save(); ctx.fillStyle = '#ecebe8'; ctx.font = 'bold 24px Arial, sans-serif';
      ctx.translate(X(-3.0), Z(-5.4)); ctx.fillText('Keyes', 20, 0); ctx.restore();
      [[-2.5, 5.6], [0.5, 5.6], [3.5, -2.4], [3.5, 2.4], [7.2, -5.2], [7.2, 5.2], [-2.6, 2.6]]
        .forEach(function (v) {
          ctx.fillStyle = '#d0d2d4'; ctx.beginPath(); ctx.arc(X(v[0]), Z(v[1]), 10, 0, 7); ctx.fill();
          ctx.fillStyle = '#0a0a0c'; ctx.beginPath(); ctx.arc(X(v[0]), Z(v[1]), 4, 0, 7); ctx.fill();
        });
    }
  });
  /* LED deitado sobre a placa, pernas dobradas 90 graus, ponta alem da borda */
  const lensMat = MAT.gloss(0xdfe9f5);
  lensMat.transparent = true; lensMat.opacity = 0.72;
  lensMat.emissive = new THREE.Color(0x2a4a7a); lensMat.emissiveIntensity = 0.18;
  const led = new THREE.Group();               // eixo +Y do grupo -> +X da placa
  const fl = mk(cyl(2.9, 1.0, 32), lensMat); fl.position.y = 0.5; led.add(fl);
  const br = mk(cyl(2.5, 5.1, 32), lensMat); br.position.y = 3.55; led.add(br);
  const cp = mk(new THREE.SphereGeometry(2.5, 32, 16, 0, Math.PI * 2, 0, Math.PI / 2), lensMat);
  cp.position.y = 6.1; led.add(cp);
  const cup = mk(cyl(1.1, 0.9, 20), MAT.metal(0xb9bec5, 0.25)); cup.position.set(0.3, 2.6, 0); led.add(cup);
  const EY = T + 3.2, BX = 6.0;
  led.rotation.z = -Math.PI / 2;
  led.position.set(BX, EY, 0);
  g.add(led);
  for (let k = -1; k <= 1; k += 2) {
    const z = k * 1.27;
    const leg = mk(tube([[-0.4, 0.2, z], [-0.4, T + 1.4, z], [0.3, EY - 0.3, z],
                         [1.6, EY, z], [BX + 0.4, EY, z]], 0.26, 40), MAT.metal(0xc9ced4, 0.28));
    g.add(leg);
  }
  g.userData.eixo = EY;
  g.userData.ponta = BX + 8.6;
  return g;
}
