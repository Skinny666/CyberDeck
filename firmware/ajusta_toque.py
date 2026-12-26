# le dados_toque.txt (teste 8) e grava src/toque_cal.h
import numpy as np
d = np.loadtxt('dados_toque.txt'); x, y = d[:, 0], d[:, 1]
# so IO3 e IO1 (ADC1): o IO14 e do ADC2, que o Wi-Fi ocupa
a, b = d[:, 4] / 3300, d[:, 7] / 3300
r = a * b / (1 - b); o = np.ones_like(a)
kx = np.linalg.lstsq(np.stack([o, r, a, a * a], 1), x, rcond=None)[0]
ky = np.linalg.lstsq(np.stack([o, a], 1), y, rcond=None)[0]
f = lambda k: ', '.join(f'{v:.3f}f' for v in k)
open('src/toque_cal.h', 'w').write('#pragma once\n// gerado por ajusta_toque.py; vale para esta tela\n'
  f'static const float CX[4] = {{{f(kx)}}};   // 1, r, f, f*f\nstatic const float CY[2] = {{{f(ky)}}};   // 1, f\n')
print(open('src/toque_cal.h').read())
