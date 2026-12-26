#pragma once
#include "rede_operacao.h"
#include "rede_servicos.h"

namespace redeserv {
enum Tipo : uint8_t { SSDP, MDNS, BANNERS, SNMP, MQTT };
enum Finalidade : uint8_t { ALVO_SERVICO, ALVO_HTTP };
struct Item {
  char tipo[16], nome[72], ip[16], detalhe[128], extra[96];
  uint16_t porta = 0; int codigo = -1;
};
struct Dados { Item itens[16]; char saida[7168]; };
static const uint16_t BANNER_PORTAS[] = {21, 22, 23, 25, 110, 143, 1883, 554, 8080};
static const uint8_t BANNER_N = 9;
static const char *COMUNIDADES[] = {"public", "private", "admin"};

static Dados *d = nullptr;
static uint8_t n = 0, tipo = SSDP, fase = 0, indice = 0, tentativa = 0;
static uint8_t mqttResp[4], mqttRespLen = 0;
static redeop::Operacao op;
static int sock = -1, udp = -1;
static uint32_t prazo = 0, proximo = 0, ultimoDesenho = 0;
static uint8_t alvo[4] = {}, alvoPronto = 0;
static uint8_t finalidade = ALVO_SERVICO;
static uint16_t alvoPorta = 0;
static Tela alvoVolta = REDE_SERVICOS;
static bool salvarPend = false, semPendrive = false;
static size_t salvarOff = 0, salvarLen = 0;
static uint32_t salvarProx = 0;
static uint8_t detalheSel = 0;

static bool telaExec(Tela t) { return t == REDE_SERVICOS_LISTA || t == REDE_SERVICOS_DET; }
static void fechaTcp() { if (sock >= 0) { close(sock); sock = -1; } }
static void fechaUdp() { if (udp >= 0) { close(udp); udp = -1; } }
static void fecha() { fechaTcp(); fechaUdp(); fase = 0; }
static void textoIpAlvo(char *out, size_t cap) { snprintf(out, cap, "%u.%u.%u.%u", alvo[0], alvo[1], alvo[2], alvo[3]); }
static void adiciona(const Item &it) {
  if (!d) return;
  for (uint8_t i = 0; i < n; i++) {
    Item &a = d->itens[i];
    if (!strcmp(a.tipo, it.tipo) && !strcmp(a.nome, it.nome) && !strcmp(a.ip, it.ip) && a.porta == it.porta) return;
  }
  if (n < 16) d->itens[n++] = it;
}
static void adicionaSimples(const char *tipo_, const char *nome, const char *ip, const char *detalhe, const char *extra, uint16_t porta, int codigo = -1) {
  Item it{};
  snprintf(it.tipo, sizeof it.tipo, "%s", tipo_); snprintf(it.nome, sizeof it.nome, "%s", nome);
  snprintf(it.ip, sizeof it.ip, "%s", ip); snprintf(it.detalhe, sizeof it.detalhe, "%s", detalhe);
  snprintf(it.extra, sizeof it.extra, "%s", extra); it.porta = porta; it.codigo = codigo; adiciona(it);
}
static void flush() {
  if (!d || salvarPend) return;
  size_t o = 0; d->saida[0] = 0;
  for (uint8_t i = 0; i < n; i++) {
    Item &a = d->itens[i]; char nome[144], det[260], extra[196];
    serv::jsonTexto(nome, sizeof nome, a.nome); serv::jsonTexto(det, sizeof det, a.detalhe); serv::jsonTexto(extra, sizeof extra, a.extra);
    int w = snprintf(d->saida + o, sizeof d->saida - o,
      "{\"tipo\":\"%s\",\"nome\":\"%s\",\"ip\":\"%s\",\"porta\":%u,\"detalhe\":\"%s\",\"extra\":\"%s\",\"codigo\":%d}\n",
      a.tipo, nome, a.ip, a.porta, det, extra, a.codigo);
    if (w <= 0 || o + (size_t)w >= sizeof d->saida) break; o += (size_t)w;
  }
  int w = snprintf(d->saida + o, sizeof d->saida - o, "{\"tipo\":\"resumo\",\"ferramenta\":%u,\"achados\":%u}\n", tipo, n);
  if (w > 0 && o + (size_t)w < sizeof d->saida) o += (size_t)w;
  salvarOff = 0; salvarLen = o; salvarPend = o > 0; salvarProx = millis() + 80;
}
static void termina() {
  fecha(); op.conclui(n); flush(); ultimoDesenho = 0;
}
static void para() {
  fecha(); if (op.ativa()) { op.para(); op.parou(); } flush(); ultimoDesenho = 0;
}
static void descarta() {
  para(); op.estado = redeop::PARADO; op.erro = nullptr;
  if (!salvarPend && d) { free(d); d = nullptr; n = 0; }
}
static void cuidaSalva() {
  if (!salvarPend || !d || (int32_t)(millis() - salvarProx) < 0) return;
  if (salvarOff >= salvarLen) {
    salvarPend = false;
    if (!telaExec(atual)) { free(d); d = nullptr; n = 0; }
    if (telaExec(atual)) redesenha(TUDO);
    return;
  }
  const char *ini = d->saida + salvarOff, *fim = strchr(ini, '\n');
  size_t len = fim ? (size_t)(fim - ini + 1) : salvarLen - salvarOff;
  const char *e = penIniciaSessao();
  if (!e) {
    if (!usbPrepara()) e = "preparo";
    else if (!usbGarantePasta("/cyberdeck/recon")) e = "pasta";
    else if (!usbAnexa("/cyberdeck/recon/servicos.jsonl", ini, len)) e = "escrita";
  }
  e = penTerminaSessao(e);
  if (e) {
    eventoLog("Servicos: resultado nao salvo (%s)", e); semPendrive = true; op.semUsb(); salvarPend = false; salvarOff = salvarLen;
    if (!telaExec(atual)) { free(d); d = nullptr; n = 0; }
    if (telaExec(atual)) redesenha(TUDO);
    return;
  }
  salvarOff += len; salvarProx = millis() + 30;
}
static bool udpNovo() {
  fechaUdp(); udp = socket(AF_INET, SOCK_DGRAM, 0); if (udp < 0) return false;
  sockaddr_in b{}; b.sin_family = AF_INET;
  if (bind(udp, (sockaddr *)&b, sizeof b) != 0) { fechaUdp(); return false; }
  int fl = fcntl(udp, F_GETFL, 0); fcntl(udp, F_SETFL, fl | O_NONBLOCK); return true;
}
static void destinoUdp(sockaddr_in &dst, uint32_t ip, uint16_t porta) {
  dst = {}; dst.sin_family = AF_INET; dst.sin_port = htons(porta); dst.sin_addr.s_addr = htonl(ip);
}
static void falha(const char *log) {
  eventoLog("Servicos: %s", log); fecha(); op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]);
}
static bool aloca() {
  if (salvarPend) return false;
  if (!d) d = (Dados *)ps_malloc(sizeof(Dados));
  if (!d) { falha("sem PSRAM"); return false; }
  memset(d, 0, sizeof(Dados)); n = 0; salvarOff = salvarLen = 0; semPendrive = false; return true;
}
static void snmpEnvia() {
  uint8_t comunidade = tentativa / 2; bool v2 = !(tentativa % 2); uint8_t pkt[96];
  size_t qn = serv::montaSnmpGet(pkt, sizeof pkt, COMUNIDADES[comunidade], (uint16_t)(0x5300 + tentativa), v2);
  sockaddr_in dst; destinoUdp(dst, ((uint32_t)alvo[0] << 24) | ((uint32_t)alvo[1] << 16) | ((uint32_t)alvo[2] << 8) | alvo[3], 161);
  if (!qn || sendto(udp, pkt, qn, 0, (sockaddr *)&dst, sizeof dst) < 0) { falha("falha SNMP"); return; }
  prazo = millis() + 800; fase = 5;
}
static bool inicia() {
  if (!op.inicia(wifiConectado())) { op.erro = redetexto::I[redetexto::I_SEM_WIFI]; return false; }
  if ((tipo == BANNERS || tipo == SNMP || tipo == MQTT) && !alvoPronto) { op.falha("Escolha um aparelho do reconhecimento."); return false; }
  if (!aloca()) { op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); return false; }
  redehttp::descarta(); redemon::descarta();
  if (reconRodando()) reconEncerra(false);
  if (mitmEstado != MITM_PARADO) paraMitm();
  if (mitmEstado == MITM_RESTAURANDO) { op.falha(redetexto::I[redetexto::I_RESTAURANDO]); return false; }
  indice = tentativa = 0; mqttRespLen = 0; prazo = proximo = 0;
  if (tipo == SSDP) {
    if (!udpNovo()) { falha("sem socket UDP"); return false; }
    char q[256]; size_t qn = serv::sondaSsdp(q, sizeof q); sockaddr_in dst; destinoUdp(dst, 0xEFFFFFFA, 1900);
    if (sendto(udp, q, qn, 0, (sockaddr *)&dst, sizeof dst) < 0) { falha("falha SSDP"); return false; }
    prazo = millis() + 3000; fase = 1;
  } else if (tipo == MDNS) {
    if (!udpNovo()) { falha("sem socket mDNS"); return false; }
    prazo = millis() + 3000; proximo = millis(); fase = 2;
  } else if (tipo == SNMP) {
    if (!udpNovo()) { falha("sem socket SNMP"); return false; }
    snmpEnvia();
  } else fase = 3;
  eventoLog("Servicos: ferramenta %u iniciada", tipo); return true;
}
static void proximoBanner() {
  fechaTcp(); if (++indice >= BANNER_N) { termina(); return; } fase = 3;
}
static void conectaTcp() {
  fechaTcp(); sock = socket(AF_INET, SOCK_STREAM, 0); if (sock < 0) { falha("sem socket TCP"); return; }
  int fl = fcntl(sock, F_GETFL, 0); fcntl(sock, F_SETFL, fl | O_NONBLOCK);
  sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(tipo == MQTT ? 1883 : BANNER_PORTAS[indice]); memcpy(&a.sin_addr.s_addr, alvo, 4);
  int r = connect(sock, (sockaddr *)&a, sizeof a);
  if (r < 0 && errno != EINPROGRESS) {
    if (tipo == BANNERS) { proximoBanner(); return; }
    fechaTcp(); op.conclui(n); flush(); return;
  }
  prazo = millis() + 800; fase = tipo == MQTT ? 6 : r == 0 ? 4 : 8;
}
static void cuidaTcp() {
  uint32_t agora = millis();
  if (fase == 8 || fase == 6) {
    fd_set wf; FD_ZERO(&wf); FD_SET(sock, &wf); timeval tv{0, 0};
    int r = select(sock + 1, nullptr, &wf, nullptr, &tv); int err = errno;
    if (r > 0) {
      socklen_t el = sizeof err; getsockopt(sock, SOL_SOCKET, SO_ERROR, &err, &el);
      if (!err) {
        if (tipo == MQTT) {
          uint8_t q[32]; size_t qn = serv::montaMqttConnect(q, sizeof q);
          if (send(sock, q, qn, 0) == (ssize_t)qn) { fase = 7; prazo = agora + 800; return; }
        } else { fase = 4; prazo = agora + 800; return; }
      }
      if (tipo == BANNERS) { proximoBanner(); return; }
      termina(); return;
    }
    if ((int32_t)(agora - prazo) >= 0) {
      if (tipo == BANNERS) proximoBanner();
      else { termina(); }
    }
    (void)err;
  } else if (fase == 4) {
    uint8_t buf[120]; ssize_t r = recv(sock, buf, sizeof buf, 0);
    if (r > 0) {
      char banner[160], ip[16]; textoIpAlvo(ip, sizeof ip);
      if (serv::banner(BANNER_PORTAS[indice], buf, (size_t)r, banner, sizeof banner))
        adicionaSimples("banner", serv::protocolo(BANNER_PORTAS[indice]), ip, banner, "", BANNER_PORTAS[indice]);
      proximoBanner(); return;
    }
    if (r == 0 || (int32_t)(agora - prazo) >= 0) proximoBanner();
  } else if (fase == 7) {
    uint8_t buf[4]; ssize_t r = recv(sock, buf, sizeof buf, 0);
    if (r > 0) {
      uint8_t copia = min((int)r, (int)(sizeof mqttResp - mqttRespLen));
      memcpy(mqttResp + mqttRespLen, buf, copia); mqttRespLen += copia;
      if (mqttRespLen < sizeof mqttResp) return;
      char ip[16], msg[64]; textoIpAlvo(ip, sizeof ip); uint8_t codigo;
      if (serv::analisaMqttConnack(mqttResp, mqttRespLen, codigo)) {
        if (!codigo) snprintf(msg, sizeof msg, "aceitou conexão anônima");
        else snprintf(msg, sizeof msg, "recusou conexão anônima (código %u)", codigo);
        adicionaSimples("MQTT", "conexão anônima", ip, msg, "", 1883, codigo);
      } else adicionaSimples("MQTT", "conexão anônima", ip, "resposta inválida", "", 1883);
      termina(); return;
    }
    if (r == 0 || (int32_t)(agora - prazo) >= 0) { termina(); }
  }
}
static void cuidaSnmp() {
  uint8_t buf[256]; sockaddr_in de; socklen_t dl = sizeof de;
  ssize_t r = recvfrom(udp, buf, sizeof buf, 0, (sockaddr *)&de, &dl);
  uint8_t comunidade = tentativa / 2; bool v2 = !(tentativa % 2), respondeu = false;
  if (r > 0 && !memcmp(&de.sin_addr.s_addr, alvo, 4)) {
    serv::SnmpResposta resp;
    if (serv::analisaSnmp(buf, (size_t)r, COMUNIDADES[comunidade], (uint16_t)(0x5300 + tentativa), resp)) {
      char ip[16], nome[32]; textoIpAlvo(ip, sizeof ip); snprintf(nome, sizeof nome, "%s (%s)", COMUNIDADES[comunidade], v2 ? "v2c" : "v1");
      adicionaSimples("SNMP", nome, ip, resp.erro ? "resposta com erro" : resp.descricao[0] ? resp.descricao : "sem descrição", "", 161, (int)resp.erro);
      respondeu = true;
    }
  }
  if (respondeu || (int32_t)(millis() - prazo) >= 0) {
    if (++tentativa >= 6) termina(); else snmpEnvia();
  }
}
static void cuida() {
  if (!op.ativa()) return;
  redeop::Estado antes = op.estado;
  if (!wifiConectado()) {
    fecha(); op.falha(redetexto::I[redetexto::I_WIFI_CAIU]);
    if (telaExec(atual)) redesenha(TUDO);
    return;
  }
  if (fase == 1) {
    for (uint8_t k = 0; k < 4; k++) {
      char buf[512]; sockaddr_in de; socklen_t dl = sizeof de; ssize_t r = recvfrom(udp, buf, sizeof buf, 0, (sockaddr *)&de, &dl);
      if (r <= 0) break;
      serv::Ssdp s; if (!serv::analisaSsdp(buf, (size_t)r, s)) continue;
      char ip[16]; unsigned char *a = (unsigned char *)&de.sin_addr.s_addr;
      snprintf(ip, sizeof ip, "%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
      adicionaSimples("SSDP", s.tipo[0] ? s.tipo : "anúncio", ip, s.servidor, s.local, 1900);
    }
    if ((int32_t)(millis() - prazo) >= 0) termina();
  } else if (fase == 2) {
    uint32_t agora = millis();
    if (indice < RECON_MDNS_N && (int32_t)(agora - proximo) >= 0) {
      uint8_t q[160]; size_t qn = recon::consultaMdns(q, sizeof q, (uint16_t)(0x5344 + indice), RECON_MDNS_SERV[indice]);
      sockaddr_in dst; destinoUdp(dst, 0xE00000FB, 5353);
      if (qn) sendto(udp, q, qn, 0, (sockaddr *)&dst, sizeof dst);
      indice++; proximo = agora + 20;
    }
    for (uint8_t k = 0; k < 4; k++) {
      uint8_t buf[512]; sockaddr_in de; socklen_t dl = sizeof de; ssize_t r = recvfrom(udp, buf, sizeof buf, 0, (sockaddr *)&de, &dl);
      if (r <= 0) break;
      recon::MdnsInfo inf; if (!recon::analisaMdns(buf, (size_t)r, inf)) continue;
      const unsigned char *a = (const unsigned char *)&de.sin_addr.s_addr; char ip[16];
      if (!inf.ip[0]) snprintf(inf.ip, sizeof inf.ip, "%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
      adicionaSimples("mDNS", inf.nome[0] ? inf.nome : inf.ip, inf.ip, inf.servico, "", inf.porta);
    }
    if ((int32_t)(agora - prazo) >= 0) termina();
  } else if (fase == 3 && tipo == BANNERS) conectaTcp();
  else if (fase == 3 && tipo == MQTT) conectaTcp();
  else if (fase == 5) cuidaSnmp();
  else cuidaTcp();
  if (telaExec(atual) && ((op.ativa() && millis() - ultimoDesenho >= 300) || antes != op.estado)) { ultimoDesenho = millis(); redesenha(CORPO); }
}

static bool alvoPorOrdem(int ordem, int &hostIdx, uint8_t ip[4], uint16_t &porta) {
  if (!reconD) return false;
  for (uint8_t i = 0; i < reconN; i++) {
    ReconHost h; if (!reconCopiaHost(i, h)) continue;
    if (finalidade == ALVO_SERVICO) {
      if (ordem-- == 0) { hostIdx = i; memcpy(ip, h.ip, 4); porta = 0; return true; }
    } else {
      for (uint8_t k = 0; k < recon::PORTA_N; k++) if ((h.portas & (1u << k)) && recon::portaHttp(recon::porta(k))) {
        if (ordem-- == 0) { hostIdx = i; memcpy(ip, h.ip, 4); porta = recon::porta(k); return true; }
      }
    }
  }
  return false;
}
static int alvoTotal() {
  int total = 0; uint8_t ip[4]; uint16_t p; int h;
  while (alvoPorOrdem(total, h, ip, p)) total++;
  return total;
}
static const char *titulo() {
  static const uint8_t T[] = {redetexto::T_SSDP, redetexto::T_MDNS, redetexto::T_BANNERS, redetexto::T_SNMP, redetexto::T_MQTT};
  return redetexto::T[T[tipo]];
}
static void explicacao() {
  if (tipo == SSDP) blocoExplicacao(redetexto::I[redetexto::I_SSDP], redetexto::I[redetexto::I_SSDP_TEMPO]);
  else if (tipo == MDNS) blocoExplicacao(redetexto::I[redetexto::I_MDNS], redetexto::I[redetexto::I_WIFI_PRECISA]);
  else if (tipo == BANNERS) blocoExplicacao(redetexto::I[redetexto::I_BANNERS], redetexto::I[redetexto::I_BANNERS_TEMPO]);
  else if (tipo == SNMP) blocoExplicacao(redetexto::I[redetexto::I_SNMP], redetexto::I[redetexto::I_SNMP_ALVO]);
  else blocoExplicacao(redetexto::I[redetexto::I_MQTT], redetexto::I[redetexto::I_MQTT_RISCO]);
}
}

static void desenhaServicos() {
  telaCabecalho(redetexto::T[redetexto::T_SERVICOS], C_WIFI);
  if (!wifiConectado()) { telaErro(redetexto::I[redetexto::I_WIFI_CAIU], "ver conexão", B_CONECTA); return; }
  acao({8, 24, 304, 32}, "Anúncios (SSDP/UPnP)", B_SERVICOS_SSDP, C_WIFI);
  acao({8, 60, 304, 32}, "Banners de serviços", B_SERVICOS_BANNERS, C_WIFI);
  acao({8, 96, 304, 32}, "SNMP padrão", B_SERVICOS_SNMP, C_WIFI);
  acao({8, 132, 304, 32}, "MQTT anônimo", B_SERVICOS_MQTT, C_WIFI);
  acao({8, 168, 304, 32}, "mDNS", B_SERVICOS_MDNS, C_WIFI);
}
static void desenhaAlvo() {
  using namespace redeserv;
  telaCabecalho(redetexto::T[redetexto::T_ALVO], C_WIFI);
  if (!wifiConectado()) { telaErro(redetexto::I[redetexto::I_WIFI_CAIU], "ver conexão", B_CONECTA); return; }
  int total = alvoTotal();
  if (!total) { telaVazia("Execute o Reconhecimento para encontrar aparelhos e portas HTTP.", "abrir reconhecimento", B_RECON_ABRE); return; }
  int pag = max(1, (total + 2) / 3); if (pagina >= pag) pagina = 0;
  for (int k = 0; k < 3; k++) {
    int host; uint8_t ip[4]; uint16_t porta;
    if (!alvoPorOrdem(pagina * 3 + k, host, ip, porta)) break;
    char titulo[28]; snprintf(titulo, sizeof titulo, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    if (finalidade == ALVO_HTTP) { size_t z = strlen(titulo); snprintf(titulo + z, sizeof titulo - z, ":%u", porta); }
    ReconHost h; reconCopiaHost((uint8_t)host, h); char sub[96]; snprintf(sub, sizeof sub, "%s%s%s", h.servidor, h.servidor[0] && h.titulo[0] ? " · " : "", h.titulo);
    int y = 30 + k * 42; linhaAchado(y, titulo, sub, nullptr, MUDO);
    botoes.push_back({{8, y - 3, 304, 38}, B_ALVO_ITEM + k});
  }
  if (pag > 1) rodapePagina(pagina, pag, B_MAIS);
}
static void desenhaServicosLista() {
  using namespace redeserv;
  telaCabecalho(titulo(), C_WIFI);
  if (op.estado == redeop::ERRO) {
    telaErro(op.erro ? op.erro : redetexto::I[redetexto::I_FALHA_BUSCA], wifiConectado() ? "tentar de novo" : "ver conexão", wifiConectado() ? B_SERVICOS_INICIA : B_CONECTA); return;
  }
  if (!wifiConectado()) { telaErro(redetexto::I[redetexto::I_WIFI_CAIU], "ver conexão", B_CONECTA); return; }
  if ((tipo == BANNERS || tipo == SNMP || tipo == MQTT) && !alvoPronto) {
    if (!alvoTotal()) telaVazia("Execute o Reconhecimento para encontrar aparelhos.", "abrir reconhecimento", B_RECON_ABRE);
    else telaVazia("Escolha um aparelho encontrado pelo Reconhecimento.", "escolher aparelho", B_SERVICOS_BANNERS + tipo - BANNERS);
    return;
  }
  if (op.estado == redeop::PARADO && !n) {
    explicacao();
    if (alvoPronto) { char ip[16]; textoIpAlvo(ip, sizeof ip); centro(F_G, ip, 160, 92, TEXTO); }
    const char *acaoTexto = tipo == SNMP ? "testar SNMP" : tipo == MQTT ? "testar MQTT" : tipo == BANNERS ? "procurar banners" : "procurar serviços";
    acao({8, 198, 304, 38}, acaoTexto, B_SERVICOS_INICIA, C_WIFI, !salvarPend); return;
  }
  const char *estado = op.estado == redeop::RODANDO ? "buscando" : op.estado == redeop::PARANDO ? "parando…" :
    op.estado == redeop::CONCLUIDO ? "concluído" : op.estado == redeop::VAZIO ? "nenhum achado" : "parado";
  centro(F_G, estado, 160, 24, op.ativa() ? TEXTO : OK);
  char t[96];
  if (op.ativa() && tipo == BANNERS) snprintf(t, sizeof t, "porta %u de %u", (unsigned)min((int)indice + 1, (int)BANNER_N), BANNER_N);
  else if (op.ativa() && tipo == SNMP) snprintf(t, sizeof t, "consulta %u de 6", (unsigned)min((int)tentativa + 1, 6));
  else snprintf(t, sizeof t, "%u achados", n);
  if (semPendrive) centro(F_P, redetexto::I[redetexto::I_SEM_PENDRIVE], 160, 44, OLHO);
  else centro(F_P, t, 160, 44, MUDO);
  int pag = max(1, ((int)n + 2) / 3); if (pagina >= pag) pagina = 0;
  if (!n) centro(F_P, op.ativa() ? "aguardando respostas" : redetexto::I[redetexto::I_VAZIO_DICA], 160, 96, MUDO);
  for (uint8_t k = 0; k < 3; k++) {
    uint8_t idx = pagina * 3 + k; if (idx >= n || !d) break; Item &a = d->itens[idx];
    int y = 64 + k * 32; linhaAchado(y, a.nome, a.detalhe, a.ip, MUDO);
    botoes.push_back({{8, y - 3, 304, 32}, B_SERVICO_ITEM + k});
  }
  bool mais = pag > 1;
  acao({8, 198, mais ? 196 : 304, 38}, op.ativa() ? "parar" : (op.estado == redeop::CONCLUIDO || op.estado == redeop::VAZIO || n) ? "nova busca" : "iniciar busca",
       B_SERVICOS_INICIA, op.ativa() ? OLHO : C_WIFI, !salvarPend || op.ativa());
  if (mais) rodapePagina(pagina, pag, B_MAIS);
}
static void desenhaServicoDetalhe() {
  using namespace redeserv;
  telaCabecalho(redetexto::T[redetexto::T_DETALHE], C_WIFI);
  if (!d || detalheSel >= n) { telaVazia("O resultado não está mais disponível.", "voltar", B_VOLTA); return; }
  Item &a = d->itens[detalheSel]; char valor[160]; const char *rotulo; const char *texto;
  if (!pagina) { rotulo = "tipo"; texto = a.tipo; }
  else if (pagina == 1) { rotulo = "nome"; texto = a.nome; }
  else if (pagina == 2) { snprintf(valor, sizeof valor, "%s porta %u", a.ip, a.porta); rotulo = "endereço"; texto = valor; }
  else if (pagina == 3) { rotulo = "detalhe"; texto = a.detalhe[0] ? a.detalhe : "sem detalhe"; }
  else { rotulo = "extra"; texto = a.extra[0] ? a.extra : "sem informação extra"; }
  escreve(F_P, rotulo, 12, 26, MUDO); textoQuebradoPalavras(F_G, texto, 12, 48, 296, 4, 18, TEXTO);
  rodapePagina(pagina, 5, B_MAIS);
}
