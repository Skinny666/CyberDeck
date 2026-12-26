#pragma once

namespace redemon {
struct Host { uint8_t ip[4], mac[6]; };
struct Evento { uint8_t ip[4], mac[6]; uint32_t quando; };
struct Dados { Host hosts[24]; Evento eventos[16]; char saida[6144]; };
static Dados *d = nullptr;
static redeop::Operacao op;
static uint8_t n = 0, eventosN = 0, descartados = 0;
static uint8_t local[4], mascara[4], mac[6];
static uint16_t total = 0, indice = 0;
static uint32_t proximo = 0, espera = 0, ultimoDesenho = 0;
static bool base = true;
static esp_netif_t *netif = nullptr;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static bool salvarPend = false, semPendrive = false;
static size_t salvarOff = 0, salvarLen = 0;
static uint32_t salvarProx = 0;

static bool naSubrede(const uint8_t ip[4]) {
  for (uint8_t i = 0; i < 4; i++) if ((ip[i] & mascara[i]) != (local[i] & mascara[i])) return false;
  return true;
}
static void liberaDados() {
  Dados *velho;
  portENTER_CRITICAL(&mux);
  velho = d; d = nullptr; n = eventosN = descartados = 0;
  portEXIT_CRITICAL(&mux);
  free(velho);
}
static void addHost(const uint8_t ip[4], const uint8_t mac_[6]) {
  if (mac_[0] & 1) return;
  portENTER_CRITICAL(&mux);
  if (!d) { portEXIT_CRITICAL(&mux); return; }
  if (op.estado == redeop::RODANDO) {
    bool achou = false;
    for (uint8_t i = 0; i < n; i++) if (!memcmp(d->hosts[i].ip, ip, 4)) { memcpy(d->hosts[i].mac, mac_, 6); achou = true; break; }
    if (!achou && n < 24) {
      memcpy(d->hosts[n].ip, ip, 4); memcpy(d->hosts[n].mac, mac_, 6); n++;
      if (!base) {
        if (eventosN < 16) {
          memcpy(d->eventos[eventosN].ip, ip, 4); memcpy(d->eventos[eventosN].mac, mac_, 6);
          d->eventos[eventosN].quando = millis(); eventosN++;
        } else if (descartados < 255) descartados++;
      }
    }
  }
  portEXIT_CRITICAL(&mux);
}
static esp_err_t rx(void *buffer, uint16_t len, void *eb) {
  if (buffer && len >= 42 && op.estado == redeop::RODANDO) {
    const uint8_t *p = (const uint8_t *)buffer;
    if (remitm::rd16(p + 12) == 0x0806) {
      uint8_t mac_[6], ip[4];
      if (remitm::analisaArp(p, len, mac_, ip) && remitm::ipUnicast(ip) && memcmp(ip, local, 4) && naSubrede(ip)) addHost(ip, mac_);
    }
  }
  if (netif) return esp_netif_receive(netif, buffer, len, eb);
  esp_wifi_internal_free_rx_buffer(eb); return ESP_OK;
}
static void desregistra() {
  if (!netif) return;
  wifi_netif_driver_t drv = (wifi_netif_driver_t)esp_netif_get_io_driver(netif);
  if (drv) esp_wifi_register_if_rxcb(drv, esp_netif_receive, netif);
  else esp_wifi_internal_reg_rxcb(WIFI_IF_STA, nullptr);
  netif = nullptr;
}
static void flush() {
  if (!d || salvarPend) return;
  Evento copia[16]; uint8_t nc, nd, nh;
  portENTER_CRITICAL(&mux);
  nc = eventosN; nh = n; nd = descartados; if (nc) memcpy(copia, d->eventos, nc * sizeof(Evento));
  portEXIT_CRITICAL(&mux);
  size_t o = 0; d->saida[0] = 0;
  for (uint8_t i = 0; i < nc; i++) {
    Evento &e = copia[i];
    int w = snprintf(d->saida + o, sizeof d->saida - o,
      "{\"quando_ms\":%lu,\"ip\":\"%u.%u.%u.%u\",\"mac\":\"%02X:%02X:%02X:%02X:%02X:%02X\"}\n",
      (unsigned long)e.quando, e.ip[0], e.ip[1], e.ip[2], e.ip[3], e.mac[0], e.mac[1], e.mac[2], e.mac[3], e.mac[4], e.mac[5]);
    if (w <= 0 || o + (size_t)w >= sizeof d->saida) break; o += (size_t)w;
  }
  int w = snprintf(d->saida + o, sizeof d->saida - o, "{\"tipo\":\"resumo\",\"conhecidos\":%u,\"novos\":%u,\"descartados\":%u}\n", nh, nc, nd);
  if (w > 0 && o + (size_t)w < sizeof d->saida) o += (size_t)w;
  salvarOff = 0; salvarLen = o; salvarPend = o > 0; salvarProx = millis() + 80;
}
static void para() {
  desregistra(); if (op.ativa()) { op.para(); op.parou(); } flush();
  if (atual == REDE_MONITOR) redesenha(TUDO);
}
static void descarta() {
  para(); op.estado = redeop::PARADO; op.erro = nullptr;
  if (!salvarPend && d) liberaDados();
}
static void cuidaSalva() {
  if (!salvarPend || !d || (int32_t)(millis() - salvarProx) < 0) return;
  if (salvarOff >= salvarLen) {
    salvarPend = false;
    if (atual != REDE_MONITOR) liberaDados();
    if (atual == REDE_MONITOR) redesenha(TUDO);
    return;
  }
  const char *ini = d->saida + salvarOff, *fim = strchr(ini, '\n');
  size_t len = fim ? (size_t)(fim - ini + 1) : salvarLen - salvarOff;
  const char *e = penIniciaSessao();
  if (!e) {
    if (!usbPrepara()) e = "preparo";
    else if (!usbGarantePasta("/cyberdeck/recon")) e = "pasta";
    else if (!usbAnexa("/cyberdeck/recon/monitor.jsonl", ini, len)) e = "escrita";
  }
  e = penTerminaSessao(e);
  if (e) {
    eventoLog("Monitor: resultado nao salvo (%s)", e); semPendrive = true; op.semUsb(); salvarPend = false; salvarOff = salvarLen;
    if (atual != REDE_MONITOR) liberaDados();
    if (atual == REDE_MONITOR) redesenha(TUDO);
    return;
  }
  salvarOff += len; salvarProx = millis() + 30;
}
static bool inicia() {
  if (!op.inicia(wifiConectado())) { op.erro = redetexto::I[redetexto::I_SEM_WIFI]; return false; }
  if (salvarPend) { op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); return false; }
  if (!d) d = (Dados *)ps_malloc(sizeof(Dados));
  if (!d) { op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); eventoLog("Monitor: sem PSRAM"); return false; }
  memset(d, 0, sizeof(Dados)); n = eventosN = descartados = 0; salvarOff = salvarLen = 0; semPendrive = false;
  redeserv::descarta(); redehttp::descarta(); if (reconRodando()) reconEncerra(false);
  if (mitmEstado != MITM_PARADO) paraMitm();
  if (mitmEstado == MITM_RESTAURANDO) { op.falha(redetexto::I[redetexto::I_RESTAURANDO]); return false; }
  IPAddress a = WiFi.localIP(), m = WiFi.subnetMask();
  for (uint8_t i = 0; i < 4; i++) { local[i] = a[i]; mascara[i] = m[i]; }
  if (esp_wifi_get_mac(WIFI_IF_STA, mac) != ESP_OK) { op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); return false; }
  netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (!netif || esp_wifi_internal_reg_rxcb(WIFI_IF_STA, rx) != ESP_OK) { netif = nullptr; op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); return false; }
  uint32_t hosts = 0; uint8_t tmp[4];
  while (hosts < 254 && recon::ipPorIndice(local, mascara, hosts + 1, tmp)) hosts++;
  total = (uint16_t)hosts; indice = 0; espera = 0; base = true;
  if (!total) { desregistra(); op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); return false; }
  proximo = millis(); eventoLog("Monitor: iniciado (%u enderecos)", total); return true;
}
static void cuida() {
  if (!op.ativa()) return;
  if (!wifiConectado()) {
    desregistra(); op.falha(redetexto::I[redetexto::I_WIFI_CAIU]); flush();
    if (atual == REDE_MONITOR) redesenha(TUDO); return;
  }
  uint32_t agora = millis();
  if (indice < total) {
    if ((int32_t)(agora - proximo) >= 0) {
      uint8_t alvo[4]; uint32_t i = ++indice;
      if (recon::ipPorIndice(local, mascara, i, alvo) && memcmp(alvo, local, 4)) {
        static const uint8_t BC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; uint8_t f[42];
        if (remitm::montaArp(f, sizeof f, BC, mac, local, BC, alvo, true) == 42) esp_wifi_internal_tx(WIFI_IF_STA, f, 42);
      }
      proximo = agora + 20;
    }
  } else if (!espera) espera = agora + 350;
  else if ((int32_t)(agora - espera) >= 0) {
    if (base) { base = false; eventoLog("Monitor: base com %u aparelhos", n); }
    indice = 0; espera = 0; proximo = agora + 2500;
  }
  if (atual == REDE_MONITOR && agora - ultimoDesenho >= 500) { ultimoDesenho = agora; redesenha(CORPO); }
}
}

static void desenhaMonitorRede() {
  using namespace redemon;
  telaCabecalho(redetexto::T[redetexto::T_MONITOR], C_WIFI);
  if (op.estado == redeop::ERRO) {
    telaErro(op.erro ? op.erro : redetexto::I[redetexto::I_FALHA_BUSCA], wifiConectado() ? "tentar de novo" : "ver conexão", wifiConectado() ? B_MONITOR_INICIA : B_CONECTA); return;
  }
  if (!wifiConectado()) { telaErro(redetexto::I[redetexto::I_WIFI_CAIU], "ver conexão", B_CONECTA); return; }
  if (op.estado == redeop::PARADO && !d) {
    blocoExplicacao(redetexto::I[redetexto::I_MONITOR], redetexto::I[redetexto::I_MONITOR_TEMPO], redetexto::I[redetexto::I_MONITOR_BOOT]);
    acao({8, 198, 304, 38}, "iniciar monitor", B_MONITOR_INICIA, C_WIFI, !salvarPend); return;
  }
  centro(F_G, op.ativa() ? base ? "mapeando a rede" : "monitorando" : "parado", 160, 24, op.ativa() ? TEXTO : OK);
  char t[96]; snprintf(t, sizeof t, "%u conhecidos · %u novos", n, eventosN);
  if (semPendrive) centro(F_P, redetexto::I[redetexto::I_SEM_PENDRIVE], 160, 44, OLHO);
  else centro(F_P, t, 160, 44, MUDO);
  int pag = max(1, ((int)eventosN + 2) / 3); if (pagina >= pag) pagina = 0;
  if (!eventosN) centro(F_P, base && op.ativa() ? "registrando aparelhos atuais" : "aguardando aparelhos novos", 160, 96, MUDO);
  for (uint8_t k = 0; k < 3; k++) {
    uint8_t idx = pagina * 3 + k; if (idx >= eventosN || !d) break;
    Evento e; portENTER_CRITICAL(&mux); e = d->eventos[idx]; portEXIT_CRITICAL(&mux);
    char titulo[40], sub[72];
    snprintf(titulo, sizeof titulo, "entrou às %02lu:%02lu", (unsigned long)(e.quando / 3600000), (unsigned long)(e.quando / 60000 % 60));
    snprintf(sub, sizeof sub, "%u.%u.%u.%u · %02X:%02X:%02X:%02X:%02X:%02X",
      e.ip[0], e.ip[1], e.ip[2], e.ip[3], e.mac[0], e.mac[1], e.mac[2], e.mac[3], e.mac[4], e.mac[5]);
    linhaAchado(64 + k * 32, titulo, sub, "novo", OK);
  }
  bool mais = pag > 1;
  acao({8, 198, mais ? 196 : 304, 38}, op.ativa() ? "parar" : "novo monitor", B_MONITOR_INICIA, op.ativa() ? OLHO : C_WIFI, !salvarPend || op.ativa());
  if (mais) rodapePagina(pagina, pag, B_MAIS);
}
