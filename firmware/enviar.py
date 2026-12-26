# envia o firmware para a placa ligada, sem o modo de gravacao
import hashlib, os, sys, time, serial
d = open(sys.argv[1], 'rb').read()
s = serial.Serial(); s.port = os.environ.get('ESP_PORT', '/dev/ttyUSB0'); s.baudrate = 115200; s.timeout = 4
s.dtr = False; s.rts = False; s.open()
time.sleep(3); s.reset_input_buffer()      # abrir a porta pode reiniciar a placa: espera ela subir
s.write(f'\nATUALIZA {len(d)} {hashlib.md5(d).hexdigest()}\n'.encode())
t = time.time(); r = b''
while b'PRONTO' not in r and time.time() - t < 10: r = s.readline()   # pula outras mensagens
if b'PRONTO' not in r: sys.exit(f'a placa nao respondeu: {r!r}')
time.sleep(0.05); s.baudrate = 460800; time.sleep(0.1)
for i in range(0, len(d), 4096):
    s.write(d[i:i + 4096])
    if s.read(1) != b'K': sys.exit(f'falha no byte {i}: a versao anterior continua valendo')
r = s.readline().decode('utf-8', 'replace').strip()
print(r, len(d), 'bytes'); sys.exit(r != 'GRAVADO')
