# escuta a placa ate "RESULTADO COMPLETO", ou por 4 min
import os, time, serial
s = serial.Serial(); s.port = os.environ.get('ESP_PORT', '/dev/ttyUSB0'); s.baudrate = 115200; s.timeout = 0.3
s.dtr = False; s.rts = False; s.open()
t = time.time(); L = []
while time.time() - t < 240:
    r = s.readline().decode('utf-8', 'replace').strip()
    if any(k in r for k in ('CAL', 'ALVO', 'DADO', 'RESULTADO')): L.append(r)
    if 'RESULTADO' in r: break
print('\n'.join(L) or 'nada recebido em 4 min')
