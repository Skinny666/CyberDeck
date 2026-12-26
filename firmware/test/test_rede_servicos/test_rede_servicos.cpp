#include <unity.h>
#include <string.h>
#include "rede_servicos.h"
#include "rede_operacao.h"
#include "rede_textos.h"

void setUp() {}
void tearDown() {}

static void test_operacao(void) {
  redeop::Operacao o;
  TEST_ASSERT_EQUAL(redeop::PARADO, o.estado);
  TEST_ASSERT_FALSE(o.inicia(false)); TEST_ASSERT_EQUAL(redeop::ERRO, o.estado);
  TEST_ASSERT_TRUE(o.inicia(true)); TEST_ASSERT_TRUE(o.ativa());
  o.para(); TEST_ASSERT_EQUAL(redeop::PARANDO, o.estado);
  o.parou(); TEST_ASSERT_EQUAL(redeop::PARADO, o.estado);
  o.inicia(true); o.conclui(0); TEST_ASSERT_EQUAL(redeop::VAZIO, o.estado);
  o.inicia(true); o.conclui(3); TEST_ASSERT_EQUAL(redeop::CONCLUIDO, o.estado);
  o.falha(redetexto::I[redetexto::I_WIFI_CAIU]); TEST_ASSERT_EQUAL(redeop::ERRO, o.estado);
  TEST_ASSERT_EQUAL_STRING("A conexão Wi-Fi caiu.", o.erro);
  o.semUsb(); TEST_ASSERT_TRUE(o.semPendrive);
}

static void test_ssdp(void) {
  char req[256]; size_t n = serv::sondaSsdp(req, sizeof req);
  TEST_ASSERT_GREATER_THAN(0, n); TEST_ASSERT_NOT_NULL(strstr(req, "M-SEARCH * HTTP/1.1\r\n"));
  TEST_ASSERT_NOT_NULL(strstr(req, "MX: 3\r\n")); TEST_ASSERT_NOT_NULL(strstr(req, "ST: ssdp:all\r\n"));
  TEST_ASSERT_EQUAL(0, serv::sondaSsdp(req, 12));
  const char *resp = "HTTP/1.1 200 OK\r\nst: urn:device:MediaRenderer:1\r\nSERVER: Linux/1 UPnP/1.0 TV/2\r\nLOCATION: http://192.168.1.8/desc.xml\r\n\r\n";
  serv::Ssdp s;
  TEST_ASSERT_TRUE(serv::analisaSsdp(resp, strlen(resp), s));
  TEST_ASSERT_EQUAL_STRING("urn:device:MediaRenderer:1", s.tipo);
  TEST_ASSERT_EQUAL_STRING("http://192.168.1.8/desc.xml", s.local);
  const char *ctrl = "HTTP/1.1 200 OK\r\nST: x\x01y\r\n";
  TEST_ASSERT_TRUE(serv::analisaSsdp(ctrl, strlen(ctrl), s));
  TEST_ASSERT_EQUAL_STRING("x y", s.tipo);
  TEST_ASSERT_FALSE(serv::analisaSsdp("nada", 4, s));
}

static void test_banner_e_json(void) {
  char b[160]; const char *bruto = "SSH-2.0-OpenSSH_9.6\r\nuser=root\n";
  TEST_ASSERT_TRUE(serv::banner(22, (const uint8_t *)bruto, strlen(bruto), b, sizeof b));
  TEST_ASSERT_EQUAL_STRING("SSH: SSH-2.0-OpenSSH_9.6 user=root", b);
  TEST_ASSERT_FALSE(serv::banner(22, (const uint8_t *)"", 0, b, sizeof b));
  TEST_ASSERT_EQUAL_STRING("SSH", serv::protocolo(22));
  TEST_ASSERT_TRUE(serv::jsonTexto(b, sizeof b, "a\"b\\c\n")); TEST_ASSERT_EQUAL_STRING("a\\\"b\\\\c ", b);
}

static size_t respostaSnmp(uint8_t *out, size_t cap, const char *desc, uint16_t id) {
  static const uint8_t OID[] = {6, 8, 0x2B, 6, 1, 2, 1, 1, 1, 0};
  uint8_t valor[140], vb[160], lista[180], pc[200], pdu[220], corpo[240], tmp[140];
  size_t z = serv::berMonta(valor, sizeof valor, 4, (const uint8_t *)desc, strlen(desc));
  uint8_t conteudo[150]; memcpy(conteudo, OID, sizeof OID); memcpy(conteudo + sizeof OID, valor, z);
  size_t a = serv::berMonta(vb, sizeof vb, 0x30, conteudo, sizeof OID + z);
  size_t b = serv::berMonta(lista, sizeof lista, 0x30, vb, a);
  size_t np = 0;
  z = serv::berInteiro(tmp, sizeof tmp, id); memcpy(pc + np, tmp, z); np += z;
  z = serv::berInteiro(tmp, sizeof tmp, 0); memcpy(pc + np, tmp, z); np += z;
  z = serv::berInteiro(tmp, sizeof tmp, 0); memcpy(pc + np, tmp, z); np += z; memcpy(pc + np, lista, b); np += b;
  a = serv::berMonta(pdu, sizeof pdu, 0xA2, pc, np);
  uint8_t versao = 1; size_t nb = serv::berMonta(corpo, sizeof corpo, 2, &versao, 1);
  z = serv::berMonta(tmp, sizeof tmp, 4, (const uint8_t *)"public", 6); memcpy(corpo + nb, tmp, z); nb += z;
  memcpy(corpo + nb, pdu, a); nb += a;
  return serv::berMonta(out, cap, 0x30, corpo, nb);
}

static void test_snmp(void) {
  uint8_t req[128]; size_t n = serv::montaSnmpGet(req, sizeof req, "public", 0x1234, true);
  TEST_ASSERT_GREATER_THAN(0, n); TEST_ASSERT_NOT_EQUAL(0, n);
  bool temGet = false; for (size_t i = 0; i < n; i++) if (req[i] == 0xA0) temGet = true;
  TEST_ASSERT_TRUE(temGet);
  for (size_t i = 0; i < n; i++) TEST_ASSERT_NOT_EQUAL(0xA3, req[i]);
  TEST_ASSERT_EQUAL(0, serv::montaSnmpGet(req, sizeof req, "", 1, true));
  uint8_t resp[256]; n = respostaSnmp(resp, sizeof resp, "Roteador de laboratorio", 0x1234);
  serv::SnmpResposta r;
  TEST_ASSERT_TRUE(serv::analisaSnmp(resp, n, "public", 0x1234, r));
  TEST_ASSERT_EQUAL_STRING("Roteador de laboratorio", r.descricao); TEST_ASSERT_EQUAL(0, r.erro);
  TEST_ASSERT_FALSE(serv::analisaSnmp(resp, n, "private", 0x1234, r));
  TEST_ASSERT_FALSE(serv::analisaSnmp(resp, n, "public", 0x1235, r));
  TEST_ASSERT_FALSE(serv::analisaSnmp(resp, n - 1, "public", 0x1234, r));
}

static void test_mqtt(void) {
  uint8_t req[32]; size_t n = serv::montaMqttConnect(req, sizeof req);
  TEST_ASSERT_EQUAL(23, n); TEST_ASSERT_EQUAL_HEX8(0x10, req[0]); TEST_ASSERT_EQUAL(21, req[1]);
  TEST_ASSERT_EQUAL_HEX8(4, req[8]); TEST_ASSERT_EQUAL_HEX8(2, req[9]);
  TEST_ASSERT_EQUAL(0, serv::montaMqttConnect(req, 8));
  uint8_t codigo;
  const uint8_t ok[] = {0x20, 2, 0, 0};
  TEST_ASSERT_TRUE(serv::analisaMqttConnack(ok, sizeof ok, codigo)); TEST_ASSERT_EQUAL(0, codigo);
  const uint8_t recusado[] = {0x20, 2, 0, 5};
  TEST_ASSERT_TRUE(serv::analisaMqttConnack(recusado, sizeof recusado, codigo)); TEST_ASSERT_EQUAL(5, codigo);
  const uint8_t invalido[] = {0x30, 2, 0, 0};
  TEST_ASSERT_FALSE(serv::analisaMqttConnack(invalido, sizeof invalido, codigo));
  TEST_ASSERT_FALSE(serv::analisaMqttConnack(ok, 3, codigo));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_operacao); RUN_TEST(test_ssdp); RUN_TEST(test_banner_e_json);
  RUN_TEST(test_snmp); RUN_TEST(test_mqtt);
  return UNITY_END();
}
