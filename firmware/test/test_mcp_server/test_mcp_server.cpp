#include <unity.h>
#include <string.h>
#include "mcp_server.h"

void setUp(void) {}
void tearDown(void) {}

static void test_initialize(void) {
  const char *j = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{},\"clientInfo\":{\"name\":\"test\",\"version\":\"1\"}}}";
  mcp::Pedido p; TEST_ASSERT_TRUE(mcp::analisa(j, strlen(j), p));
  TEST_ASSERT_TRUE(p.temId); TEST_ASSERT_EQUAL_STRING("1", p.id); TEST_ASSERT_EQUAL_STRING("initialize", p.metodo); TEST_ASSERT_EQUAL_STRING("2025-06-18", p.protocolo);
}

static void test_tools_call(void) {
  const char *j = "{\"id\":\"abc\",\"method\":\"tools/call\",\"jsonrpc\":\"2.0\",\"params\":{\"name\":\"logs_read\",\"arguments\":{\"offset\":512,\"limit\":1024,\"name\":\"nao_troca\",\"uri\":\"nao_troca\"}}}";
  mcp::Pedido p; TEST_ASSERT_TRUE(mcp::analisa(j, strlen(j), p));
  TEST_ASSERT_EQUAL_STRING("\"abc\"", p.id); TEST_ASSERT_EQUAL_STRING("tools/call", p.metodo); TEST_ASSERT_EQUAL_STRING("logs_read", p.nome);
  TEST_ASSERT_EQUAL_UINT32(512, p.offset); TEST_ASSERT_EQUAL_UINT32(1024, p.limite);
}

static void test_eventos_read(void) {
  const char *j = "{\"jsonrpc\":\"2.0\",\"id\":10,\"method\":\"tools/call\",\"params\":{\"name\":\"events_read\",\"arguments\":{\"depois\":41,\"limit\":8}}}";
  mcp::Pedido p; TEST_ASSERT_TRUE(mcp::analisa(j, strlen(j), p));
  TEST_ASSERT_EQUAL_STRING("events_read", p.nome); TEST_ASSERT_EQUAL_UINT32(41, p.depois); TEST_ASSERT_EQUAL_UINT32(8, p.limite);
}

static void test_resource(void) {
  const char *j = "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"resources/read\",\"params\":{\"uri\":\"cyberdeck://logs/bateria.csv\"}}";
  mcp::Pedido p; TEST_ASSERT_TRUE(mcp::analisa(j, strlen(j), p)); TEST_ASSERT_EQUAL_STRING("cyberdeck://logs/bateria.csv", p.uri);
  const char *n = "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}";
  mcp::Pedido aviso; TEST_ASSERT_TRUE(mcp::analisa(n, strlen(n), aviso)); TEST_ASSERT_FALSE(aviso.temId); TEST_ASSERT_EQUAL_STRING("notifications/initialized", aviso.metodo);
}

static void test_json_invalido(void) {
  mcp::Pedido p;
  const char *ruim[] = {"", "{}", "[]", "{\"jsonrpc\":\"1.0\",\"id\":1,\"method\":\"ping\"}",
    "{\"jsonrpc\":\"2.0\",\"id\":1}", "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"}lixo",
    "{\"jsonrpc\":\"2.0\",\"id\":true,\"method\":\"ping\"}", "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"arguments\":{\"offset\":-1}}}"};
  for (auto j : ruim) { p = {}; TEST_ASSERT_FALSE(mcp::analisa(j, strlen(j), p)); }
}

static void test_campos_desconhecidos(void) {
  const char *j = "{\"jsonrpc\":\"2.0\",\"id\":0,\"method\":\"ping\",\"extra\":[null,true,-1.2e3,{\"x\":\"a\\u0041\"}],\"params\":{}}";
  mcp::Pedido p; TEST_ASSERT_TRUE(mcp::analisa(j, strlen(j), p)); TEST_ASSERT_EQUAL_STRING("0", p.id); TEST_ASSERT_EQUAL_STRING("ping", p.metodo);
}

static void test_metodos(void) {
  const char *metodos[] = {"ping", "resources/list", "tools/list"};
  for (auto metodo : metodos) {
    char j[160]; snprintf(j, sizeof j, "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"%s\"}", metodo);
    mcp::Pedido p; TEST_ASSERT_TRUE(mcp::analisa(j, strlen(j), p)); TEST_ASSERT_EQUAL_STRING(metodo, p.metodo); TEST_ASSERT_EQUAL_STRING("7", p.id);
  }
}

static void test_fatias(void) {
  char out[5] = {}; mcp::Fatia f{out, 4, 0, 2, 0};
  TEST_ASSERT_TRUE(mcp::fatiaBloco((const uint8_t *)"ab", 2, &f));
  TEST_ASSERT_TRUE(mcp::fatiaBloco((const uint8_t *)"cdef", 4, &f));
  TEST_ASSERT_EQUAL_UINT(4, f.n); TEST_ASSERT_EQUAL_MEMORY("cdef", out, 4);
  f = {out, 4, 0, 20, 0}; TEST_ASSERT_TRUE(mcp::fatiaBloco((const uint8_t *)"abc", 3, &f)); TEST_ASSERT_EQUAL_UINT(0, f.n);
  f = {out, 4, 0, 0, 0}; mcp::fatiaBloco((const uint8_t *)"abcdef", 6, &f); TEST_ASSERT_EQUAL_UINT(4, f.n); TEST_ASSERT_EQUAL_MEMORY("abcd", out, 4);
}

static void test_redes_json(void) {
  uint8_t a[6] = {0x02, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE}, b[6] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15};
  mcp::RedeInfo redes[] = {{"Casa \"IoT\"", -50, 6, a, false, true}, {"Aberta", -80, 11, b, true, false}};
  char out[1024]; size_t n = mcp::redesJson(out, sizeof out, false, 4, 12, redes, 2); TEST_ASSERT_EQUAL_CHAR(0, out[n]); TEST_ASSERT_EQUAL_UINT(strlen(out), n);
  TEST_ASSERT_TRUE(strstr(out, "\"offset\":4,\"total\":12"));
  TEST_ASSERT_TRUE(strstr(out, "\"ssid\":\"Casa \\\"IoT\\\"\""));
  TEST_ASSERT_TRUE(strstr(out, "\"bssid\":\"02:AA:BB:CC:DD:EE\"")); TEST_ASSERT_TRUE(strstr(out, "\"bssid\":\"10:11:12:13:14:15\""));
  TEST_ASSERT_TRUE(strstr(out, "\"aberta\":false,\"conectada\":true")); TEST_ASSERT_TRUE(strstr(out, "\"aberta\":true,\"conectada\":false"));
  TEST_ASSERT_EQUAL_UINT(0, mcp::redesJson(out, 32, false, 0, 0, redes, 2));
}

static void test_initialize_resposta(void) {
  char out[512]; memset(out, 0xA5, sizeof out);
  size_t n = mcp::initializeJson(out, sizeof out, "2025-06-18", "1.14.1");
  TEST_ASSERT_EQUAL_CHAR(0, out[n]); TEST_ASSERT_EQUAL_UINT(strlen(out), n);
  TEST_ASSERT_EQUAL_STRING("{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{\"resources\":{},\"tools\":{}},\"serverInfo\":{\"name\":\"cyberdeck\",\"version\":\"1.14.1\"}}", out);
  mcp::Pedido p = {}; p.temId = true; strcpy(p.id, "1"); mcp::Saida o; mcp::comeca(o, out + 256, 256, p); mcp::resultado(o, out);
  TEST_ASSERT_EQUAL_CHAR(0, out[256 + o.n]);
  TEST_ASSERT_EQUAL_UINT(strlen(out + 256), o.n); TEST_ASSERT_TRUE(strstr(out + 256, "\"serverInfo\":{\"name\":\"cyberdeck\",\"version\":\"1.14.1\"}"));
}

static void test_respostas(void) {
  char out[512]; mcp::Pedido p = {}; p.temId = true; strcpy(p.id, "\"a\""); mcp::Saida o;
  mcp::comeca(o, out, sizeof out, p); mcp::resultado(o, "{}"); TEST_ASSERT_EQUAL_STRING("{\"jsonrpc\":\"2.0\",\"id\":\"a\",\"result\":{}}", out);
  mcp::comeca(o, out, sizeof out, p); mcp::textoResultado(o, "linha 1\n\"ok\""); TEST_ASSERT_TRUE(o.ok);
  TEST_ASSERT_TRUE(strstr(out, "\"text\":\"linha 1\\n\\\"ok\\\"\""));
  mcp::comeca(o, out, sizeof out, p); mcp::recursoResultado(o, "cyberdeck://status", "application/json", "{\"v\":\"1\"}");
  TEST_ASSERT_TRUE(strstr(out, "\"mimeType\":\"application/json\"")); TEST_ASSERT_TRUE(strstr(out, "\\\"v\\\":\\\"1\\\""));
  mcp::erro(o, out, sizeof out, p, -32601, "não encontrado"); TEST_ASSERT_TRUE(strstr(out, "\"code\":-32601"));
  char pequeno[24]; mcp::comeca(o, pequeno, sizeof pequeno, p); mcp::resultado(o, "{}"); TEST_ASSERT_FALSE(o.ok);
}

int main(int, char **) {
  UNITY_BEGIN(); RUN_TEST(test_initialize); RUN_TEST(test_tools_call); RUN_TEST(test_eventos_read); RUN_TEST(test_resource);
  RUN_TEST(test_json_invalido); RUN_TEST(test_campos_desconhecidos); RUN_TEST(test_metodos); RUN_TEST(test_fatias); RUN_TEST(test_redes_json); RUN_TEST(test_initialize_resposta); RUN_TEST(test_respostas); return UNITY_END();
}
