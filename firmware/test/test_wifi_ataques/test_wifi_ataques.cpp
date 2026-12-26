#include <unity.h>
#include <string.h>
#include "wifi_ataques.h"

void setUp(void) {}
void tearDown(void) {}

static void test_deauth(void) {
  uint8_t cli[6] = {1, 2, 3, 4, 5, 6}, ap[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}, out[26];
  TEST_ASSERT_EQUAL_UINT(26, wifia::montaDeauth(out, cli, ap));
  TEST_ASSERT_EQUAL_HEX8(0xC0, out[0]);
  TEST_ASSERT_EQUAL_MEMORY(cli, out + 4, 6);
  TEST_ASSERT_EQUAL_MEMORY(ap, out + 10, 6);
  TEST_ASSERT_EQUAL_MEMORY(ap, out + 16, 6);
  TEST_ASSERT_EQUAL_UINT8(7, out[24]);
}

static void test_beacon(void) {
  uint8_t bssid[6] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66}, f[96];
  TEST_ASSERT_EQUAL_UINT(0, wifia::montaBeacon(f, 10, "x", bssid, 6, 1));
  size_t n = wifia::montaBeacon(f, sizeof f, "Cyber Deck", bssid, 6, 0x123);
  TEST_ASSERT_EQUAL_UINT(51 + 10, n);
  TEST_ASSERT_EQUAL_HEX8(0x80, f[0]);
  TEST_ASSERT_EQUAL_HEX8(0xFF, f[4]);
  TEST_ASSERT_EQUAL_MEMORY(bssid, f + 10, 6);
  TEST_ASSERT_EQUAL_MEMORY(bssid, f + 16, 6);
  TEST_ASSERT_EQUAL_UINT16(100, f[32] | f[33] << 8);
  TEST_ASSERT_EQUAL_UINT8(0, f[36]);
  TEST_ASSERT_EQUAL_UINT8(10, f[37]);
  TEST_ASSERT_EQUAL_MEMORY("Cyber Deck", f + 38, 10);
  TEST_ASSERT_EQUAL_UINT8(3, f[n - 3]);
  TEST_ASSERT_EQUAL_UINT8(6, f[n - 1]);
  char grande[40]; memset(grande, 'A', 39); grande[39] = 0;
  TEST_ASSERT_EQUAL_UINT(51 + 32, wifia::montaBeacon(f, sizeof f, grande, bssid, 1, 0));
}

static void test_probe(void) {
  uint8_t p[24 + 2 + 5 + 2 + 3] = {};
  p[0] = 0x40; p[1] = 0;
  uint8_t mac[6] = {0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x11};
  memcpy(p + 10, mac, 6);
  p[24] = 0; p[25] = 5; memcpy(p + 26, "Casa!", 5);
  p[31] = 1; p[32] = 3; p[33] = 0x82; p[34] = 0x84; p[35] = 0x8B;
  uint8_t m[6]; char ssid[16];
  TEST_ASSERT_TRUE(wifia::analisaProbe(p, sizeof p, m, ssid, sizeof ssid));
  TEST_ASSERT_EQUAL_MEMORY(mac, m, 6);
  TEST_ASSERT_EQUAL_STRING("Casa!", ssid);
  p[0] = 0x80;
  TEST_ASSERT_FALSE(wifia::analisaProbe(p, sizeof p, m, ssid, sizeof ssid));
  p[0] = 0x40; uint8_t curto[23] = {};
  TEST_ASSERT_FALSE(wifia::analisaProbe(curto, sizeof curto, m, ssid, sizeof ssid));
  // probe selvagem sem IE de SSID
  uint8_t wild[24] = {}; wild[0] = 0x40;
  TEST_ASSERT_TRUE(wifia::analisaProbe(wild, sizeof wild, m, ssid, sizeof ssid));
  TEST_ASSERT_EQUAL_STRING("", ssid);
}

static void montaEapol(uint8_t *f, size_t cap, uint16_t ki, const uint8_t *kd, uint16_t kdN, bool qos, uint8_t ds) {
  size_t h = qos ? 26 : 24;
  memset(f, 0, cap);
  f[0] = qos ? 0x88 : 0x08; f[1] = ds;
  uint8_t sta[6] = {1, 1, 1, 1, 1, 1}, ap[6] = {2, 2, 2, 2, 2, 2};
  if (ds == 1) { memcpy(f + 4, ap, 6); memcpy(f + 10, sta, 6); }
  else { memcpy(f + 4, sta, 6); memcpy(f + 10, ap, 6); }
  uint8_t *q = f + h;
  q[0] = 0xAA; q[1] = 0xAA; q[2] = 0x03; q[6] = 0x88; q[7] = 0x8E;
  uint8_t *ep = q + 8;
  ep[0] = 2; ep[1] = 3; uint16_t bl = (uint16_t)(95 + kdN);
  ep[2] = (uint8_t)(bl >> 8); ep[3] = (uint8_t)bl;
  ep[4] = 2;
  ep[5] = (uint8_t)(ki >> 8); ep[6] = (uint8_t)ki;
  ep[9] = 1; ep[17] = 2; ep[81] = 3;
  ep[97] = (uint8_t)(kdN >> 8); ep[98] = (uint8_t)kdN;
  if (kdN) memcpy(ep + 99, kd, kdN);
}

static void test_eapol(void) {
  uint8_t f[256]; wifia::Eapol e;
  montaEapol(f, sizeof f, 0x008A, nullptr, 0, true, 1);     // M1 real: pairwise + ack, sem mic
  TEST_ASSERT_TRUE(wifia::analisaEapol(f, 26 + 8 + 4 + 95, e));
  TEST_ASSERT_EQUAL_UINT8(1, e.msg);
  TEST_ASSERT_FALSE(e.pmkid);
  TEST_ASSERT_EQUAL_UINT8(1, e.sta[5]);
  TEST_ASSERT_EQUAL_UINT8(2, e.bssid[5]);
  TEST_ASSERT_EQUAL_UINT8(26 + 8, e.hdrLen);
  TEST_ASSERT_EQUAL_UINT16(99, e.eapolLen);

  montaEapol(f, sizeof f, 0x010A, nullptr, 0, false, 2);     // M2 real: pairwise + mic, sem secure
  TEST_ASSERT_TRUE(wifia::analisaEapol(f, 24 + 8 + 4 + 95, e));
  TEST_ASSERT_EQUAL_UINT8(2, e.msg);
  TEST_ASSERT_EQUAL_UINT8(1, e.sta[5]);
  TEST_ASSERT_EQUAL_UINT8(2, e.bssid[5]);

  montaEapol(f, sizeof f, 0x13CA, nullptr, 0, false, 1);     // M3 real: ack + mic + install
  TEST_ASSERT_TRUE(wifia::analisaEapol(f, 24 + 8 + 4 + 95, e));
  TEST_ASSERT_EQUAL_UINT8(3, e.msg);

  montaEapol(f, sizeof f, 0x030A, nullptr, 0, false, 1);     // M4 real: mic + secure, sem ack
  TEST_ASSERT_TRUE(wifia::analisaEapol(f, 24 + 8 + 4 + 95, e));
  TEST_ASSERT_EQUAL_UINT8(4, e.msg);

  const uint8_t pmkid[22] = {0xDD, 0x14, 0x00, 0x0F, 0xAC, 0x04,
    0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
  montaEapol(f, sizeof f, 0x008A, pmkid, sizeof pmkid, false, 1);
  TEST_ASSERT_TRUE(wifia::analisaEapol(f, 24 + 8 + 4 + 95 + sizeof pmkid, e));
  TEST_ASSERT_EQUAL_UINT8(1, e.msg);
  TEST_ASSERT_TRUE(e.pmkid);
  TEST_ASSERT_EQUAL_MEMORY(pmkid + 6, e.pmkidId, 16);
  montaEapol(f, sizeof f, 0x008A, pmkid, sizeof pmkid - 1, false, 1);
  TEST_ASSERT_TRUE(wifia::analisaEapol(f, 24 + 8 + 4 + 95 + sizeof pmkid - 1, e));
  TEST_ASSERT_FALSE(e.pmkid);
  const uint8_t zeros[16] = {}; TEST_ASSERT_EQUAL_MEMORY(zeros, e.pmkidId, 16);

  montaEapol(f, sizeof f, 0x0022, nullptr, 0, false, 1);     // grupo, nao pairwise
  TEST_ASSERT_FALSE(wifia::analisaEapol(f, 24 + 8 + 4 + 95, e));
  montaEapol(f, sizeof f, 0x008A, nullptr, 0, false, 0);
  TEST_ASSERT_FALSE(wifia::analisaEapol(f, 24 + 8 + 4 + 95, e));
  montaEapol(f, sizeof f, 0x002A, nullptr, 0, false, 1);
  f[24 + 8 + 1] = 0;                                         // nao e EAPOL
  TEST_ASSERT_FALSE(wifia::analisaEapol(f, 24 + 8 + 4 + 95, e));
  TEST_ASSERT_FALSE(wifia::analisaEapol(f, 10, e));
}

static void test_progresso_por_cliente(void) {
  wifia::Eapol a = {}; a.msg = 1; a.sta[0] = 1; a.bssid[0] = 2; a.pmkid = true;
  a.replay[0] = 1; a.nonce[0] = 2; a.mic[0] = 3;
  wifia::ProgressoHandshake hs[wifia::PROGRESSO_CLIENTES];
  wifia::ProgressoHandshake *ha = wifia::acumulaHandshake(hs, wifia::PROGRESSO_CLIENTES, a, 1);
  TEST_ASSERT_TRUE(ha == &hs[0]); TEST_ASSERT_EQUAL_UINT8(1, ha->mask); TEST_ASSERT_TRUE(ha->pmkid);
  wifia::Eapol b = a; b.sta[0] = 3; b.bssid[0] = 4; b.replay[0] = 7; b.pmkid = false;
  wifia::ProgressoHandshake *hb = wifia::acumulaHandshake(hs, wifia::PROGRESSO_CLIENTES, b, 2);
  TEST_ASSERT_TRUE(hb == &hs[1]); TEST_ASSERT_EQUAL_UINT8(1, hb->mask);
  a.msg = 2; ha = wifia::acumulaHandshake(hs, wifia::PROGRESSO_CLIENTES, a, 3);
  TEST_ASSERT_TRUE(ha == &hs[0]); TEST_ASSERT_EQUAL_UINT8(3, ha->mask); TEST_ASSERT_EQUAL_UINT8(1, hb->mask);
  TEST_ASSERT_TRUE(wifia::prontoHandshake(hs, wifia::PROGRESSO_CLIENTES));
  a.msg = 3; wifia::acumulaHandshake(hs, wifia::PROGRESSO_CLIENTES, a, 4);
  TEST_ASSERT_EQUAL_UINT8(7, ha->mask);
  a.msg = 4; wifia::acumulaHandshake(hs, wifia::PROGRESSO_CLIENTES, a, 5);
  TEST_ASSERT_EQUAL_UINT8(15, ha->mask);

  wifia::ProgressoHandshake cheios[wifia::PROGRESSO_CLIENTES];
  wifia::Eapol c = a; c.msg = 1; uint32_t base = UINT32_MAX - 3;
  for (uint8_t i = 0; i < wifia::PROGRESSO_CLIENTES; i++) {
    c.sta[0] = 10 + i;
    TEST_ASSERT_NOT_NULL(wifia::acumulaHandshake(cheios, wifia::PROGRESSO_CLIENTES, c, base + i));
  }
  c.sta[0] = 99;
  wifia::ProgressoHandshake *quinto = wifia::acumulaHandshake(cheios, wifia::PROGRESSO_CLIENTES, c, 2);
  TEST_ASSERT_TRUE(quinto == &cheios[0]); TEST_ASSERT_EQUAL_UINT32(2, quinto->visto);
  TEST_ASSERT_EQUAL_UINT8(99, quinto->sta[0]); TEST_ASSERT_EQUAL_UINT8(1, quinto->mask);
  for (uint8_t i = 1; i < wifia::PROGRESSO_CLIENTES; i++) {
    TEST_ASSERT_EQUAL_UINT8(10 + i, cheios[i].sta[0]); TEST_ASSERT_EQUAL_UINT8(1, cheios[i].mask);
  }
  c.msg = 2;
  TEST_ASSERT_TRUE(wifia::acumulaHandshake(cheios, wifia::PROGRESSO_CLIENTES, c, 3) == quinto);
  TEST_ASSERT_EQUAL_UINT8(3, quinto->mask);
  TEST_ASSERT_TRUE(wifia::prontoHandshake(cheios, wifia::PROGRESSO_CLIENTES));
}

static void montaWps(uint8_t *f, size_t cap, uint8_t eapCode, uint8_t msgWsc, uint8_t ds) {
  memset(f, 0, cap);
  f[0] = 0x08; f[1] = ds;
  uint8_t sta[6] = {3, 1, 1, 1, 1, 1}, ap[6] = {2, 2, 2, 2, 2, 2};
  if (ds == 1) { memcpy(f + 4, ap, 6); memcpy(f + 10, sta, 6); }
  else { memcpy(f + 4, sta, 6); memcpy(f + 10, ap, 6); }
  uint8_t *q = f + 24;
  q[0] = 0xAA; q[1] = 0xAA; q[2] = 0x03; q[6] = 0x88; q[7] = 0x8E;
  uint8_t *ep = q + 8;                                      // EAPOL
  uint8_t *eap = ep + 4;                                    // EAP
  eap[0] = eapCode; eap[1] = 7;                             // code, id
  uint8_t *tlv = eap + 14;                                  // expanded + opcode/flags + TLVs
  // atributo 0x104A (version) len 1 valor 0x10
  tlv[0] = 0x10; tlv[1] = 0x4A; tlv[2] = 0; tlv[3] = 1; tlv[4] = 0x10;
  // atributo 0x1022 (msg type) len 1 valor msgWsc
  tlv[5] = 0x10; tlv[6] = 0x22; tlv[7] = 0; tlv[8] = 1; tlv[9] = msgWsc;
  uint16_t eapLen = 26;                                     // header EAP + expanded + TLVs
  eap[2] = (uint8_t)(eapLen >> 8); eap[3] = (uint8_t)eapLen;
  eap[4] = 0xFE; eap[5] = 0x00; eap[6] = 0x37; eap[7] = 0x2A;
  eap[8] = 0; eap[9] = 0; eap[10] = 0; eap[11] = 1; eap[12] = 1; eap[13] = 0;
  ep[0] = 2; ep[1] = 0;
  ep[2] = (uint8_t)(eapLen >> 8); ep[3] = (uint8_t)eapLen;
}

static void test_wps(void) {
  uint8_t f[128]; wifia::Wps w;
  montaWps(f, sizeof f, 1, 0x04, 1);                        // Request (AP->STA)
  TEST_ASSERT_TRUE(wifia::analisaWps(f, 24 + 8 + 4 + 26, w));
  TEST_ASSERT_EQUAL_UINT8(1, w.eap);
  TEST_ASSERT_EQUAL_UINT8(0x04, w.msgWsc);
  TEST_ASSERT_EQUAL_UINT8(1, w.sta[1]);
  TEST_ASSERT_EQUAL_UINT8(2, w.bssid[5]);
  TEST_ASSERT_EQUAL_UINT8(24 + 8, w.hdrLen);
  TEST_ASSERT_FALSE(wifia::analisaWps(f, 24 + 8 + 4 + 18, w));
  TEST_ASSERT_EQUAL_UINT16(4 + 26, w.eapolLen);
  montaWps(f, sizeof f, 2, 0x05, 2);                        // Response (STA->AP)
  TEST_ASSERT_TRUE(wifia::analisaWps(f, 24 + 8 + 4 + 26, w));
  TEST_ASSERT_EQUAL_UINT8(2, w.eap); TEST_ASSERT_EQUAL_UINT8(0x05, w.msgWsc);
  TEST_ASSERT_EQUAL_UINT8(1, w.sta[5]); TEST_ASSERT_EQUAL_UINT8(2, w.bssid[5]);
  f[24 + 8 + 4 + 8] = 0x05;                                 // vendor type errado -> EAPOL-Key/outro
  TEST_ASSERT_FALSE(wifia::analisaWps(f, 24 + 8 + 4 + 26, w));
  montaWps(f, sizeof f, 1, 0x04, 1); f[24 + 8 + 4 + 5] = 0x01;
  TEST_ASSERT_FALSE(wifia::analisaWps(f, 24 + 8 + 4 + 26, w));
  TEST_ASSERT_FALSE(wifia::analisaWps(f, 10, w));
}

static void test_wps_progresso(void) {
  wifia::ProgressoWps p;
  wifia::acumulaWps(p, 0x04);
  TEST_ASSERT_EQUAL_UINT16(1, p.mask); TEST_ASSERT_EQUAL_UINT8(4, p.ultima);
  wifia::acumulaWps(p, 0x05);
  TEST_ASSERT_EQUAL_UINT16(3, p.mask); TEST_ASSERT_EQUAL_UINT8(5, p.ultima);
  wifia::acumulaWps(p, 0x00);
  TEST_ASSERT_EQUAL_UINT16(3, p.mask); TEST_ASSERT_EQUAL_UINT8(5, p.ultima);
  wifia::ProgressoWps fora;
  wifia::acumulaWps(fora, 0x05); wifia::acumulaWps(fora, 0x04);
  TEST_ASSERT_EQUAL_UINT16(1, fora.mask);
  uint8_t a[6] = {1, 1, 1, 1, 1, 1}, b[6] = {2, 2, 2, 2, 2, 2};
  wifia::ProgressoWps q;
  wifia::acumulaWps(q, 0x04, a, a);
  wifia::acumulaWps(q, 0x05, b, b);
  TEST_ASSERT_EQUAL_UINT16(2, q.mask);
  wifia::acumulaWps(q, 0x04, b, b); wifia::acumulaWps(q, 0x05, b, b);
  TEST_ASSERT_EQUAL_UINT16(3, q.mask);
  wifia::ProgressoWps ps[wifia::PROGRESSO_CLIENTES];
  wifia::acumulaWps(ps, wifia::PROGRESSO_CLIENTES, 0x04, a, a, 1);
  wifia::acumulaWps(ps, wifia::PROGRESSO_CLIENTES, 0x04, b, b, 2);
  wifia::ProgressoWps *pa = wifia::acumulaWps(ps, wifia::PROGRESSO_CLIENTES, 0x05, a, a, 3);
  TEST_ASSERT_TRUE(pa == &ps[0]); TEST_ASSERT_EQUAL_UINT16(3, pa->mask);
  TEST_ASSERT_EQUAL_UINT16(1, ps[1].mask);
  TEST_ASSERT_EQUAL_UINT16(3, wifia::mascaraWps(ps, wifia::PROGRESSO_CLIENTES));
}

static void test_fila_cheia_nao_bloqueia_handshake(void) {
  wifia::Eapol e = {}; e.msg = 1; e.sta[0] = 1; e.bssid[0] = 2;
  e.replay[0] = 1; e.nonce[0] = 2; e.mic[0] = 3;
  wifia::ProgressoHandshake h = {};
  wifia::AcaoCaptura acao = wifia::acaoCaptura(false, true, 8, 8);
  TEST_ASSERT_TRUE(acao.progresso); TEST_ASSERT_FALSE(acao.enfileira);
  if (acao.progresso) wifia::acumulaHandshake(h, e);
  TEST_ASSERT_EQUAL_UINT8(1, h.mask); TEST_ASSERT_FALSE(wifia::prontoHandshake(h));
  e.msg = 2; acao = wifia::acaoCaptura(false, true, 8, 8);
  TEST_ASSERT_TRUE(acao.progresso); TEST_ASSERT_FALSE(acao.enfileira);
  if (acao.progresso) wifia::acumulaHandshake(h, e);
  TEST_ASSERT_TRUE(wifia::prontoHandshake(h));
  acao = wifia::acaoCaptura(false, true, 7, 8);
  TEST_ASSERT_TRUE(acao.progresso); TEST_ASSERT_TRUE(acao.enfileira);
  acao = wifia::acaoCaptura(true, true, 0, 8);
  TEST_ASSERT_FALSE(acao.progresso); TEST_ASSERT_FALSE(acao.enfileira);
  acao = wifia::acaoCaptura(false, false, 0, 8);
  TEST_ASSERT_FALSE(acao.progresso); TEST_ASSERT_FALSE(acao.enfileira);
}

static size_t poeIe(uint8_t *f, size_t n, uint8_t tag, const uint8_t *v, size_t l) {
  f[n++] = tag; f[n++] = (uint8_t)l; memcpy(f + n, v, l); return n + l;
}

static void test_info_beacon(void) {
  uint8_t f[256]; size_t n = 36;
  memset(f, 0, sizeof f); f[0] = 0x80; f[34] = 0x11; f[35] = 0x00;   // ESS + privacy
  n = poeIe(f, n, 0, (const uint8_t *)"Lab", 3);
  const uint8_t rsn[] = {1, 0, 0x00, 0x0F, 0xAC, 4, 1, 0, 0x00, 0x0F, 0xAC, 4, 1, 0, 0x00, 0x0F, 0xAC, 8, 0x80, 0x00};
  n = poeIe(f, n, 48, rsn, sizeof rsn);
  const uint8_t wps[] = {0x00, 0x50, 0xF2, 0x04, 0x10, 0x4A, 0x00, 0x01, 0x10, 0x10, 0x57, 0x00, 0x01, 0x01};
  n = poeIe(f, n, 221, wps, sizeof wps);
  wifia::Info info; char ssid[33];
  TEST_ASSERT_TRUE(wifia::analisaBeacon(f, n, info, ssid, sizeof ssid));
  TEST_ASSERT_EQUAL_STRING("Lab", ssid);
  TEST_ASSERT_TRUE(info.privada); TEST_ASSERT_TRUE(info.rsn); TEST_ASSERT_FALSE(info.wpa);
  TEST_ASSERT_TRUE(info.wpa3); TEST_ASSERT_TRUE(info.pmfCap); TEST_ASSERT_FALSE(info.pmfReq);
  TEST_ASSERT_TRUE(info.wps); TEST_ASSERT_TRUE(info.wpsLocked);
  f[0] = 0x40; TEST_ASSERT_FALSE(wifia::analisaBeacon(f, n, info, ssid, sizeof ssid));
  f[0] = 0x80; TEST_ASSERT_FALSE(wifia::analisaBeacon(f, 35, info, ssid, sizeof ssid));
}

static void test_limite_eapol(void) {
  TEST_ASSERT_FALSE(wifia::tamanhoEapolValido(0));
  TEST_ASSERT_TRUE(wifia::tamanhoEapolValido(1024));
  TEST_ASSERT_FALSE(wifia::tamanhoEapolValido(1025));
  uint8_t dados[wifia::EAPOL_MAX_DADOS], frame[8 + 24 + 8 + wifia::EAPOL_MAX_DADOS];
  for (size_t i = 0; i < sizeof dados; i++) dados[i] = (uint8_t)i;
  uint8_t sta[6] = {1, 2, 3, 4, 5, 6}, ap[6] = {6, 5, 4, 3, 2, 1};
  size_t n = wifia::montaPcapEapol(frame, sizeof frame, sta, ap, true, dados, 600);
  TEST_ASSERT_EQUAL_UINT(8 + 24 + 8 + 600, n); TEST_ASSERT_EQUAL_UINT8(dados[599], frame[n - 1]);
  n = wifia::montaPcapEapol(frame, sizeof frame, sta, ap, true, dados, sizeof dados);
  TEST_ASSERT_EQUAL_UINT(sizeof frame, n); TEST_ASSERT_EQUAL_MEMORY(dados, frame + 40, sizeof dados);
}

static void test_pcap_e_hashcat(void) {
  uint8_t sta[6] = {1, 2, 3, 4, 5, 6}, ap[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}, f[128];
  const uint8_t eapol[8] = {2, 3, 0, 96, 0, 2, 0, 0x4A};
  size_t n = wifia::montaPcapEapol(f, sizeof f, sta, ap, true, eapol, sizeof eapol);
  TEST_ASSERT_EQUAL_UINT(8 + 24 + 8 + 8, n);
  TEST_ASSERT_EQUAL_HEX8(0, f[0]); TEST_ASSERT_EQUAL_HEX8(0, f[1]);
  TEST_ASSERT_EQUAL_HEX8(0x08, f[8]); TEST_ASSERT_EQUAL_HEX8(0x01, f[9]);
  TEST_ASSERT_EQUAL_MEMORY(ap, f + 12, 6); TEST_ASSERT_EQUAL_MEMORY(sta, f + 18, 6);
  TEST_ASSERT_EQUAL_HEX8(0x88, f[8 + 24 + 6]); TEST_ASSERT_EQUAL_HEX8(0x8E, f[8 + 24 + 7]);
  TEST_ASSERT_EQUAL_MEMORY(eapol, f + 8 + 24 + 8, sizeof eapol);
  n = wifia::montaPcapEapol(f, sizeof f, sta, ap, false, eapol, sizeof eapol);
  TEST_ASSERT_EQUAL_HEX8(0x02, f[9]); TEST_ASSERT_EQUAL_MEMORY(sta, f + 12, 6); TEST_ASSERT_EQUAL_MEMORY(ap, f + 18, 6);
  TEST_ASSERT_EQUAL_UINT(0, wifia::montaPcapEapol(f, 20, sta, ap, true, eapol, sizeof eapol));
  uint8_t g[24], r[16];
  TEST_ASSERT_EQUAL_UINT(24, wifia::pcapGlobal(g));
  TEST_ASSERT_EQUAL_HEX8(0xD4, g[0]); TEST_ASSERT_EQUAL_HEX8(127, g[20]);
  TEST_ASSERT_EQUAL_UINT(16, wifia::pcapRegistro(r, 0x11223344, 5, 100));
  TEST_ASSERT_EQUAL_HEX8(0x44, r[0]); TEST_ASSERT_EQUAL_HEX32(100, r[8] | r[9] << 8 | r[10] << 16 | (uint32_t)r[11] << 24);
  const uint8_t pmkid[16] = {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
  char linha[256];
  size_t k = wifia::hashcatPmkid(linha, sizeof linha, pmkid, ap, sta, "Lab");
  TEST_ASSERT_GREATER_THAN(0, k);
  TEST_ASSERT_EQUAL_STRING("WPA*01*00112233445566778899AABBCCDDEEFF*AABBCCDDEEFF*010203040506*4C6162***\n", linha);
  TEST_ASSERT_EQUAL_UINT(0, wifia::hashcatPmkid(linha, 20, pmkid, ap, sta, "Lab"));
  TEST_ASSERT_EQUAL_UINT(0, wifia::hashcatPmkid(linha, sizeof linha, pmkid, ap, sta, ""));
}


static void hexv(const char *h, uint8_t *out, size_t n) {
  for (size_t i = 0; i < n; i++) { char b[3] = {h[i*2], h[i*2+1], 0}; out[i] = (uint8_t)strtoul(b, nullptr, 16); }
}

static void test_wps_pin(void) {
  TEST_ASSERT_EQUAL_UINT8(0, wifia::wpsPinChecksum(1234567));
  TEST_ASSERT_TRUE(wifia::wpsPinValido(12345670));
  TEST_ASSERT_TRUE(wifia::wpsPinValido(0));
  TEST_ASSERT_FALSE(wifia::wpsPinValido(12345671));
  TEST_ASSERT_TRUE(wifia::wpsPinValido(12345670));
  TEST_ASSERT_EQUAL_UINT32(12345670, wifia::wpsPinGera(1234567));
  char b[9]; wifia::wpsPinFormata(b, 42); TEST_ASSERT_EQUAL_STRING("00000042", b);
  uint32_t pin; TEST_ASSERT_TRUE(wifia::wpsPinDeTexto("00000000", pin)); TEST_ASSERT_EQUAL_UINT32(0, pin);
  TEST_ASSERT_TRUE(wifia::wpsPinDeTexto("12345670", pin)); TEST_ASSERT_EQUAL_UINT32(12345670, pin);
  TEST_ASSERT_FALSE(wifia::wpsPinDeTexto("1234567", pin));
  TEST_ASSERT_FALSE(wifia::wpsPinDeTexto("1234567a", pin));
  wifia::WpsPinIterador it; it.inicia(0);
  uint32_t a = it.proximo(), c = it.proximo();
  TEST_ASSERT_TRUE(wifia::wpsPinValido(a)); TEST_ASSERT_TRUE(wifia::wpsPinValido(c));
  TEST_ASSERT_EQUAL_UINT32(2, it.tentativas);
  TEST_ASSERT_EQUAL_UINT32(wifia::wpsPinGera(0), a);
  TEST_ASSERT_EQUAL_UINT32(wifia::wpsPinGera(1), c);
  TEST_ASSERT_EQUAL_UINT32(0, wifia::WPS_PINS_PADRAO[0]);
}

static void test_crypto_vetores(void) {
  uint8_t h[20];
  wifia::sha1("abc", 3, h); uint8_t e1[20]; hexv("a9993e364706816aba3e25717850c26c9cd0d89d", e1, 20);
  TEST_ASSERT_EQUAL_MEMORY(e1, h, 20);
  uint8_t key[20]; memset(key, 0x0b, 20);
  wifia::hmacSha1(key, 20, "Hi There", 8, h); hexv("b617318655057264e28bc0b6fb378c8ef146be00", e1, 20);
  TEST_ASSERT_EQUAL_MEMORY(e1, h, 20);
  uint8_t dk[20];
  wifia::pbkdf2Sha1("password", 8, (const uint8_t *)"salt", 4, 1, dk, 20);
  hexv("0c60c80f961f0e71f3a9b524af6012062fe037a6", e1, 20); TEST_ASSERT_EQUAL_MEMORY(e1, dk, 20);
  wifia::pbkdf2Sha1("password", 8, (const uint8_t *)"salt", 4, 2, dk, 20);
  hexv("ea6c014dc72d6f8ccd1ed92ace1d41f0d8de8957", e1, 20); TEST_ASSERT_EQUAL_MEMORY(e1, dk, 20);
  uint8_t pmk[32];
  wifia::pmkWpa("password", (const uint8_t *)"IEEE", 4, pmk);
  uint8_t e2[32]; hexv("f42c6fc52df0ebef9ebb4b90b38a5f902e83fe1b135a70e23aed762e9710a12e", e2, 32);
  TEST_ASSERT_EQUAL_MEMORY(e2, pmk, 32);
}

static void test_pmkid_e_mic(void) {
  uint8_t pmk[32], aa[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}, spa[6] = {1, 2, 3, 4, 5, 6};
  wifia::pmkWpa("password", (const uint8_t *)"IEEE", 4, pmk);
  uint8_t pmkid[16]; wifia::pmkidDePmk(pmk, aa, spa, pmkid);
  uint8_t pmkidEsperado[16]; hexv("a3a5a574c8bc57f42bae9f4463a16010", pmkidEsperado, 16);
  TEST_ASSERT_EQUAL_MEMORY(pmkidEsperado, pmkid, 16);
  TEST_ASSERT_TRUE(wifia::verificaPmkidSenha("password", (const uint8_t *)"IEEE", 4, aa, spa, pmkid));
  TEST_ASSERT_FALSE(wifia::verificaPmkidSenha("password2", (const uint8_t *)"IEEE", 4, aa, spa, pmkid));
  TEST_ASSERT_FALSE(wifia::verificaPmkidSenha("curta", (const uint8_t *)"IEEE", 4, aa, spa, pmkid));
  uint8_t anonce[32], snonce[32]; memset(anonce, 0x11, 32); memset(snonce, 0x22, 32);
  uint8_t ptk[64]; wifia::ptkWpa(pmk, aa, spa, anonce, snonce, ptk);
  uint8_t eapol[99] = {};
  eapol[1] = 3; eapol[2] = 0; eapol[3] = 95; eapol[5] = 0x01; eapol[6] = 0x0A;
  memcpy(eapol + 17, snonce, 32);
  uint8_t mh[20], mic[16]; wifia::hmacSha1(ptk, 16, eapol, sizeof eapol, mh);
  memcpy(mic, mh, 16); memcpy(eapol + 81, mic, 16);
  TEST_ASSERT_TRUE(wifia::verificaMicEapol(pmk, aa, spa, anonce, snonce, eapol, sizeof eapol, mic));
  uint8_t micErrada[16]; memcpy(micErrada, mic, 16); micErrada[0] ^= 1;
  TEST_ASSERT_FALSE(wifia::verificaMicEapol(pmk, aa, spa, anonce, snonce, eapol, sizeof eapol, micErrada));
}

static void test_wsc_parser(void) {
  uint8_t w[256]; size_t n = 0;
  auto tlv = [&](uint16_t t, const void *v, size_t l) {
    w[n++] = (uint8_t)(t >> 8); w[n++] = (uint8_t)t; w[n++] = (uint8_t)(l >> 8); w[n++] = (uint8_t)l;
    if (l) { memcpy(w + n, v, l); n += l; }
  };
  uint8_t msg = 0x05, nonce[16], rnonce[16], es1[16], es2[16], h1[32], h2[32], auth[8], pke[3] = {1, 2, 3};
  memset(nonce, 0xA1, 16); memset(rnonce, 0xB2, 16); memset(es1, 0xC3, 16); memset(es2, 0xD4, 16);
  memset(h1, 0xE5, 32); memset(h2, 0xF6, 32); memset(auth, 0x77, 8);
  tlv(0x1022, &msg, 1); tlv(0x101a, nonce, 16); tlv(0x1039, rnonce, 16);
  tlv(0x1016, es1, 16); tlv(0x1017, es2, 16); tlv(0x1014, h1, 32); tlv(0x1015, h2, 32);
  tlv(0x1005, auth, 8); tlv(0x1032, pke, 3); tlv(0x1021, "ACME", 4);
  uint8_t opcode = 0;
  wifia::WscInfo info;
  TEST_ASSERT_TRUE(wifia::analisaWsc(w, n, info));
  TEST_ASSERT_TRUE(info.temMsg); TEST_ASSERT_EQUAL_UINT8(5, info.msgType);
  TEST_ASSERT_TRUE(info.temNonceE); TEST_ASSERT_EQUAL_HEX8(0xA1, info.enrolleeNonce[0]);
  TEST_ASSERT_EQUAL_HEX8(0xB2, info.registrarNonce[0]);
  TEST_ASSERT_EQUAL_HEX8(0xC3, info.eS1[0]); TEST_ASSERT_EQUAL_HEX8(0xD4, info.eS2[0]);
  TEST_ASSERT_EQUAL_HEX8(0xE5, info.eHash1[0]); TEST_ASSERT_EQUAL_HEX8(0xF6, info.eHash2[0]);
  TEST_ASSERT_EQUAL_HEX8(0x77, info.authenticator[0]); TEST_ASSERT_TRUE(info.temAuthenticator);
  TEST_ASSERT_EQUAL_UINT16(3, info.pkrLen); TEST_ASSERT_TRUE(info.temPkr); TEST_ASSERT_FALSE(info.temPke); TEST_ASSERT_EQUAL_STRING("ACME", info.manufacturer);
  w[4] = 0x04;
  wifia::WscInfo m1; TEST_ASSERT_TRUE(wifia::analisaWsc(w, n, m1));
  TEST_ASSERT_TRUE(m1.temPke); TEST_ASSERT_FALSE(m1.temPkr); TEST_ASSERT_EQUAL_UINT16(3, m1.pkeLen);
  w[4] = 0x05;
  // TLV truncado deve falhar
  w[n - 1] = 0; w[n] = 0; // nao altera estrutura? testa corte
  TEST_ASSERT_FALSE(wifia::analisaWsc(w, n - 1, info));
  // EAPOL expandido com WSC
  uint8_t ep[320] = {}; ep[1] = 0; size_t blen = 14 + n; ep[2] = (uint8_t)(blen >> 8); ep[3] = (uint8_t)blen;
  uint8_t *eap = ep + 4; eap[0] = 2; eap[4] = 0xFE; eap[5] = 0x00; eap[6] = 0x37; eap[7] = 0x2A;
  eap[11] = 1; eap[12] = 1; eap[13] = 0; memcpy(eap + 14, w, n);
  uint8_t ep2[4] = {0}; (void)ep2; (void)opcode;
  wifia::WscInfo info2;
  TEST_ASSERT_TRUE(wifia::analisaWpsEapol(ep, 4 + 14 + n, info2));
  TEST_ASSERT_EQUAL_UINT8(5, info2.msgType);
  ep[1] = 3; TEST_ASSERT_FALSE(wifia::analisaWpsEapol(ep, 4 + 14 + n, info2));
}

static void test_auth_assoc(void) {
  uint8_t sta[6] = {1, 2, 3, 4, 5, 6}, ap[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
  uint8_t f[256];
  size_t n = wifia::montaAuth(f, sta, ap, 0x123);
  TEST_ASSERT_EQUAL_UINT(30, n); TEST_ASSERT_EQUAL_HEX8(0xB0, f[0]);
  TEST_ASSERT_EQUAL_MEMORY(ap, f + 4, 6); TEST_ASSERT_EQUAL_MEMORY(sta, f + 10, 6);
  TEST_ASSERT_EQUAL_HEX8(0x30, f[22]); TEST_ASSERT_EQUAL_HEX8(1, f[26]);
  n = wifia::montaAssoc(f, sizeof f, sta, ap, "Lab", nullptr, 2);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_EQUAL_UINT(65, n);
  TEST_ASSERT_EQUAL_HEX8(0x00, f[0]); TEST_ASSERT_EQUAL_MEMORY(ap, f + 4, 6); TEST_ASSERT_EQUAL_MEMORY(sta, f + 10, 6);
  TEST_ASSERT_EQUAL_HEX8(0, f[28]); TEST_ASSERT_EQUAL_HEX8(3, f[29]);
  TEST_ASSERT_EQUAL_MEMORY("Lab", f + 30, 3);
  // procura IE 48 e confere RSN v1 sem IEs excedentes
  size_t i = 28; bool rsn = false;
  while (i + 2 <= n) {
    uint8_t tag = f[i], l = f[i + 1];
    TEST_ASSERT_LESS_OR_EQUAL(n, i + 2 + l);
    if (tag == 48) { rsn = true; TEST_ASSERT_EQUAL_UINT8(20, l); TEST_ASSERT_EQUAL_HEX8(1, f[i + 2]); TEST_ASSERT_EQUAL_HEX8(0, f[i + 3]); TEST_ASSERT_EQUAL_HEX8(0xAC, f[i + 6]); }
    TEST_ASSERT_NOT_EQUAL(221, tag);
    i += 2 + l;
  }
  TEST_ASSERT_TRUE(rsn); TEST_ASSERT_EQUAL_UINT(n, i);
  uint8_t pmkid[16]; memset(pmkid, 0x5A, 16);
  n = wifia::montaAssoc(f, 20, sta, ap, "Lab", nullptr, 0); TEST_ASSERT_EQUAL_UINT(0, n);
  n = wifia::montaAssoc(f, sizeof f, sta, ap, "Lab", pmkid, 0);
  TEST_ASSERT_EQUAL_UINT(83, n);
  bool achouPmkid = false; i = 28;
  while (i + 2 <= n) {
    uint8_t tag = f[i], l = f[i + 1];
    TEST_ASSERT_LESS_OR_EQUAL(n, i + 2 + l);
    TEST_ASSERT_NOT_EQUAL(221, tag);
    if (tag == 48) {
      TEST_ASSERT_EQUAL_UINT8(38, l); TEST_ASSERT_EQUAL_HEX8(1, f[i + 2]); TEST_ASSERT_EQUAL_HEX8(0, f[i + 3]);
      TEST_ASSERT_EQUAL_HEX8(1, f[i + 22]); TEST_ASSERT_EQUAL_HEX8(0, f[i + 23]);
      TEST_ASSERT_EQUAL_MEMORY(pmkid, f + i + 24, 16); achouPmkid = true;
    }
    i += 2 + l;
  }
  TEST_ASSERT_TRUE(achouPmkid); TEST_ASSERT_EQUAL_UINT(n, i);
}


static void test_verif_alvo(void) {
  wifia::VerifAlvo a; a.valido = true; a.ehMic = false;
  const char *ss = "IEEE"; memcpy(a.ssid, ss, 4); a.ssidLen = 4;
  uint8_t aa[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}, spa[6] = {1, 2, 3, 4, 5, 6};
  memcpy(a.aa, aa, 6); memcpy(a.spa, spa, 6);
  uint8_t pmk[32], pmkid[16]; wifia::pmkWpa("password", a.ssid, a.ssidLen, pmk); wifia::pmkidDePmk(pmk, aa, spa, pmkid);
  memcpy(a.pmkid, pmkid, 16);
  char buf[4096]; size_t n = wifia::verifSerializa(a, buf, sizeof buf);
  TEST_ASSERT_GREATER_THAN(0, n);
  wifia::VerifAlvo b;
  TEST_ASSERT_TRUE(wifia::verifAnalisa(buf, n, b));
  TEST_ASSERT_TRUE(b.valido); TEST_ASSERT_FALSE(b.ehMic);
  TEST_ASSERT_EQUAL_UINT8(4, b.ssidLen); TEST_ASSERT_EQUAL_MEMORY(ss, b.ssid, 4);
  TEST_ASSERT_TRUE(wifia::verifSenha(b, "password"));
  TEST_ASSERT_FALSE(wifia::verifSenha(b, "password2"));
  TEST_ASSERT_FALSE(wifia::verifAnalisa(buf, n - 4, b));  // truncado
  b.valido = false;
  TEST_ASSERT_FALSE(wifia::verifAnalisa("tipo=pmkid\nssid=IEEE\n", 21, b));

  // Alvo MIC
  wifia::VerifAlvo m; m.valido = true; m.ehMic = true;
  memcpy(m.ssid, ss, 4); m.ssidLen = 4; memcpy(m.aa, aa, 6); memcpy(m.spa, spa, 6);
  uint8_t anonce[32], snonce[32]; memset(anonce, 0x11, 32); memset(snonce, 0x22, 32);
  memcpy(m.anonce, anonce, 32); memcpy(m.snonce, snonce, 32);
  m.eapolLen = 99; m.eapol[1] = 3; m.eapol[3] = 95; m.eapol[5] = 0x01; m.eapol[6] = 0x0A;
  memcpy(m.eapol + 17, snonce, 32);
  uint8_t ptk[64], mh[20]; wifia::ptkWpa(pmk, aa, spa, anonce, snonce, ptk);
  wifia::hmacSha1(ptk, 16, m.eapol, m.eapolLen, mh); memcpy(m.mic, mh, 16);
  memcpy(m.eapol + 81, m.mic, 16);
  n = wifia::verifSerializa(m, buf, sizeof buf);
  TEST_ASSERT_GREATER_THAN(0, n);
  wifia::VerifAlvo mb;
  TEST_ASSERT_TRUE(wifia::verifAnalisa(buf, n, mb));
  TEST_ASSERT_TRUE(mb.ehMic); TEST_ASSERT_EQUAL_UINT16(99, mb.eapolLen);
  TEST_ASSERT_TRUE(wifia::verifSenha(mb, "password"));
  TEST_ASSERT_FALSE(wifia::verifSenha(mb, "password2"));
  // hex helpers
  uint8_t tmp[4]; char hx[9];
  TEST_ASSERT_EQUAL_UINT(8, wifia::hexEscreve((const uint8_t *)"\x01\xAB\xCD\xEF", 4, hx, sizeof hx));
  TEST_ASSERT_EQUAL_STRING("01abcdef", hx);
  TEST_ASSERT_TRUE(wifia::hexLe("01ABCDEF", 8, tmp, 4));
  TEST_ASSERT_EQUAL_HEX8(0xAB, tmp[1]);
  TEST_ASSERT_FALSE(wifia::hexLe("01ABC", 5, tmp, 4));
}

static void test_pbkdf2_incremental(void) {
  wifia::Pbkdf2Wpa p;
  TEST_ASSERT_TRUE(p.inicia("password", (const uint8_t *)"IEEE", 4));
  unsigned guard = 0; while (!p.pronto && guard++ < 2000) TEST_ASSERT_TRUE(p.passo(7));
  TEST_ASSERT_TRUE(p.pronto); TEST_ASSERT_LESS_THAN(2000, guard);
  uint8_t esperado[32]; hexv("f42c6fc52df0ebef9ebb4b90b38a5f902e83fe1b135a70e23aed762e9710a12e", esperado, 32);
  TEST_ASSERT_EQUAL_MEMORY(esperado, p.pmk, 32);

  wifia::VerifAlvo a = {}; a.valido = true; a.ssidLen = 4; memcpy(a.ssid, "IEEE", 4);
  uint8_t aa[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF}, spa[6] = {1,2,3,4,5,6};
  memcpy(a.aa, aa, 6); memcpy(a.spa, spa, 6);
  hexv("a3a5a574c8bc57f42bae9f4463a16010", a.pmkid, 16);
  wifia::VerifTentativa t;
  TEST_ASSERT_TRUE(t.inicia(a, "password2"));
  wifia::VerifPasso r; guard = 0;
  do { r = t.passo(11); } while (r == wifia::VERIF_TESTANDO && guard++ < 2000);
  TEST_ASSERT_EQUAL(wifia::VERIF_DIFERENTE, r); TEST_ASSERT_FALSE(t.ativo);
  TEST_ASSERT_TRUE(t.inicia(a, "password")); guard = 0;
  do { r = t.passo(5); } while (r == wifia::VERIF_TESTANDO && guard++ < 2000);
  TEST_ASSERT_EQUAL(wifia::VERIF_ENCONTROU, r); TEST_ASSERT_FALSE(t.ativo);
  TEST_ASSERT_FALSE(t.inicia(a, "curta"));
  TEST_ASSERT_EQUAL(wifia::VERIF_INVALIDO, t.passo(1));

  wifia::VerifAlvo m = a; m.ehMic = true;
  memset(m.anonce, 0x11, 32); memset(m.snonce, 0x22, 32); m.eapolLen = 99;
  m.eapol[1] = 3; m.eapol[3] = 95; m.eapol[5] = 1; m.eapol[6] = 0x0A;
  memcpy(m.eapol + 17, m.snonce, 32);
  uint8_t ptk[64], mh[20]; wifia::ptkWpa(p.pmk, m.aa, m.spa, m.anonce, m.snonce, ptk);
  wifia::hmacSha1(ptk, 16, m.eapol, m.eapolLen, mh); memcpy(m.mic, mh, 16); memcpy(m.eapol + 81, m.mic, 16);
  TEST_ASSERT_TRUE(t.inicia(m, "password")); guard = 0;
  do { r = t.passo(9); } while (r == wifia::VERIF_TESTANDO && guard++ < 2000);
  TEST_ASSERT_EQUAL(wifia::VERIF_ENCONTROU, r);
}

static int alimentaDicionario(wifia::DicionarioCursor &d, const char *texto, char encontrados[][64], int maximo) {
  size_t n = strlen(texto); int qtd = 0;
  for (size_t i = 0; i <= n; i++) {
    size_t usados = 0; char senha[64];
    wifia::DicionarioPasso r = d.consome((const uint8_t *)texto + i, i < n ? 1 : 0, usados, i == n, senha);
    if (r == wifia::DIC_CANDIDATO && qtd < maximo) snprintf(encontrados[qtd++], 64, "%s", senha);
    TEST_ASSERT_EQUAL_UINT(i < n ? 1 : 0, usados);
  }
  return qtd;
}

static void test_dicionario_cursor(void) {
  wifia::DicionarioCursor d; d.inicia(); char out[4][64] = {};
  int n = alimentaDicionario(d, "curta\npassword\r\n12345678", out, 4);
  TEST_ASSERT_EQUAL_INT(2, n); TEST_ASSERT_EQUAL_STRING("password", out[0]); TEST_ASSERT_EQUAL_STRING("12345678", out[1]);
  TEST_ASSERT_EQUAL_UINT32(2, d.candidatos); TEST_ASSERT_EQUAL_UINT32(1, d.descartados);
  char senha[64]; size_t usados = 9; TEST_ASSERT_EQUAL(wifia::DIC_FIM, d.consome(nullptr, 0, usados, true, senha));

  d.inicia(); memset(out, 0, sizeof out);
  char longa[90]; memset(longa, 'x', sizeof longa); memcpy(longa, "12345678", 8);
  memset(longa + 70, '\n', 1); memcpy(longa + 71, "password", 8); longa[79] = 0;
  n = alimentaDicionario(d, longa, out, 4);
  TEST_ASSERT_EQUAL_INT(1, n); TEST_ASSERT_EQUAL_STRING("password", out[0]); TEST_ASSERT_EQUAL_UINT32(1, d.descartados);
  d.inicia(); n = alimentaDicionario(d, "", out, 4); TEST_ASSERT_EQUAL_INT(0, n);
  d.inicia(); char exata[140]; memset(exata, 'b', 63); exata[63] = '\n'; memset(exata + 64, 'c', 64); exata[128] = 0;
  n = alimentaDicionario(d, exata, out, 4);
  TEST_ASSERT_EQUAL_INT(1, n); TEST_ASSERT_EQUAL_UINT(63, strlen(out[0])); TEST_ASSERT_EQUAL_UINT32(1, d.descartados);
}

static void test_pmkid_fluxo(void) {
  uint8_t sta[6] = {1,2,3,4,5,6}, ap[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF}, f[60] = {};
  wifia::PmkidFluxo p; p.inicia();
  TEST_ASSERT_EQUAL(wifia::PMKID_ENVIA_AUTH, p.passo(0)); TEST_ASSERT_EQUAL_UINT8(1, p.tentativa);
  TEST_ASSERT_EQUAL(wifia::PMKID_ACAO_NENHUMA, p.passo(299));
  wifia::montaAuth(f, ap, sta); memcpy(f + 16, ap, 6); f[26] = 2;
  TEST_ASSERT_EQUAL(wifia::PMKID_ENVIA_ASSOC, p.recebe(f, sizeof f, sta, ap, 100));
  TEST_ASSERT_EQUAL(wifia::PMKID_AGUARDA_ASSOC, p.estado);
  wifia::montaAuth(f, ap, sta); memcpy(f + 16, ap, 6); f[0] = 0x10; f[26] = 0;
  TEST_ASSERT_EQUAL(wifia::PMKID_ACAO_NENHUMA, p.recebe(f, sizeof f, sta, ap, 200));
  TEST_ASSERT_EQUAL(wifia::PMKID_AGUARDA_M1, p.estado);
  TEST_ASSERT_TRUE(p.recebeuPmkid()); TEST_ASSERT_EQUAL(wifia::PMKID_CONCLUIDO, p.estado);
  TEST_ASSERT_EQUAL(wifia::PMKID_ACAO_NENHUMA, p.passo(10000));

  p.inicia(); TEST_ASSERT_EQUAL(wifia::PMKID_ENVIA_AUTH, p.passo(0));
  TEST_ASSERT_EQUAL(wifia::PMKID_ENVIA_AUTH, p.passo(300));
  TEST_ASSERT_EQUAL(wifia::PMKID_ENVIA_AUTH, p.passo(600));
  TEST_ASSERT_EQUAL_UINT8(3, p.tentativa);
  TEST_ASSERT_EQUAL(wifia::PMKID_ACAO_NENHUMA, p.passo(900));
  TEST_ASSERT_EQUAL(wifia::PMKID_FALHOU, p.estado);

  p.inicia(); p.passo(0); wifia::montaAuth(f, ap, sta); memcpy(f + 16, ap, 6); f[26] = 2; f[28] = 1;
  TEST_ASSERT_EQUAL(wifia::PMKID_ENVIA_AUTH, p.recebe(f, sizeof f, sta, ap, 10));
  TEST_ASSERT_EQUAL_UINT8(2, p.tentativa);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_deauth);
  RUN_TEST(test_beacon);
  RUN_TEST(test_probe);
  RUN_TEST(test_eapol);
  RUN_TEST(test_progresso_por_cliente);
  RUN_TEST(test_wps); RUN_TEST(test_wps_progresso); RUN_TEST(test_fila_cheia_nao_bloqueia_handshake);
  RUN_TEST(test_info_beacon);
  RUN_TEST(test_limite_eapol);
  RUN_TEST(test_pcap_e_hashcat);
  RUN_TEST(test_wps_pin);
  RUN_TEST(test_crypto_vetores);
  RUN_TEST(test_pmkid_e_mic);
  RUN_TEST(test_wsc_parser);
  RUN_TEST(test_auth_assoc);
  RUN_TEST(test_verif_alvo);
  RUN_TEST(test_pbkdf2_incremental);
  RUN_TEST(test_dicionario_cursor);
  RUN_TEST(test_pmkid_fluxo);
  return UNITY_END();
}
