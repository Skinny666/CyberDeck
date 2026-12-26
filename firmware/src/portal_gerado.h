// gerado por ../previa/gera_portal.py; HTML fica no pendrive
#pragma once

struct PortalTema {
  const char *id;
  const char *nome;
  const char *arquivo;
};

static const PortalTema PORTAL_TEMAS[] = {
  {"padrao", "Padrão", "/cyberdeck/templates/roteadores/padrao.html"},
  {"tplink", "TP-Link", "/cyberdeck/templates/roteadores/tplink.html"},
  {"intelbras", "Intelbras", "/cyberdeck/templates/roteadores/intelbras.html"},
  {"huawei", "Huawei", "/cyberdeck/templates/roteadores/huawei.html"},
  {"zte", "ZTE", "/cyberdeck/templates/roteadores/zte.html"},
  {"dlink", "D-Link", "/cyberdeck/templates/roteadores/dlink.html"},
  {"tenda", "Tenda", "/cyberdeck/templates/roteadores/tenda.html"},
  {"mercusys", "Mercusys", "/cyberdeck/templates/roteadores/mercusys.html"},
  {"multilaser", "Multilaser", "/cyberdeck/templates/roteadores/multilaser.html"},
  {"xiaomi", "Xiaomi", "/cyberdeck/templates/roteadores/xiaomi.html"},
  {"asus", "Asus", "/cyberdeck/templates/roteadores/asus.html"},
  {"fiberhome", "Fiberhome", "/cyberdeck/templates/roteadores/fiberhome.html"},
};
static const uint8_t PORTAL_TEMAS_N = 12;

static uint8_t temaPortalPorOui(const uint8_t *m) {
  if (m[0] == 0xF4 && m[1] == 0xEC && m[2] == 0x38) return 1;
  if (m[0] == 0x54 && m[1] == 0xA7 && m[2] == 0x03) return 1;
  if (m[0] == 0xB0 && m[1] == 0xBE && m[2] == 0x76) return 1;
  if (m[0] == 0x34 && m[1] == 0xF7 && m[2] == 0x16) return 1;
  if (m[0] == 0x94 && m[1] == 0xD9 && m[2] == 0xB3) return 1;
  if (m[0] == 0xC0 && m[1] == 0x25 && m[2] == 0xE9) return 1;
  if (m[0] == 0x58 && m[1] == 0x10 && m[2] == 0x8C) return 2;
  if (m[0] == 0x98 && m[1] == 0x2A && m[2] == 0x0A) return 2;
  if (m[0] == 0x80 && m[1] == 0x8F && m[2] == 0xE8) return 2;
  if (m[0] == 0x18 && m[1] == 0x0D && m[2] == 0x2C) return 2;
  if (m[0] == 0xAC && m[1] == 0x1E && m[2] == 0xA9) return 2;
  if (m[0] == 0xCC && m[1] == 0x81 && m[2] == 0x30) return 2;
  if (m[0] == 0xE0 && m[1] == 0x06 && m[2] == 0x30) return 3;
  if (m[0] == 0xD8 && m[1] == 0xDA && m[2] == 0xF1) return 3;
  if (m[0] == 0x54 && m[1] == 0x44 && m[2] == 0x3B) return 3;
  if (m[0] == 0x5C && m[1] == 0x70 && m[2] == 0x75) return 3;
  if (m[0] == 0x78 && m[1] == 0x2D && m[2] == 0xAD) return 3;
  if (m[0] == 0xF0 && m[1] == 0x1B && m[2] == 0x24) return 4;
  if (m[0] == 0x98 && m[1] == 0xEE && m[2] == 0x8C) return 4;
  if (m[0] == 0x90 && m[1] == 0xC7 && m[2] == 0x10) return 4;
  if (m[0] == 0xDC && m[1] == 0x51 && m[2] == 0x93) return 4;
  if (m[0] == 0xF4 && m[1] == 0x2E && m[2] == 0x48) return 4;
  if (m[0] == 0x20 && m[1] == 0x3A && m[2] == 0xEB) return 4;
  if (m[0] == 0xBC && m[1] == 0x22 && m[2] == 0x28) return 5;
  if (m[0] == 0xA0 && m[1] == 0xA3 && m[2] == 0xF0) return 5;
  if (m[0] == 0xBC && m[1] == 0x0F && m[2] == 0x9A) return 5;
  if (m[0] == 0x74 && m[1] == 0xDA && m[2] == 0xDA) return 5;
  if (m[0] == 0x1C && m[1] == 0x5F && m[2] == 0x2B) return 5;
  if (m[0] == 0x00 && m[1] == 0x50 && m[2] == 0xBA) return 5;
  if (m[0] == 0xB4 && m[1] == 0x0F && m[2] == 0x3B) return 6;
  if (m[0] == 0xE8 && m[1] == 0x63 && m[2] == 0x01) return 6;
  if (m[0] == 0xCC && m[1] == 0x2D && m[2] == 0x21) return 6;
  if (m[0] == 0xB8 && m[1] == 0x3A && m[2] == 0x08) return 6;
  if (m[0] == 0x8C && m[1] == 0x05 && m[2] == 0x28) return 6;
  if (m[0] == 0x0C && m[1] == 0x85 && m[2] == 0x09) return 6;
  if (m[0] == 0x0C && m[1] == 0x1C && m[2] == 0x31) return 7;
  if (m[0] == 0x08 && m[1] == 0x8A && m[2] == 0xF1) return 7;
  if (m[0] == 0x94 && m[1] == 0x74 && m[2] == 0x2E) return 7;
  if (m[0] == 0x00 && m[1] == 0xEB && m[2] == 0xD8) return 7;
  if (m[0] == 0x30 && m[1] == 0x16 && m[2] == 0x9D) return 7;
  if (m[0] == 0xFC && m[1] == 0xCA && m[2] == 0x10) return 7;
  if (m[0] == 0x74 && m[1] == 0x58 && m[2] == 0x89) return 8;
  if (m[0] == 0x64 && m[1] == 0x09 && m[2] == 0x80) return 9;
  if (m[0] == 0x78 && m[1] == 0x11 && m[2] == 0xDC) return 9;
  if (m[0] == 0x50 && m[1] == 0x8F && m[2] == 0x4C) return 9;
  if (m[0] == 0x9C && m[1] == 0x9D && m[2] == 0x7E) return 9;
  if (m[0] == 0x8C && m[1] == 0x53 && m[2] == 0xC3) return 9;
  if (m[0] == 0xD4 && m[1] == 0x97 && m[2] == 0x0B) return 9;
  if (m[0] == 0x2C && m[1] == 0xFD && m[2] == 0xA1) return 10;
  if (m[0] == 0x04 && m[1] == 0xD4 && m[2] == 0xC4) return 10;
  if (m[0] == 0x38 && m[1] == 0xD5 && m[2] == 0x47) return 10;
  if (m[0] == 0xAC && m[1] == 0x9E && m[2] == 0x17) return 10;
  if (m[0] == 0xB0 && m[1] == 0x6E && m[2] == 0xBF) return 10;
  if (m[0] == 0xD0 && m[1] == 0x17 && m[2] == 0xC2) return 10;
  if (m[0] == 0x50 && m[1] == 0x46 && m[2] == 0x5D) return 10;
  if (m[0] == 0x78 && m[1] == 0x46 && m[2] == 0x5F) return 11;
  if (m[0] == 0x30 && m[1] == 0x86 && m[2] == 0xF1) return 11;
  if (m[0] == 0x7C && m[1] == 0xC7 && m[2] == 0x4A) return 11;
  if (m[0] == 0xAC && m[1] == 0xCB && m[2] == 0x36) return 11;
  if (m[0] == 0xEC && m[1] == 0xE6 && m[2] == 0xA2) return 11;
  if (m[0] == 0x10 && m[1] == 0x07 && m[2] == 0x1D) return 11;
  if (m[0] == 0xB0 && m[1] == 0x5C && m[2] == 0x16) return 11;
  if (m[0] == 0xF4 && m[1] == 0x57 && m[2] == 0x3E) return 11;
  if (m[0] == 0x38 && m[1] == 0x7A && m[2] == 0x3C) return 11;
  if (m[0] == 0x20 && m[1] == 0x89 && m[2] == 0x6F) return 11;
  if (m[0] == 0xE0 && m[1] == 0x2A && m[2] == 0xE6) return 11;
  if (m[0] == 0xB4 && m[1] == 0x60 && m[2] == 0x8C) return 11;
  return 255;
}

static uint8_t temaPortalPorSsid(const char *s) {
  if (contemCi(s, "tp-link")) return 1;
  if (contemCi(s, "tplink")) return 1;
  if (contemCi(s, "archer")) return 1;
  if (contemCi(s, "intelbras")) return 2;
  if (contemCi(s, "iwr")) return 2;
  if (contemCi(s, "action")) return 2;
  if (contemCi(s, "huawei")) return 3;
  if (contemCi(s, "vivo")) return 3;
  if (contemCi(s, "zte")) return 4;
  if (contemCi(s, "claro")) return 4;
  if (contemCi(s, "d-link")) return 5;
  if (contemCi(s, "dlink")) return 5;
  if (contemCi(s, "dir-")) return 5;
  if (contemCi(s, "tenda")) return 6;
  if (contemCi(s, "mercusys")) return 7;
  if (contemCi(s, "mwr")) return 7;
  if (contemCi(s, "halo")) return 7;
  if (contemCi(s, "multilaser")) return 8;
  if (contemCi(s, "re170")) return 8;
  if (contemCi(s, "re180")) return 8;
  if (contemCi(s, "re270")) return 8;
  if (contemCi(s, "re300")) return 8;
  if (contemCi(s, "xiaomi")) return 9;
  if (contemCi(s, "redmi")) return 9;
  if (contemCi(s, "miwifi")) return 9;
  if (contemCi(s, "mi router")) return 9;
  if (contemCi(s, "asus")) return 10;
  if (contemCi(s, "rt-ax")) return 10;
  if (contemCi(s, "rt-ac")) return 10;
  if (contemCi(s, "zenwifi")) return 10;
  if (contemCi(s, "tuf-")) return 10;
  if (contemCi(s, "fiberhome")) return 11;
  if (contemCi(s, "an5506")) return 11;
  if (contemCi(s, "hg6245")) return 11;
  return 255;
}

struct PortalPainel {
  const char *id;
  const char *nome;
  const char *arquivo;
};

static const PortalPainel PAINEIS_SOCIAIS[] = {
  {"google", "Google", "/cyberdeck/templates/sociais/google.html"},
  {"instagram", "Instagram", "/cyberdeck/templates/sociais/instagram.html"},
  {"facebook", "Facebook", "/cyberdeck/templates/sociais/facebook.html"},
  {"microsoft", "Microsoft", "/cyberdeck/templates/sociais/microsoft.html"},
};
static const uint8_t PAINEIS_SOCIAIS_N = 4;

static const char *const SSIDS_FIXOS[] = {
  "McDonald's", "Vivo Fibra", "#CLARO-WIFI", "Burger King", "Mufato Supermercados", "Angelone", "Condor Supermercado", "Condor", "Wi-Fi Grátis", "Wi-Fi Público", "Hotel Wi-Fi", "Aeroporto Wi-Fi", "Café Wi-Fi", "Shopping Wi-Fi", "Restaurante Wi-Fi"
};
static const uint8_t SSIDS_FIXOS_N = 15;

static const char PORTAL_SPLASH_ARQUIVO[] = "/cyberdeck/templates/splash.html";
