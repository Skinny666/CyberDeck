# reinicia a placa e mostra o que ela escreve; para no "=== FIM"
import os, sys, time, serial
s = serial.Serial(); s.port = os.environ.get('ESP_PORT', '/dev/ttyUSB0'); s.baudrate = 115200; s.timeout = 0.3
s.dtr = False; s.rts = False; s.open()
s.rts = True; time.sleep(0.2); s.reset_input_buffer(); s.rts = False
t = time.time(); b = b''
while time.time() - t < 15 and b'=== FIM' not in b: b += s.read(4096)
print(b.decode('utf-8', 'replace')[-3000:])
