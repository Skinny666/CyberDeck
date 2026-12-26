#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "credencial_store.h"

namespace captura {
enum Tipo : uint8_t { RECON, SERVICOS, MONITOR, DNS, CREDENCIAL, WPS };
struct Resumo { char titulo[72], detalhe[144]; };

inline bool campo(const char *linha, const char *chave, char *out, size_t cap) {
  if (!linha || !chave || !out || !cap) return false;
  out[0] = 0; char nome[40]; snprintf(nome, sizeof nome, "\"%s\"", chave);
  const char *p = linha;
  while ((p = strstr(p, nome))) {
    if (p == linha || p[-1] == '{' || p[-1] == ',') {
      credstore::Cursor c{p, linha + strlen(linha)};
      if (credstore::literal(c, nome) && credstore::consome(c, ':')) {
        credstore::espacos(c);
        if (c.p < c.fim && *c.p == '"') return credstore::string(c, out, cap);
        if (c.p < c.fim && *c.p == '[') {
          c.p++; size_t o = 0;
          while (c.p < c.fim && o + 1 < cap && (isdigit((unsigned char)*c.p) || *c.p == ',' || *c.p == ' ')) out[o++] = *c.p++;
          if (c.p < c.fim && *c.p == ']') { out[o] = 0; return o > 0; }
          return false;
        }
        size_t o = 0;
        while (c.p < c.fim && o + 1 < cap && (isalnum((unsigned char)*c.p) || *c.p == '-' || *c.p == '_')) out[o++] = *c.p++;
        out[o] = 0; return o > 0;
      }
    }
    p++;
  }
  return false;
}
inline bool resumo(Tipo tipo, const char *linha, Resumo &r) {
  r = {}; char tipoLinha[24];
  if (campo(linha, "tipo", tipoLinha, sizeof tipoLinha) && !strcmp(tipoLinha, "resumo") && tipo != WPS) return false;
  if (tipo == SERVICOS && !strcmp(tipoLinha, "http") && strstr(linha, "\"metodo\"") && strstr(linha, "\"caminho\"")) {
    char metodo[10], caminho[24], status[8], server[32];
    if (!campo(linha, "metodo", metodo, sizeof metodo) || !campo(linha, "caminho", caminho, sizeof caminho)) return false;
    campo(linha, "status", status, sizeof status); campo(linha, "server", server, sizeof server);
    snprintf(r.titulo, sizeof r.titulo, "%s %s", metodo, caminho);
    snprintf(r.detalhe, sizeof r.detalhe, "%s%s%s", status, server[0] ? " · " : "", server);
    return true;
  }
  if (tipo == CREDENCIAL) {
    credstore::Registro c;
    if (!credstore::analisa(linha, strlen(linha), c)) return false;
    snprintf(r.titulo, sizeof r.titulo, "%s", c.site[0] ? c.site : c.ssid);
    snprintf(r.detalhe, sizeof r.detalhe, "%s%s · senha: %s", c.usuario[0] ? "usuário: " : "", c.usuario, c.senha);
    return true;
  }
  if (tipo == RECON) {
    char ip[16], portas[80], server[32], titulo[48];
    if (!campo(linha, "ip", ip, sizeof ip)) return false;
    snprintf(r.titulo, sizeof r.titulo, "%s", ip);
    bool temP = campo(linha, "portas", portas, sizeof portas), temS = campo(linha, "server", server, sizeof server);
    campo(linha, "titulo", titulo, sizeof titulo);
    if (temP) snprintf(r.detalhe, sizeof r.detalhe, "portas %s%s%s", portas, temS ? " · " : "", server);
    else if (temS || titulo[0]) snprintf(r.detalhe, sizeof r.detalhe, "%s%s%s", server, titulo[0] ? " · " : "", titulo);
    else snprintf(r.detalhe, sizeof r.detalhe, "mDNS ou sem portas abertas");
    return true;
  }
  if (tipo == SERVICOS) {
    char nome[72], ip[16], porta[8], det[96], extra[64];
    bool temNome = campo(linha, "nome", nome, sizeof nome), temIp = campo(linha, "ip", ip, sizeof ip);
    if (!temNome && !temIp) return false;
    if (!temNome) snprintf(nome, sizeof nome, "serviço");
    campo(linha, "porta", porta, sizeof porta);
    campo(linha, "detalhe", det, sizeof det); campo(linha, "extra", extra, sizeof extra);
    snprintf(r.titulo, sizeof r.titulo, "%s", nome);
    snprintf(r.detalhe, sizeof r.detalhe, "%s%s%s%s%s%s", ip, porta[0] ? ":" : "", porta,
             det[0] ? " · " : "", det, extra[0] && !det[0] ? extra : "");
    return true;
  }
  if (tipo == MONITOR) {
    char ip[16], mac[24], ms[16];
    if (!campo(linha, "ip", ip, sizeof ip)) return false;
    campo(linha, "mac", mac, sizeof mac); campo(linha, "quando_ms", ms, sizeof ms);
    unsigned long tempo = ms[0] ? strtoul(ms, nullptr, 10) : 0;
    snprintf(r.titulo, sizeof r.titulo, "novo %s", ip);
    snprintf(r.detalhe, sizeof r.detalhe, "%s · %02lu:%02lu", mac, tempo / 3600000, tempo / 60000 % 60);
    return true;
  }
  if (tipo == DNS) {
    char alvo[16], tx[16], dns[16], http[16], logins[16];
    if (campo(linha, "alvo", alvo, sizeof alvo) && campo(linha, "tx", tx, sizeof tx)) {
      campo(linha, "dns", dns, sizeof dns); campo(linha, "http", http, sizeof http); campo(linha, "logins", logins, sizeof logins);
      snprintf(r.titulo, sizeof r.titulo, "Sessão MITM");
      snprintf(r.detalhe, sizeof r.detalhe, "%s · DNS %s · HTTP %s · logins %s", alvo, dns, http, logins);
      return true;
    }
    char dominio[72], falso[8];
    if (!campo(linha, "dominio", dominio, sizeof dominio)) return false;
    campo(linha, "falso", falso, sizeof falso);
    snprintf(r.titulo, sizeof r.titulo, "%s", dominio);
    snprintf(r.detalhe, sizeof r.detalhe, "%s", !strcmp(falso, "true") ? "resposta DNS falsa" : "consulta DNS vista");
    return true;
  }
  char msg[8], bssid[24], tipoWps[12], pmkid[8];
  if (!campo(linha, "msg", msg, sizeof msg)) return false;
  campo(linha, "bssid", bssid, sizeof bssid); campo(linha, "tipo", tipoWps, sizeof tipoWps); campo(linha, "pmkid", pmkid, sizeof pmkid);
  snprintf(r.titulo, sizeof r.titulo, "%s M%s", !strcmp(tipoWps, "wps") ? "WPS" : "WPA", msg);
  snprintf(r.detalhe, sizeof r.detalhe, "%s%s", bssid, !strcmp(pmkid, "true") ? " · PMKID" : "");
  return true;
}
}
