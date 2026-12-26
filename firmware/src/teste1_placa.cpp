// Teste 1: so a placa, sem a tela. Mostra chip, memoria e redes Wi-Fi.
#include <Arduino.h>
#include <WiFi.h>

static bool testaPsram() {
  const size_t n = 4 * 1024 * 1024;
  uint32_t *p = (uint32_t *)ps_malloc(n);
  if (!p) return false;
  bool ok = true;
  for (size_t i = 0; i < n / 4; i++) p[i] = i * 2654435761u;
  for (size_t i = 0; i < n / 4; i++) if (p[i] != i * 2654435761u) { ok = false; break; }
  free(p);
  return ok;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TESTE CYBERDECK 1 ===");
  Serial.printf("chip   %s rev %d, %d nucleos, %d MHz\n", ESP.getChipModel(),
                ESP.getChipRevision(), ESP.getChipCores(), ESP.getCpuFreqMHz());
  Serial.printf("flash  %u MB\n", ESP.getFlashChipSize() / 1048576);
  Serial.printf("psram  %u KB, gravacao/leitura %s\n", ESP.getPsramSize() / 1024,
                testaPsram() ? "OK" : "FALHOU");
  WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks();
  int melhor = -127;
  for (int i = 0; i < n; i++) melhor = max(melhor, (int)WiFi.RSSI(i));
  Serial.printf("wifi   %d redes, sinal mais forte %d dBm\n", n, melhor);
  WiFi.scanDelete();
  Serial.println("=== FIM ===");
}

void loop() {
  Serial.printf("vivo %lu s\n", millis() / 1000);
  delay(5000);
}
