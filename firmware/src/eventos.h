#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "credencial_store.h"

namespace eventos {

enum { MAX = 24, TEXTO = 128 };
struct Item { uint32_t seq, ms; char texto[TEXTO]; };
struct Buffer { Item itens[MAX]; uint8_t inicio = 0, qtd = 0; uint32_t ultimo = 0; };

static inline void adiciona(Buffer &b, uint32_t ms, const char *texto) {
  if (!texto || !*texto) return;
  uint8_t i;
  if (b.qtd < MAX) { i = (b.inicio + b.qtd) % MAX; b.qtd++; }
  else { i = b.inicio; b.inicio = (b.inicio + 1) % MAX; }
  Item &e = b.itens[i]; e.seq = ++b.ultimo; e.ms = ms;
  snprintf(e.texto, sizeof e.texto, "%s", texto);
}

static inline const Item *recente(const Buffer &b, uint8_t ordem) {
  if (ordem >= b.qtd) return nullptr;
  return &b.itens[(b.inicio + b.qtd - 1 - ordem + MAX) % MAX];
}

enum Filtro : uint8_t { TODOS, REDE, MITM, WIFI, BLE, NFC, IR, USB, ERROS };
static inline bool contemCi(const char *s, const char *trecho) {
  if (!s || !trecho || !*trecho) return false;
  size_t n = strlen(trecho);
  for (; *s; s++) {
    size_t i = 0; while (i < n && s[i] && ((s[i] >= 'A' && s[i] <= 'Z') ? s[i] + 32 : s[i]) == ((trecho[i] >= 'A' && trecho[i] <= 'Z') ? trecho[i] + 32 : trecho[i])) i++;
    if (i == n) return true;
  }
  return false;
}
static inline bool erro(const char *s) {
  return contemCi(s, "falh") || contemCi(s, "erro") || contemCi(s, "trav") || contemCi(s, "nao respondeu") || contemCi(s, "sem resposta") || contemCi(s, "descart");
}
static inline Filtro categoria(const char *s) {
  if (!s) return TODOS;
  if (contemCi(s, "MITM")) return MITM;
  if (contemCi(s, "ble ") || contemCi(s, "ble:")) return BLE;
  if (contemCi(s, "nfc")) return NFC;
  if (contemCi(s, "ir ") || contemCi(s, "ir:")) return IR;
  if (contemCi(s, "Recon:") || contemCi(s, "Servicos:") || contemCi(s, "Monitor:")) return REDE;
  if (contemCi(s, "pendrive") || contemCi(s, "milhao") || contemCi(s, "credencial") || contemCi(s, "USB")) return USB;
  if (contemCi(s, "Captura:") || contemCi(s, "Dicionario:") || contemCi(s, "scan:") || contemCi(s, "wifi") || contemCi(s, "OTA:") || contemCi(s, "portal") || contemCi(s, "deauth") || contemCi(s, "evil ap")) return WIFI;
  return TODOS;
}
static inline bool aceita(Filtro f, const char *s) { return f == TODOS || (f == ERROS ? erro(s) : categoria(s) == f); }
static inline const char *nomeFiltro(Filtro f) {
  static const char *N[] = {"todos", "rede", "MITM", "Wi-Fi", "BLE", "NFC", "IR", "USB", "erros"};
  return f <= ERROS ? N[f] : N[0];
}

static inline size_t json(const Buffer &b, char *destino, size_t cap, uint32_t depois, uint32_t limite = MAX) {
  credstore::Saida o{destino, 0, cap, true};
  credstore::texto(o, "{\"eventos\":["); bool primeiro = true; uint32_t incluidos = 0;
  for (uint8_t k = 0; k < b.qtd && incluidos < limite; k++) {
    const Item &e = b.itens[(b.inicio + k) % MAX];
    if (e.seq <= depois) continue;
    char numero[96];
    snprintf(numero, sizeof numero, "%s{\"seq\":%lu,\"ms\":%lu,\"texto\":", primeiro ? "" : ",", (unsigned long)e.seq, (unsigned long)e.ms);
    credstore::texto(o, numero); credstore::stringJson(o, e.texto); credstore::caractere(o, '}'); primeiro = false; incluidos++;
  }
  bool perdidos = depois && depois < UINT32_MAX && b.qtd && b.itens[b.inicio].seq > depois + 1;
  char fim[80]; snprintf(fim, sizeof fim, "],\"ultimo\":%lu,\"perdidos\":%s}", (unsigned long)b.ultimo, perdidos ? "true" : "false");
  credstore::texto(o, fim);
  if (!o.ok) { if (cap) destino[0] = 0; return 0; }
  destino[o.n] = 0; return o.n;
}

}
