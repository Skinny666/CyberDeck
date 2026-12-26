// Teste do pendrive.h: lista a raiz e le um arquivo inteiro para medir. Nunca grava.
#include "pendrive.h"

static void particoes() {
  static uint8_t m[4096], v[4096];
  if (!pendrive::le(0, m, 1)) return;
  for (int i = 0; i < 4; i++) {
    const uint8_t *e = m + 446 + 16 * i; uint32_t ini, qtd; memcpy(&ini, e + 8, 4); memcpy(&qtd, e + 12, 4);
    if (!e[4] || !pendrive::le(ini, v, 1)) continue;
    char nome[9] = {0}; for (int k = 0; k < 8; k++) nome[k] = isprint(v[3 + k]) ? v[3 + k] : '.';
    Serial.printf("  particao %d: tipo %02X, %.2f GB, formato \"%s\"\n", i + 1, e[4], (double)qtd * pendrive::tamBloco / 1e9, nome);
  }
}

static void lista() {
  static const char *TIPO[] = {"?", "FAT12", "FAT16", "FAT32", "exFAT"};
  Serial.printf("pendrive: %s, %lu setores de %lu bytes (%.2f GB)\n", TIPO[pendrive::fs.fs_type],
                (unsigned long)pendrive::blocos, (unsigned long)pendrive::tamBloco,
                (double)pendrive::blocos * pendrive::tamBloco / 1e9);
  particoes();
  FF_DIR d; static FILINFO f; static char alvo[300]; FSIZE_t tamAlvo = 0; int n = 0;
  FRESULT r = f_opendir(&d, "1:/");
  while (r == FR_OK && (r = f_readdir(&d, &f)) == FR_OK && f.fname[0]) {
    if (++n <= 40) Serial.printf("  %s %10lu  %s\n", f.fattrib & AM_DIR ? "[pasta]" : "       ", (unsigned long)f.fsize, f.fname);
    if (!(f.fattrib & AM_DIR) && f.fsize > tamAlvo && f.fsize <= 2000000) { tamAlvo = f.fsize; snprintf(alvo, sizeof alvo, "1:/%s", f.fname); }
  }
  f_closedir(&d);
  Serial.printf("pendrive: %d itens na raiz (resultado %d)\n", n, r);
  if (!tamAlvo) return;
  static FIL a; static uint8_t b[4096]; UINT lidos; uint32_t total = 0, t = millis();
  if (f_open(&a, alvo, FA_READ) != FR_OK) { Serial.println("pendrive: nao abriu o arquivo"); return; }
  while ((r = f_read(&a, b, sizeof b, &lidos)) == FR_OK && lidos) {
    if (!total && b[0] == 'B' && b[1] == 'M') { uint32_t z; memcpy(&z, b + 2, 4); Serial.printf("pendrive: cabecalho BMP valido, declara %lu bytes\n", (unsigned long)z); }
    total += lidos;
  }
  t = millis() - t; f_close(&a);
  Serial.printf("pendrive: leu %lu de %lu bytes de \"%s\" em %lu ms (%lu KB/s) resultado %d\n", (unsigned long)total,
                (unsigned long)tamAlvo, alvo + 3, (unsigned long)t, (unsigned long)(total / max<uint32_t>(t, 1)), r);
}

static void listaEx() {
  using namespace exfat; static Arquivo pasta, it, alvo; int n = 0, k;
  Serial.printf("exFAT: clusters de %lu KB\n", (unsigned long)(pendrive::ex.tamSetor * pendrive::ex.setoresPorCluster / 1024));
  pasta = raiz(pendrive::ex); alvo = {};
  while ((k = proximo(pendrive::ex, pasta, it)) == 1) {
    if (++n <= 40) Serial.printf("  %s %12llu  %s\n", it.pasta ? "[pasta]" : "       ", it.tam, it.nome);
    if (!it.pasta && it.tam > alvo.tam) alvo = it;
  }
  Serial.printf("exFAT: %d itens na raiz (resultado %d)\n", n, k);
  if (!alvo.tam) return;
  static uint8_t b[4096]; uint32_t total = 0, t = millis();   // ate 2 MB do maior arquivo
  while (total < 2097152 && (k = le(pendrive::ex, alvo, b, sizeof b)) > 0) {
    if (total == 32768) Serial.printf("exFAT: assinatura de ISO: %s\n", memcmp(b + 1, "CD001", 5) ? "nao" : "sim");
    total += k;
  }
  t = millis() - t;
  Serial.printf("exFAT: leu %lu bytes de \"%s\" em %lu ms (%lu KB/s)\n", (unsigned long)total, alvo.nome, (unsigned long)t, (unsigned long)(total / max<uint32_t>(t, 1)));
}

void setup() {
  Serial.begin(115200); delay(300);
  Serial.println("\n=== TESTE PENDRIVE (so leitura) ===");
  for (int p : {6, 2}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // CS/RD: tela fora do barramento
  Serial.println(pendrive::inicia() ? "pendrive: aguardando" : "pendrive: USB nao iniciou");
}

void loop() {
  if (pendrive::saiu) { pendrive::fecha(); Serial.println("pendrive: removido"); }
  if (pendrive::novo && !pendrive::dev) {
    const char *erro = pendrive::abre();
    if (erro) Serial.printf("pendrive: %s\n", erro); else { if (pendrive::temFat) lista(); if (pendrive::temEx) listaEx(); }
    Serial.println("=== FIM ===");
  }
  delay(10);
}
