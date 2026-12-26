#pragma once
#include <stdint.h>
#include <string.h>
#include <esp_wifi.h>
#include <esp_random.h>
#include <Preferences.h>
#include "wifi_mac_endereco.h"

namespace wifimac {
inline uint8_t atual[6] = {};

inline bool carrega() {
  if (valido(atual)) return true;
  Preferences pf; size_t n = 0;
  if (pf.begin("wifimac", true)) { n = pf.getBytes("mac", atual, sizeof atual); pf.end(); }
  if (n == sizeof atual && valido(atual)) return true;
  uint32_t a = esp_random(), b = esp_random();
  memcpy(atual, &a, 4); memcpy(atual + 4, &b, 2); atual[0] = (atual[0] & 0xFC) | 0x02;
  if (!pf.begin("wifimac", false)) { memset(atual, 0, sizeof atual); return false; }
  bool ok = pf.putBytes("mac", atual, sizeof atual) == sizeof atual; pf.end();
  if (!ok) memset(atual, 0, sizeof atual); return ok;
}
inline bool aplica(wifi_interface_t iface) {
  if (!carrega()) return false;
  uint8_t mac[6]; paraInterface(atual, iface == WIFI_IF_AP, mac);
  if (esp_wifi_set_mac(iface, mac) != ESP_OK) { memset(atual, 0, sizeof atual); return false; }
  return true;
}
}
