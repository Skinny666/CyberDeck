# junta modelo.html + desenho.js + fonte Hack em mapa de bits -> previa.html
import base64, json
from PIL import Image, ImageDraw, ImageFont
CH = [chr(c) for c in list(range(32, 127)) + list(range(0xA0, 0x100))] + ['…']
dados = bytearray(); F = {}
for n, arq, tam in (('T', 'Bold', 18), ('G', 'Bold', 13), ('L', 'Bold', 12), ('P', 'Regular', 12)):
    f = ImageFont.truetype(f'/usr/share/fonts/truetype/hack/Hack-{arq}.ttf', tam); g = {}
    for c in CH:
        x0, y0, x1, y1 = f.getbbox(c); w, h = int(x1 - x0), int(y1 - y0); p = len(dados)
        if w > 0 and h > 0:
            im = Image.new('L', (w, h)); ImageDraw.Draw(im).text((-x0, -y0), c, 255, font=f); dados.extend(im.tobytes())
        g[c] = [p, max(w, 0), max(h, 0), int(x0), int(y0), round(f.getlength(c), 3)]
    F[n] = {'g': g}
d = f'const FONTES={json.dumps(F, ensure_ascii=False)};const MAPAS=Uint8Array.from(atob("{base64.b64encode(bytes(dados)).decode()}"),c=>c.charCodeAt(0));'
s = open('modelo.html').read().replace('/*DADOS*/', d).replace('/*DESENHO*/', open('desenho.js').read())
open('previa.html', 'w').write(s); print(len(s), 'bytes')
