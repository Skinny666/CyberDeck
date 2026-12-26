# Prompt — Sprite sheet dos 4 botões do INÍCIO

**Objetivo:** gerar o "chrome" (moldura/container visual) dos 4 botões principais da tela INÍCIO do CyberDeck. Sem ícone (já temos), sem texto (já renderizamos). A IA cria só o visual do botão em si — eu sobreponho ícone + label + status depois.

**Formato:** 1 PNG de **512×80 pixels**, com 4 botões idênticos lado a lado, cada um 128×80. Cada botão na cor da sua função.

---

## Prompt principal (copia direto pra IA)

**Dica crítica:** se possível, envia o PNG do olho (o que gerou `eye_preview.gif`) como imagem de referência, pedindo pra IA manter a mesma estética e paleta.

```
Generate a pixel art UI button sprite sheet for a dark cyberpunk pentest handheld device with a small LCD screen. The device already has a dark bone-and-blood aesthetic (I'll attach the mascot eye for reference — same vibe).

TECHNICAL SPECS:
- Output: single PNG, exactly 512×80 pixels, transparent background
- 4 buttons arranged horizontally side by side, each exactly 128×80 pixels
- No gap between buttons (they touch at pixel 128, 256, 384)
- True pixel art: crisp 1:1 pixels, no anti-aliasing, hard edges, no gradients softer than 1 step
- Each button is horizontally symmetric along its own vertical center axis

STRICT PALETTE (same base for all 4 buttons, plus one accent per button):
Base palette, reuse these colors only:
- #07080B (near-black, outer background — keep transparent actually)
- #0F1116 (very dark gray, button body fill)
- #2B303A (dark gray-blue, outlines and recessed areas)
- #A39D8C (bone shadow, secondary/muted strokes)
- #E9E4D6 (bone white, highlights)

Per-button accent (one per button):
- Button 1 (leftmost) — CYAN #38D6FF
- Button 2 — PURPLE #B58CFF
- Button 3 — ORANGE #FF9A3D
- Button 4 (rightmost) — GREEN #5CF2A0

STRUCTURE OF EACH BUTTON — IDENTICAL across all 4, only the accent color differs:

A rectangular container 128×80 px with:
- A 1 to 2 pixel border in the accent color that frames the button
- Two opposite corners slightly chamfered — cut diagonally at ~45 degrees with a 5-6 pixel cut (top-right and bottom-left, or top-left and bottom-right — pick one and stick with it for all 4)
- Inside, an area clearly defined for:
  * An ICON SLOT in the top-left (around 24×24 pixels, around coords x:10, y:8) — leave it EMPTY (just the background color, no placeholder shape, no dashed outline)
  * A LABEL AREA below the icon slot (~90×12 px at y:42) — leave EMPTY
  * A STATUS AREA at the bottom-left (~90×10 px at y:62) — leave EMPTY
- A SUBTLE visual element that gives the button personality — your choice but KEEP IT MINIMAL:
  * Option A — a thin accent bar on the left edge (2-3 px wide, in the accent color, maybe with a slight gradient)
  * Option B — small "corner brackets" in the accent color (2-3 pixel L-shaped marks at 3 or 4 of the corners)
  * Option C — a faint accent-colored horizontal rule just below the icon slot (divider between icon and label areas)
  Pick ONE option consistently across all 4 buttons.

The button must feel like a physical, pressable element — slight depth, defined edges, "clickable". NOT flat. NOT just a rectangle.

VIBE REFERENCE:
- Dark hacker handheld. Think: Mr. Robot's control panel meets a retro 16-bit game's inventory UI meets Linear.app's minimalism
- Low-key sinister but functional
- Emil Kowalski minimalism: zero decoration that doesn't serve function
- Carrion-adjacent (dark industrial, red could be used in base palette but not in the accent)

CRITICAL CONSTRAINTS:
- Leave the ICON, LABEL and STATUS areas completely empty — just the button background shows through
- Do NOT add any text, labels, numbers, or decorative icons
- All 4 buttons must be structurally IDENTICAL — same geometry, same decoration style, same proportions — ONLY the accent color differs
- Deliver as a flat PNG with transparent background
- No device frame, no mockup phone, no label describing what each button is
```

---

## Opcional — estado pressionado (segunda linha da sheet)

Se quiser também o visual do botão apertado (quando o usuário toca), peça uma segunda linha na sheet:

```
Add a second row below the first — same 4 buttons, same accent colors, same positions, but in the PRESSED state:
- Background fills with the accent color (instead of dark)
- Border inverts (now dark on accent background)
- Internal elements (bar/brackets/rule) stay but use a dark tone instead of accent

Final sheet becomes 512×160 — row 1 idle, row 2 pressed.
```

---

## Negative prompt (SD / Flux)

```
blurry, anti-aliased, soft edges, smooth gradient, photorealistic, 3d render, chibi, kawaii, cute, text, labels, numbers, icons inside buttons, placeholder icons, dashed outlines, mockup phone frame, device illustration, inconsistent corner chamfers between buttons, more than 4 buttons, less than 4 buttons, asymmetric buttons, drop shadow, outer glow, bloom
```

---

## Dicas por ferramenta

- **Flux / Flux Kontext:** melhor opção. Envia o olho como ref. Peça "UI asset sheet, pixel art, flat, 512×80".
- **GPT-Image 1 / Nano Banana:** aceita reference image bem.
- **Midjourney v6+:** `--ar 32:5 --stylize 50 --style raw`. Pode perder o grid 1:1, iterar.
- **DALL-E 3:** tende a ignorar "sprite sheet" — reforça "4 separate button graphics in one PNG, laid out side by side, each occupying a 128x80 section".

---

## Como me manda

Nome sugerido: `previa/botoes_chrome.png` (512×80, 4 botões idle lado a lado).

Se gerar também pressed: `previa/botoes_chrome_pressed.png` (512×80, mesma ordem).

Ou tudo em um: `previa/botoes_sheet.png` (512×160, idle em cima, pressed embaixo).

Eu converto cada botão pra sprite ASCII, substituo a função `chapa()` nos cards do INÍCIO pra usar o chrome novo, e aplico ícone + label + status por cima. Pronto — design 100% da IA, implementação otimizada pro LCD.
