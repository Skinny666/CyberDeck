/* ============================================================================
   parts/a.js  —  Carcaça, tampa, botões, SMA e antena   (escala 1:1, 1u = 1mm)
   Eixos: Y para cima · X = comprimento 148 · Z = largura 97
   ============================================================================ */

/* --- helpers privados deste arquivo (prefixo _a para não colidir) --------- */

function _aThreadRings(parent, radius, yTop, yBottom, pitch, tubeR, mat) {
  for (let y = yTop; y >= yBottom + 1e-6; y -= pitch) {
    const ring = mk(new THREE.TorusGeometry(radius, tubeR, 8, 40), mat);
    ring.rotation.x = Math.PI / 2;
    ring.position.y = y;
    parent.add(ring);
  }
}

function _aKnurl(parent, radius, yTop, yBottom, count, mat) {
  for (let i = 0; i < count; i++) {
    const a = (i / count) * Math.PI * 2;
    const h = yTop - yBottom;
    const s = mk(rbox(0.35, h, 0.45, 0.12), mat);
    s.position.set(Math.sin(a) * radius, (yTop + yBottom) / 2, Math.cos(a) * radius);
    s.rotation.y = a;
    parent.add(s);
  }
}

function _aScrewM3(x, z) {
  /* Parafuso M3 cabeça panela cromada Ø5 × 1,2 mm, assentado sobre a tampa
     (tampa 0..3 → cabeça 3,0..4,2). Fenda cruzada via CanvasTexture. */
  const g = new THREE.Group();

  const crossTex = canvasTex(5, 5, (ctx, W, H) => {
    const g2 = ctx.createRadialGradient(W * 0.38, H * 0.34, W * 0.04, W * 0.5, H * 0.5, W * 0.56);
    g2.addColorStop(0, '#f2f4f6');
    g2.addColorStop(0.55, '#c9ced4');
    g2.addColorStop(1, '#8e969e');
    ctx.fillStyle = g2;
    ctx.fillRect(0, 0, W, H);
    ctx.strokeStyle = 'rgba(25,28,32,0.85)';
    ctx.lineCap = 'round';
    ctx.lineWidth = W * 0.085;
    ctx.beginPath();
    ctx.moveTo(W * 0.24, H * 0.5); ctx.lineTo(W * 0.76, H * 0.5);
    ctx.moveTo(W * 0.5, H * 0.24); ctx.lineTo(W * 0.5, H * 0.76);
    ctx.stroke();
    ctx.strokeStyle = 'rgba(255,255,255,0.35)';
    ctx.lineWidth = W * 0.02;
    ctx.beginPath();
    ctx.arc(W * 0.5, H * 0.5, W * 0.44, 0, Math.PI * 2);
    ctx.stroke();
  });

  const headMat = MAT.metal(0xd9dde1, 0.16);
  headMat.map = crossTex;

  const head = mk(cyl(2.5, 1.2, 36), headMat);
  head.position.y = 3.6;
  g.add(head);

  /* leve abaulamento da cabeça panela */
  const crown = mk(new THREE.SphereGeometry(2.5, 28, 10, 0, Math.PI * 2, 0, Math.PI / 2), MAT.metal(0xd9dde1, 0.16));
  crown.scale.y = 0.16;
  crown.position.y = 4.2;
  g.add(crown);

  /* assento/rebaixo na chapa ao redor do parafuso */
  const seat = mk(new THREE.TorusGeometry(2.95, 0.28, 8, 36), MAT.plastic(0xd8d4ca, 0.55));
  seat.rotation.x = Math.PI / 2;
  seat.position.y = 2.94;
  g.add(seat);

  /* haste M3 descendo por dentro da tampa */
  const shank = mk(cyl(1.5, 5.4, 20), MAT.metal(0xb9bec4, 0.3));
  shank.position.y = 0.3;
  g.add(shank);
  _aThreadRings(g, 1.5, -0.4, -2.3, 0.5, 0.14, MAT.metal(0xa9aeb4, 0.35));

  g.position.set(x, 0, z);
  return g;
}

/* ========================================================================== */
/*  CAIXA PATOLA PB-114 — 148 × 97 × 55 mm, paredes 2 mm, topo aberto         */
/* ========================================================================== */

function buildCase() {
  const g = new THREE.Group();
  const shell = [];
  const matBody = MAT.plastic(0x1b1d20, 0.82);
  const matDeep = MAT.plastic(0x0a0b0c, 0.9);

  /* fundo: 148 × 2 × 97, face externa em y=0 */
  const floor = mk(rbox(148, 2, 97, 0.8), matBody);
  floor.position.y = 1;
  g.add(floor); shell.push(floor);

  /* 4 paredes: de y=2 até y=52 (altura 50). A tampa de 3 mm assenta 52→55. */
  /* PAREDE LOCAL -X -> no mundo e a lateral de BAIXO (z = +73), a mesma
     para onde aponta o painel de portas do power bank. Leva o rasgo de
     recarga, entao nao e uma caixa: e um perfil extrudado com o recorte.

     Coordenadas do Shape: sx = -(z local) = x do mundo, sy = y.
     O rasgo desce ate a base da parede (y = 2) e fica fechado por baixo
     pela borda do fundo - deixar um filete de 0,9 mm ali so criaria um
     ponto fragil, e na pratica a lima vai ate o fundo mesmo.            */
  const MU = { x: 0, w: 11.5, top: 9.8, r: 0.8 };   // rasgo do micro-USB
  {
    const sh = new THREE.Shape();
    const a = MU.x - MU.w / 2, b = MU.x + MU.w / 2, t = MU.top, r = MU.r;
    sh.moveTo(-48.5, 2);
    sh.lineTo(a, 2);
    sh.lineTo(a, t - r);
    sh.quadraticCurveTo(a, t, a + r, t);
    sh.lineTo(b - r, t);
    sh.quadraticCurveTo(b, t, b, t - r);
    sh.lineTo(b, 2);
    sh.lineTo(48.5, 2);
    sh.lineTo(48.5, 52);
    sh.lineTo(-48.5, 52);
    sh.closePath();
    const wg = new THREE.ExtrudeGeometry(sh, { depth: 2, bevelEnabled: false,
                                               curveSegments: 8 });
    wg.rotateY(Math.PI / 2);
    wg.translate(-74, 0, 0);
    const wallXn = mk(wg, matBody);
    g.add(wallXn); shell.push(wallXn);

    /* friso escuro do corte, na face externa (y 2 -> 9,8) */
    const fr = MAT.plastic(0x2a2d31, 0.7);
    const barT = mk(rbox(0.35, 0.7, MU.w + 1.2, 0.15), fr);
    barT.position.set(-74.15, MU.top + 0.35, -MU.x);
    g.add(barT);
    for (const sgn of [-1, 1]) {
      const barS = mk(rbox(0.35, MU.top - 2 + 0.7, 0.7, 0.15), fr);
      barS.position.set(-74.15, (MU.top + 2) / 2 + 0.35,
                        -(MU.x + sgn * (MU.w / 2 + 0.35)));
      g.add(barS);
    }
  }

  /* PAREDE LOCAL +X -> lateral de CIMA do aparelho (z = -74 no mundo).
     Leva 3 furos de verdade: os 2 modulos IR e a base RP-SMA. Eram so
     aneis desenhados; as lentes ficavam enterradas no plastico.
     Shape: sx = -(x do mundo), sy = y.                                  */
  const IR_HOLES = [[-20, 24, 3.5], [5, 24, 2.6]];   // [x, y, raio] KY-022, KY-005
  const SMA_HOLE = [-31, 34, 3.2];
  {
    const sh = _aRoundRectPath(new THREE.Shape(), -48.5, 2, 97, 50, 0.6);
    const furos = IR_HOLES.concat([SMA_HOLE]);
    for (let i = 0; i < furos.length; i++) {
      const pth = new THREE.Path();
      pth.absarc(-furos[i][0], furos[i][1], furos[i][2], 0, Math.PI * 2, true);
      sh.holes.push(pth);
    }
    const wg = new THREE.ExtrudeGeometry(sh, { depth: 2, bevelEnabled: false,
                                               curveSegments: 20 });
    wg.rotateY(Math.PI / 2);
    wg.translate(72, 0, 0);
    const wallXp = mk(wg, matBody);
    g.add(wallXp); shell.push(wallXp);
  }

  const wallZn = mk(rbox(144, 50, 2, 0.6), matBody);
  wallZn.position.set(0, 27, -47.5);
  g.add(wallZn); shell.push(wallZn);

  const wallZp = mk(rbox(144, 50, 2, 0.6), matBody);
  wallZp.position.set(0, 27, 47.5);
  g.add(wallZp); shell.push(wallZp);

  /* ressalto interno (encosto da tampa): friso 1,2 mm correndo o perímetro,
     topo em y=52, logo abaixo da borda, para a tampa encostar. */
  const ledgeY = 50.6;
  const lgA = mk(rbox(1.2, 2.8, 93, 0.3), matBody);
  lgA.position.set(-71.4, ledgeY, 0);
  g.add(lgA); shell.push(lgA);
  const lgB = mk(rbox(1.2, 2.8, 93, 0.3), matBody);
  lgB.position.set(71.4, ledgeY, 0);
  g.add(lgB); shell.push(lgB);
  const lgC = mk(rbox(142, 2.8, 1.2, 0.3), matBody);
  lgC.position.set(0, ledgeY, -45.9);
  g.add(lgC); shell.push(lgC);
  const lgD = mk(rbox(142, 2.8, 1.2, 0.3), matBody);
  lgD.position.set(0, ledgeY, 45.9);
  g.add(lgD); shell.push(lgD);

  /* colunas de fixação nos 4 cantos (postes M3 da PB-114) */
  const bossXZ = [[-66, -40.5], [66, -40.5], [-66, 40.5], [66, 40.5]];
  for (let i = 0; i < bossXZ.length; i++) {
    const post = mk(cyl(3.6, 48, 20), matBody);
    post.position.set(bossXZ[i][0], 26, bossXZ[i][1]);
    g.add(post); shell.push(post);
    const bore = mk(cyl(1.35, 10, 16), matDeep);
    bore.position.set(bossXZ[i][0], 47, bossXZ[i][1]);
    g.add(bore);
    /* esquadro de reforço ligando o poste às paredes */
    const rib = mk(rbox(5, 44, 1.4, 0.3), matBody);
    rib.position.set(bossXZ[i][0], 24, bossXZ[i][1] + (bossXZ[i][1] < 0 ? 3.2 : -3.2));
    g.add(rib); shell.push(rib);
  }

  /* sem nervuras no fundo: o power bank assenta direto no piso (y = 2) */

  /* furos dos módulos IR na mesma parede curta da antena (local +X).
     No formato retrato essa parede e a lateral de cima do aparelho.      */
  for (let i = 0; i < IR_HOLES.length; i++) {
    const hw = IR_HOLES[i][0], hy = IR_HOLES[i][1], hr = IR_HOLES[i][2];
    const ring = mk(new THREE.TorusGeometry(hr, 0.22, 8, 40), MAT.plastic(0x2a2d31, 0.7));
    ring.rotation.y = Math.PI / 2;
    ring.position.set(74.05, hy, hw);
    g.add(ring);
  }

  /* marcação do furo da base SMA na parede curta local +X
     (no formato retrato essa parede vira a lateral superior do aparelho) */
  {
    const ring = mk(new THREE.TorusGeometry(SMA_HOLE[2], 0.22, 8, 40),
                    MAT.plastic(0x2a2d31, 0.7));
    ring.rotation.y = Math.PI / 2;
    ring.position.set(74.05, SMA_HOLE[1], SMA_HOLE[0]);
    g.add(ring);
  }

  /* chanfro/aba de topo das paredes (quebra de aresta visível no render) */
  const lipZp = mk(rbox(148, 0.8, 1.2, 0.35), MAT.plastic(0x232528, 0.75));
  lipZp.position.set(0, 51.7, 48.2);
  g.add(lipZp); shell.push(lipZp);
  const lipZn = mk(rbox(148, 0.8, 1.2, 0.35), MAT.plastic(0x232528, 0.75));
  lipZn.position.set(0, 51.7, -48.2);
  g.add(lipZn); shell.push(lipZn);

  g.userData.shell = shell;
  reg(g, 'Caixa Patola PB-114 (estojo, topo aberto)', '148 × 97 × 55 mm');
  return g;
}

/* ========================================================================== */
/*  TAMPA — 148 × 97 × 3 mm, branco marfim, 4 parafusos M3                     */
/* ========================================================================== */

function _aRoundRectPath(p, x, y, w, h, r) {
  p.moveTo(x + r, y);
  p.lineTo(x + w - r, y);
  p.absarc(x + w - r, y + r, r, -Math.PI / 2, 0, false);
  p.lineTo(x + w, y + h - r);
  p.absarc(x + w - r, y + h - r, r, 0, Math.PI / 2, false);
  p.lineTo(x + r, y + h);
  p.absarc(x + r, y + h - r, r, Math.PI / 2, Math.PI, false);
  p.lineTo(x, y + r);
  p.absarc(x + r, y + r, r, Math.PI, Math.PI * 1.5, false);
  return p;
}

function buildLid(win) {
  const g = new THREE.Group();

  const brushed = canvasTex(148, 97, (ctx, W, H) => {
    ctx.fillStyle = '#ece8df';
    ctx.fillRect(0, 0, W, H);
    for (let i = 0; i < 2600; i++) {
      const y = Math.random() * H;
      const x = Math.random() * W;
      const l = 8 + Math.random() * 60;
      ctx.strokeStyle = 'rgba(0,0,0,' + (0.012 + Math.random() * 0.02).toFixed(3) + ')';
      ctx.lineWidth = 0.6 + Math.random();
      ctx.beginPath();
      ctx.moveTo(x, y);
      ctx.lineTo(x + l, y + (Math.random() - 0.5) * 1.2);
      ctx.stroke();
    }
  });

  const plateMat = MAT.plastic(0xece8df, 0.5);
  plateMat.map = brushed;

  /* chapa com recorte (janela) para o display: Shape + furo, extrudado 3 mm.
     O eixo Y do Shape vira -Z no mundo, por isso o furo usa -win.z.          */
  const outer = _aRoundRectPath(new THREE.Shape(), -74, -48.5, 148, 97, 2.5);
  if (win) {
    const hole = _aRoundRectPath(new THREE.Path(),
      win.x - win.w / 2, -win.z - win.d / 2, win.w, win.d, 1.6);
    outer.holes.push(hole);
  }
  const plateGeo = new THREE.ExtrudeGeometry(outer, {
    depth: 2.3, bevelEnabled: true, bevelThickness: 0.35,
    bevelSize: 0.35, bevelSegments: 2, curveSegments: 10
  });
  plateGeo.rotateX(-Math.PI / 2);
  plateGeo.translate(0, 0.35, 0);
  brushed.wrapS = brushed.wrapT = THREE.ClampToEdgeWrapping;
  brushed.repeat.set(1 / 148, 1 / 97);
  brushed.offset.set(0.5, 0.5);
  const plate = mk(plateGeo, plateMat);
  g.add(plate);

  /* moldura interna da janela: friso escuro rente ao recorte */
  if (win) {
    const fMat = MAT.plastic(0x2b2823, 0.75);
    const fw = 0.9;
    const fa = mk(rbox(win.w + fw * 2, 0.3, fw, 0.12), fMat);
    fa.castShadow = false;
    fa.position.set(win.x, 3.02, win.z - win.d / 2 - fw / 2); g.add(fa);
    const fb = fa.clone(); fb.position.z = win.z + win.d / 2 + fw / 2; g.add(fb);
    const fc = mk(rbox(fw, 0.3, win.d, 0.12), fMat);
    fc.castShadow = false;
    fc.position.set(win.x - win.w / 2 - fw / 2, 3.02, win.z); g.add(fc);
    const fd = fc.clone(); fd.position.x = win.x + win.w / 2 + fw / 2; g.add(fd);
  }

  /* friso de contorno discreto (1 mm para dentro da borda) */
  const edgeMat = MAT.plastic(0xd9d5cb, 0.6);
  const frameA = mk(rbox(145, 0.35, 0.6, 0.15), edgeMat);
  frameA.position.set(0, 3.0, 46.4);
  g.add(frameA);
  const frameB = mk(rbox(145, 0.35, 0.6, 0.15), edgeMat);
  frameB.position.set(0, 3.0, -46.4);
  g.add(frameB);
  const frameC = mk(rbox(0.6, 0.35, 95, 0.15), edgeMat);
  frameC.position.set(71.9, 3.0, 0);
  g.add(frameC);
  const frameD = mk(rbox(0.6, 0.35, 95, 0.15), edgeMat);
  frameD.position.set(-71.9, 3.0, 0);
  g.add(frameD);

  /* 4 parafusos M3, recuados 6 mm das bordas */
  g.add(_aScrewM3(-68, -42.5));
  g.add(_aScrewM3(68, -42.5));
  g.add(_aScrewM3(-68, 42.5));
  g.add(_aScrewM3(68, 42.5));

  g.userData.plate = plate;
  reg(g, 'Tampa frontal (ABS marfim)', '148 × 97 × 3 mm');
  return g;
}

/* ========================================================================== */
/*  PUSH BUTTON METÁLICO 12 mm PANEL-MOUNT                                     */
/*  Âncora: y=0 = face externa da tampa (flange 0..2, cap 2..4, rosca <0)       */
/* ========================================================================== */

function buildButton(labelText) {
  const g = new THREE.Group();
  const label = (labelText === undefined || labelText === null) ? '' : String(labelText);

  const chrome = MAT.metal(0xcfd4d9, 0.2);
  const blackPl = MAT.plastic(0x141619, 0.55);
  const blackSat = MAT.plastic(0x101214, 0.75);

  /* Cotas do desenho do vendedor. O Ø13,8 e o ANEL preto que assenta sobre a
     tampa; a porca sextavada (~14 mm entre faces) aperta por baixo dela.   */
  const bez = mk(new THREE.CylinderGeometry(5.7, 6.9, 1.6, 48), blackPl);
  bez.position.y = 2.5;
  g.add(bez);
  const bezBase = mk(cyl(6.9, 1.7, 48), blackPl);
  bezBase.position.y = 0.85;
  g.add(bezBase);
  /* atuador Ø9 */
  const cap = mk(cyl(4.5, 1.8, 48), MAT.gloss(0x17191c));
  cap.position.y = 4.2;
  g.add(cap);
  const dome = mk(new THREE.SphereGeometry(4.5, 48, 16, 0, Math.PI * 2, 0, Math.PI / 2), MAT.gloss(0x17191c));
  dome.scale.y = 0.06;
  dome.position.y = 5.1;
  g.add(dome);
  /* porca, abaixo da tampa de 3 mm */
  const nut = mk(hex(8.0, 2), chrome);
  nut.position.y = -4.05;
  g.add(nut);

  /* gravação discreta do label no topo do cap */
  if (label.length > 0) {
    const labelTex = canvasTex(7, 7, (ctx, W, H) => {
      ctx.fillStyle = '#17191c';
      ctx.fillRect(0, 0, W, H);
      ctx.fillStyle = 'rgba(236,240,245,0.34)';
      ctx.font = '600 ' + Math.round(W * 0.20) + 'px "Helvetica Neue", Arial, sans-serif';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.letterSpacing = Math.round(W * 0.02) + 'px';
      ctx.fillText(label, W / 2, H / 2);
    });
    const labMat = MAT.gloss(0x17191c);
    labMat.map = labelTex;
    const labDisc = mk(new THREE.CircleGeometry(3.5, 40), labMat);
    labDisc.rotation.x = -Math.PI / 2;
    labDisc.position.y = 5.39;
    g.add(labDisc);
  }

  /* ROSCA Ø11,7 × 11,4 mm e base lisa ate 18,5 mm do topo */
  const barrel = mk(cyl(5.65, 11.4, 40), blackSat);
  barrel.position.y = -5.7;
  g.add(barrel);
  _aThreadRings(g, 5.66, -0.6, -11.0, 0.75, 0.2, MAT.plastic(0x1d2024, 0.65));
  const term = mk(cyl(5.6, 1.9, 36), blackPl);
  term.position.y = -12.35;
  g.add(term);
  const blue = mk(cyl(4.9, 0.5, 36), MAT.plastic(0x1f7fe0, 0.5));
  blue.position.y = -13.45;
  g.add(blue);
  /* 2 rabichos com termo-retratil, 7,2 mm entre eles */
  const leadX = [-3.6, 3.6];
  g.userData.pins = {};
  for (let i = 0; i < 2; i++) {
    const neck = mk(cyl(0.9, 4.3, 14), MAT.rubber(0x101114));
    neck.position.set(leadX[i], -15.8, 0);
    g.add(neck);
    const hs = mk(cyl(1.4, 7.0, 18), MAT.rubber(0x15171a));
    hs.position.set(leadX[i], -21.3, 0);
    g.add(hs);
    g.userData.pins[i ? 'GND' : 'S'] = [leadX[i], -24.6, 0];
  }

  /* Os 2 rabichos de fabrica (140 mm, 26 AWG) sao cortados no comprimento
     e aparecem no grupo 'Fiacao' em coordenadas do mundo, nao aqui.     */

  reg(g, 'Push button metálico 12 mm' + (label ? ' — ' + label : ''),
      'Ø13,8 × 18,5 mm · furo 12 mm · 140 mm com os rabichos');
  return g;
}

/* ========================================================================== */
/*  BASE SMA DE PAINEL + PIGTAIL U.FL                                          */
/*  Âncora: y=0 = face externa da tampa (corpo -5 .. +5, porca -3 .. -5)        */
/* ========================================================================== */

function buildSMA() {
  const g = new THREE.Group();
  const gold = MAT.gold();
  const goldDark = MAT.metal(0xb08b2e, 0.35);

  /* corpo rosqueado Ø6,6 passando pela tampa (y -5 .. +1) */
  const barrel = mk(cyl(3.3, 6, 32), gold);
  barrel.position.y = -2;
  g.add(barrel);
  _aThreadRings(g, 3.32, -1.2, -4.8, 0.5, 0.16, goldDark);

  /* hexágono externo Ø8 (entre vértices) × 6 mm, y -1 .. +5 */
  const hexBody = mk(hex(4, 5), gold);
  hexBody.position.y = 2.5;
  g.add(hexBody);
  const hexBevel = mk(hex(3.6, 0.3), MAT.metal(0xe3c766, 0.2));
  hexBevel.position.y = 5.05;
  g.add(hexBevel);

  /* porca hexagonal Ø10 × 2 mm por baixo da tampa (y -3 .. -5) */
  const nut = mk(hex(5, 2), gold);
  nut.position.y = -4;
  g.add(nut);
  const washer = mk(cyl(4.6, 0.4, 32), goldDark);
  washer.position.y = -2.85;
  g.add(washer);

  /* miolo PTFE branco + pino central */
  const ptfe = mk(cyl(1.6, 5.2, 32), MAT.plastic(0xf2f2ee, 0.35));
  ptfe.position.y = 2.45;
  g.add(ptfe);
  const pin = mk(cyl(0.48, 5.4, 16), gold);
  pin.position.y = 2.4;
  g.add(pin);
  const socket = mk(new THREE.TorusGeometry(1.05, 0.18, 8, 28), goldDark);
  socket.rotation.x = Math.PI / 2;
  socket.position.y = 5.0;
  g.add(socket);

  /* corpo traseiro de crimpagem do pigtail */
  const crimp = mk(cyl(2.1, 1.6, 24), goldDark);
  crimp.position.y = -5.8;
  g.add(crimp);
  const boot = mk(cyl(1.5, 2.2, 20), MAT.rubber(0x15171a));
  boot.position.y = -7.3;
  g.add(boot);

  /* o cabo do pigtail e desenhado na montagem, ate o U.FL da placa */
  /* arruela lisa + dentada, por dentro */
  const wt = mk(cyl(5.2, 0.35, 12), gold);
  wt.position.y = -2.5;
  g.add(wt);

  reg(g, 'Base RP-SMA de painel + pigtail U.FL', 'Ø10 × 10 mm (cabo 150 mm)');
  return g;
}

/* ========================================================================== */
/*  ANTENA WIFI EXTERNA DOBRÁVEL (dobrada 75° na articulação)                  */
/*  Âncora: y=0 na base do conector                                            */
/* ========================================================================== */

function buildAntenna() {
  const g = new THREE.Group();
  const chrome = MAT.plastic(0x17181b, 0.5);   // toda preta, como na foto
  const chromeDark = MAT.plastic(0x0d0e10, 0.6);
  const rubber = MAT.rubber(0x15161a);

  /* base cromada com SMA fêmea Ø7 × 8 mm (y 0..8) */
  const base = mk(cyl(3.5, 8, 32), chrome);
  base.position.y = 4;
  g.add(base);
  _aKnurl(g, 3.52, 7.0, 1.4, 26, chromeDark);
  const baseRing = mk(new THREE.TorusGeometry(3.5, 0.3, 8, 32), chromeDark);
  baseRing.rotation.x = Math.PI / 2;
  baseRing.position.y = 0.4;
  g.add(baseRing);
  /* rosca fêmea interna vista por baixo */
  const bore = mk(cyl(2.1, 5, 24), MAT.plastic(0x101113, 0.8));
  bore.position.y = 2.2;
  g.add(bore);
  const inPin = mk(cyl(0.5, 4.4, 14), MAT.gold());
  inPin.position.y = 2.0;
  g.add(inPin);

  /* articulação pivotante Ø8 × 10 mm: metade fixa (y 8..13) */
  const hingeLow = mk(cyl(4, 5, 28), chrome);
  hingeLow.position.y = 10.5;
  g.add(hingeLow);
  const hingeCollar = mk(new THREE.TorusGeometry(4, 0.35, 8, 32), chromeDark);
  hingeCollar.rotation.x = Math.PI / 2;
  hingeCollar.position.y = 8.3;
  g.add(hingeCollar);

  /* pino do pivô, eixo Z */
  const pivotPin = mk(cyl(1.2, 9, 20), chromeDark);
  pivotPin.rotation.x = Math.PI / 2;
  pivotPin.position.y = 13;
  g.add(pivotPin);
  const pinCapA = mk(cyl(1.7, 0.5, 18), chrome);
  pinCapA.rotation.x = Math.PI / 2;
  pinCapA.position.set(0, 13, 4.4);
  g.add(pinCapA);
  const pinCapB = mk(cyl(1.7, 0.5, 18), chrome);
  pinCapB.rotation.x = Math.PI / 2;
  pinCapB.position.set(0, 13, -4.4);
  g.add(pinCapB);

  /* trecho dobrado: Group filho rotacionado 75° em torno de Z */
  const bend = new THREE.Group();
  bend.position.y = 13;
  bend.rotation.z = -Math.PI * 75 / 180;

  const hingeUp = mk(cyl(4, 5, 28), chrome);
  hingeUp.position.y = 2.5;
  bend.add(hingeUp);
  const hingeUpRing = mk(new THREE.TorusGeometry(4, 0.35, 8, 32), chromeDark);
  hingeUpRing.rotation.x = Math.PI / 2;
  hingeUpRing.position.y = 4.7;
  bend.add(hingeUpRing);

  /* colar de transição para a haste */
  const collar = mk(cyl(4.1, 1.6, 28), chromeDark);
  collar.position.y = 5.8;
  bend.add(collar);

  /* haste de borracha Ø8 × 100 mm com ponta arredondada */
  const rod = mk(cyl(4, 100, 32), rubber);
  rod.position.y = 56.6;
  bend.add(rod);
  const tip = mk(new THREE.SphereGeometry(4, 32, 20), rubber);
  tip.position.y = 106.6;
  tip.scale.y = 0.95;
  bend.add(tip);

  /* costura/friso sutil ao longo da haste (detalhe de molde) */
  const seam = mk(rbox(0.5, 98, 0.35, 0.15), MAT.rubber(0x1e2024));
  seam.position.set(3.85, 56.6, 0);
  bend.add(seam);

  g.add(bend);

  reg(g, 'Antena WiFi externa dobrável', 'Ø8 × 118 mm (dobrada 75°)');
  return g;
}
