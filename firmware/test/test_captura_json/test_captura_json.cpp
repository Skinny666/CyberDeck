#include <unity.h>
#include <string.h>
#include "captura_json.h"

void setUp() {}
void tearDown() {}

static void test_recon_servicos(void) {
  captura::Resumo r;
  const char *host = "{\"ip\":\"192.168.1.9\",\"mac\":\"AA:BB:CC:DD:EE:FF\",\"portas\":[80,443],\"server\":\"nginx\",\"titulo\":\"Painel\"}";
  TEST_ASSERT_TRUE(captura::resumo(captura::RECON, host, r));
  TEST_ASSERT_EQUAL_STRING("192.168.1.9", r.titulo);
  TEST_ASSERT_EQUAL_STRING("portas 80,443 · nginx", r.detalhe);
  const char *srv = "{\"tipo\":\"http\",\"nome\":\"GET /admin\",\"ip\":\"192.168.1.9\",\"porta\":80,\"detalhe\":\"200 OK\",\"extra\":\"nginx\",\"codigo\":-1}";
  TEST_ASSERT_TRUE(captura::resumo(captura::SERVICOS, srv, r));
  TEST_ASSERT_EQUAL_STRING("GET /admin", r.titulo);
  TEST_ASSERT_EQUAL_STRING("192.168.1.9:80 · 200 OK", r.detalhe);
  const char *mdns = "{\"tipo\":\"mDNS\",\"nome\":\"Impressora.local\",\"ip\":\"192.168.1.8\",\"porta\":80,\"detalhe\":\"_http._tcp.local\",\"extra\":\"\",\"codigo\":-1}";
  TEST_ASSERT_TRUE(captura::resumo(captura::SERVICOS, mdns, r));
  TEST_ASSERT_EQUAL_STRING("Impressora.local", r.titulo);
  TEST_ASSERT_EQUAL_STRING("192.168.1.8:80 · _http._tcp.local", r.detalhe);
  const char *realHttp = "{\"tipo\":\"http\",\"metodo\":\"GET\",\"caminho\":\"/admin\",\"status\":200,\"server\":\"nginx\",\"titulo\":\"\",\"allow\":\"\",\"location\":\"\",\"tamanho\":123,\"limitado\":false,\"timeout\":false}";
  TEST_ASSERT_TRUE(captura::resumo(captura::SERVICOS, realHttp, r));
  TEST_ASSERT_EQUAL_STRING("GET /admin", r.titulo);
  TEST_ASSERT_EQUAL_STRING("200 · nginx", r.detalhe);
  TEST_ASSERT_FALSE(captura::resumo(captura::SERVICOS, "{\"tipo\":\"resumo\",\"achados\":2}", r));
  TEST_ASSERT_FALSE(captura::resumo(captura::SERVICOS, "nada", r));
}

static void test_monitor_dns(void) {
  captura::Resumo r;
  const char *novo = "{\"quando_ms\":3661000,\"ip\":\"192.168.1.50\",\"mac\":\"02:AA:BB:CC:DD:EE\"}";
  TEST_ASSERT_TRUE(captura::resumo(captura::MONITOR, novo, r));
  TEST_ASSERT_EQUAL_STRING("novo 192.168.1.50", r.titulo);
  TEST_ASSERT_EQUAL_STRING("02:AA:BB:CC:DD:EE · 01:01", r.detalhe);
  const char *dns = "{\"quando\":123,\"dominio\":\"lab.test\",\"falso\":true}";
  TEST_ASSERT_TRUE(captura::resumo(captura::DNS, dns, r));
  TEST_ASSERT_EQUAL_STRING("lab.test", r.titulo);
  TEST_ASSERT_EQUAL_STRING("resposta DNS falsa", r.detalhe);
  const char *sessao = "{\"quando\":123,\"alvo\":\"192.168.1.50\",\"dominio\":\"lab.test\",\"tx\":80,\"descartes\":2,\"dns\":4,\"dns_falsos\":1,\"http\":3,\"logins\":1}";
  TEST_ASSERT_TRUE(captura::resumo(captura::DNS, sessao, r));
  TEST_ASSERT_EQUAL_STRING("Sessão MITM", r.titulo);
  TEST_ASSERT_EQUAL_STRING("192.168.1.50 · DNS 4 · HTTP 3 · logins 1", r.detalhe);
  TEST_ASSERT_FALSE(captura::resumo(captura::DNS, "{}", r));
}

static void test_credencial_wps(void) {
  captura::Resumo r;
  const char *cred = "{\"ssid\":\"Café\",\"usuario\":\"ana\",\"senha\":\"segredo\",\"site\":\"Google\",\"quando\":123,\"fonte\":2}";
  TEST_ASSERT_TRUE(captura::resumo(captura::CREDENCIAL, cred, r));
  TEST_ASSERT_EQUAL_STRING("Google", r.titulo);
  TEST_ASSERT_EQUAL_STRING("usuário: ana · senha: segredo", r.detalhe);
  const char *wps = "{\"tipo\":\"wps\",\"msg\":5,\"sta\":\"01:02:03:04:05:06\",\"bssid\":\"AA:BB:CC:DD:EE:FF\",\"quando\":1,\"hex\":\"00\"}";
  TEST_ASSERT_TRUE(captura::resumo(captura::WPS, wps, r));
  TEST_ASSERT_EQUAL_STRING("WPS M5", r.titulo);
  TEST_ASSERT_EQUAL_STRING("AA:BB:CC:DD:EE:FF", r.detalhe);
  const char *eapol = "{\"tipo\":\"eapol\",\"msg\":2,\"pmkid\":true,\"sta\":\"01:02:03:04:05:06\",\"bssid\":\"AA:BB:CC:DD:EE:FF\",\"quando\":1,\"hex\":\"00\"}";
  TEST_ASSERT_TRUE(captura::resumo(captura::WPS, eapol, r));
  TEST_ASSERT_EQUAL_STRING("WPA M2", r.titulo);
  TEST_ASSERT_EQUAL_STRING("AA:BB:CC:DD:EE:FF · PMKID", r.detalhe);
  TEST_ASSERT_FALSE(captura::resumo(captura::CREDENCIAL, "{\"ssid\":\"incompleta\"}", r));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_recon_servicos); RUN_TEST(test_monitor_dns); RUN_TEST(test_credencial_wps);
  return UNITY_END();
}
