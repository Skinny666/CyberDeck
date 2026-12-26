# Prompt v3 — Sprite sheet do olho (poses + piscar)

**Sprite sheet** (também: *sprite strip*, *atlas de sprites*, *folha de sprites*, *animation sheet*) = uma única imagem contendo vários frames em sequência, posicionados em grade (linha, coluna ou matriz). O programa recorta cada frame em tempo de execução. É o padrão da indústria de pixel art animada desde os anos 80.

Vantagem vs pedir frames separados: **continuidade visual garantida**. A IA pinta todos os frames na mesma geração, então olho, paleta, posição e dithering ficam idênticos entre eles.

---

## Prompt principal — sprite sheet de 5 poses (olho vivo)

Rode isso na **mesma IA** que gerou o olho atual (`/tmp/claude-1000/-mnt-dados-CyberDeck/.../images/2.png`). Se possível, envie esse PNG como **imagem de referência** junto do prompt.

```
Generate a pixel art sprite sheet (animation strip) of the eye character I previously generated. Keep the EXACT same eye — same shape, same palette, same dithering pattern, same red iris with serrated rays, same bone-tone sclera, same black pupil with white highlight, same red veins in the corners. ONLY the pupil position and the eyelid change between frames.

TECHNICAL SPECS:
- Output: a single PNG, total size 640×64 pixels
- 5 frames arranged horizontally, side by side
- Each frame is exactly 128×64 pixels
- No gap between frames (they touch each other)
- No labels, no numbers, no borders between frames
- Each individual frame is horizontally symmetric along its own vertical center axis (except for the sideways-looking frames, where only the pupil shifts off-center)
- Transparent PNG background
- Same strict 5-color palette: #07080B, #2B303A, #A39D8C, #E9E4D6, #FF3347
- True pixel art: crisp 1:1 pixels, hard edges, zero anti-aliasing

THE 5 FRAMES, LEFT TO RIGHT:

Frame 1 — CENTER (default idle): eye wide open, pupil perfectly centered, same as the reference image.

Frame 2 — LOOKING LEFT: same eye, same eyelids, but the pupil + red iris shift about 10 pixels to the LEFT within the eye. The outer eye shape (sclera, veins, eyelid shape) stays identical. You can see slightly more sclera on the right side.

Frame 3 — LOOKING RIGHT: mirror of frame 2. Pupil + red iris shifted about 10 pixels to the RIGHT. Outer eye shape identical. Slightly more sclera on the left side.

Frame 4 — BLINK MID (half closed): same centered pupil, but the upper eyelid has descended covering the top ~40% of the eye. Draw the eyelid in bone-shadow (#A39D8C) with a 1-pixel darker edge (#2B303A) along the bottom of the eyelid. The red iris is partially visible below the eyelid.

Frame 5 — BLINK FULL (closed): the upper eyelid has descended fully. You can only see a thin horizontal line where the eye was — made of the eye's lower lash edge in bone-shadow (#A39D8C), with a subtle red glow (#FF3347) hinting at the iris trying to shine through. The outer eye SHAPE (the almond outline) is still visible as a 1-pixel darker outline so you can tell it's still the same eye.

CRITICAL: do not vary the overall eye shape, position, size, veins, or dithering pattern between frames. The eye itself is anchored in place; only internal elements (pupil, eyelid) move. This is a strip animation — consistency is everything.

Deliver as a single 640×64 PNG with transparent background.
```

---

## Dicas por ferramenta

### Midjourney
Adicione `--ar 10:1 --stylize 50 --style raw` no fim. Envie a imagem do olho (v6+ aceita `--sref` ou drag image). Repita alguns runs até vir uma strip boa.

### DALL-E 3 (ChatGPT / Copilot)
Cole o prompt. DALL-E 3 muitas vezes ignora "sprite sheet" e gera 1 imagem grande — se acontecer, peça explicitamente: "arrange 5 separate frames horizontally in one image, no labels". Pode precisar iterar.

### Flux / Flux Dev / Flux.1 Kontext
Melhor opção pra isso. Kontext aceita a imagem de referência (`image_input`) e preserva o personagem entre frames. Use "sprite sheet, animation strip, retro game asset" no começo.

### GPT-Image 1 / Nano Banana (Gemini)
Suportam reference images muito bem. Faça upload da imagem original + o prompt. Essa provavelmente é a melhor pra manter continuidade.

### Retro Diffusion
É o modelo dedicado a pixel art. Já tem preset "sprite sheet" — basta pedir "5-frame horizontal strip, eye character animation".

---

## Negative prompt (SD / Flux)

```
blurry, anti-aliased, soft edges, smooth gradient, photorealistic, 3d render, labels, numbers, grid lines, borders between frames, different eye size between frames, different eye position between frames, inconsistent palette, extra frames, less frames, missing frame
```

---

## Como me manda

Pode ser 1 PNG de 640×64 (sprite sheet completo) OU 5 PNGs separados de 128×64 (se preferir). Nome sugerido:

- **Opção A**: `previa/olho_sheet.png` (640×64, sprite sheet)
- **Opção B**: `previa/olho_f1_centro.png`, `olho_f2_esq.png`, `olho_f3_dir.png`, `olho_f4_piscar_meio.png`, `olho_f5_piscar_fechado.png`

Eu converto automaticamente pra array de sprites ASCII (como o `OLHO_SPR` atual), substituo a função `olho()` pra escolher o frame certo baseado em tempo (em vez de derivação programática que ficou feia), e animo assim:

- **Idle loop**: frame 1 por ~1,2s → frame 2 (esq) por ~1,2s → frame 1 por ~1,2s → frame 3 (dir) por ~1,2s → repete.
- **Piscada natural**: a cada ~3,8s, interrompe o loop: frame 4 (meio) por 60ms → frame 5 (fechado) por 80ms → frame 4 por 60ms → volta pro frame 1.

Resultado: olho vivo sem programar interpolação de pupila (que foi o que ficou estranho nas tentativas anteriores).

---

## Opcional — sprite sheet dos humores (gere depois se quiser)

Se quiser substituir também a derivação atual de BUSCA / FELIZ / FALTA (que também é gambiarra programática):

```
Generate another 3-frame sprite sheet of the same eye, 384×64 pixels total, 128×64 per frame, horizontal.

Frame 1 — SEARCHING: pupil shifted right AND slightly up (like scanning). Iris slightly tighter. Add a faint 1-pixel red ghost trail where the pupil just was.

Frame 2 — HAPPY: eye closed in a smile. Upper and lower eyelids meet in an upward-curving arc rendered in red (#FF3347) with bone-shadow outline. No iris visible. Add 2-3 tiny wrinkles radiating from the corners.

Frame 3 — ABSENT: eye half-closed and dead. Iris is desaturated to dark gray-blue (#2B303A) instead of red. Pupil is faded gray-bone (#A39D8C) instead of black. Upper eyelid droops to 30%. A single horizontal dark line crosses the iris.

Same palette, same shape, same consistency rules as the idle strip.
```

Me manda os 2 sheets e eu integro tudo numa só função que seleciona frame por humor + tempo.
