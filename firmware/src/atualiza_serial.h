#pragma once
// A tela segura o IO46 em nivel alto e impede o modo de gravacao da ROM.
// (Forcar esse modo por software trava a ROM deste chip: testado.)
// Saida: o proprio firmware recebe a versao nova pela serial, grava na outra
// particao, confere o MD5 e so entao troca. Protocolo em enviar.py.
//   setup(): iniciaSerial();     loop(): ouveAtualizacao();
#include <Arduino.h>
#include <Update.h>

inline void iniciaSerial() { Serial.setRxBufferSize(8192); Serial.begin(115200); }

inline void recebeFirmware(size_t total, const char *md5) {
  const size_t cap = 4096; uint8_t *buf = (uint8_t *)ps_malloc(cap);
  if (!buf) { Serial.println("ERRO memoria"); return; }
  if (!Update.begin(total) || !Update.setMD5(md5)) { Serial.println("ERRO inicio"); Update.abort(); free(buf); return; }
  Serial.println("PRONTO"); Serial.flush();
  Serial.updateBaudRate(460800);
  size_t feito = 0; bool ok = true;
  Serial.setTimeout(3000);
  while (feito < total) {
    size_t n = min(cap, total - feito);
    if (Serial.readBytes(buf, n) != n || Update.write(buf, n) != n) { ok = false; break; }
    feito += n;
    Serial.write('K');
  }
  ok = ok && Update.end();
  if (!ok) Update.abort();
  Serial.println(ok ? "GRAVADO" : "ERRO gravacao"); Serial.flush();
  free(buf); delay(100);
  ESP.restart();               // com erro, volta a versao anterior
}

inline void (*antesDeAtualizar)() = nullptr;             // chamado antes de receber a versao nova (desliga perifericos)
inline void (*outroComando)(const char *) = nullptr;     // demais linhas vao para ca

inline void ouveAtualizacao() {
  static String l;
  static bool estourou = false;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n') { if (l.length() < 80) l += c; else estourou = true; continue; }
    if (!estourou) {
      unsigned total; char md5[33];
      if (sscanf(l.c_str(), "ATUALIZA %u %32s", &total, md5) == 2) { if (antesDeAtualizar) antesDeAtualizar(); recebeFirmware(total, md5); }
      else if (outroComando && l.length()) outroComando(l.c_str());
    }
    l = ""; estourou = false;
  }
}
