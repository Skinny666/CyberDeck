// Teste de enumeracao USB host (SO LEITURA) — confirma que o pendrive soldado
// no USB nativo do S3 (D- IO19, D+ IO20, VBUS 5V, GND) e' detectado pelo stack.
// Nao monta FAT, nao le setores, nao escreve NADA no pendrive: so abre o device
// e imprime VID/PID e a classe da interface. Classe 0x08 = Mass Storage (pendrive).
//
// Para gravar este teste, build_src_filter aponta so para este arquivo.
// Depois, restaurar o filtro para +<sistema.cpp>.
#include <Arduino.h>
#include "usb/usb_host.h"
#include "esp_log.h"
#include "soc/usb_serial_jtag_struct.h"

// Continuidade do D- sem depender do stack: segura as duas linhas em 0 (reset USB) e solta
// so o D-. Um pendrive high-speed responde em ate 6 ms empurrando o D- para cima (chirp K).
static void testaDMenos() {
  const int DM = 19, DP = 20;
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;
  pinMode(DM, INPUT_PULLDOWN); pinMode(DP, INPUT_PULLDOWN); delay(300);
  Serial.printf("fio: repouso  D-=%d D+=%d\n", digitalRead(DM), digitalRead(DP));
  for (int n = 0; n < 5; n++) {
    digitalWrite(DP, LOW); pinMode(DP, OUTPUT); digitalWrite(DP, LOW);
    int altos = 0, total = 0; uint32_t t = micros(), primeiro = 0;
    while (micros() - t < 15000) {
      total++;
      if (digitalRead(DM)) { if (!altos) primeiro = micros() - t; altos++; }
    }
    pinMode(DP, INPUT_PULLDOWN);
    Serial.printf("fio: reset %d  D- alto em %d de %d leituras (inicio %u us)\n", n, altos, total, (unsigned)primeiro);
    delay(200);
  }
  pinMode(DM, INPUT); pinMode(DP, INPUT);
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 1;
}

static int logSerial(const char *, va_list);
static void tarefaLib(void *);
static void tarefaCliente(void *);
static bool filtro(const usb_device_desc_t *d, uint8_t *cfg) {   // chamado no meio da identificacao
  Serial.printf("[%lu] descritor lido: VID=%04X PID=%04X classe=%02X USB=%04X MPS0=%u configs=%u\n", millis(),
                d->idVendor, d->idProduct, d->bDeviceClass, d->bcdUSB, d->bMaxPacketSize0, d->bNumConfigurations);
  *cfg = 1; return true;
}
static usb_host_client_handle_t cliente = nullptr;
static volatile bool temEvento = false;

static void aoEvento(const usb_host_client_event_msg_t *msg, void *) {
  temEvento = true;
  if (msg->event == USB_HOST_CLIENT_EVENT_NEW_DEV) {
    uint8_t addr = msg->new_dev.address;
    usb_device_handle_t dev;
    if (usb_host_device_open(cliente, addr, &dev) != ESP_OK) {
      Serial.printf("usb: device %u encontrado, mas falhou ao abrir\n", addr);
      return;
    }
    const usb_device_desc_t *dd = nullptr;
    if (usb_host_get_device_descriptor(dev, &dd) == ESP_OK && dd) {
      Serial.printf("usb: DISPOSITIVO DETECTADO  VID=%04X PID=%04X  classe=%02X\n",
                    dd->idVendor, dd->idProduct, dd->bDeviceClass);
    }
    const usb_config_desc_t *cd = nullptr;
    if (usb_host_get_active_config_descriptor(dev, &cd) == ESP_OK && cd) {
      int off = 0;
      const usb_standard_desc_t *d = (const usb_standard_desc_t *)cd;
      while ((d = usb_parse_next_descriptor_of_type(d, cd->wTotalLength,
                 USB_B_DESCRIPTOR_TYPE_INTERFACE, &off)) != nullptr) {
        const usb_intf_desc_t *i = (const usb_intf_desc_t *)d;
        Serial.printf("usb: interface classe=%02X sub=%02X proto=%02X  %s\n",
                      i->bInterfaceClass, i->bInterfaceSubClass, i->bInterfaceProtocol,
                      i->bInterfaceClass == 0x08 ? "<-- MASS STORAGE (pendrive!)" : "");
      }
    }
    usb_host_device_close(cliente, dev);
  } else if (msg->event == USB_HOST_CLIENT_EVENT_DEV_GONE) {
    Serial.println("usb: dispositivo removido");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== TESTE USB HOST (so leitura) ===");
  for (int p : {6, 2}) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); digitalWrite(p, HIGH); }  // CS/RD: tela fora do barramento
  testaDMenos();
  esp_log_level_set("*", ESP_LOG_VERBOSE); esp_log_set_vprintf(logSerial);

  usb_host_config_t hc = {};
  hc.skip_phy_setup = false;
  hc.intr_flags = ESP_INTR_FLAG_LEVEL1;
  hc.enum_filter_cb = filtro;
  ESP_LOGE("teste", "log do IDF funcionando");
  esp_err_t r = usb_host_install(&hc);
  Serial.printf("usb_host_install: %s\n", esp_err_to_name(r));
  if (r != ESP_OK) { Serial.println("=== FIM (host nao instalou) ==="); return; }

  usb_host_client_config_t cc = {};
  cc.is_synchronous = false;
  cc.max_num_event_msg = 5;
  cc.async.client_event_callback = aoEvento;
  cc.async.callback_arg = nullptr;
  r = usb_host_client_register(&cc, &cliente);
  Serial.printf("usb_host_client_register: %s\n", esp_err_to_name(r));
  xTaskCreate(tarefaLib, "usblib", 6144, nullptr, 10, nullptr);
  xTaskCreate(tarefaCliente, "usbcli", 6144, nullptr, 9, nullptr);
  Serial.println("=== FIM ===");
  Serial.println("usb: aguardando pendrive... (espeta/reespeta o pendrive agora)");
}

// --- rastreio: muda de estado da porta, eventos do stack e nova tentativa a cada 4 s
static int logSerial(const char *f, va_list a) {
  char b[200]; int n = vsnprintf(b, sizeof b, f, a); Serial.print(b); return n;
}
static void tarefaLib(void *) {
  for (;;) {
    uint32_t fl = 0; esp_err_t r = usb_host_lib_handle_events(portMAX_DELAY, &fl);
    if (r != ESP_OK || fl) Serial.printf("[%lu] lib: %s flags=%lx\n", millis(), esp_err_to_name(r), (unsigned long)fl);
  }
}
static void tarefaCliente(void *) { for (;;) usb_host_client_handle_events(cliente, portMAX_DELAY); }

void loop() {
  static uint32_t ant = 0, t = 0; static bool ligado = true;
  uint32_t h = *(volatile uint32_t *)0x60080440 & 0x00061D0F;   // HPRT do controlador
  if (h != ant) {
    ant = h;
    Serial.printf("[%lu] porta %05X conectado=%u habilitado=%u reset=%u energia=%u D+=%u D-=%u\n", millis(), (unsigned)h,
      (unsigned)(h & 1), (unsigned)(h >> 2 & 1), (unsigned)(h >> 8 & 1), (unsigned)(h >> 12 & 1), (unsigned)(h >> 10 & 1), (unsigned)(h >> 11 & 1));
  }
  if (millis() - t > (ligado ? 4000 : 500)) {
    t = millis(); usb_host_lib_info_t i; usb_host_lib_info(&i);
    if (ligado) Serial.printf("[%lu] dispositivos identificados: %d\n", millis(), i.num_devices);
    if (!i.num_devices || !ligado) { ligado = !ligado; usb_host_lib_set_root_port_power(ligado); }
  }
  delayMicroseconds(200);
}
