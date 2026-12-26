// ===========================================================================
// parts/b.js  —  ESP32-S3 UNO (N16R8) + 2.4" TFT display shield
// escala 1:1, 1 unidade = 1 mm.  Y para cima, X = comprimento, Z = largura.
// Depende de helpers já em escopo: mk, rbox, cyl, hex, tube, canvasTex,
// MAT.*, header(), reg().
// ===========================================================================

// ---------------------------------------------------------------- utilidades

function _bLcg(seed) {
  let s = (seed >>> 0) || 1;
  return function () {
    s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
    return s / 4294967296;
  };
}

function _bRR(ctx, x, y, w, h, r) {
  const rr = Math.min(r, Math.abs(w) / 2, Math.abs(h) / 2);
  ctx.beginPath();
  ctx.moveTo(x + rr, y);
  ctx.lineTo(x + w - rr, y);
  ctx.quadraticCurveTo(x + w, y, x + w, y + rr);
  ctx.lineTo(x + w, y + h - rr);
  ctx.quadraticCurveTo(x + w, y + h, x + w - rr, y + h);
  ctx.lineTo(x + rr, y + h);
  ctx.quadraticCurveTo(x, y + h, x, y + h - rr);
  ctx.lineTo(x, y + rr);
  ctx.quadraticCurveTo(x, y, x + rr, y);
  ctx.closePath();
}

function _bText(ctx, px, py, txt, font, color, rot, align) {
  ctx.save();
  ctx.translate(px, py);
  if (rot) ctx.rotate(rot);
  ctx.font = font;
  ctx.fillStyle = color;
  ctx.textAlign = align || 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(txt, 0, 0);
  ctx.restore();
}

// planos de massa levemente mais claros, com malha de cobre
function _bGroundRects(ctx, rnd, W, H, n, fill, hatch) {
  for (let i = 0; i < n; i++) {
    const w = W * (0.10 + rnd() * 0.30);
    const h = H * (0.08 + rnd() * 0.28);
    const x = rnd() * (W - w);
    const y = rnd() * (H - h);
    ctx.fillStyle = fill;
    _bRR(ctx, x, y, w, h, 10);
    ctx.fill();
    if (hatch) {
      ctx.save();
      ctx.clip();
      ctx.strokeStyle = hatch;
      ctx.lineWidth = 1;
      for (let k = -h; k < w + h; k += 9) {
        ctx.beginPath();
        ctx.moveTo(x + k, y);
        ctx.lineTo(x + k - h, y + h);
        ctx.stroke();
      }
      ctx.restore();
    }
  }
}

// traços de cobre: random walk em 45°, estilo roteamento de PCB
function _bTraces(ctx, rnd, W, H, count, color, lw) {
  ctx.save();
  ctx.strokeStyle = color;
  ctx.lineWidth = lw;
  ctx.lineCap = 'round';
  ctx.lineJoin = 'round';
  for (let i = 0; i < count; i++) {
    let x = 10 + rnd() * (W - 20);
    let y = 10 + rnd() * (H - 20);
    ctx.beginPath();
    ctx.moveTo(x, y);
    let dir = Math.floor(rnd() * 8);
    const segs = 4 + Math.floor(rnd() * 10);
    for (let s = 0; s < segs; s++) {
      if (rnd() < 0.6) dir = (dir + (rnd() < 0.5 ? 1 : 7)) & 7;
      const a = (dir * Math.PI) / 4;
      const len = 10 + rnd() * 75;
      x = Math.max(6, Math.min(W - 6, x + Math.cos(a) * len));
      y = Math.max(6, Math.min(H - 6, y + Math.sin(a) * len));
      ctx.lineTo(x, y);
    }
    ctx.stroke();
  }
  ctx.restore();
}

// ilhas de solda / vias
function _bPads(ctx, px, py, dx, dy, n, rOut, rIn, padColor, holeColor, square0) {
  for (let i = 0; i < n; i++) {
    const x = px + dx * i;
    const y = py + dy * i;
    ctx.fillStyle = padColor;
    if (square0 && i === 0) {
      ctx.fillRect(x - rOut, y - rOut, rOut * 2, rOut * 2);
    } else {
      ctx.beginPath();
      ctx.arc(x, y, rOut, 0, Math.PI * 2);
      ctx.fill();
    }
    if (rIn > 0) {
      ctx.fillStyle = holeColor;
      ctx.beginPath();
      ctx.arc(x, y, rIn, 0, Math.PI * 2);
      ctx.fill();
    }
  }
}

function _bScatterVias(ctx, rnd, W, H, n, gold, dark) {
  for (let i = 0; i < n; i++) {
    const x = 12 + rnd() * (W - 24);
    const y = 12 + rnd() * (H - 24);
    ctx.fillStyle = gold;
    ctx.beginPath();
    ctx.arc(x, y, 3.6, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = dark;
    ctx.beginPath();
    ctx.arc(x, y, 1.5, 0, Math.PI * 2);
    ctx.fill();
  }
}

// contorno de serigrafia de componente
function _bSilkBox(ctx, cx, cy, w, h, color, lw) {
  ctx.strokeStyle = color;
  ctx.lineWidth = lw || 1.6;
  ctx.strokeRect(cx - w / 2, cy - h / 2, w, h);
}

function _bVignette(ctx, W, H) {
  const g = ctx.createLinearGradient(0, 0, W, H);
  g.addColorStop(0, 'rgba(255,255,255,0.06)');
  g.addColorStop(0.5, 'rgba(255,255,255,0.0)');
  g.addColorStop(1, 'rgba(0,0,0,0.10)');
  ctx.fillStyle = g;
  ctx.fillRect(0, 0, W, H);
}

// furos de fixação desenhados na serigrafia
function _bMountHoles(ctx, pts, rOut, rIn) {
  for (let i = 0; i < pts.length; i++) {
    ctx.fillStyle = '#c9a227';
    ctx.beginPath();
    ctx.arc(pts[i][0], pts[i][1], rOut, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#17060f';
    ctx.beginPath();
    ctx.arc(pts[i][0], pts[i][1], rIn, 0, Math.PI * 2);
    ctx.fill();
  }
}

// ---------------------------------------------- geometria comum dos headers
// Padrão Arduino UNO: 8 + 10 numa borda longa, 8 + 6 na outra.
// Retorna { n, x0 (centro do 1º pino), z }
/* Barramentos do UNO R3 vistos de cima com o USB a ESQUERDA (x negativo):
   borda z-: header de 10 (SCL,SDA,AREF,GND,D13..D8) do lado do USB,
             depois vao de 4,06 mm e o header de 8 (D7..D0);
   borda z+: header de power de 8 (NC..VIN) do lado do USB, depois analogico
             de 6 (A0..A5).                                                  */
function _bUnoRows() {
  return [
    { n: 10, x0: -16.91, z: -24.13 },
    { n: 8, x0: 10.01, z: -24.13 },
    { n: 8, x0: -7.77, z: 24.13 },
    { n: 6, x0: 15.09, z: 24.13 }
  ];
}

/* Shield TFT, lido na foto do verso: 8+8 na borda digital (cobre GND e AREF,
   deixa SDA/SCL livres), 6 no power (VIN..RST) e 6 no analogico.         */
function _bShieldRows() {
  return [
    { n: 8, x0: -11.83, z: -24.13 },
    { n: 8, x0: 10.01, z: -24.13 },
    { n: 6, x0: -2.69, z: 24.13 },
    { n: 6, x0: 15.09, z: 24.13 }
  ];
}
/* O PCB do shield nao e centrado nos headers: na foto a borda fica 6,5 mm
   alem do pino D0, o que desloca o PCB 1,26 mm para o lado do USB.       */
const SHIELD_DX = -1.26;

/* Fileiras INTERNAS de furos banhados. Posicao medida na foto da placa por
   homografia a partir dos 4 furos de fixacao (erro estimado +-0,7 mm).
   IO42 fica do lado da ANTENA e IO35 do lado do USB.                     */
function _bInnerRows() {
  return [
    { n: 8, x0: 0.75, z: -18.45,
      lab: ['IO35','IO36','IO37','IO38','IO39','IO40','IO41','IO42'] },
    { n: 5, x0: -0.6, z: 18.45,
      lab: ['IO45','IO16','IO15','IO47','IO48'] }
  ];
}

/* Furos de fixacao do UNO R3 (conferem com a foto): [x, z]. */
const ESP_HOLES = [[-21.74, 24.13], [-20.47, -24.13], [30.33, 19.05], [30.33, -8.89]];

/* Mapa unico de pinos usado pela fiacao: nome -> [x, z] no sistema da placa.
   Os fios leem daqui; se a placa mudar, eles acompanham.                 */
const ESP_PINS = (function () {
  const m = {
    SCL: [-16.91, -24.13], SDA: [-14.37, -24.13], GND_D: [-9.29, -24.13],
    '3V3': [-0.15, 24.13], GND_P1: [4.93, 24.13], GND_P2: [7.47, 24.13]
  };
  _bInnerRows().forEach(function (r) {
    r.lab.forEach(function (n, i) { m[n] = [r.x0 + i * 2.54, r.z]; });
  });
  return m;
})();

function _bRowCenter(row) {
  return row.x0 + ((row.n - 1) * 2.54) / 2;
}

// header fêmea preto, base em y=0, centrado em XZ
function _bFemaleHeader(cols) {
  const g = new THREE.Group();
  const L = cols * 2.54;
  const body = mk(rbox(L, 8, 2.54, 0.22), MAT.plastic(0x111214, 0.75));
  body.position.y = 4;
  g.add(body);

  // chanfro superior (moldura levemente mais clara)
  const lip = mk(rbox(L - 0.5, 0.5, 2.1, 0.12), MAT.plastic(0x1c1e22, 0.65));
  lip.position.y = 7.85;
  g.add(lip);

  const holeGeo = rbox(1.75, 1.6, 1.75, 0.18);
  const pinGeo = cyl(0.32, 2.2, 10);
  const holeMat = MAT.plastic(0x040406, 0.95);
  const goldMat = MAT.gold();
  for (let i = 0; i < cols; i++) {
    const x = -L / 2 + 1.27 + i * 2.54;
    const h = mk(holeGeo, holeMat);
    h.position.set(x, 7.19, 0);
    h.castShadow = false;
    g.add(h);
    const p = mk(pinGeo, goldMat);
    p.position.set(x, 5.6, 0);
    p.castShadow = false;
    g.add(p);
  }
  return g;
}

// fileira de pinos macho dourados: pinos ocupam y=0..pinLen, espaçador preto
// encostado no topo (topo do espaçador em y=pinLen)
function _bMalePinRow(cols, pinLen) {
  const g = new THREE.Group();
  const L = cols * 2.54;
  const spacer = mk(rbox(L, 2.5, 2.54, 0.2), MAT.plastic(0xf0c31e, 0.6));
  spacer.position.y = pinLen - 1.25;
  g.add(spacer);

  const pinGeo = rbox(0.64, pinLen, 0.64, 0.12);
  const tipGeo = cyl(0.3, 0.5, 8);
  const goldMat = MAT.gold();
  for (let i = 0; i < cols; i++) {
    const x = -L / 2 + 1.27 + i * 2.54;
    const p = mk(pinGeo, goldMat);
    p.position.set(x, pinLen / 2, 0);
    g.add(p);
    const t = mk(tipGeo, goldMat);
    t.position.set(x, 0.1, 0);
    t.castShadow = false;
    g.add(t);
  }
  return g;
}

// ------------------------------------------------------------ componentes SMD

function _bRes0805(dark) {
  const g = new THREE.Group();
  const body = mk(rbox(2.0, 0.55, 1.25, 0.1), MAT.plastic(dark ? 0x14141a : 0x2a2a33, 0.55));
  body.position.y = 0.275;
  g.add(body);
  const capGeo = rbox(0.45, 0.6, 1.3, 0.1);
  const capMat = MAT.metal(0xb9bcc4, 0.3);
  for (let s = -1; s <= 1; s += 2) {
    const c = mk(capGeo, capMat);
    c.position.set(s * 0.82, 0.3, 0);
    c.castShadow = false;
    g.add(c);
  }
  return g;
}

function _bLedSmd(color, emissive) {
  const g = new THREE.Group();
  const base = mk(rbox(1.6, 0.4, 0.9, 0.08), MAT.plastic(0xe8e8ea, 0.7));
  base.position.y = 0.2;
  g.add(base);
  const lens = mk(
    rbox(1.1, 0.5, 0.7, 0.14),
    emissive ? MAT.emis(color, 0.35) : MAT.gloss(color)
  );
  lens.position.y = 0.58;
  lens.castShadow = false;
  g.add(lens);
  return g;
}

function _bSot223() {
  const g = new THREE.Group();
  const body = mk(rbox(6.5, 1.65, 3.5, 0.18), MAT.plastic(0x15161a, 0.62));
  body.position.y = 0.95;
  g.add(body);
  const goldMat = MAT.gold();
  // aba térmica
  const tab = mk(rbox(3.6, 0.25, 1.9, 0.08), goldMat);
  tab.position.set(0, 0.14, 2.5);
  tab.castShadow = false;
  g.add(tab);
  const legGeo = rbox(1.0, 0.25, 1.9, 0.08);
  for (let i = -1; i <= 1; i++) {
    const l = mk(legGeo, goldMat);
    l.position.set(i * 2.3, 0.14, -2.5);
    l.castShadow = false;
    g.add(l);
  }
  return g;
}

// chip SOIC/TSSOP: w (X) x d (Z), pernas douradas nos dois lados longos
function _bSoic(w, d, pinsPerSide, h) {
  const g = new THREE.Group();
  const bh = h || 1.75;
  const body = mk(rbox(w, bh, d, 0.2), MAT.plastic(0x16171b, 0.5));
  body.position.y = bh / 2 + 0.22;
  g.add(body);
  // marcação do pino 1
  const dot = mk(cyl(0.35, 0.08, 10), MAT.plastic(0x3a3c45, 0.9));
  dot.position.set(-w / 2 + 0.9, bh + 0.26, -d / 2 + 0.9);
  dot.castShadow = false;
  g.add(dot);
  const pitch = w / (pinsPerSide + 0.4);
  const legGeo = rbox(0.42, 0.22, 1.0, 0.07);
  const goldMat = MAT.gold();
  for (let s = -1; s <= 1; s += 2) {
    for (let i = 0; i < pinsPerSide; i++) {
      const x = -((pinsPerSide - 1) * pitch) / 2 + i * pitch;
      const l = mk(legGeo, goldMat);
      l.position.set(x, 0.12, s * (d / 2 + 0.45));
      l.castShadow = false;
      g.add(l);
    }
  }
  return g;
}

function _bInductor() {
  const g = new THREE.Group();
  const body = mk(rbox(4.2, 2.0, 4.2, 0.45), MAT.plastic(0x2b2d33, 0.85));
  body.position.y = 1.1;
  g.add(body);
  const top = mk(rbox(3.2, 0.2, 3.2, 0.3), MAT.plastic(0x1a1b20, 0.9));
  top.position.y = 2.12;
  top.castShadow = false;
  g.add(top);
  const padGeo = rbox(1.2, 0.2, 4.2, 0.08);
  const padMat = MAT.metal(0xc6c9d0, 0.32);
  for (let s = -1; s <= 1; s += 2) {
    const p = mk(padGeo, padMat);
    p.position.set(s * 1.8, 0.11, 0);
    p.castShadow = false;
    g.add(p);
  }
  return g;
}

function _bTactile(w, bh, capR, capH) {
  const g = new THREE.Group();
  const base = mk(rbox(w, bh, w, 0.35), MAT.plastic(0x101115, 0.72));
  base.position.y = bh / 2;
  g.add(base);
  const rim = mk(rbox(w - 0.8, 0.25, w - 0.8, 0.2), MAT.plastic(0x1d1f25, 0.6));
  rim.position.y = bh + 0.1;
  rim.castShadow = false;
  g.add(rim);
  const cap = mk(cyl(capR, capH, 20), MAT.metal(0xcfd3da, 0.28));
  cap.position.y = bh + capH / 2 + 0.1;
  g.add(cap);
  const legGeo = rbox(0.7, 0.2, 0.9, 0.07);
  const goldMat = MAT.gold();
  for (let sx = -1; sx <= 1; sx += 2) {
    for (let sz = -1; sz <= 1; sz += 2) {
      const l = mk(legGeo, goldMat);
      l.position.set(sx * (w / 2 - 0.9), 0.1, sz * (w / 2 + 0.3));
      l.castShadow = false;
      g.add(l);
    }
  }
  return g;
}

// USB-C fêmea prateado: 9 (Z) x 3.2 (Y) x 7 (X)
function _bUsbC() {
  const g = new THREE.Group();
  const shell = mk(rbox(7, 3.2, 9, 1.0), MAT.metal(0xc3c7cf, 0.22));
  shell.position.y = 1.6;
  g.add(shell);
  // boca escura
  const mouth = mk(rbox(1.2, 2.1, 7.4, 0.9), MAT.plastic(0x08090b, 0.9));
  mouth.position.set(-3.1, 1.6, 0);
  mouth.castShadow = false;
  g.add(mouth);
  const tongue = mk(rbox(1.0, 0.7, 5.6, 0.25), MAT.plastic(0xe9e9ec, 0.5));
  tongue.position.set(-3.0, 1.6, 0);
  tongue.castShadow = false;
  g.add(tongue);
  // abas de solda
  const tabGeo = rbox(2.0, 0.3, 1.2, 0.08);
  const tabMat = MAT.metal(0xb6bac2, 0.3);
  for (let sz = -1; sz <= 1; sz += 2) {
    for (let sx = -1; sx <= 1; sx += 2) {
      const t = mk(tabGeo, tabMat);
      t.position.set(sx * 2.2, 0.12, sz * 4.4);
      t.castShadow = false;
      g.add(t);
    }
  }
  return g;
}

// DC jack barrel preto: 14 (X) x 11 (Y) x 9 (Z), furo Ø5.5 na face -X
function _bDcJack() {
  const g = new THREE.Group();
  const body = mk(rbox(14, 11, 9, 0.7), MAT.plastic(0x0d0e11, 0.8));
  body.position.y = 5.5;
  g.add(body);
  // rebaixo frontal
  const face = mk(rbox(0.8, 9.6, 8.0, 0.5), MAT.plastic(0x16171b, 0.7));
  face.position.set(-6.9, 5.5, 0);
  face.castShadow = false;
  g.add(face);
  // furo Ø5.5 (eixo X)
  const bore = mk(cyl(2.75, 9.0, 28), MAT.plastic(0x050506, 0.95));
  bore.rotation.z = Math.PI / 2;
  bore.position.set(-2.6, 5.5, 0);
  bore.castShadow = false;
  g.add(bore);
  // pino central dourado
  const pin = mk(cyl(0.65, 6.0, 14), MAT.gold());
  pin.rotation.z = Math.PI / 2;
  pin.position.set(-3.5, 5.5, 0);
  pin.castShadow = false;
  g.add(pin);
  // terminais
  const legGeo = rbox(1.1, 1.4, 2.2, 0.15);
  const legMat = MAT.metal(0xb0b4bc, 0.33);
  const legs = [[4.0, 4.0], [4.0, -4.0], [6.2, 0.0]];
  for (let i = 0; i < legs.length; i++) {
    const l = mk(legGeo, legMat);
    l.position.set(legs[i][0], 0.3, legs[i][1]);
    l.castShadow = false;
    g.add(l);
  }
  return g;
}

// conector U.FL Ø2 x 1.2
function _bUfl() {
  const g = new THREE.Group();
  const base = mk(cyl(1.0, 0.9, 20), MAT.metal(0xc8ccd4, 0.26));
  base.position.y = 0.45;
  g.add(base);
  const ring = mk(cyl(0.78, 0.35, 20), MAT.metal(0x9ba0a9, 0.3));
  ring.position.y = 1.02;
  ring.castShadow = false;
  g.add(ring);
  const core = mk(cyl(0.28, 0.5, 12), MAT.gold());
  core.position.y = 0.95;
  core.castShadow = false;
  g.add(core);
  return g;
}

// -------------------------------------------------- texturas do ESP32-S3 UNO

function _bDrawEspTop(ctx, W, H) {
  const rnd = _bLcg(90217);
  const PX = function (x) { return W / 2 + x * 10; };
  const PZ = function (z) { return H / 2 + z * 10; };

  ctx.fillStyle = '#6b2b7a';
  ctx.fillRect(0, 0, W, H);

  // mosqueado do solder mask
  for (let i = 0; i < 260; i++) {
    ctx.fillStyle = rnd() < 0.5 ? 'rgba(255,255,255,0.028)' : 'rgba(0,0,0,0.045)';
    ctx.fillRect(rnd() * W, rnd() * H, 8 + rnd() * 90, 8 + rnd() * 90);
  }

  _bGroundRects(ctx, rnd, W, H, 10, 'rgba(255,220,255,0.06)', 'rgba(201,162,39,0.10)');
  _bTraces(ctx, rnd, W, H, 42, 'rgba(66,18,78,0.55)', 1.8);
  _bTraces(ctx, rnd, W, H, 16, 'rgba(66,18,78,0.45)', 3.0);
  _bTraces(ctx, rnd, W, H, 10, 'rgba(120,60,135,0.85)', 5.0);
  _bScatterVias(ctx, rnd, W, H, 40, 'rgba(60,16,72,0.9)', '#20081a');

  // ilhas dos 4 headers
  const rows = _bUnoRows();
  for (let r = 0; r < rows.length; r++) {
    const row = rows[r];
    _bPads(ctx, PX(row.x0), PZ(row.z), 25.4, 0, row.n, 8.2, 4.6, '#cfa72f', '#1b0714', true);
  }

  // fileiras internas de furos banhados (IO42..IO35 / IO45..IO48)
  const inner = _bInnerRows();
  for (let r = 0; r < inner.length; r++) {
    const row = inner[r];
    _bPads(ctx, PX(row.x0), PZ(row.z), 25.4, 0, row.n, 6.4, 0.1,
           '#d9d6dc', '#d9d6dc', false);
    for (let i = 0; i < row.n; i++) {
      _bText(ctx, PX(row.x0 + i * 2.54) + 5,
             PZ(row.z + (row.z < 0 ? 2.5 : -2.5)),
             row.lab[i], 'bold 10px monospace', 'rgba(236,234,242,0.88)',
             Math.PI / 2);
    }
  }

  // serigrafia dos pinos. Power e analogico lidos na foto; a fileira digital
  // nao e legivel nela, entao leva a posicao do UNO (D0..D13).
  const labs = [
    ['SCL', 'SDA', 'REF', 'GND', 'D13', 'D12', 'D11', 'D10', 'D9', 'D8'],
    ['D7', 'D6', 'D5', 'D4', 'D3', 'D2', 'D1', 'D0'],
    ['IO0', '5V', 'RST', '3V3', '5V', 'GND', 'GND', 'VIN'],
    ['IO2', 'IO1', 'IO7', 'IO6', 'IO5', 'IO4']
  ];
  const silk = '#eceaf2';
  for (let r = 0; r < 4; r++) {
    for (let i = 0; i < labs[r].length; i++) {
      const up = rows[r].z < 0;
      _bText(ctx, PX(rows[r].x0 + i * 2.54) + (up ? 5 : -5), PZ(up ? -22.4 : 22.4),
             labs[r][i], 'bold 13px monospace', silk, up ? Math.PI / 2 : -Math.PI / 2);
    }
  }

  // contornos de componentes
  const box = 'rgba(236,234,242,0.6)';
  _bSilkBox(ctx, PX(-2.5), PZ(0.5), 78, 78, box);
  _bSilkBox(ctx, PX(-12), PZ(3), 72, 72, box);
  _bSilkBox(ctx, PX(-21), PZ(3), 62, 72, box);
  _bSilkBox(ctx, PX(-15), PZ(-13.5), 112, 72, box);
  _bSilkBox(ctx, PX(-28), PZ(14.5), 146, 96, box);

  _bText(ctx, PX(12.5), PZ(-10.6), 'ESP32-S3 UNO', 'bold 27px monospace', '#f3f1f8', 0, 'center');
  _bText(ctx, PX(23.2), PZ(-21.4), 'DIGITAL', 'bold 13px monospace', silk, 0, 'center');
  _bText(ctx, PX(21.4), PZ(18.6), 'ANALOG', 'bold 13px monospace', silk, 0, 'center');
  _bText(ctx, PX(-26), PZ(-6.2), 'USB', 'bold 20px monospace', silk, 0, 'center');

  _bMountHoles(ctx, ESP_HOLES.map(function (h) { return [PX(h[0]), PZ(h[1])]; }), 26, 16);

  _bVignette(ctx, W, H);
}

function _bDrawEspBottom(ctx, W, H) {
  const rnd = _bLcg(4417);
  const PX = function (x) { return W / 2 + x * 10; };
  const PZ = function (z) { return H / 2 - z * 10; };

  ctx.fillStyle = '#5b2367';
  ctx.fillRect(0, 0, W, H);
  for (let i = 0; i < 150; i++) {
    ctx.fillStyle = rnd() < 0.5 ? 'rgba(255,255,255,0.025)' : 'rgba(0,0,0,0.05)';
    ctx.fillRect(rnd() * W, rnd() * H, 10 + rnd() * 80, 10 + rnd() * 80);
  }
  _bGroundRects(ctx, rnd, W, H, 5, 'rgba(255,220,255,0.05)', null);
  _bTraces(ctx, rnd, W, H, 18, 'rgba(201,162,39,0.55)', 1.8);
  _bScatterVias(ctx, rnd, W, H, 40, 'rgba(206,169,58,0.9)', '#1b0714');

  const rows = _bUnoRows();
  for (let r = 0; r < rows.length; r++) {
    const row = rows[r];
    _bPads(ctx, PX(row.x0), PZ(row.z), 25.4, 0, row.n, 8.0, 4.6, '#c79f2c', '#1b0714', true);
  }

  const inn = _bInnerRows();
  for (let r = 0; r < inn.length; r++) {
    const row = inn[r];
    _bPads(ctx, PX(row.x0), PZ(row.z), 25.4, 0, row.n, 7.4, 3.8, '#c79f2c', '#1b0714', false);
    for (let i = 0; i < row.n; i++) {
      _bText(ctx, PX(row.x0 + i * 2.54) - 4, PZ(row.z + (row.z < 0 ? 1.4 : -1.4)), row.lab[i],
             'bold 11px monospace', 'rgba(240,236,246,0.9)', row.z < 0 ? -Math.PI / 2 : Math.PI / 2);
    }
  }
  _bMountHoles(ctx, ESP_HOLES.map(function (h) { return [PX(h[0]), PZ(h[1])]; }), 26, 16);
  _bText(ctx, PX(0), PZ(0), 'ESP32-S3 UNO  ·  N16R8', 'bold 26px monospace', 'rgba(240,236,246,0.85)', 0, 'center');
  _bText(ctx, PX(0), PZ(3.4), 'REV 1.2   DIY CYBERDECK', 'bold 14px monospace', 'rgba(240,236,246,0.6)', 0, 'center');
  ctx.strokeStyle = 'rgba(240,236,246,0.4)';
  ctx.lineWidth = 1.4;
  ctx.strokeRect(5, 5, W - 10, H - 10);
  _bVignette(ctx, W, H);
}

// antena PCB serpentina (área 18 x 6 mm) gravada no fim do módulo
function _bDrawAntenna(ctx, W, H) {
  ctx.fillStyle = '#1d0c22';
  ctx.fillRect(0, 0, W, H);
  // massa dourada de borda
  ctx.strokeStyle = '#cfa72f';
  ctx.lineWidth = 3;
  ctx.strokeRect(4, 4, W - 8, H - 8);

  // meandro
  ctx.strokeStyle = '#e0bd56';
  ctx.lineWidth = 5;
  ctx.lineJoin = 'miter';
  ctx.lineCap = 'butt';
  ctx.beginPath();
  const x0 = 18;
  const x1 = W - 18;
  const yTop = 16;
  const yBot = H - 16;
  const steps = 7;
  const dx = (x1 - x0) / steps;
  let up = true;
  ctx.moveTo(x0, yBot);
  for (let i = 0; i < steps; i++) {
    const x = x0 + dx * i;
    ctx.lineTo(x, up ? yTop : yBot);
    ctx.lineTo(x + dx, up ? yTop : yBot);
    up = !up;
  }
  ctx.stroke();

  // feed line + serigrafia
  ctx.strokeStyle = '#e0bd56';
  ctx.lineWidth = 4;
  ctx.beginPath();
  ctx.moveTo(x0, yBot);
  ctx.lineTo(x0 - 8, yBot);
  ctx.stroke();
  _bText(ctx, W / 2, H - 7, '2.4GHz', 'bold 9px monospace', 'rgba(240,236,246,0.7)', 0, 'center');
}

// ======================================================= PEÇA 1: ESP32-S3 UNO

/* pontos de encaixe usados tambem pela montagem: [x, z] e z do USB-C */
const ESP_UFL = [25.0, 11.6];
const ESP_USB_Z = -12.5;

function buildEspUno() {
  const g = new THREE.Group();

  const BW = 68;
  const BD = 53;
  const BT = 1.6;

  // --- PCB roxo escuro + texturas procedurais
  const pcb = mk(rbox(BW, BT, BD, 0.8), MAT.pcb(0x6b2b7a));
  pcb.position.y = BT / 2;
  g.add(pcb);

  const topSkin = mk(new THREE.PlaneGeometry(BW, BD), MAT.pcb(0xb4b4b4, canvasTex(BW, BD, _bDrawEspTop)));
  topSkin.rotation.x = -Math.PI / 2;
  topSkin.position.y = BT + 0.012;
  topSkin.castShadow = false;
  g.add(topSkin);

  const botSkin = mk(new THREE.PlaneGeometry(BW, BD), MAT.pcb(0xffffff, canvasTex(BW, BD, _bDrawEspBottom)));
  botSkin.rotation.x = Math.PI / 2;
  botSkin.position.y = -0.012;
  botSkin.castShadow = false;
  g.add(botSkin);

  // --- 4 headers fêmea pretos (10+8 / 8+6)
  const rows = _bUnoRows();
  for (let r = 0; r < rows.length; r++) {
    const row = rows[r];
    const h = _bFemaleHeader(row.n);
    h.scale.y = 8.5 / 8;              // header Arduino padrao: 8,5 mm
    h.position.set(_bRowCenter(row), BT, row.z);
    g.add(h);
  }

  // --- módulo ESP32-S3 (18 x 25,5), antena apontando para +X, na ponta
  //     oposta ao USB, como na foto
  const mod = new THREE.Group();
  const modPcb = mk(rbox(25.5, 0.8, 18, 0.25), MAT.pcb(0x141216));
  modPcb.position.y = 0.4;
  mod.add(modPcb);
  // blindagem com o canto recortado para o conector U.FL
  {
    const s = new THREE.Shape();           // sx = x, sy = -z
    s.moveTo(-12.0, -8.2); s.lineTo(2.6, -8.2); s.lineTo(2.6, -4.2);
    s.lineTo(6.0, -4.2); s.lineTo(6.0, 8.2); s.lineTo(-12.0, 8.2); s.closePath();
    const sg = new THREE.ExtrudeGeometry(s, { depth: 2.1, bevelEnabled: true,
      bevelThickness: 0.2, bevelSize: 0.2, bevelOffset: -0.2, bevelSegments: 2 });
    sg.rotateX(-Math.PI / 2);
    const can = mk(sg, MAT.metal(0xc9c3b6, 0.36));
    can.position.y = 1.0;
    mod.add(can);
  }
  const stamp = mk(
    new THREE.PlaneGeometry(14, 11.5),
    MAT.pcb(0xffffff, canvasTex(14, 11.5, function (ctx, W, H) {
      ctx.clearRect(0, 0, W, H);
      const c = 'rgba(70,64,54,0.9)';
      _bText(ctx, W / 2, H * 0.22, 'ESP32-S3-N16R8', 'bold 14px sans-serif', c, 0, 'center');
      _bText(ctx, W / 2, H * 0.42, 'WiFi+BT Module', 'bold 12px sans-serif', c, 0, 'center');
      _bText(ctx, W / 2, H * 0.66, 'FC  CE', 'bold 18px sans-serif', c, 0, 'center');
      _bText(ctx, W / 2, H * 0.86, 'ISM2.4G  802.11b/g/n', 'bold 9px sans-serif', c, 0, 'center');
    }))
  );
  stamp.material.transparent = true;
  stamp.rotation.x = -Math.PI / 2;
  stamp.position.set(-4.7, 3.33, -1.6);
  stamp.castShadow = false;
  mod.add(stamp);
  // zona da antena impressa: na foto e uma tarja preta lisa
  const ant = mk(rbox(6.0, 0.12, 17.4, 0.05), MAT.plastic(0x0b0a0d, 0.7));
  ant.position.set(9.6, 0.84, 0);
  mod.add(ant);
  // meias-ilhas soldadas
  const cast = rbox(0.9, 0.5, 0.9, 0.1);
  for (let i = 0; i < 15; i++) {
    for (let s = -1; s <= 1; s += 2) {
      const c = mk(cast, MAT.metal(0xcfd2d6, 0.3));
      c.position.set(-11.6 + i * 1.27, 0.35, s * 9.1);
      c.castShadow = false;
      mod.add(c);
    }
  }
  mod.position.set(20.6, BT, 5.0);
  g.add(mod);
  reg(mod, 'Módulo ESP32-S3-N16R8 (com U.FL)', '18 × 25,5 × 3,1 mm');

  // --- U.FL no canto recortado da blindagem
  const ufl = _bUfl();
  ufl.position.set(ESP_UFL[0], BT + 0.8, ESP_UFL[1]);
  g.add(ufl);

  // --- USB-C e DC jack na mesma ponta curta; UM botao so, ao lado do USB
  const usb = _bUsbC();
  usb.position.set(-BW / 2 + 3.5 - 1.5, BT, ESP_USB_Z);
  g.add(usb);
  const jack = _bDcJack();
  jack.position.set(-BW / 2 + 7 - 1.0, BT, 14.5);
  g.add(jack);
  const rst = _bTactile(6, 3.5, 1.75, 1.0);
  rst.position.set(-28.5, BT, -21.0);
  g.add(rst);

  // --- demais componentes nas posicoes medidas na foto
  const reg1 = _bSot223();
  reg1.position.set(-2.5, BT, 0.5);
  reg1.rotation.y = Math.PI / 2;
  g.add(reg1);
  const ind = _bInductor();
  ind.position.set(-12, BT, 3);
  g.add(ind);
  const so8 = _bSoic(5, 4, 4, 1.6);
  so8.position.set(-21, BT, 3);
  g.add(so8);
  const ch340 = _bSoic(10, 4, 8, 1.6);
  ch340.position.set(-15, BT, -13.5);
  g.add(ch340);
  const dark = MAT.plastic(0x141418, 0.6);
  [[-8, 9.2, 4.4, 2.6], [-18.2, 13.5, 2.6, 4.4], [-11.5, 16.5, 1.5, 2.9],
   [-8.6, 16.5, 1.5, 2.9]].forEach(function (d) {
    const m = mk(rbox(d[2], 1.6, d[3], 0.15), dark);
    m.position.set(d[0], BT + 0.8, d[1]);
    g.add(m);
  });
  const tant = mk(rbox(3.4, 1.7, 1.8, 0.15), MAT.plastic(0xd39a2c, 0.5));
  tant.position.set(1.5, BT + 0.85, -8.8);
  g.add(tant);
  const rgb = mk(rbox(3.4, 1.4, 3.4, 0.2), MAT.plastic(0xeeeeec, 0.4));
  rgb.position.set(1, BT + 0.7, 8.6);
  g.add(rgb);
  const rgbEye = mk(cyl(1.15, 0.1, 20), MAT.gloss(0xd9d2ae));
  rgbEye.position.set(1, BT + 1.42, 8.6);
  g.add(rgbEye);

  const resPos = [
    [-4, -5.5, 0], [-4, -8, 0], [-4, -10.5, 0], [-7.5, -5.5, 0], [-7.5, -8, 0],
    [-18.5, -3.6, 0], [-21.5, -3.6, 0], [-24.5, -3.6, 0], [-22, -20, Math.PI / 2],
    [-27, 3, 0], [-27, 5.5, 0], [-27, 0.5, 0], [-15.5, 9.5, 0], [-15.5, 12, 0]
  ];
  for (let i = 0; i < resPos.length; i++) {
    const r = _bRes0805(i % 3 !== 0);
    r.position.set(resPos[i][0], BT, resPos[i][1]);
    r.rotation.y = resPos[i][2];
    g.add(r);
  }

  reg(g, 'Placa ESP32-S3 UNO N16R8', '68 × 53 × 12,6 mm');
  return g;
}

// ------------------------------------------- texturas do shield TFT 2.4"

function _bShieldLabels() {
  return {
    rowsLab: [
      ['', '', 'SD_SCK', 'SD_DO', 'SD_DI', 'SD_SS', 'LCD_D1', 'LCD_D0'],
      ['LCD_D7', 'LCD_D6', 'LCD_D5', 'LCD_D4', 'LCD_D3', 'LCD_D2', '', ''],
      ['', '3V3', '5V', '', 'GND', ''],
      ['LCD_RD', 'LCD_WR', 'LCD_RS', 'LCD_CS', 'LCD_RST', '']
    ]
  };
}

function _bDrawShieldTop(ctx, W, H) {
  const rnd = _bLcg(240711);
  const PX = function (x) { return W / 2 + x * 10; };
  const PZ = function (z) { return H / 2 + z * 10; };

  ctx.fillStyle = '#b82020';
  ctx.fillRect(0, 0, W, H);
  for (let i = 0; i < 240; i++) {
    ctx.fillStyle = rnd() < 0.5 ? 'rgba(255,255,255,0.03)' : 'rgba(0,0,0,0.05)';
    ctx.fillRect(rnd() * W, rnd() * H, 8 + rnd() * 90, 8 + rnd() * 90);
  }
  _bGroundRects(ctx, rnd, W, H, 8, 'rgba(255,230,230,0.06)', 'rgba(201,162,39,0.10)');
  _bTraces(ctx, rnd, W, H, 34, 'rgba(201,162,39,0.72)', 1.8);
  _bTraces(ctx, rnd, W, H, 12, 'rgba(228,196,112,0.55)', 3.2);
  _bScatterVias(ctx, rnd, W, H, 55, 'rgba(206,169,58,0.95)', '#290707');

  const rows = _bShieldRows();
  for (let r = 0; r < rows.length; r++) {
    _bPads(ctx, PX(rows[r].x0 - SHIELD_DX), PZ(rows[r].z), 25.4, 0, rows[r].n, 8.2, 4.6, '#cfa72f', '#290707', true);
  }

  const lab = _bShieldLabels().rowsLab;
  const silk = '#f4f0ee';
  for (let r = 0; r < rows.length; r++) {
    const inward = rows[r].z < 0 ? 1 : -1;
    for (let i = 0; i < lab[r].length; i++) {
      _bText(
        ctx,
        PX(rows[r].x0 - SHIELD_DX + i * 2.54) + 5 * inward,
        PZ(rows[r].z + 1.8 * inward),
        lab[r][i],
        'bold 14px monospace',
        silk,
        (inward > 0 ? 1 : -1) * (Math.PI / 2)
      );
    }
  }

  // moldura e identificação na faixa livre da esquerda
  ctx.strokeStyle = 'rgba(244,240,238,0.55)';
  ctx.lineWidth = 1.4;
  ctx.strokeRect(5, 5, W - 10, H - 10);
  _bSilkBox(ctx, PX(1.5), PZ(0), 592, 472, 'rgba(244,240,238,0.7)', 2.0);

  _bText(ctx, PX(-32), PZ(0), '2.4" TFT LCD SHIELD', 'bold 26px monospace', '#f8f4f2', -Math.PI / 2, 'center');
  _bText(ctx, PX(-29.5), PZ(0), 'ILI9341  ·  8-BIT  ·  microSD', 'bold 13px monospace', 'rgba(248,244,242,0.8)', -Math.PI / 2, 'center');
  _bText(ctx, PX(33.5), PZ(0), 'DIY CYBERDECK  REV B', 'bold 13px monospace', 'rgba(248,244,242,0.7)', -Math.PI / 2, 'center');

  _bMountHoles(ctx, [
    [PX(-32.5), PZ(-23.0)],
    [PX(-32.5), PZ(23.0)],
    [PX(33.0), PZ(-23.0)],
    [PX(33.0), PZ(23.0)]
  ], 9, 5.2);

  _bVignette(ctx, W, H);
}

function _bDrawShieldBottom(ctx, W, H) {
  const rnd = _bLcg(1337);
  const PX = function (x) { return W / 2 + x * 10; };
  const PZ = function (z) { return H / 2 - z * 10; };

  ctx.fillStyle = '#a81c1c';
  ctx.fillRect(0, 0, W, H);
  for (let i = 0; i < 240; i++) {
    ctx.fillStyle = rnd() < 0.5 ? 'rgba(255,255,255,0.03)' : 'rgba(0,0,0,0.055)';
    ctx.fillRect(rnd() * W, rnd() * H, 8 + rnd() * 90, 8 + rnd() * 90);
  }
  _bGroundRects(ctx, rnd, W, H, 9, 'rgba(255,230,230,0.07)', 'rgba(201,162,39,0.12)');
  _bTraces(ctx, rnd, W, H, 46, 'rgba(206,169,58,0.80)', 2.0);
  _bTraces(ctx, rnd, W, H, 18, 'rgba(230,200,118,0.65)', 3.4);
  _bScatterVias(ctx, rnd, W, H, 80, 'rgba(210,172,58,0.95)', '#260606');

  const rows = _bShieldRows();
  for (let r = 0; r < rows.length; r++) {
    _bPads(ctx, PX(rows[r].x0 - SHIELD_DX), PZ(rows[r].z), 25.4, 0, rows[r].n, 8.4, 4.6, '#d4ab30', '#260606', true);
  }

  const lab = _bShieldLabels().rowsLab;
  const silk = '#fbf7f5';
  for (let r = 0; r < rows.length; r++) {
    const inward = rows[r].z < 0 ? 1 : -1;
    for (let i = 0; i < lab[r].length; i++) {
      _bText(
        ctx,
        PX(rows[r].x0 - SHIELD_DX + i * 2.54) + 5 * inward,
        PZ(rows[r].z + 1.8 * inward),
        lab[r][i],
        'bold 15px monospace',
        silk,
        (inward > 0 ? -1 : 1) * (Math.PI / 2)
      );
    }
  }

  // serigrafia do verso, como na foto
  _bText(ctx, PX(-3.5), PZ(12.2), 'U2', 'bold 15px monospace', silk, 0, 'center');
  _bText(ctx, PX(-3.5), PZ(-2.6), 'U3', 'bold 15px monospace', silk, 0, 'center');
  _bText(ctx, PX(-18.2), PZ(-21.6), 'U1', 'bold 15px monospace', silk, 0, 'center');
  _bText(ctx, PX(33.4), PZ(8.9), 'R2', 'bold 13px monospace', silk, 0, 'center');
  _bText(ctx, PX(33.4), PZ(11.6), 'R1', 'bold 13px monospace', silk, 0, 'center');
  _bText(ctx, PX(-19), PZ(23.8), '2.4"TFT LCD SHIELD', 'bold 22px monospace', '#fffaf8', 0, 'center');
  _bText(ctx, PX(-13), PZ(19.4), 'CE', 'bold 44px sans-serif', '#fffaf8', 0, 'center');

  ctx.strokeStyle = 'rgba(251,247,245,0.5)';
  ctx.lineWidth = 1.4;
  ctx.strokeRect(5, 5, W - 10, H - 10);
  _bVignette(ctx, W, H);
}

// UI sóbria estilo terminal na área ativa (49 x 37 mm)
function _bDrawScreen(ctx, W, H) {
  const bg = ctx.createLinearGradient(0, 0, 0, H);
  bg.addColorStop(0, '#0a1016');
  bg.addColorStop(0.55, '#05080c');
  bg.addColorStop(1, '#070d12');
  ctx.fillStyle = bg;
  ctx.fillRect(0, 0, W, H);

  const ink = 'rgba(96,214,200,0.88)';
  const dim = 'rgba(96,214,200,0.42)';
  const faint = 'rgba(96,214,200,0.22)';

  // moldura interna da UI
  ctx.strokeStyle = faint;
  ctx.lineWidth = 2;
  ctx.strokeRect(18, 18, W - 36, H - 36);

  // barra de título
  ctx.fillStyle = 'rgba(96,214,200,0.10)';
  ctx.fillRect(18, 18, W - 36, 34);
  _bText(ctx, 30, 36, 'CYBERDECK // sys', 'bold 20px monospace', ink);
  _bText(ctx, W - 30, 36, '03:17', 'bold 18px monospace', dim, 0, 'right');

  // bloco de linhas de log
  const pool = [
    '> boot esp32-s3  ok',
    '> psram 8MB      ok',
    '> tft ili9341    ok',
    '> sd  32G fat32  ok',
    '> wifi  scan ... 7 ap',
    '> uplink  idle',
    '> nfc pn532  rdy',
    '> ir  38khz  rdy',
    '> bat 3.98V  87%',
    '> log  /sd/dump.bin'
  ];
  const nL = (H >= 440) ? 10 : 6;
  for (let i = 0; i < nL; i++) {
    _bText(ctx, 32, 76 + i * 26, pool[i], '17px monospace', i < 4 ? ink : dim);
  }

  // barra de progresso
  const barY = 76 + nL * 26 + 14;
  ctx.strokeStyle = dim;
  ctx.lineWidth = 2;
  ctx.strokeRect(32, barY, W - 64, 16);
  ctx.fillStyle = 'rgba(96,214,200,0.55)';
  ctx.fillRect(35, barY + 3, (W - 70) * 0.62, 10);
  _bText(ctx, 32, barY + 34, 'mem 62%  cpu 11%', '15px monospace', dim);

  // cursor
  ctx.fillStyle = ink;
  ctx.fillRect(32, barY + 54, 12, 18);

  // rodapé
  ctx.strokeStyle = faint;
  ctx.beginPath();
  ctx.moveTo(18, H - 46);
  ctx.lineTo(W - 18, H - 46);
  ctx.stroke();
  _bText(ctx, 30, H - 30, '[F1] net  [F2] log  [F3] sd', '15px monospace', dim);

  // scanlines
  ctx.fillStyle = 'rgba(0,0,0,0.16)';
  for (let y = 0; y < H; y += 3) ctx.fillRect(0, y, W, 1);

  // reflexo diagonal do vidro
  const gl = ctx.createLinearGradient(0, 0, W * 0.75, H);
  gl.addColorStop(0, 'rgba(255,255,255,0.085)');
  gl.addColorStop(0.35, 'rgba(255,255,255,0.02)');
  gl.addColorStop(0.6, 'rgba(255,255,255,0.0)');
  gl.addColorStop(1, 'rgba(255,255,255,0.03)');
  ctx.fillStyle = gl;
  ctx.fillRect(0, 0, W, H);

  // vinheta
  const vg = ctx.createRadialGradient(W / 2, H / 2, Math.min(W, H) * 0.25, W / 2, H / 2, Math.max(W, H) * 0.72);
  vg.addColorStop(0, 'rgba(0,0,0,0)');
  vg.addColorStop(1, 'rgba(0,0,0,0.45)');
  ctx.fillStyle = vg;
  ctx.fillRect(0, 0, W, H);
}

// =================================================== PEÇA 2: shield TFT 2.4"
// ÂNCORA: y=0 na ponta dos pinos macho. pinos 0..8, PCB 8..9.6, tela acima.

function buildDisplayShield() {
  const g = new THREE.Group();

  const BW = 71;
  const BD = 52;
  const BT = 1.6;
  const PIN = 8;        // comprimento dos pinos macho
  const Y0 = PIN;       // face inferior do PCB
  const Y1 = PIN + BT;  // face superior do PCB

  // --- pinos macho dourados (mesmas 4 posições do UNO)
  const rows = _bShieldRows();
  for (let r = 0; r < rows.length; r++) {
    const row = rows[r];
    const p = _bMalePinRow(row.n, PIN);
    p.position.set(_bRowCenter(row), 0, row.z);
    g.add(p);
  }

  // tudo menos os pinos anda junto com o PCB
  const K = new THREE.Group();
  K.position.x = SHIELD_DX;
  g.add(K);

  // --- PCB vermelho
  const pcb = mk(rbox(BW, BT, BD, 0.8), MAT.pcb(0xb82020));
  pcb.position.y = Y0 + BT / 2;
  K.add(pcb);

  const topSkin = mk(new THREE.PlaneGeometry(BW, BD), MAT.pcb(0xffffff, canvasTex(BW, BD, _bDrawShieldTop)));
  topSkin.rotation.x = -Math.PI / 2;
  topSkin.position.y = Y1 + 0.012;
  topSkin.castShadow = false;
  K.add(topSkin);

  const botSkin = mk(new THREE.PlaneGeometry(BW, BD), MAT.pcb(0xffffff, canvasTex(BW, BD, _bDrawShieldBottom)));
  botSkin.rotation.x = Math.PI / 2;
  botSkin.position.y = Y0 - 0.012;
  botSkin.castShadow = false;
  K.add(botSkin);

  // --- painel TFT: vidro + rim cromado + bezel fosco
  const SX = 1.5;   // centro do painel em X
  const SZ = 0.0;
  const panel = new THREE.Group();

  // vidro / área ativa elevada 1.2 mm
  const glass = mk(rbox(49.8, 1.2, 37.8, 0.18), MAT.gloss(0x05070a));
  glass.position.set(0, 0.6, 0);
  panel.add(glass);

  // a tela fica em retrato: o conteudo e desenhado girado 90 graus na textura
  const scrTex = canvasTex(49, 37, function (ctx, W, H) {
    ctx.save();
    ctx.translate(W, 0);
    ctx.rotate(Math.PI / 2);
    _bDrawScreen(ctx, H, W);
    ctx.restore();
  });
  const scrMat = MAT.gloss(0xffffff);
  scrMat.map = scrTex;
  scrMat.emissiveMap = scrTex;
  if (scrMat.emissive) scrMat.emissive.setHex(0x16222a);
  scrMat.emissiveIntensity = 0.45;
  const screen = mk(new THREE.PlaneGeometry(49, 37), scrMat);
  screen.rotation.x = -Math.PI / 2;
  screen.position.set(0, 1.21, 0);
  screen.castShadow = false;
  panel.add(screen);

  // rim cromado fino (0.7 mm) rente ao vidro
  const chromeMat = MAT.metal(0xd2d6dd, 0.18);
  const rimIX = 24.9, rimOX = 25.6, rimIZ = 18.9, rimOZ = 19.6;
  const rimH = 1.5;
  const rimLong = mk(rbox(rimOX * 2, rimH, rimOZ - rimIZ, 0.1), chromeMat);
  for (let s = -1; s <= 1; s += 2) {
    const b = rimLong.clone();
    b.position.set(0, rimH / 2, s * (rimIZ + (rimOZ - rimIZ) / 2));
    panel.add(b);
  }
  const rimSideGeo = rbox(rimOX - rimIX, rimH, rimIZ * 2, 0.1);
  for (let s = -1; s <= 1; s += 2) {
    const b = mk(rimSideGeo, chromeMat);
    b.position.set(s * (rimIX + (rimOX - rimIX) / 2), rimH / 2, 0);
    panel.add(b);
  }

  // bezel preto fosco de 4 mm
  const bezMat = MAT.plastic(0x101114, 0.9);
  const bIX = rimOX, bOX = rimOX + 4.0, bIZ = rimOZ, bOZ = rimOZ + 4.0;
  const bezH = 1.7;
  const bezLongGeo = rbox(bOX * 2, bezH, bOZ - bIZ, 0.25);
  for (let s = -1; s <= 1; s += 2) {
    const b = mk(bezLongGeo, bezMat);
    b.position.set(0, bezH / 2, s * (bIZ + (bOZ - bIZ) / 2));
    panel.add(b);
  }
  const bezSideGeo = rbox(bOX - bIX, bezH, bIZ * 2, 0.25);
  for (let s = -1; s <= 1; s += 2) {
    const b = mk(bezSideGeo, bezMat);
    b.position.set(s * (bIX + (bOX - bIX) / 2), bezH / 2, 0);
    panel.add(b);
  }

  // flex do painel saindo por baixo do bezel
  const flex = mk(rbox(22, 0.25, 4.0, 0.1), MAT.plastic(0x7a5a1f, 0.6));
  flex.position.set(-6, 0.14, bOZ - 1.2);
  flex.castShadow = false;
  panel.add(flex);

  // corpo do modulo TFT (o painel real tem ~4 mm de altura sobre o PCB)
  const modBody = mk(rbox(59.2, 4.7, 47.2, 0.3), MAT.plastic(0x15161a, 0.7));
  modBody.position.set(SX, Y1 + 2.35, SZ);
  K.add(modBody);

  panel.position.set(SX, Y1 + 4.7, SZ);
  K.add(panel);
  reg(panel, 'Painel TFT 2.4" (area ativa)', '49 × 37 mm');

  // --- botão táctil pequeno no canto superior
  const btn = _bTactile(4.0, 2.5, 1.2, 0.8);
  btn.position.set(-31.5, Y1, -22.0);
  K.add(btn);

  // --- face INFERIOR: slot microSD + chips + regulador + resistores
  const sd = new THREE.Group();
  const sdShell = mk(rbox(10, 1.8, 11, 0.25), MAT.metal(0xc5c9d1, 0.24));
  sdShell.position.y = -0.9;
  sd.add(sdShell);
  const sdMouth = mk(rbox(1.0, 1.1, 9.4, 0.15), MAT.plastic(0x08090b, 0.92));
  sdMouth.position.set(-4.6, -0.9, 0);
  sdMouth.castShadow = false;
  sd.add(sdMouth);
  const sdLid = mk(rbox(8.4, 0.2, 9.4, 0.15), MAT.metal(0xaeb3bb, 0.3));
  sdLid.position.y = -1.72;
  sdLid.castShadow = false;
  sd.add(sdLid);
  sd.scale.set(1.5, 1, 1.42);                 // soquete real: ~15 x 15,6 mm
  sd.position.set(-26.0, Y0, 5.0);
  K.add(sd);

  const bottomParts = [];
  function verso(o, x, z, ry) {
    o.position.set(x, Y0, z);
    if (ry) o.rotation.y = ry;
    bottomParts.push(o);
  }
  verso(_bSoic(6.6, 5, 10, 1.4), -4.0, -8.4, Math.PI / 2);   // U3
  verso(_bSoic(6.6, 5, 10, 1.4), -4.0, 4.3, Math.PI / 2);    // U2
  verso(_bSot223(), -18.2, -16.5, 0);                        // U1
  verso(_bRes0805(true), 29.0, 8.9, 0);
  verso(_bRes0805(true), 29.0, 11.6, 0);

  for (let i = 0; i < bottomParts.length; i++) {
    bottomParts[i].rotation.x = Math.PI; // virado para baixo
    K.add(bottomParts[i]);
  }

  reg(g, 'Shield TFT 2.4" (ILI9341)', '71 × 52 × 8 mm (16 mm com os pinos)');
  return g;
}
