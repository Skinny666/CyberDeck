# Prompt v2 — mais detalhes + 5 frames pra animação de humor

## O que mudou vs v1

- Resolução **128×64** (antes era 32×32) → mais do dobro de pixels pra detalhes. Mesmo footprint na tela (hoje o olho roda em k=2, 128×64 na tela), mas agora cada pixel conta sem upscale.
- **5 frames explícitos** gerados pela IA em vez de derivar programaticamente. O piscar programático ficou abrupto; frame nativo pintado com pálpebra fica orgânico.
- Continuidade visual **explícita**: cada frame referencia o anterior ("same eye, same palette, only change...").

---

## Prompt principal (FRAME 1 — NORMAL / idle)

```
Create a dark hacker mascot eye sprite in true pixel art style, for an embedded cyberpunk pentest device (handheld with a small LCD screen).

TECHNICAL SPECS (CRITICAL):
- Exact resolution: 128×64 pixels, rendered 1:1 (each pixel is a solid square, no anti-aliasing, no soft edges, no gradients)
- Transparent PNG background
- Horizontally symmetric along the vertical center axis
- The eye occupies roughly 85% of the canvas width, centered

STRICT PALETTE (exactly 5 colors, no others):
- #07080B (near-black, background shadow, deep pupil center)
- #2B303A (dark gray-blue, outline, iris dark bands)
- #A39D8C (bone shadow, mid-tone sclera, veins muted)
- #E9E4D6 (bone white, sclera highlight)
- #FF3347 (blood red, iris, veins, accent)

CHARACTER:
A single large eye — mysterious, watchful, slightly menacing. Deep red iris (fills ~40% of eye width) with a pitch-black pupil at its center. The sclera has subtle dithering in bone tones (not pure white, feels organic). Delicate red veins creep in from the corners, more prominent than in simpler sprites. A tiny bone-white highlight sits just above the pupil for "life". Think: eye of Sauron × HAL 9000 × retro 16-bit game sprite. Low-key sinister, never cartoonish.

FRAME 1 — NORMAL (idle, alert):
Eye wide open. Pupil perfectly centered. Iris showing full ring of red around the pupil. Sclera visible on both sides. This is the default state the character sits in most of the time.

OUTPUT: 128×64 PNG, transparent background, no text, no border, no signature.
```

---

## Variações (rode uma por vez, mantendo o mesmo thread/conversa pra preservar contexto)

### FRAME 2 — PISCANDO (mid-blink, pálpebra meio-fechada)

```
Same character, same palette, same 128×64 grid, same eye position. Now generate FRAME 2 — BLINKING.

The upper eyelid is HALFWAY DOWN, covering the top ~45% of the iris. The visible lower portion of the iris still shows its full red color with the pupil (now partially hidden). Draw the eyelid itself in bone-white (#E9E4D6) with a 1-pixel darker outline using #A39D8C. The eyelid has a soft natural curve matching the eye's upper shape. The lower eye shape (bottom of sclera, veins, outer edges) is UNCHANGED from Frame 1 — this is clearly the SAME eye, just caught mid-blink. If possible, hint at eyelash shadow (1-2 pixels of #2B303A along the eyelid edge).
```

### FRAME 3 — BUSCANDO (pupila deslocada, rastreando algo)

```
Same character, same palette, same 128×64 grid. Now generate FRAME 3 — SEARCHING.

The eye is fully open like Frame 1. But the PUPIL IS SHIFTED to the right — about 20% of the iris width off-center (so it's clearly looking at something specific, not centered). The iris is slightly tighter (pupil smaller, like it's focusing). Add a very faint 1-2 pixel "ghost trail" or secondary red dot on the LEFT side of the iris, suggesting rapid eye movement — the eye just moved and the trail hasn't faded. The sclera, veins, and outer eye shape are UNCHANGED from Frame 1.
```

### FRAME 4 — FELIZ (olho fechado em sorriso)

```
Same character, same palette, same 128×64 grid. Now generate FRAME 4 — HAPPY.

The eye is CLOSED IN A SMILE. The eyelid forms an upward arc — like a ^ or ‿ shape — drawn in blood red (#FF3347) so the arc glows and feels alive (as if the red iris is still shining through closed eyelids). Below the arc, add 2-3 subtle "smile wrinkles" radiating outward in bone-shadow (#A39D8C). No iris, no pupil visible — the eye is fully closed. The outer shape (where the sclera boundary WOULD be) is preserved as 1-pixel hint lines, so you can still recognize this as the same character.
```

### FRAME 5 — AUSENTE (desligado, sem sinal)

```
Same character, same palette, same 128×64 grid. Now generate FRAME 5 — DISCONNECTED / POWERED DOWN.

The eye is HALF-CLOSED and VISUALLY DEAD. The iris has lost its red — replaced with a dull gray-blue (#2B303A). The pupil is now a faded bone-shadow (#A39D8C) instead of deep black (looks drained). The eyelid droops over the top 30% of the eye. Add a single horizontal darker line (#07080B, 1 pixel thick) crossing the iris at mid-level — a visual "no signal" indicator. The sclera shifts to mostly bone-shadow tone (#A39D8C), with #E9E4D6 highlights removed. The veins fade to bone-shadow instead of red. Overall feel: the eye is "off" — same shape, but drained of life.
```

---

## Dicas de continuidade

1. **Mesma conversa/thread na IA** — não começa thread nova. A IA mantém contexto visual.
2. **Mesma seed se puder controlar** — Flux/SD aceitam. Midjourney usa `--seed <número>` (pega a seed do frame 1 e reusa).
3. **Referência explícita**: ao pedir os frames 2-5, cole a imagem do FRAME 1 junto com o prompt. IAs que aceitam img2img ou reference image (Flux, DALL-E 3 com reference, GPT-Image 1, Nano Banana / Gemini Native Image): essencial.
4. **Reforce no prompt**: "ONLY CHANGE [o estado]. Everything else — shape, colors, position, size, dithering pattern — stays IDENTICAL to Frame 1."

---

## Negative prompt (SD / Flux)

```
blurry, anti-aliased, soft edges, smooth gradient, photorealistic, 3d render, chibi, kawaii, cute, bright colors, rainbow, text, watermark, signature, border frame, asymmetric shape, off-center, dithering noise unrelated to the sclera pattern, isometric angle, three-quarter view, different eye shape between frames, inconsistent palette
```

---

## Como me manda

Nomes sugeridos pra eu integrar automaticamente:

- `previa/olho_01_normal.png`
- `previa/olho_02_piscando.png`
- `previa/olho_03_buscando.png`
- `previa/olho_04_feliz.png`
- `previa/olho_05_ausente.png`

Ou qualquer convenção — me diz o padrão. Eu:
1. Converto os 5 PNGs em sprites ASCII (formato que o `desenho.js` entende).
2. Substituo a função `olho()` atual pra selecionar entre os 5 sprites por estado em vez de derivação programática.
3. Animação de piscar vira: NORMAL (3000ms) → PISCANDO (100ms) → NORMAL. Fluida, orgânica.
4. Porto tudo pro firmware (mesmo caminho: `graficos.h` + `sistema.cpp`).

Se gerar só alguns (ex: só o PISCANDO que é o problema real), também serve — eu uso IA pros que tiver e mantenho derivação pro resto.
