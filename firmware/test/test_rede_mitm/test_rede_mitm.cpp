#include <unity.h>
#include <string.h>
#include "rede_mitm.h"

using namespace remitm;
void setUp(void) {}
void tearDown(void) {}

static const uint8_t GW[6] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15};
static const uint8_t ALVO[6] = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25};
static const uint8_t DECK[6] = {0x02, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE};
static const uint8_t IP_ALVO[4] = {192, 168, 1, 50};
static const uint8_t IP_GW[4] = {192, 168, 1, 1};

static size_t consulta(uint8_t *f, const char *nome = "LaB.Example", uint16_t tipo = 1) {
  memset(f, 0, 600); memcpy(f, DECK, 6); memcpy(f + 6, ALVO, 6); wr16(f + 12, 0x0800);
  uint8_t *ip = f + 14; ip[0] = 0x45; wr16(ip + 4, 0x4321); ip[8] = 64; ip[9] = 17;
  memcpy(ip + 12, IP_ALVO, 4); const uint8_t dnsIp[4] = {8, 8, 8, 8}; memcpy(ip + 16, dnsIp, 4);
  uint8_t *udp = ip + 20, *dns = udp + 8; wr16(udp, 12345); wr16(udp + 2, 53);
  wr16(dns, 0x1234); wr16(dns + 2, 0x0100); wr16(dns + 4, 1);
  size_t p = 12;
  while (*nome) {
    const char *fim = strchr(nome, '.'); size_t l = fim ? (size_t)(fim - nome) : strlen(nome);
    dns[p++] = (uint8_t)l; memcpy(dns + p, nome, l); p += l; nome += l; if (*nome == '.') nome++;
  }
  dns[p++] = 0; wr16(dns + p, tipo); wr16(dns + p + 2, 1); p += 4;
  wr16(udp + 4, (uint16_t)(8 + p)); wr16(ip + 2, (uint16_t)(20 + 8 + p)); wr16(ip + 10, checksumIp(ip, 20));
  return 14 + 20 + 8 + p;
}

static void test_ip(void) {
  uint8_t ip[4]; TEST_ASSERT_TRUE(textoIp("192.168.1.50", ip)); TEST_ASSERT_EQUAL_MEMORY(IP_ALVO, ip, 4);
  TEST_ASSERT_FALSE(textoIp("192.168.1", ip)); TEST_ASSERT_FALSE(textoIp("192.168.1.256", ip));
  TEST_ASSERT_FALSE(textoIp("192.168.1.2x", ip)); TEST_ASSERT_FALSE(textoIp("", ip));
  const uint8_t mask[4] = {255, 255, 255, 0}; TEST_ASSERT_TRUE(mesmaSubrede(IP_ALVO, IP_GW, mask));
  const uint8_t fora[4] = {192, 168, 2, 50}; TEST_ASSERT_FALSE(mesmaSubrede(fora, IP_GW, mask));
  const uint8_t local[4] = {192, 168, 1, 20};
  TEST_ASSERT_TRUE(alvoMitmValido(IP_ALVO, local, IP_GW, mask));
  TEST_ASSERT_FALSE(alvoMitmValido(IP_GW, local, IP_GW, mask));
  TEST_ASSERT_FALSE(alvoMitmValido(local, local, IP_GW, mask));
  TEST_ASSERT_FALSE(alvoMitmValido(fora, local, IP_GW, mask));
  TEST_ASSERT_TRUE(ipUnicast(IP_ALVO)); const uint8_t multi[4] = {224, 0, 0, 1}; TEST_ASSERT_FALSE(ipUnicast(multi));
  TEST_ASSERT_TRUE(aprendeMacPermitido(true, ALVO, DECK));
  TEST_ASSERT_FALSE(aprendeMacPermitido(false, ALVO, DECK));
  TEST_ASSERT_FALSE(aprendeMacPermitido(true, DECK, DECK));
  const uint8_t bc[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  TEST_ASSERT_FALSE(aprendeMacPermitido(true, bc, DECK));
  char dom[32] = "LaB.Example."; TEST_ASSERT_TRUE(normalizaDominio(dom)); TEST_ASSERT_EQUAL_STRING("lab.example", dom);
  strcpy(dom, ".lab"); TEST_ASSERT_FALSE(normalizaDominio(dom)); strcpy(dom, "lab..x"); TEST_ASSERT_FALSE(normalizaDominio(dom));
  strcpy(dom, "-lab"); TEST_ASSERT_FALSE(normalizaDominio(dom)); strcpy(dom, "lab-"); TEST_ASSERT_FALSE(normalizaDominio(dom));
}

static void test_arp(void) {
  uint8_t f[42]; TEST_ASSERT_EQUAL_UINT(42, montaArp(f, sizeof f, ALVO, DECK, IP_GW, ALVO, IP_ALVO));
  TEST_ASSERT_EQUAL_MEMORY(ALVO, f, 6); TEST_ASSERT_EQUAL_MEMORY(DECK, f + 6, 6); TEST_ASSERT_EQUAL_HEX16(0x0806, rd16(f + 12));
  TEST_ASSERT_EQUAL_HEX16(2, rd16(f + 20)); TEST_ASSERT_EQUAL_MEMORY(IP_GW, f + 28, 4);
  uint8_t mac[6], ip[4]; TEST_ASSERT_TRUE(analisaArp(f, sizeof f, mac, ip)); TEST_ASSERT_EQUAL_MEMORY(DECK, mac, 6); TEST_ASSERT_EQUAL_MEMORY(IP_GW, ip, 4);
  TEST_ASSERT_FALSE(analisaArp(f, 41, mac, ip)); f[20] = 0; f[21] = 1; TEST_ASSERT_FALSE(analisaArp(f, sizeof f, mac, ip));
  TEST_ASSERT_EQUAL_UINT(42, montaArp(f, sizeof f, ALVO, DECK, IP_ALVO, ALVO, IP_GW, true));
  TEST_ASSERT_EQUAL_HEX8(0xFF, f[0]); TEST_ASSERT_EQUAL_HEX16(1, rd16(f + 20)); TEST_ASSERT_EQUAL_HEX8(0, f[32]);
  TEST_ASSERT_EQUAL_UINT(0, montaArp(f, 41, ALVO, DECK, IP_ALVO, ALVO, IP_GW));
}

static void test_consulta_dns(void) {
  uint8_t f[600]; size_t n = consulta(f); Consulta c; char nome[64];
  TEST_ASSERT_TRUE(analisaConsulta(f, n, c, nome, sizeof nome)); TEST_ASSERT_EQUAL_STRING("lab.example", nome);
  TEST_ASSERT_EQUAL_UINT16(12345, c.porta); TEST_ASSERT_EQUAL_UINT16(0x4321, c.ipId); TEST_ASSERT_EQUAL_UINT(c.fimPergunta, n);
  TEST_ASSERT_FALSE(analisaConsulta(f, n - 1, c)); TEST_ASSERT_FALSE(analisaConsulta(f, 20, c));
  f[14 + 7] = 1; TEST_ASSERT_FALSE(analisaConsulta(f, n, c));
  n = consulta(f, "lab.example", 28); TEST_ASSERT_FALSE(analisaConsulta(f, n, c));
  n = consulta(f); f[c.dns + 12] = 0xC0; f[c.dns + 13] = 0x0C; TEST_ASSERT_FALSE(analisaConsulta(f, n, c));
  TEST_ASSERT_FALSE(analisaConsulta(f, n, c, nome, 3));
}

static void test_resposta_dns(void) {
  uint8_t f[600], out[600]; size_t n = consulta(f); Consulta c; TEST_ASSERT_TRUE(analisaConsulta(f, n, c));
  const uint8_t falso[4] = {192, 168, 1, 20}; size_t r = respostaDnsA(out, sizeof out, f, n, c, falso, ALVO, DECK);
  TEST_ASSERT_EQUAL_UINT(n + 16, r); TEST_ASSERT_EQUAL_MEMORY(ALVO, out, 6); TEST_ASSERT_EQUAL_MEMORY(DECK, out + 6, 6);
  const uint8_t *ip = out + 14, *udp = ip + 20, *dns = udp + 8;
  TEST_ASSERT_EQUAL_HEX8(0x45, ip[0]); TEST_ASSERT_EQUAL_HEX16(r - 14, rd16(ip + 2)); TEST_ASSERT_EQUAL_HEX16(0, checksumIp(ip, 20));
  TEST_ASSERT_EQUAL_MEMORY(f + 14 + 16, ip + 12, 4); TEST_ASSERT_EQUAL_MEMORY(IP_ALVO, ip + 16, 4);
  TEST_ASSERT_EQUAL_HEX16(53, rd16(udp)); TEST_ASSERT_EQUAL_HEX16(12345, rd16(udp + 2)); TEST_ASSERT_EQUAL_HEX16(0, rd16(udp + 6));
  TEST_ASSERT_EQUAL_HEX16(0x1234, rd16(dns)); TEST_ASSERT_EQUAL_HEX16(0x8180, rd16(dns + 2)); TEST_ASSERT_EQUAL_HEX16(1, rd16(dns + 6));
  TEST_ASSERT_EQUAL_MEMORY(f + c.dns + 12, dns + 12, c.fimPergunta - c.dns - 12);
  const uint8_t *a = dns + c.fimPergunta - c.dns; TEST_ASSERT_EQUAL_HEX16(0xC00C, rd16(a)); TEST_ASSERT_EQUAL_HEX16(60, rd16(a + 8)); TEST_ASSERT_EQUAL_MEMORY(falso, a + 12, 4);
  TEST_ASSERT_EQUAL_UINT(0, respostaDnsA(out, r - 1, f, n, c, falso, ALVO, DECK));
}

static void test_ethernet(void) {
  uint8_t f[14] = {}; reescreveEthernet(f, sizeof f, GW, DECK);
  TEST_ASSERT_EQUAL_MEMORY(GW, f, 6); TEST_ASSERT_EQUAL_MEMORY(DECK, f + 6, 6); reescreveEthernet(f, 13, ALVO, DECK);
  TEST_ASSERT_EQUAL_MEMORY(GW, f, 6);
}

static size_t httpPacote(uint8_t *f, const char *req) {
  memset(f, 0, 600); memcpy(f, DECK, 6); memcpy(f + 6, ALVO, 6); wr16(f + 12, 0x0800);
  uint8_t *ip = f + 14; ip[0] = 0x45; ip[8] = 64; ip[9] = 6;
  memcpy(ip + 12, IP_ALVO, 4); const uint8_t srv[4] = {192, 168, 1, 9}; memcpy(ip + 16, srv, 4);
  uint8_t *tcp = ip + 20; wr16(tcp, 40000); wr16(tcp + 2, 80); tcp[12] = 5 << 4;   // header 20 bytes
  size_t rn = strlen(req); memcpy(tcp + 20, req, rn);
  wr16(ip + 2, (uint16_t)(20 + 20 + rn)); wr16(ip + 10, checksumIp(ip, 20));
  return 14 + 40 + rn;
}

static void test_http(void) {
  uint8_t f[600]; HttpObs o;
  const char *post = "POST /login HTTP/1.1\r\nHost: exemplo.test\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: 33\r\n\r\nuser=ana&password=Segredo%211";
  size_t n = httpPacote(f, post);
  TEST_ASSERT_TRUE(analisaHttp(f, n, o));
  TEST_ASSERT_EQUAL_STRING("POST", o.metodo); TEST_ASSERT_EQUAL_STRING("exemplo.test", o.host);
  TEST_ASSERT_EQUAL_STRING("/login", o.caminho); TEST_ASSERT_TRUE(o.login);
  TEST_ASSERT_EQUAL_STRING("ana", o.usuario); TEST_ASSERT_EQUAL_STRING("Segredo!1", o.senha);
  const char *get = "GET /a HTTP/1.1\r\nhost: x.test\r\n\r\n";
  n = httpPacote(f, get); TEST_ASSERT_TRUE(analisaHttp(f, n, o)); TEST_ASSERT_FALSE(o.login); TEST_ASSERT_EQUAL_STRING("x.test", o.host);
  TEST_ASSERT_FALSE(analisaHttp(f, 30, o));
  n = httpPacote(f, get); f[14 + 7] = 1; TEST_ASSERT_FALSE(analisaHttp(f, n, o));   // nao e TCP
  n = httpPacote(f, get); f[14 + 20 + 3] = 0; TEST_ASSERT_FALSE(analisaHttp(f, n, o)); // porta destino != 80
}

static void test_orcamento_drenagem(void) {
  TEST_ASSERT_TRUE(dentroOrcamento(100, 100, 2000));
  TEST_ASSERT_TRUE(dentroOrcamento(100, 2099, 2000));
  TEST_ASSERT_FALSE(dentroOrcamento(100, 2100, 2000));
  uint32_t inicio = UINT32_MAX - 999;
  TEST_ASSERT_TRUE(dentroOrcamento(inicio, 999, 2000));
  TEST_ASSERT_FALSE(dentroOrcamento(inicio, 1000, 2000));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_ip); RUN_TEST(test_arp); RUN_TEST(test_consulta_dns); RUN_TEST(test_resposta_dns); RUN_TEST(test_ethernet);
  RUN_TEST(test_http); RUN_TEST(test_orcamento_drenagem);
  return UNITY_END();
}
