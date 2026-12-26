# gera src/graficos.h a partir da previa aprovada (../previa/desenho.js): fonte Hack, icones e caveira
# Subset: ASCII 32-126 + Latin-1 realmente usado nos .cpp/.h/.json + '…'.
# Glifos Latin-1 não-usados ficam com w=h=0 (sem bitmap em MAPAS) mas ocupam
# o slot por ordem, pra preservar indexação fixa em ui.h:glifo().
import re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

raiz = Path(__file__).parent
js = (raiz.parent / 'previa' / 'desenho.js').read_text()

usados = set(chr(c) for c in range(32, 127)); usados.add('…')
fontes_texto = (list((raiz / 'src').glob('*.cpp')) + list((raiz / 'src').glob('*.h'))
                + [raiz.parent / 'previa' / 'portal_temas.json'])
for f in fontes_texto:
    if not f.exists(): continue
    for c in f.read_text(encoding='utf-8'):
        if 0xA0 <= ord(c) < 0x100: usados.add(c)

CH = [chr(c) for c in list(range(32, 127)) + list(range(0xA0, 0x100))] + ['…']
dados = bytearray(); saida = []
for nome, arq, tam in (('F_T', 'Bold', 18), ('F_G', 'Bold', 13), ('F_L', 'Bold', 12), ('F_P', 'Regular', 12)):
    f = ImageFont.truetype(f'/usr/share/fonts/truetype/hack/Hack-{arq}.ttf', tam); g = []
    for c in CH:
        if c in usados:
            x0, y0, x1, y1 = map(int, f.getbbox(c)); w, h = max(0, x1 - x0), max(0, y1 - y0); p = len(dados)
            if w and h:
                im = Image.new('L', (w, h)); ImageDraw.Draw(im).text((-x0, -y0), c, 255, font=f); dados.extend(im.tobytes())
            g.append(f'{{{ord(c)},{p},{w},{h},{x0},{y0},{round(f.getlength(c) * 64)}}}')
        else:
            g.append(f'{{{ord(c)},0,0,0,0,0,0}}')
    saida.append(f'static const Glifo {nome}_G[] = {{{",".join(g)}}};\nstatic const Fonte {nome} = {{{nome}_G, {len(g)}}};')
for n, b in re.findall(r'^(wifi|nfc|ir|ajustes|volta|atualiza|deauth): `([^`]*)`', js, re.M):
    l = b.split('\n'); v = [int(x.replace('o', '1').replace('x', '1').replace('.', '0'), 2) for x in l]
    saida.append(f'static const uint16_t L_{n}[] = {{{",".join(map(str, v))}}};\nstatic const Icone I_{n.upper()} = {{L_{n}, {len(l[0])}, {len(l)}}};')
m = re.search(r'M\.root = `([^`]*)`', js)[1].split('\n'); cod = {'.': 0, 'o': 1, 'h': 2, 'd': 3, 'k': 4}
saida.append(f'static const uint8_t CAVEIRA[{len(m)}][32] = {{' + ','.join('{' + ','.join(str(cod[c]) for c in l + l[::-1]) + '}' for l in m) + '};')
with open('src/graficos.h', 'w') as o:
    o.write('#pragma once\n// gerado por gera_graficos.py (fonte Hack, licenca MIT)\n#include <stdint.h>\nstruct Glifo { uint16_t c; uint32_t p; uint8_t w, h; int8_t x, y; uint16_t av; };\nstruct Fonte { const Glifo *g; uint16_t n; };\nstruct Icone { const uint16_t *l; uint8_t w, h; };\n')
    o.write('\n'.join(saida) + '\nstatic const uint8_t MAPAS[] = {' + ','.join(map(str, dados)) + '};\n')
print(f'{len(dados)} bytes de letras, {len(usados)} glifos no subset (esperado 96 ASCII + Latin-1 usado + 1)')
