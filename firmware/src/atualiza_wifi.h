#pragma once
// OTA por WiFi (sem cabo). Sobe o AP "CyberDeck_OTA" e um servidor HTTP proprio;
// scanner e captura WPS podem manter esse AP em AP+STA. O usuario conecta, abre a pagina e envia
// o firmware.bin; os bytes alimentam o mesmo motor Update.* do OTA serial
// (atualiza_serial.h). O OTA serial continua sendo a rede de seguranca: isto nao o toca.
//   ligar: otawifi::inicia();  no loop: otawifi::cuida();  sair: otawifi::para();
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>
#include "wifi_mac.h"
#include "wifi_reconexao.h"
#include "mcp_server.h"

namespace otawifi {
enum Estado : uint8_t { PARADO, AGUARDANDO, RECEBENDO, SUCESSO, FALHOU };
inline Estado estado = PARADO;
inline size_t recebido = 0, total = 0;
inline char erro[48] = "";
inline char md5[33] = "";                 // MD5 calculado da imagem gravada (confere com o do .bin)
inline uint32_t fimEm = 0;                 // marca quando reiniciar depois do sucesso
inline WebServer *servidor = nullptr;
inline void (*antes)() = nullptr;          // desliga perifericos (menos o WiFi) antes de gravar
inline bool (*escritaApLiberada)() = nullptr;
inline void (*progresso)() = nullptr;      // redesenha a tela durante o upload (handleClient bloqueia o loop)
inline void (*atividade)() = nullptr;      // acorda antes de scan, USB ou escritas remotas
inline void (*estacaoMudou)() = nullptr;   // conexao do Monitor mudou de estado
inline void (*estadoInfo)(char *, size_t) = nullptr;   // preenche o JSON de estado para GET /estado
inline size_t (*logInfo)(char *, size_t, uint32_t) = nullptr; // CSV de autonomia, a partir do offset em bytes
inline size_t (*eventosInfo)(char *, size_t, uint32_t, uint32_t) = nullptr;
inline void (*evento)(const char *) = nullptr;
inline size_t (*redesInfo)(char *, size_t, uint32_t, uint32_t) = nullptr;
inline void (*mitmInfo)(char *, size_t) = nullptr;
inline void (*scanInicia)() = nullptr;
inline bool (*scanAtivo)() = nullptr;
inline const char *versao = "";
inline bool modoEstacao = false;           // true = conectado na rede do usuario (STA); false = AP proprio
inline char ip[16] = "";                   // IP no modo estacao
inline char chave[33] = "";                // chave exigida no /update quando em modo estacao (vazia = sem protecao)
static const char AP_SSID[] = "CyberDeck_OTA";

static const char PAGINA[] = R"HTML(<!doctype html><html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>CyberDeck OTA</title>
<style>body{font-family:sans-serif;background:#06070b;color:#ece6dc;max-width:28rem;margin:2rem auto;padding:0 1rem}
h1{color:#38d6ff}input,button{font-size:1rem;padding:.6rem;width:100%;box-sizing:border-box;margin:.4rem 0}
button{background:#38d6ff;color:#06070b;border:0;border-radius:.4rem;font-weight:bold}progress{width:100%}
a{color:#38d6ff}pre{white-space:pre-wrap;overflow-wrap:anywhere;background:#10131a;padding:.7rem;min-height:8rem;max-height:18rem;overflow:auto}</style></head>
<body><h1>CyberDeck OTA / Monitor</h1><p>Envie o firmware.bin para gravar por WiFi.</p>
<form id=f method=POST action=/update enctype=multipart/form-data>
<input type=file name=f accept=".bin" required><button>Gravar</button></form>
<progress id=p value=0 max=100 hidden></progress><p id=s></p>
<p><a href=/wifi>Configurar rede local (no AP OTA)</a></p>
<h2>Eventos ao vivo</h2><input id=k type=password autocomplete=off placeholder="Chave do Monitor, se configurada">
<button type=button id=pausa>Pausar</button><button type=button id=limpa>Limpar visualização</button>
<p id=es></p><pre id=e></pre>
<script>const f=document.getElementById('f'),p=document.getElementById('p'),s=document.getElementById('s'),e=document.getElementById('e'),k=document.getElementById('k'),pausa=document.getElementById('pausa'),es=document.getElementById('es');
let ultimo=0,pausado=false,ocupado=false;
f.onsubmit=ev=>{ev.preventDefault();const x=new XMLHttpRequest();x.open('POST','/update');if(k.value)x.setRequestHeader('Authorization','Bearer '+k.value);p.hidden=false;
x.upload.onprogress=ev=>{if(ev.lengthComputable){p.value=ev.loaded/ev.total*100;s.textContent=Math.round(p.value)+'%'}};
x.onload=()=>{s.textContent=x.responseText||('status '+x.status)};x.onerror=()=>{s.textContent='falha no envio'};x.send(new FormData(f))};
function buscaEventos(){if(pausado||ocupado)return;ocupado=true;const x=new XMLHttpRequest();x.open('GET','/eventos?depois='+ultimo);
if(k.value)x.setRequestHeader('Authorization','Bearer '+k.value);
x.onload=()=>{ocupado=false;if(x.status===401){es.textContent='Eventos: chave ausente ou recusada';return}if(x.status!==200){es.textContent='Eventos: HTTP '+x.status;return}es.textContent='';const j=JSON.parse(x.responseText);if(j.perdidos)e.textContent='[eventos antigos sobreescritos]\n';
for(const v of j.eventos){e.textContent+='['+v.seq+' · '+v.ms+' ms] '+v.texto+'\n';ultimo=v.seq}e.scrollTop=e.scrollHeight};
x.onerror=()=>{ocupado=false;es.textContent='Eventos: sem conexão; tentando novamente'};x.send()}
pausa.onclick=()=>{pausado=!pausado;pausa.textContent=pausado?'Retomar':'Pausar';if(!pausado)buscaEventos()};
document.getElementById('limpa').onclick=()=>{e.textContent=''};k.oninput=()=>{ultimo=0;e.textContent='';es.textContent='';buscaEventos()};
buscaEventos();setInterval(buscaEventos,1000)</script></body></html>)HTML";

static void aoEnviar() {                   // resposta HTTP depois que o upload termina
  bool ok = estado == SUCESSO;
  char resp[96];
  if (ok) snprintf(resp, sizeof resp, "GRAVADO %u bytes, MD5 %s - reiniciando", (unsigned)total, md5);
  else snprintf(resp, sizeof resp, "ERRO: %s", erro[0] ? erro : "falhou");
  servidor->send(ok ? 200 : 500, "text/plain", resp);
  if (evento) evento(resp);
  if (ok) fimEm = millis() + 1500;         // deixa a resposta sair antes de reiniciar
}

static bool segredoIgual(const String &a, const char *b) {
  size_t n = strlen(b); if (a.length() != n) return false;
  uint8_t dif = 0; for (size_t i = 0; i < n; i++) dif |= (uint8_t)(a[i] ^ b[i]);
  return dif == 0;
}
static bool chaveUploadOk() {
  if (servidor->hasArg("key") && segredoIgual(servidor->arg("key"), chave)) return true;
  String auth = servidor->header("Authorization");
  return auth.startsWith("Bearer ") && segredoIgual(auth.substring(7), chave);
}
static void aoReceber() {                  // callback de streaming do upload (chunks)
  HTTPUpload &up = servidor->upload();
  if (up.status == UPLOAD_FILE_START) {
    if (!modoEstacao && (!escritaApLiberada || !escritaApLiberada())) { snprintf(erro, sizeof erro, "volte a tela OTA para gravar"); estado = FALHOU; return; }
    if (modoEstacao && !chave[0]) { snprintf(erro, sizeof erro, "defina uma chave no AP OTA"); estado = FALHOU; return; }
    if (modoEstacao && !chaveUploadOk()) {
      snprintf(erro, sizeof erro, "chave invalida"); estado = FALHOU; return;   // na rede local exige a chave
    }
    if (atividade) atividade(); esp_wifi_set_ps(WIFI_PS_NONE);
    if (antes) antes();                    // desliga BLE/IR/NFC; WiFi fica de pe' (e o transporte)
    if (evento) evento("OTA: recebendo firmware");
    recebido = 0; erro[0] = 0; md5[0] = 0;
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { snprintf(erro, sizeof erro, "inicio: %s", Update.errorString()); estado = FALHOU; return; }
    if (servidor->hasArg("md5") && servidor->arg("md5").length() == 32) Update.setMD5(servidor->arg("md5").c_str());  // confere se informado
    estado = RECEBENDO;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (estado != RECEBENDO) return;
    if (Update.write(up.buf, up.currentSize) != up.currentSize) { snprintf(erro, sizeof erro, "escrita: %s", Update.errorString()); Update.abort(); estado = FALHOU; return; }
    recebido += up.currentSize;
    static uint32_t ult = 0; uint32_t a = millis();       // progresso ao vivo, no maximo ~4x/s
    if (progresso && a - ult > 250) { ult = a; progresso(); }
  } else if (up.status == UPLOAD_FILE_END) {
    if (estado != RECEBENDO) return;
    if (Update.end(true)) {                // true = confere tamanho/MD5 e marca a particao nova so se valida
      total = recebido; snprintf(md5, sizeof md5, "%s", Update.md5String().c_str()); estado = SUCESSO;
    } else { snprintf(erro, sizeof erro, "fim: %s", Update.errorString()); estado = FALHOU; }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort(); snprintf(erro, sizeof erro, "envio cancelado"); estado = FALHOU;
  }
}

static const char CONFIG[] =               // pagina de provisionamento da rede local (so no AP)
  "<!doctype html><meta charset=utf-8><meta name=viewport content=\"width=device-width,initial-scale=1\">"
  "<title>CyberDeck WiFi</title><body style='font-family:sans-serif;background:#06070b;color:#ece6dc;max-width:28rem;margin:2rem auto;padding:0 1rem'>"
  "<h1 style='color:#38d6ff'>Rede local</h1><p>Conecte o CyberDeck na sua WiFi pra monitorar por ela.</p>"
  "<form method=POST action=/wifi>"
  "<p>Rede (SSID)<br><input name=ssid style='width:100%;padding:.5rem'></p>"
  "<p>Senha<br><input name=senha type=password style='width:100%;padding:.5rem'></p>"
  "<p>Chave atual no Monitor (se já configurado)<br><input name=key style='width:100%;padding:.5rem'></p>"
  "<p>Nova chave p/ OTA e MCP (obrigatória)<br><input name=chave required minlength=8 style='width:100%;padding:.5rem'></p>"
  "<button style='width:100%;padding:.6rem;background:#38d6ff;border:0;border-radius:.4rem;font-weight:bold'>Salvar</button></form></body>";

static const uint16_t MCP_REQ_MAX = 4096, MCP_RESP_MAX = 8192, MCP_DADOS_MAX = 2048;
static const char MCP_RECURSOS[] = "{\"resources\":["
  "{\"uri\":\"cyberdeck://status\",\"name\":\"Estado do CyberDeck\",\"mimeType\":\"application/json\"},"
  "{\"uri\":\"cyberdeck://redes\",\"name\":\"Redes Wi-Fi encontradas\",\"mimeType\":\"application/json\"},"
  "{\"uri\":\"cyberdeck://mitm/status\",\"name\":\"Estado do MITM\",\"mimeType\":\"application/json\"},"
  "{\"uri\":\"cyberdeck://eventos\",\"name\":\"Eventos recentes do CyberDeck\",\"mimeType\":\"application/json\"},"
  "{\"uri\":\"cyberdeck://logs/bateria.csv\",\"name\":\"Log de bateria paginado\",\"mimeType\":\"text/csv\"}]}";
static const char MCP_FERRAMENTAS[] = "{\"tools\":["
  "{\"name\":\"device_status\",\"description\":\"Lê versão, bateria, memória, tela e armazenamento.\",\"inputSchema\":{\"type\":\"object\"}},"
  "{\"name\":\"wifi_scan\",\"description\":\"Inicia um scan Wi-Fi assíncrono no Monitor em modo estação.\",\"inputSchema\":{\"type\":\"object\"}},"
  "{\"name\":\"wifi_scan_results\",\"description\":\"Lista redes encontradas; offset e limit paginam até 10 por resposta.\",\"inputSchema\":{\"type\":\"object\",\"properties\":{\"offset\":{\"type\":\"integer\",\"minimum\":0},\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":10}}}},"
  "{\"name\":\"logs_read\",\"description\":\"Lê até 1024 bytes do CSV de bateria a partir de offset.\",\"inputSchema\":{\"type\":\"object\",\"properties\":{\"offset\":{\"type\":\"integer\",\"minimum\":0},\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":1024}}}},"
  "{\"name\":\"mitm_status\",\"description\":\"Lê estado e contadores do módulo MITM, sem alterá-lo.\",\"inputSchema\":{\"type\":\"object\"}},"
  "{\"name\":\"events_read\",\"description\":\"Lê eventos após depois; limit vai até 8, sem credenciais ou handshakes.\",\"inputSchema\":{\"type\":\"object\",\"properties\":{\"depois\":{\"type\":\"integer\",\"minimum\":0},\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":8}}}}]}";

static void mcpEnvia(const char *out, size_t n) {
  servidor->setContentLength(n); servidor->send(200, "application/json", ""); servidor->sendContent(out, n);
}
static bool mcpHostOk() {
  String host = servidor->hostHeader(); if (host.endsWith(":80")) host.remove(host.length() - 3);
  String local = (modoEstacao ? WiFi.localIP() : WiFi.softAPIP()).toString();
  return host.equalsIgnoreCase("cyberdeck.local") || host == local;
}
static bool mcpAcesso() {
  if (!mcpHostOk()) return false;
  String origin = servidor->header("Origin");
  if (origin.length() && origin != String("http://") + servidor->hostHeader()) return false;
  if (!modoEstacao || !chave[0]) return true;
  String auth = servidor->header("Authorization"); size_t n = strlen(chave);
  if (auth.length() != n + 7 || !auth.startsWith("Bearer ")) return false;
  const char *a = auth.c_str() + 7; uint8_t dif = 0;
  for (size_t i = 0; i < n; i++) dif |= (uint8_t)(a[i] ^ chave[i]);
  return dif == 0;
}
static bool mcpDados(const char *nome, const mcp::Pedido &p, char *dados, size_t cap, const char *&mime) {
  dados[0] = 0; mime = "application/json";
  if (!strcmp(nome, "device_status") || !strcmp(nome, "cyberdeck://status")) {
    if (!estadoInfo) return false; estadoInfo(dados, cap); return true;
  }
  if (!strcmp(nome, "wifi_scan_results") || !strcmp(nome, "cyberdeck://redes")) {
    if (!redesInfo) return false; uint32_t lim = p.limite ? min(p.limite, (uint32_t)10) : 10U;
    return redesInfo(dados, cap, p.offset, lim) > 0;
  }
  if (!strcmp(nome, "mitm_status") || !strcmp(nome, "cyberdeck://mitm/status")) {
    if (!mitmInfo) return false; mitmInfo(dados, cap); return true;
  }
  if (!strcmp(nome, "events_read") || !strcmp(nome, "cyberdeck://eventos")) {
    if (!eventosInfo) return false; uint32_t lim = p.limite ? min(p.limite, (uint32_t)8) : 8U;
    return eventosInfo(dados, cap, p.depois, lim) > 0;
  }
  if (!strcmp(nome, "logs_read") || !strcmp(nome, "cyberdeck://logs/bateria.csv")) {
    if (!logInfo) return false; uint32_t lim = p.limite ? min(p.limite, (uint32_t)1024) : 1024U;
    size_t n = logInfo(dados, min((size_t)lim + 1, cap - 1), p.offset); dados[min(n, cap - 1)] = 0; mime = "text/csv"; return true;
  }
  return false;
}
static void mcpPost() {
  if (!mcpAcesso()) { servidor->send(401, "text/plain", "MCP nao autorizado"); return; }
  if (atividade) atividade();
  int anunciado = servidor->clientContentLength();
  if (anunciado > MCP_REQ_MAX) { servidor->send(413, "text/plain", "MCP: requisicao grande"); return; }
  String corpo = servidor->arg("plain");
  if (corpo.length() > MCP_REQ_MAX) { servidor->send(413, "text/plain", "MCP: requisicao grande"); return; }
  mcp::Pedido p;
  if (!mcp::analisa(corpo.c_str(), corpo.length(), p)) {
    char out[256]; mcp::Saida o; mcp::erro(o, out, sizeof out, p, -32700, "JSON invalido"); mcpEnvia(out, o.n); return;
  }
  if (!p.temId) { servidor->send(202, "text/plain", ""); return; }
  char *mem = (char *)ps_malloc(MCP_RESP_MAX + MCP_DADOS_MAX);
  if (!mem) { servidor->send(503, "text/plain", "MCP: memoria indisponivel"); return; }
  char *out = mem, *dados = mem + MCP_RESP_MAX; mcp::Saida o; mcp::comeca(o, out, MCP_RESP_MAX, p);
  if (!strcmp(p.metodo, "initialize")) {
    const char *pv = !strcmp(p.protocolo, "2025-03-26") ? "2025-03-26" : "2025-06-18";
    if (mcp::initializeJson(dados, MCP_DADOS_MAX, pv, versao)) mcp::resultado(o, dados); else o.ok = false;
  } else if (!strcmp(p.metodo, "ping")) mcp::resultado(o, "{}");
  else if (!strcmp(p.metodo, "resources/list")) mcp::resultado(o, MCP_RECURSOS);
  else if (!strcmp(p.metodo, "tools/list")) mcp::resultado(o, MCP_FERRAMENTAS);
  else if (!strcmp(p.metodo, "resources/read")) {
    const char *mime = "application/json";
    if (!p.uri[0] || !mcpDados(p.uri, p, dados, MCP_DADOS_MAX, mime)) mcp::erro(o, out, MCP_RESP_MAX, p, -32602, "recurso desconhecido ou indisponivel");
    else mcp::recursoResultado(o, p.uri, mime, dados);
  } else if (!strcmp(p.metodo, "tools/call")) {
    if (!strcmp(p.nome, "wifi_scan")) {
      if (!modoEstacao || !scanInicia) mcp::erro(o, out, MCP_RESP_MAX, p, -32602, "scan disponivel somente no Monitor WiFi");
      else {
        if (!scanAtivo || !scanAtivo()) scanInicia();
        snprintf(dados, MCP_DADOS_MAX, "{\"scanning\":%s}", scanAtivo && scanAtivo() ? "true" : "false"); mcp::textoResultado(o, dados);
      }
    } else {
      const char *mime = "application/json";
      if (!p.nome[0] || !mcpDados(p.nome, p, dados, MCP_DADOS_MAX, mime)) mcp::erro(o, out, MCP_RESP_MAX, p, -32602, "ferramenta desconhecida ou indisponivel");
      else mcp::textoResultado(o, dados);
    }
  } else mcp::erro(o, out, MCP_RESP_MAX, p, -32601, "metodo desconhecido");
  if (!o.ok) mcp::erro(o, out, MCP_RESP_MAX, p, -32603, "resposta excedeu o limite");
  mcpEnvia(out, o.n); free(mem);
}

static void eventosGet() {
  if (!mcpAcesso()) { servidor->send(401, "text/plain", "eventos nao autorizados"); return; }
  String d = servidor->arg("depois"); char *fim = nullptr;
  if (d.length() > 10 || (d.length() && (d[0] < '0' || d[0] > '9'))) { servidor->send(400, "text/plain", "depois invalido"); return; }
  unsigned long long depois = d.length() ? strtoull(d.c_str(), &fim, 10) : 0;
  if ((fim && *fim) || depois > UINT32_MAX) { servidor->send(400, "text/plain", "depois invalido"); return; }
  if (!eventosInfo) { servidor->send(503, "text/plain", "eventos indisponiveis"); return; }
  char *mem = (char *)ps_malloc(20480); if (!mem) { servidor->send(503, "text/plain", "memoria indisponivel"); return; }
  size_t n = eventosInfo(mem, 20480, (uint32_t)depois, 24);
  if (!n) { free(mem); servidor->send(503, "text/plain", "eventos indisponiveis"); return; }
  servidor->setContentLength(n); servidor->sendHeader("Cache-Control", "no-store"); servidor->send(200, "application/json", ""); servidor->sendContent(mem, n); free(mem);
}

inline void montaRotas() {                 // rotas comuns ao AP e ao modo estacao
  static const char *MCP_HEADERS[] = {"Authorization", "Origin"};
  servidor->collectHeaders(MCP_HEADERS, 2);
  servidor->on("/mcp", HTTP_POST, mcpPost);
  servidor->on("/mcp", HTTP_GET, [] { servidor->send(405, "text/plain", "MCP sem stream SSE"); });
  servidor->on("/eventos", HTTP_GET, eventosGet);
  servidor->on("/", HTTP_GET, [] { servidor->send(200, "text/html", PAGINA); });
  servidor->on("/update", HTTP_POST, aoEnviar, aoReceber);
  servidor->on("/estado", HTTP_GET, [] {   // estado do device em JSON (leitura)
    char buf[384]; buf[0] = 0; if (estadoInfo) estadoInfo(buf, sizeof buf);
    servidor->send(200, "application/json", buf);
  });
  servidor->on("/log", HTTP_GET, [] {      // baixa o CSV de autonomia do pendrive (leitura)
    if (!mcpAcesso()) { servidor->send(401, "text/plain", "chave ausente ou invalida"); return; }
    if (atividade) atividade();
    static char *lb = nullptr; if (!lb) lb = (char *)ps_malloc(96 * 1024);
    if (!lb || !logInfo) { servidor->send(503, "text/plain", "sem log"); return; }
    size_t n = logInfo(lb, 96 * 1024, 0);
    if (!n) { servidor->send(404, "text/plain", "sem arquivo"); return; }
    servidor->setContentLength(n); servidor->send(200, "text/csv", ""); servidor->sendContent(lb, n);
  });
  servidor->on("/wifi", HTTP_GET, [] { servidor->send(200, "text/html", CONFIG); });
  servidor->on("/wifi", HTTP_POST, [] {    // salva SSID/senha/chave na NVS
    if (!modoEstacao && (!escritaApLiberada || !escritaApLiberada())) { servidor->send(403, "text/plain", "volte a tela OTA para configurar"); return; }
    if (modoEstacao && !chave[0]) { servidor->send(403, "text/plain", "defina uma chave no AP OTA"); return; }
    if (modoEstacao && (!servidor->hasArg("key") || !segredoIgual(servidor->arg("key"), chave))) {
      servidor->send(403, "text/plain", "chave atual invalida"); return;
    }
    if (servidor->arg("chave").length() < 8) { servidor->send(403, "text/plain", "a nova chave precisa de 8 caracteres ou mais"); return; }
    if (atividade) atividade();
    Preferences pf; pf.begin("monitor", false);
    pf.putString("ssid", servidor->arg("ssid")); pf.putString("senha", servidor->arg("senha"));
    pf.putString("chave", servidor->arg("chave")); pf.end();
    servidor->send(200, "text/html", "<meta charset=utf-8><body style='font-family:sans-serif'>Salvo. No aparelho: Ajustes &gt; Monitor WiFi.</body>");
  });
  servidor->onNotFound([] { servidor->send(200, "text/html", PAGINA); });
}

inline void inicia(uint8_t canal = 1) {    // AP proprio (CyberDeck_OTA)
  if (servidor) return;
  modoEstacao = false; estado = AGUARDANDO; recebido = total = 0; erro[0] = 0; md5[0] = 0; fimEm = 0;
  WiFi.mode(WIFI_AP);
  if (!wifimac::aplica(WIFI_IF_AP)) { estado = FALHOU; snprintf(erro, sizeof erro, "falha ao definir MAC"); WiFi.mode(WIFI_OFF); return; }
  WiFi.softAPsetHostname("cyberdeck"); WiFi.softAP(AP_SSID, nullptr, canal, false, 2);
  servidor = new WebServer(80); montaRotas(); servidor->begin();
  if (evento) evento("OTA: AP CyberDeck_OTA em 192.168.4.1");
}

inline bool iniciandoEstacao = false;      // conexao STA em andamento (sem travar o loop)
inline uint32_t estacaoInicio = 0;
inline char estacaoSsid[33] = "";
inline char estacaoSenha[65] = "";
inline bool estacaoQueda = false;          // perdeu a conexao depois de conectar; reconecta sozinho
inline uint32_t estacaoProx = 0;
inline wifiretry::Backoff estacaoRetry;

static inline void publicaEstacao() {
  esp_wifi_set_ps(WIFI_PS_NONE); IPAddress a = WiFi.localIP(); snprintf(ip, sizeof ip, "%u.%u.%u.%u", (unsigned)a[0], (unsigned)a[1], (unsigned)a[2], (unsigned)a[3]);
  MDNS.end();
  MDNS.begin("cyberdeck"); MDNS.addService("http", "tcp", 80); MDNS.addService("mcp", "tcp", 80);
  MDNS.addServiceTxt("mcp", "tcp", "path", "/mcp"); MDNS.addServiceTxt("mcp", "tcp", "version", versao);
}

inline void finalizaEstacao(bool ok) {
  iniciandoEstacao = false; estacaoQueda = false; estacaoProx = 0;
  if (ok) estacaoRetry.ok();
  if (!ok) {
    if (evento) evento("Monitor: conexao falhou");
    WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
    modoEstacao = false; estado = PARADO; ip[0] = 0; estacaoSsid[0] = 0; estacaoSenha[0] = 0;
    if (estacaoMudou) estacaoMudou();
    return;
  }
  publicaEstacao();
  servidor = new WebServer(80); montaRotas(); servidor->begin();
  if (evento) { char m[128]; snprintf(m, sizeof m, "Monitor: conectado em %s", ip); evento(m); }
  if (estacaoMudou) estacaoMudou();
}

inline bool iniciaEstacao(const char *ssid, const char *senha, const char *ch) {   // conecta na rede do usuario
  if (!ssid || !ssid[0]) return false;
  if (!ch || !ch[0]) { estado = FALHOU; snprintf(erro, sizeof erro, "defina uma chave no AP OTA"); if (evento) evento(erro); return false; }
  if (servidor) { snprintf(chave, sizeof chave, "%s", ch); return true; }
  modoEstacao = true; estado = AGUARDANDO; recebido = total = 0; erro[0] = 0; md5[0] = 0; fimEm = 0; ip[0] = 0;
  estacaoQueda = false; estacaoRetry.ok(); estacaoProx = 0;
  snprintf(chave, sizeof chave, "%s", ch ? ch : "");
  snprintf(estacaoSsid, sizeof estacaoSsid, "%s", ssid);
  snprintf(estacaoSenha, sizeof estacaoSenha, "%s", senha ? senha : "");
  WiFi.mode(WIFI_STA);
  if (!wifimac::aplica(WIFI_IF_STA)) { estado = FALHOU; snprintf(erro, sizeof erro, "falha ao definir MAC"); WiFi.mode(WIFI_OFF); modoEstacao = false; return false; }
  WiFi.setAutoReconnect(false); esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.setHostname("cyberdeck"); WiFi.begin(ssid, senha);
  iniciandoEstacao = true; estacaoInicio = millis();
  if (evento) { char m[128]; snprintf(m, sizeof m, "Monitor: conectando em %s", ssid); evento(m); }
  if (estacaoMudou) estacaoMudou();
  return true;
}

inline void para() {
  if (!servidor && !iniciandoEstacao && !modoEstacao) return;
  if (servidor) {
    if (estado == RECEBENDO) Update.abort();
    servidor->stop(); delete servidor; servidor = nullptr;
  }
  if (modoEstacao) MDNS.end();
  WiFi.softAPdisconnect(true); WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
  estado = PARADO; fimEm = 0; modoEstacao = false; ip[0] = 0; iniciandoEstacao = false;
  estacaoQueda = false; estacaoRetry.ok(); estacaoProx = 0; estacaoSsid[0] = 0; estacaoSenha[0] = 0;
  if (evento) evento("Monitor/OTA: servidor parado");
  if (estacaoMudou) estacaoMudou();
}

inline bool ativo() { return servidor != nullptr; }

inline void cuida() {                      // chamar sempre no loop; so faz algo com o modo ligado
  if (iniciandoEstacao) {
    uint32_t agora = millis(); int st = WiFi.status();
    if (st == WL_CONNECTED) finalizaEstacao(true);
    else if (estacaoProx) {
      if ((int32_t)(agora - estacaoProx) >= 0) {
        estacaoProx = 0; WiFi.disconnect(false); WiFi.begin(estacaoSsid, estacaoSenha); estacaoInicio = agora;
        if (evento) { char m[96]; snprintf(m, sizeof m, "Monitor: tentativa %u", estacaoRetry.falhas); evento(m); }
      }
    } else if (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL || st == WL_CONNECTION_LOST || wifiretry::tempoInicial(agora, estacaoInicio)) {
      if (wifiretry::permiteTentativa(estacaoRetry.falhas)) {
        uint32_t espera = estacaoRetry.falha(); estacaoProx = agora + espera;
        if (evento) { char m[96]; snprintf(m, sizeof m, "Monitor: nova tentativa em %lu ms", (unsigned long)espera); evento(m); }
      } else {
        estacaoProx = agora + estacaoRetry.falha();
        if (evento) evento("Monitor: ainda indisponivel; novas tentativas");
      }
    }
  } else if (modoEstacao && servidor) {
    if (WiFi.status() == WL_CONNECTED) {
      if (estacaoQueda) {
        estacaoQueda = false; estacaoRetry.ok(); publicaEstacao();
        if (evento) { char m[128]; snprintf(m, sizeof m, "Monitor: reconectado em %s", ip); evento(m); }
        if (estacaoMudou) estacaoMudou();
      }
    } else if (!estacaoQueda) {
      estacaoQueda = true; ip[0] = 0; estacaoProx = millis() + estacaoRetry.falha();
      if (evento) evento("Monitor: conexao caiu, reconectando");
      if (estacaoMudou) estacaoMudou();
    } else if ((int32_t)(millis() - estacaoProx) >= 0) {
      uint32_t espera = estacaoRetry.falha(); estacaoProx = millis() + espera;
      if (estacaoSsid[0]) { WiFi.disconnect(false); WiFi.begin(estacaoSsid, estacaoSenha); }
    }
  }
  if (!servidor) return;
  servidor->handleClient();
  if (fimEm && (int32_t)(millis() - fimEm) >= 0) ESP.restart();   // com erro volta a versao anterior
}
}
