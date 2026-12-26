# Monta previa/redesign2.html (lote 2: Fósforo/Íris/Esquemático). Reusa o motor do redesign_app.js.
import base64, json, os
from PIL import Image, ImageDraw, ImageFont

AQUI = os.path.dirname(os.path.abspath(__file__))
HACK = '/usr/share/fonts/truetype/hack'
CH = [chr(c) for c in list(range(32, 127)) + list(range(0xA0, 0x100))] + ['…']
FONTES_DEF = [('T', 'Bold', 18), ('G', 'Bold', 13), ('L', 'Bold', 12), ('P', 'Regular', 12), ('D', 'Bold', 26), ('N', 'Bold', 10)]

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

des = open(f'{AQUI}/desenho.js', encoding='utf-8').read().split('\n')
L = lambda a, b: '\n'.join(des[a-1:b])
reuso = '\n'.join([L(34, 138), L(147, 148), L(185, 726), L(727, 730)])

core = open(f'{AQUI}/redesign_app.js', encoding='utf-8').read()     # motor + Deck + M1..M3
skins = open(f'{AQUI}/redesign2_app.js', encoding='utf-8').read()    # M4..M6 + override de MODELOS
html = open(f'{AQUI}/redesign_shell.html', encoding='utf-8').read()
html = (html.replace('CyberDeck — 3 modelos de interface', 'CyberDeck — lote 2 (3 conceitos)')
            .replace('CyberDeck · três direções de interface', 'CyberDeck · lote 2 · três conceitos')
            .replace('Cada modelo tem seu layout, cor, tipografia e movimento. Fluxo: Início → Wi-Fi · NFC · IR · Ajustes.',
                     'Conceitos mais autorais, o olho como protagonista. Fluxo: Início → Wi-Fi · NFC · IR · Ajustes.'))
out = html.replace('/*FONTE*/', fonte).replace('/*REUSO*/', reuso).replace('/*APP*/', core + '\n' + skins)
open(f'{AQUI}/redesign2.html', 'w', encoding='utf-8').write(out)
print(len(out), 'bytes ->', f'{AQUI}/redesign2.html')
