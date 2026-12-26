# Monta previa/redesign.html: injeta a fonte bitmap, reusa olho()/ICONES/dados do desenho.js.
# Fontes da placa: T18 G13 L12 P12 (bold/regular). Extras p/ os novos modelos: D26 display, N10 micro.
import base64, json, re, os
from PIL import Image, ImageDraw, ImageFont

AQUI = os.path.dirname(os.path.abspath(__file__))
HACK = '/usr/share/fonts/truetype/hack'
CH = [chr(c) for c in list(range(32, 127)) + list(range(0xA0, 0x100))] + ['…']

FONTES_DEF = [('T', 'Bold', 18), ('G', 'Bold', 13), ('L', 'Bold', 12), ('P', 'Regular', 12),
              ('D', 'Bold', 26), ('N', 'Bold', 10)]

dados = bytearray(); F = {}
for n, arq, tam in FONTES_DEF:
    f = ImageFont.truetype(f'{HACK}/Hack-{arq}.ttf', tam); g = {}
    for c in CH:
        x0, y0, x1, y1 = f.getbbox(c); w, h = int(x1 - x0), int(y1 - y0); p = len(dados)
        if w > 0 and h > 0:
            im = Image.new('L', (w, h)); ImageDraw.Draw(im).text((-x0, -y0), c, 255, font=f); dados.extend(im.tobytes())
        g[c] = [p, max(w, 0), max(h, 0), int(x0), int(y0), round(f.getlength(c), 3)]
    F[n] = {'g': g}

fonte = (f'const FONTES={json.dumps(F, ensure_ascii=False)};'
         f'const MAPAS=Uint8Array.from(atob("{base64.b64encode(bytes(dados)).decode()}"),c=>c.charCodeAt(0));')

# Reaproveita blocos do desenho.js por intervalo de linhas (sem alterar o original).
des = open(f'{AQUI}/desenho.js', encoding='utf-8').read().split('\n')
def linhas(a, b): return '\n'.join(des[a-1:b])            # 1-indexado inclusivo
icones  = linhas(34, 138)                                  # const ICONES = {...}; const OLHO=...
rgbjun  = linhas(147, 148)                                 # rgb(), junta()
mascote = linhas(185, 726)                                 # OLHO_FRAMES, olhoFrame, OLHO_PAL*, olho()
dadosjs = linhas(727, 730)                                 # REDES, BT_DEV, CREDS

reuso = '\n'.join([icones, rgbjun, mascote, dadosjs])

app = open(f'{AQUI}/redesign_app.js', encoding='utf-8').read()
html = open(f'{AQUI}/redesign_shell.html', encoding='utf-8').read()
out = (html.replace('/*FONTE*/', fonte)
           .replace('/*REUSO*/', reuso)
           .replace('/*APP*/', app))
open(f'{AQUI}/redesign.html', 'w', encoding='utf-8').write(out)
print(len(out), 'bytes ->', f'{AQUI}/redesign.html')
