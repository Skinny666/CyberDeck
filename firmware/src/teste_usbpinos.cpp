// Teste eletrico dos fios de dados do USB-A (D- branco IO19, D+ verde IO20).
// Nao inicia USB nem le o dispositivo: so mede o nivel dos dois pinos.
// Um dispositivo ligado puxa uma linha para 3,3 V com 1,5k: pendrive puxa D+ (IO20);
// mouse de baixa velocidade puxa D- (IO19). Os pulldowns internos (~45k) seguram o resto em 0.
#include <Arduino.h>
#include "soc/usb_serial_jtag_struct.h"

static const int DM = 19, DP = 20;

// Forca um pino nos dois niveis e ve se o outro acompanha: so acontece com curto.
static bool segue(int forca, int le) {
  pinMode(le, INPUT_PULLDOWN); pinMode(forca, OUTPUT);
  digitalWrite(forca, HIGH); delayMicroseconds(200); bool a = digitalRead(le);
  digitalWrite(forca, LOW);  delayMicroseconds(200); bool b = digitalRead(le);
  pinMode(forca, INPUT_PULLDOWN);
  return a && !b;
}

void setup() {
  Serial.begin(115200);
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;   // solta IO19/IO20 do USB
  // A tela divide IO19/IO20 (D4/D5). CS e RD altos mantem ela fora do barramento.
  for (int p : {6, 2}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  delay(300);
  Serial.println("\n=== TESTE ELETRICO USB (IO19/IO20) ===");
}

void loop() {
  bool curto = segue(DM, DP) && segue(DP, DM);
  pinMode(DM, INPUT_PULLDOWN); pinMode(DP, INPUT_PULLDOWN); delay(5);
  bool m = digitalRead(DM), p = digitalRead(DP);
  int vm = analogReadMilliVolts(DM), vp = analogReadMilliVolts(DP);
  const char *d = curto ? "CURTO entre IO19 e IO20"
                : m && p ? "os dois altos"
                : p ? "D+ (IO20) alto"
                : m ? "D- (IO19) alto"
                : "nenhum alto";
  Serial.printf("pinos: IO19=%d (%d mV)  IO20=%d (%d mV)  %s\n", m, vm, p, vp, d);
  delay(500);
}
