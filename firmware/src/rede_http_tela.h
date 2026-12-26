#pragma once

namespace redehttp {
struct Item {
  char metodo[8] = "", caminho[16] = "";
  recon::HttpInfo info; uint32_t tamanho = 0; bool limitado = false, timeout = false;
};
struct Dados { Item itens[10]; char saida[6144]; };
static const char *CAMINHOS[] = {"/", "/admin", "/login", "/status", "/config", "/api", "/setup", "/debug"};
static Dados *d = nullptr;
static redeop::Operacao op;
static uint8_t n = 0, respostas = 0, indice = 0, fase = 0;
static int sock = -1;
static uint32_t prazo = 0, proximo = 0, ultimoDesenho = 0, recebidos = 0, corpo = 0;
static size_t cabecalho = 0;
static bool salvarPend = false, semPendrive = false, https443 = false;
static size_t salvarOff = 0, salvarLen = 0;
static uint32_t salvarProx = 0;

static void fecha() { if (sock >= 0) { close(sock); sock = -1; } fase = 0; }
static const char *metodo(uint8_t i) { return i == 0 ? "OPTIONS" : i == 1 ? "HEAD" : "GET"; }
static const char *caminho(uint8_t i) { return i < 2 ? "/" : CAMINHOS[i - 2]; }
static void flush() {
  if (!d || salvarPend) return;
  size_t o = 0; d->saida[0] = 0;
  for (uint8_t i = 0; i < n; i++) {
    Item &a = d->itens[i]; char srv[48], tit[88], allow[128], loc[192];
    serv::jsonTexto(srv, sizeof srv, a.info.server); serv::jsonTexto(tit, sizeof tit, a.info.titulo);
    serv::jsonTexto(allow, sizeof allow, a.info.allow); serv::jsonTexto(loc, sizeof loc, a.info.location);
    int w = snprintf(d->saida + o, sizeof d->saida - o,
      "{\"tipo\":\"http\",\"metodo\":\"%s\",\"caminho\":\"%s\",\"status\":%u,\"server\":\"%s\",\"titulo\":\"%s\",\"allow\":\"%s\",\"location\":\"%s\",\"tamanho\":%lu,\"limitado\":%s,\"timeout\":%s}\n",
      a.metodo, a.caminho, a.info.status, srv, tit, allow, loc, (unsigned long)a.tamanho,
      a.limitado ? "true" : "false", a.timeout ? "true" : "false");
    if (w <= 0 || o + (size_t)w >= sizeof d->saida) break; o += (size_t)w;
  }
  int w = snprintf(d->saida + o, sizeof d->saida - o, "{\"tipo\":\"resumo\",\"ferramenta\":\"http\",\"testes\":%u,\"respostas\":%u}\n", n, respostas);
  if (w > 0 && o + (size_t)w < sizeof d->saida) o += (size_t)w;
  salvarOff = 0; salvarLen = o; salvarPend = o > 0; salvarProx = millis() + 80;
}
static void termina() {
  fecha(); op.conclui(respostas); flush();
  if (atual == REDE_HTTP) redesenha(TUDO);
}
static void para() {
  fecha(); if (op.ativa()) { op.para(); op.parou(); } flush();
  if (atual == REDE_HTTP) redesenha(TUDO);
}
static void descarta() {
  para(); op.estado = redeop::PARADO; op.erro = nullptr;
  if (!salvarPend && d) { free(d); d = nullptr; n = respostas = 0; }
}
static void cuidaSalva() {
  if (!salvarPend || !d || (int32_t)(millis() - salvarProx) < 0) return;
  if (salvarOff >= salvarLen) {
    salvarPend = false;
    if (atual != REDE_HTTP) { free(d); d = nullptr; n = respostas = 0; }
    if (atual == REDE_HTTP) redesenha(TUDO);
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
    eventoLog("HTTP: resultado nao salvo (%s)", e); semPendrive = true; op.semUsb(); salvarPend = false; salvarOff = salvarLen;
    if (atual != REDE_HTTP) { free(d); d = nullptr; n = respostas = 0; }
    if (atual == REDE_HTTP) redesenha(TUDO);
    return;
  }
  salvarOff += len; salvarProx = millis() + 30;
}
static bool tem443() {
  if (!reconD) return false;
  for (uint8_t i = 0; i < reconN; i++) {
    ReconHost h; if (!reconCopiaHost(i, h) || memcmp(h.ip, redeserv::alvo, 4)) continue;
    for (uint8_t k = 0; k < recon::PORTA_N; k++) if ((h.portas & (1u << k)) && recon::porta(k) == 443) return true;
  }
  return false;
}
static bool inicia() {
  if (!op.inicia(wifiConectado())) { op.erro = redetexto::I[redetexto::I_SEM_WIFI]; return false; }
  if (!redeserv::alvoPronto || !redeserv::alvoPorta) { op.falha("Escolha um aparelho e uma porta HTTP."); return false; }
  if (salvarPend) { op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); return false; }
  if (!d) d = (Dados *)ps_malloc(sizeof(Dados));
  if (!d) { op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); eventoLog("HTTP: sem PSRAM"); return false; }
  memset(d, 0, sizeof(Dados)); n = respostas = indice = 0; salvarOff = salvarLen = 0; semPendrive = false;
  redeserv::descarta(); redemon::descarta(); if (reconRodando()) reconEncerra(false); if (mitmEstado != MITM_PARADO) paraMitm();
  if (mitmEstado == MITM_RESTAURANDO) { op.falha(redetexto::I[redetexto::I_RESTAURANDO]); return false; }
  https443 = tem443(); proximo = millis(); fase = 1;
  eventoLog("HTTP: superficie iniciada"); return true;
}
static void proxima() {
  fecha(); indice++; proximo = millis() + 150; fase = 1;
}
static void conecta() {
  if (indice >= 10) { termina(); return; }
  fecha(); sock = socket(AF_INET, SOCK_STREAM, 0); if (sock < 0) { op.falha(redetexto::I[redetexto::I_FALHA_BUSCA]); if (atual == REDE_HTTP) redesenha(TUDO); return; }
  int fl = fcntl(sock, F_GETFL, 0); fcntl(sock, F_SETFL, fl | O_NONBLOCK);
  sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(redeserv::alvoPorta); memcpy(&a.sin_addr.s_addr, redeserv::alvo, 4);
  int r = connect(sock, (sockaddr *)&a, sizeof a);
  if (r < 0 && errno != EINPROGRESS) { fecha(); Item &it = d->itens[n++];
    snprintf(it.metodo, sizeof it.metodo, "%s", metodo(indice)); snprintf(it.caminho, sizeof it.caminho, "%s", caminho(indice)); proxima(); return; }
  recebidos = corpo = cabecalho = 0; reconHttpRespLen = 0; prazo = millis() + 2000;
  if (r == 0) {
    char ip[32]; redeserv::textoIpAlvo(ip, sizeof ip);
    if (redeserv::alvoPorta != 80) { size_t z = strlen(ip); snprintf(ip + z, sizeof ip - z, ":%u", redeserv::alvoPorta); }
    size_t qn = recon::sondaHttpMetodo(reconHttpReq, sizeof reconHttpReq, metodo(indice), ip, caminho(indice));
    if (!qn || send(sock, reconHttpReq, qn, 0) != (ssize_t)qn) {
      fecha(); Item &it = d->itens[n++];
      snprintf(it.metodo, sizeof it.metodo, "%s", metodo(indice)); snprintf(it.caminho, sizeof it.caminho, "%s", caminho(indice)); proxima(); return;
    }
    fase = 3;
  } else fase = 2;
}
static void registra(bool timeout) {
  Item it{}; snprintf(it.metodo, sizeof it.metodo, "%s", metodo(indice)); snprintf(it.caminho, sizeof it.caminho, "%s", caminho(indice));
  if (reconHttpRespLen) {
    recon::analisaHttpInfo(reconHttpResp, reconHttpRespLen, it.info);
    if (it.info.status) respostas++;
  }
  it.tamanho = it.info.temTamanho ? it.info.tamanho : corpo; it.limitado = !it.info.temTamanho && corpo >= 2048; it.timeout = timeout;
  if (d && n < 10) d->itens[n++] = it;
  proxima();
}
static void cuida() {
  if (!op.ativa()) return;
  if (!wifiConectado()) { fecha(); op.falha(redetexto::I[redetexto::I_WIFI_CAIU]); if (atual == REDE_HTTP) redesenha(TUDO); return; }
  uint32_t agora = millis();
  if (fase == 1) { if ((int32_t)(agora - proximo) >= 0) conecta(); }
  else if (fase == 2) {
    fd_set wf; FD_ZERO(&wf); FD_SET(sock, &wf); timeval tv{0, 0};
    int r = select(sock + 1, nullptr, &wf, nullptr, &tv);
    if (r > 0) {
      int err = 0; socklen_t el = sizeof err; getsockopt(sock, SOL_SOCKET, SO_ERROR, &err, &el);
      if (!err) {
        char ip[32]; redeserv::textoIpAlvo(ip, sizeof ip);
        if (redeserv::alvoPorta != 80) { size_t z = strlen(ip); snprintf(ip + z, sizeof ip - z, ":%u", redeserv::alvoPorta); }
        size_t qn = recon::sondaHttpMetodo(reconHttpReq, sizeof reconHttpReq, metodo(indice), ip, caminho(indice));
        if (qn && send(sock, reconHttpReq, qn, 0) == (ssize_t)qn) { fase = 3; return; }
      }
      registra(false); return;
    }
    if ((int32_t)(agora - prazo) >= 0) registra(true);
  } else if (fase == 3) {
    char buf[256]; ssize_t r = recv(sock, buf, sizeof buf, 0);
    if (r > 0) {
      recebidos += (uint32_t)r;
      if (!cabecalho) {
        size_t cp = min((int)r, (int)(sizeof reconHttpResp - 1 - reconHttpRespLen));
        if (cp) { memcpy(reconHttpResp + reconHttpRespLen, buf, cp); reconHttpRespLen += cp; reconHttpResp[reconHttpRespLen] = 0; }
        char *fim = strstr(reconHttpResp, "\r\n\r\n");
        if (fim) { cabecalho = (size_t)(fim - reconHttpResp) + 4; corpo = recebidos - cabecalho; }
      } else corpo += (uint32_t)r;
      if (!cabecalho && recebidos >= sizeof reconHttpResp - 1) { registra(false); return; }
      if (cabecalho) {
        recon::HttpInfo info; recon::analisaHttpInfo(reconHttpResp, reconHttpRespLen, info);
        bool get = indice >= 2, tituloPronto = indice != 2 || info.titulo[0];
        if (!get || (info.temTamanho && tituloPronto) || corpo >= 2048) { registra(false); return; }
      }
    }
    if (r == 0) { registra(false); return; }
    if ((int32_t)(agora - prazo) >= 0) { registra(true); return; }
  }
  if (op.ativa() && atual == REDE_HTTP && agora - ultimoDesenho >= 300) { ultimoDesenho = agora; redesenha(CORPO); }
}
}

static void desenhaHttp() {
  using namespace redehttp;
  telaCabecalho(redetexto::T[redetexto::T_HTTP], C_WIFI);
  if (op.estado == redeop::ERRO) {
    telaErro(op.erro ? op.erro : redetexto::I[redetexto::I_FALHA_BUSCA], wifiConectado() ? "tentar de novo" : "ver conexão", wifiConectado() ? B_HTTP_INICIA : B_CONECTA); return;
  }
  if (!wifiConectado()) { telaErro(redetexto::I[redetexto::I_WIFI_CAIU], "ver conexão", B_CONECTA); return; }
  if (!redeserv::alvoPronto || !redeserv::alvoPorta) {
    https443 = false;
    if (!redeserv::alvoTotal()) telaVazia("Execute o Reconhecimento para encontrar portas HTTP.", "abrir reconhecimento", B_RECON_ABRE);
    else telaVazia("Escolha um aparelho e uma porta HTTP encontrados.", "escolher aparelho", B_HTTP_ABRE);
    return;
  }
  if (op.estado == redeop::PARADO && !n) {
    https443 = tem443();
    blocoExplicacao(redetexto::I[redetexto::I_HTTP], redetexto::I[redetexto::I_HTTP_RISCO]);
    char alvo[40]; redeserv::textoIpAlvo(alvo, sizeof alvo); size_t z = strlen(alvo);
    snprintf(alvo + z, sizeof alvo - z, ":%u%s", redeserv::alvoPorta, https443 ? " · 443 aberta" : "");
    centro(F_G, alvo, 160, 92, TEXTO);
    acao({8, 198, 304, 38}, "testar HTTP", B_HTTP_INICIA, C_WIFI, !salvarPend); return;
  }
  const char *estado = op.estado == redeop::RODANDO ? "testando" : op.estado == redeop::PARANDO ? "parando…" :
    op.estado == redeop::CONCLUIDO ? "concluído" : op.estado == redeop::VAZIO ? "sem resposta" : "parado";
  centro(F_G, estado, 160, 24, op.ativa() ? TEXTO : OK);
  char t[96];
  if (op.ativa()) snprintf(t, sizeof t, "%s %s · %u de 10", metodo(indice), caminho(indice), (unsigned)min((int)indice + 1, 10));
  else snprintf(t, sizeof t, "%u respostas de %u testes", respostas, n);
  if (semPendrive) centro(F_P, redetexto::I[redetexto::I_SEM_PENDRIVE], 160, 44, OLHO);
  else centro(F_P, t, 160, 44, MUDO);
  if (op.estado == redeop::VAZIO) {
    textoQuebradoPalavras(F_P, redetexto::I[redetexto::I_VAZIO_DICA], 12, 112, 296, 3, 15, MUDO);
  } else {
    int pag = max(1, ((int)n + 2) / 3); if (pagina >= pag) pagina = 0;
    for (uint8_t k = 0; k < 3; k++) {
      uint8_t idx = pagina * 3 + k; if (idx >= n || !d) break; Item &a = d->itens[idx];
      char titulo[40], sub[128], status[24];
      snprintf(titulo, sizeof titulo, "%s %s", a.metodo, a.caminho);
      if (a.info.status) {
        snprintf(status, sizeof status, "%u", a.info.status);
        snprintf(sub, sizeof sub, "%s%lu B%s%s", a.limitado ? "≥" : "", (unsigned long)a.tamanho,
                 a.info.server[0] ? " · " : "", a.info.server);
      } else { snprintf(status, sizeof status, "falhou"); snprintf(sub, sizeof sub, "%s", a.timeout ? "sem resposta em 2 s" : "sem resposta"); }
      if (a.info.https) snprintf(status, sizeof status, "%u HTTPS", a.info.status);
      linhaAchado(64 + k * 32, titulo, sub, status, a.info.https ? OK : MUDO);
    }
  }
  int pag = max(1, ((int)n + 2) / 3); bool mais = pag > 1 && op.estado != redeop::VAZIO;
  acao({8, 198, mais ? 196 : 304, 38}, op.ativa() ? "parar" : n ? "nova busca" : "iniciar busca",
       B_HTTP_INICIA, op.ativa() ? OLHO : C_WIFI, !salvarPend || op.ativa());
  if (mais) rodapePagina(pagina, pag, B_MAIS);
}
