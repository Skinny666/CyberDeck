# comanda o sistema pelo cabo e copia o que esta na tela. Uso: fotos.py pasta CMD[=nome.png] ...
import os, sys, time, serial, numpy as np
from PIL import Image
pasta = sys.argv[1]; os.makedirs(pasta, exist_ok=True)
s = serial.Serial(); s.port = os.environ.get('ESP_PORT', '/dev/ttyUSB0'); s.baudrate = 115200; s.timeout = 0.4; s.dtr = False; s.rts = False; s.open()
def le(t):
    f = time.time() + t; o = []
    while time.time() < f:
        l = s.readline().decode('utf-8', 'replace').strip()
        if l: o.append(l)
    return o
print('\n'.join(l for l in le(3) if not l.startswith(('load', 'entry', 'ESP-ROM', 'Build', 'SPIWP', 'mode', 'clock'))))
for a in sys.argv[2:]:
    c, _, nome = a.partition('=')
    if c.startswith('ESPERA'): print('\n'.join(le(float(c[6:])))); continue
    if c != 'FOTO': s.write((c + '\n').encode()); print(c, "->", " | ".join(le(2.5 if c in ("MEDE", "TROCA", "CONFERE") else 0.5)))
    if nome:
        s.reset_input_buffer(); s.write(b'FOTO\n'); t = time.time()
        while b'FOTO 320 240' not in s.readline():
            if time.time() - t > 4: sys.exit('sem foto')
        s.baudrate = 460800; b = b''; t = time.time()
        while len(b) < 153600 and time.time() - t < 6: b += s.read(153600 - len(b))
        time.sleep(0.15); s.baudrate = 115200; s.reset_input_buffer()
        if len(b) < 153600: print(nome, 'incompleta', len(b)); continue
        v = np.frombuffer(b, '<u2').reshape(240, 320).astype(int)
        im = np.stack([(v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31], 2).astype('uint8')
        Image.fromarray(im).save(f'{pasta}/{nome}')
