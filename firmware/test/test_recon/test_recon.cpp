#include <unity.h>
#include <string.h>
#include "../../src/recon.h"

void setUp() {}
void tearDown() {}

static void test_portas(void) {
  TEST_ASSERT_EQUAL_UINT8(19, recon::PORTA_N);
  TEST_ASSERT_EQUAL_UINT16(80, recon::porta(5));
  TEST_ASSERT_EQUAL_UINT16(0, recon::porta(19));
  TEST_ASSERT_TRUE(recon::portaHttp(80)); TEST_ASSERT_TRUE(recon::portaHttp(8080));
  TEST_ASSERT_FALSE(recon::portaHttp(443));
}

static void test_subrede(void) {
  const uint8_t local[4] = {192, 168, 1, 37}, mask[4] = {255, 255, 255, 0};
  uint8_t ip[4];
  TEST_ASSERT_TRUE(recon::ipPorIndice(local, mask, 1, ip));
  TEST_ASSERT_EQUAL_UINT8(192, ip[0]); TEST_ASSERT_EQUAL_UINT8(1, ip[3]);
  TEST_ASSERT_TRUE(recon::ipPorIndice(local, mask, 254, ip));
  TEST_ASSERT_EQUAL_UINT8(254, ip[3]);
  TEST_ASSERT_FALSE(recon::ipPorIndice(local, mask, 255, ip));
  TEST_ASSERT_FALSE(recon::ipPorIndice(local, mask, 0, ip));
  const uint8_t mask16[4] = {255, 255, 0, 0};
  TEST_ASSERT_TRUE(recon::ipPorIndice(local, mask16, 254, ip));
  TEST_ASSERT_FALSE(recon::ipPorIndice(local, mask16, 255, ip));
  const uint8_t mask32[4] = {255, 255, 255, 255};
  TEST_ASSERT_FALSE(recon::ipPorIndice(local, mask32, 1, ip));
}

static void test_recv_nao_bloqueante(void) {
  TEST_ASSERT_TRUE(recon::erroRecvTemporario(EAGAIN));
  TEST_ASSERT_TRUE(recon::erroRecvTemporario(EWOULDBLOCK));
  TEST_ASSERT_FALSE(recon::erroRecvTemporario(ECONNRESET));
}

static void test_http(void) {
  char req[160];
  size_t n = recon::sondaHttp(req, sizeof req, "192.168.1.9");
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_NOT_NULL(strstr(req, "GET / HTTP/1.0\r\n"));
  TEST_ASSERT_NOT_NULL(strstr(req, "Host: 192.168.1.9\r\n"));
  TEST_ASSERT_EQUAL_UINT(0, recon::sondaHttp(req, 10, "x"));
  char srv[32], tit[48];
  const char *resp = "HTTP/1.1 200 OK\r\nserver:  nginx/1.18\r\nContent-Type: text/html\r\n\r\n"
                     "<html><head><TiTlE>  Roteador   da casa  </TiTlE></head></html>";
  TEST_ASSERT_TRUE(recon::extraiBannerHttp(resp, strlen(resp), srv, sizeof srv, tit, sizeof tit));
  TEST_ASSERT_EQUAL_STRING("nginx/1.18", srv);
  TEST_ASSERT_EQUAL_STRING("Roteador da casa", tit);
  TEST_ASSERT_TRUE(recon::extraiBannerHttp("HTTP/1.0 404\nServer: x\n", 23, srv, sizeof srv, tit, sizeof tit));
  TEST_ASSERT_EQUAL_STRING("x", srv); TEST_ASSERT_EQUAL_STRING("", tit);
  TEST_ASSERT_FALSE(recon::extraiBannerHttp("nada", 4, srv, sizeof srv, tit, sizeof tit));
  TEST_ASSERT_EQUAL_STRING("", srv);
  char ctrl[] = "Server: a\x01" "b  c \r\n";
  TEST_ASSERT_TRUE(recon::extraiBannerHttp(ctrl, sizeof ctrl - 1, srv, sizeof srv, tit, sizeof tit));
  TEST_ASSERT_EQUAL_STRING("a b c", srv);
}

static void test_mdns(void) {
  uint8_t q[160];
  size_t qn = recon::consultaMdns(q, sizeof q, 0x1234, "_http._tcp.local");
  TEST_ASSERT_EQUAL_UINT(12 + 6 + 5 + 6 + 1 + 4, qn);
  TEST_ASSERT_EQUAL_HEX8(0x12, q[0]); TEST_ASSERT_EQUAL_HEX8(1, q[5]);
  TEST_ASSERT_EQUAL_HEX8(5, q[12]); TEST_ASSERT_EQUAL_MEMORY("_http", q + 13, 5);
  TEST_ASSERT_EQUAL_HEX8(0x80, q[qn - 2]); TEST_ASSERT_EQUAL_HEX8(1, q[qn - 1]);
  TEST_ASSERT_EQUAL_UINT(0, recon::consultaMdns(q, 10, 1, "_http._tcp.local"));
  TEST_ASSERT_EQUAL_UINT(0, recon::consultaMdns(q, sizeof q, 1, ".."));

  // resposta: pergunta + PTR com nome comprimido + A
  uint8_t pkt[256]; memset(pkt, 0, sizeof pkt);
  pkt[2] = 0x84; pkt[3] = 0x00; pkt[5] = 1; pkt[6] = 3;
  size_t p = 12;
  memcpy(pkt + p, q + 12, qn - 12); p += qn - 12;
  pkt[p++] = 0xC0; pkt[p++] = 0x0C;                 // PTR aponta para pergunta
  pkt[p++] = 0; pkt[p++] = 12; pkt[p++] = 0; pkt[p++] = 1;
  pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 120;
  size_t rdl = p; p += 2;                           // rdlength depois
  uint8_t nome[] = {8, 'I', 'm', 'p', 'r', 'e', 's', 's', 'a', 5, '_', 'h', 't', 't', 'p', 4, '_', 't', 'c', 'p', 5, 'l', 'o', 'c', 'a', 'l', 0};
  size_t nomeOff = p; memcpy(pkt + p, nome, sizeof nome); p += sizeof nome;
  pkt[rdl] = (uint8_t)((sizeof nome) >> 8); pkt[rdl + 1] = (uint8_t)sizeof nome;
  pkt[p++] = 0xC0; pkt[p++] = 0x0C;                 // SRV
  pkt[p++] = 0; pkt[p++] = 33; pkt[p++] = 0; pkt[p++] = 1;
  pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 60;
  pkt[p++] = 0; pkt[p++] = 8; pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 0;
  pkt[p++] = 0x1F; pkt[p++] = 0x90; pkt[p++] = 0xC0; pkt[p++] = (uint8_t)nomeOff;
  pkt[p++] = 0xC0; pkt[p++] = 0x0C;                 // A
  pkt[p++] = 0; pkt[p++] = 1; pkt[p++] = 0; pkt[p++] = 1;
  pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 0; pkt[p++] = 60;
  pkt[p++] = 0; pkt[p++] = 4; pkt[p++] = 192; pkt[p++] = 168; pkt[p++] = 1; pkt[p++] = 9;
  recon::MdnsInfo info;
  TEST_ASSERT_EQUAL_UINT8(3, recon::analisaMdns(pkt, p, info));
  TEST_ASSERT_EQUAL_STRING("Impressa._http._tcp.local", info.nome);
  TEST_ASSERT_EQUAL_STRING("192.168.1.9", info.ip);
  TEST_ASSERT_EQUAL_STRING("_http._tcp.local", info.servico);
  TEST_ASSERT_EQUAL_UINT16(8080, info.porta);
  pkt[2] = 0x00;
  TEST_ASSERT_EQUAL_UINT8(0, recon::analisaMdns(pkt, p, info));
  TEST_ASSERT_EQUAL_UINT8(0, recon::analisaMdns(pkt, 8, info));
  // ponteiro em loop nao pode travar
  uint8_t loop[20] = {}; loop[2] = 0x84; loop[5] = 1; loop[12] = 0xC0; loop[13] = 0x0C;
  TEST_ASSERT_EQUAL_UINT8(0, recon::analisaMdns(loop, sizeof loop, info));
  size_t dep = 0; char saida[32];
  TEST_ASSERT_FALSE(recon::nomeDns(loop, sizeof loop, 12, dep, saida, sizeof saida));
}

static void test_http_superficie(void) {
  char req[240];
  TEST_ASSERT_GREATER_THAN(0, recon::sondaHttpMetodo(req, sizeof req, "OPTIONS", "192.168.1.9", "/"));
  TEST_ASSERT_NOT_NULL(strstr(req, "OPTIONS / HTTP/1.0\r\n"));
  TEST_ASSERT_GREATER_THAN(0, recon::sondaHttpMetodo(req, sizeof req, "HEAD", "alvo.local", "/admin"));
  TEST_ASSERT_NOT_NULL(strstr(req, "HEAD /admin HTTP/1.0\r\n"));
  TEST_ASSERT_EQUAL(0, recon::sondaHttpMetodo(req, sizeof req, "POST", "alvo.local", "/"));
  TEST_ASSERT_EQUAL(0, recon::sondaHttpMetodo(req, sizeof req, "GET", "alvo.local\r\nX: y", "/"));
  TEST_ASSERT_EQUAL(0, recon::sondaHttpMetodo(req, sizeof req, "GET", "alvo.local", "admin"));
  const char *resp = "HTTP/1.1 301 Moved\r\nServer: nginx/1.24\r\nAllow: GET, HEAD, OPTIONS\r\nContent-Length: 1234\r\nLocation: https://alvo.local/login\r\n\r\n<title>Painel</title>";
  recon::HttpInfo info;
  TEST_ASSERT_TRUE(recon::analisaHttpInfo(resp, strlen(resp), info));
  TEST_ASSERT_EQUAL_UINT16(301, info.status); TEST_ASSERT_EQUAL_STRING("nginx/1.24", info.server);
  TEST_ASSERT_EQUAL_STRING("GET, HEAD, OPTIONS", info.allow); TEST_ASSERT_EQUAL_STRING("Painel", info.titulo);
  TEST_ASSERT_EQUAL_UINT32(1234, info.tamanho); TEST_ASSERT_TRUE(info.temTamanho); TEST_ASSERT_TRUE(info.https);
  TEST_ASSERT_FALSE(recon::analisaHttpInfo("nada", 4, info));
  TEST_ASSERT_FALSE(recon::analisaHttpInfo("HTTP/1.1 20x OK\r\n", 17, info));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_portas);
  RUN_TEST(test_subrede);
  RUN_TEST(test_recv_nao_bloqueante);
  RUN_TEST(test_http);
  RUN_TEST(test_mdns); RUN_TEST(test_http_superficie);
  return UNITY_END();
}
