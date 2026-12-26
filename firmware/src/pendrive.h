// Pendrive no USB nativo (IO19/IO20): USB host + Mass Storage + FatFs.
// FAT12/16/32 pelo FatFs (`fs`, "1:/"); exFAT usa o leitor minimo e o FatFs R0.16 isolado.
#pragma once
#include <Arduino.h>
#include "usb/usb_host.h"
#include "ff.h"
#include "soc/rtc_cntl_struct.h"
#include "soc/usb_serial_jtag_struct.h"
#include "diskio_impl.h"
#include "exfat.h"
#include "exfat_rw.h"

namespace pendrive {

static const char *RAIZ = "1:";                        // a 0 fica para o microSD
static const BYTE UNIDADE = 1;
static const int BUF = 4096;

static usb_host_client_handle_t cliente = nullptr;
static usb_device_handle_t dev = nullptr;
static usb_transfer_t *xfer = nullptr;
static SemaphoreHandle_t fim = nullptr;
static volatile uint8_t novo = 0;          // endereco do dispositivo recem-chegado
static volatile bool saiu = false;
static uint8_t itf, epIn, epOut;
static int mps;
static uint32_t blocos = 0, tamBloco = 0;
static FATFS fs;
static exfat::Volume ex;
static bool temFat = false, temEx = false;

// Sem este filtro a biblioteca (espressif__usb 1.6.1) descarta o dispositivo sem avisar.
static bool filtro(const usb_device_desc_t *, uint8_t *cfg) { *cfg = 1; return true; }

static void aoEvento(const usb_host_client_event_msg_t *m, void *) {
  if (m->event == USB_HOST_CLIENT_EVENT_NEW_DEV) novo = m->new_dev.address;
  else if (m->event == USB_HOST_CLIENT_EVENT_DEV_GONE) saiu = true;
}
static void aoTerminar(usb_transfer_t *) { xSemaphoreGive(fim); }
static volatile bool parar = false;
static bool rodando = false;
static SemaphoreHandle_t parou = nullptr;
static void tarefaLib(void *) {
  for (;;) {
    uint32_t f = 0; usb_host_lib_handle_events(portMAX_DELAY, &f);
    if (f & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS && usb_host_device_free_all() == ESP_OK) break;
    if (parar && f & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE) break;
  }
  xSemaphoreGive(parou); vTaskDelete(nullptr);
}
static void tarefaCliente(void *) {
  while (!parar) usb_host_client_handle_events(cliente, portMAX_DELAY);
  usb_host_client_deregister(cliente);                  // avisa a tarefaLib, que libera o resto
  vTaskDelete(nullptr);
}

static void soltaPhy();

static bool inicia() {
  if (!fim) { fim = xSemaphoreCreateBinary(); parou = xSemaphoreCreateBinary(); }
  parar = false; novo = 0; saiu = false;
  usb_host_config_t hc = {};
  hc.intr_flags = ESP_INTR_FLAG_LEVEL1;
  hc.enum_filter_cb = filtro;
  if (usb_host_install(&hc) != ESP_OK) return false;
  usb_host_client_config_t cc = {};
  cc.max_num_event_msg = 5;
  cc.async.client_event_callback = aoEvento;
  if (usb_host_client_register(&cc, &cliente) != ESP_OK) { usb_host_uninstall(); soltaPhy(); return false; }
  if (!xfer && usb_host_transfer_alloc(BUF, 0, &xfer) != ESP_OK) {
    usb_host_client_deregister(cliente); cliente = nullptr; usb_host_uninstall(); soltaPhy(); return false;
  }
  bool ok = xTaskCreate(tarefaLib, "usblib", 4096, nullptr, 10, nullptr) == pdPASS &&
            xTaskCreate(tarefaCliente, "usbcli", 4096, nullptr, 9, nullptr) == pdPASS;
  if (ok) rodando = true;
  return ok;
}

// Uma transferencia bulk. IN precisa pedir multiplo do MPS; devolve os bytes recebidos ou -1.
static int bulk(uint8_t ep, int n) {
  if (!dev || saiu) return -1;
  bool in = ep & 0x80;
  xfer->device_handle = dev; xfer->bEndpointAddress = ep; xfer->callback = aoTerminar;
  xfer->num_bytes = in ? usb_round_up_to_mps(n, mps) : n;
  if (usb_host_transfer_submit(xfer) != ESP_OK) return -1;
  if (!xSemaphoreTake(fim, pdMS_TO_TICKS(5000))) {     // travou: cancela e espera o retorno
    usb_host_endpoint_halt(dev, ep); usb_host_endpoint_flush(dev, ep);
    xSemaphoreTake(fim, portMAX_DELAY);
    usb_host_endpoint_clear(dev, ep);
    return -1;
  }
  if (xfer->status == USB_TRANSFER_STATUS_COMPLETED) return xfer->actual_num_bytes;
  bool stall = xfer->status == USB_TRANSFER_STATUS_STALL;
  usb_host_endpoint_flush(dev, ep); usb_host_endpoint_clear(dev, ep);
  if (stall) {                                          // tira o endpoint do halt no dispositivo
    USB_SETUP_PACKET_INIT_CLEAR_EP_FEATURE((usb_setup_packet_t *)xfer->data_buffer, ep, 0);
    xfer->bEndpointAddress = 0; xfer->num_bytes = sizeof(usb_setup_packet_t);
    if (usb_host_transfer_submit_control(cliente, xfer) == ESP_OK) xSemaphoreTake(fim, portMAX_DELAY);
    usb_host_endpoint_reset_data_toggle(dev, ep);
  }
  return -1;
}

// Comando SCSI pelo Bulk-Only Transport. `n` bytes de resposta vao para `saida`.
static bool comando(const uint8_t *cdb, int tam, void *dados, int n, bool entrada = true) {
  switch (cdb[0]) {   // TEST UNIT READY, REQUEST SENSE, INQUIRY, READ CAPACITY(10), READ/WRITE(10), SYNC CACHE(10)
    case 0x00: case 0x35: if (n) return false; break;
    case 0x03: case 0x12: case 0x25: case 0x28: if (!entrada || n <= 0) return false; break;
    case 0x2A: if (entrada || n <= 0) return false; break;
    default: return false;
  }
  if (n > BUF) return false;
  static uint32_t tag = 0; tag++;
  uint8_t *b = xfer->data_buffer;
  memset(b, 0, 31);
  memcpy(b, "USBC", 4); memcpy(b + 4, &tag, 4); memcpy(b + 8, &n, 4);
  b[12] = n && entrada ? 0x80 : 0; b[14] = tam; memcpy(b + 15, cdb, tam);
  if (bulk(epOut, 31) != 31) { if (cdb[0] == 0x2A) Serial.println("scsi: WRITE CBW falhou"); return false; }
  int transferidos = 0;
  if (n) {
    if (entrada) {
      transferidos = bulk(epIn, n);
      if (transferidos > 0) memcpy(dados, b, min(transferidos, n));
    } else {
      memcpy(b, dados, n);
      transferidos = bulk(epOut, n);
    }
  }
  int c = bulk(epIn, 13);
  if (c < 0) c = bulk(epIn, 13);                        // o CSW pode vir depois de um stall
  bool ok = c == 13 && !memcmp(b, "USBS", 4) && !memcmp(b + 4, &tag, 4) && b[12] == 0 && transferidos >= n;
  if (!ok && cdb[0] == 0x2A) Serial.printf("scsi: WRITE dados %d/%d, CSW %d, status %u\n", transferidos, n, c, c == 13 ? b[12] : 255);
  return ok;
}

static bool le(uint32_t setor, uint8_t *dst, uint32_t qtd) {
  while (qtd) {
    uint32_t k = min<uint32_t>(qtd, BUF / tamBloco);
    const uint8_t c[10] = {0x28, 0, (uint8_t)(setor >> 24), (uint8_t)(setor >> 16), (uint8_t)(setor >> 8),
                           (uint8_t)setor, 0, (uint8_t)(k >> 8), (uint8_t)k, 0};
    if (!comando(c, 10, dst, k * tamBloco) && !comando(c, 10, dst, k * tamBloco)) return false;
    setor += k; dst += k * tamBloco; qtd -= k;
  }
  return true;
}

static bool escreve(uint32_t setor, const uint8_t *src, uint32_t qtd) {
  while (qtd) {
    uint32_t k = min<uint32_t>(qtd, BUF / tamBloco);
    const uint8_t c[10] = {0x2A, 0, (uint8_t)(setor >> 24), (uint8_t)(setor >> 16), (uint8_t)(setor >> 8),
                           (uint8_t)setor, 0, (uint8_t)(k >> 8), (uint8_t)k, 0};
    if (!comando(c, 10, (void *)(src), k * tamBloco, false) && !comando(c, 10, (void *)(src), k * tamBloco, false)) {
      Serial.printf("scsi: WRITE falhou setor %lu, %lu setores\n", (unsigned long)setor, (unsigned long)k);
      return false;
    }
    setor += k; src += k * tamBloco; qtd -= k;
  }
  return true;
}

static bool sincroniza() {
  const uint8_t c[10] = {0x35}, sense[6] = {0x03, 0, 0, 0, 18, 0};
  if (comando(c, 10, nullptr, 0, false)) return true;
  uint8_t r[18];
  if (comando(sense, 6, r, 18) && (r[2] & 0x0F) == 0x05) {
    Serial.println("scsi: SYNC CACHE nao suportado; dados serao relidos");
    return true;
  }
  Serial.println("scsi: SYNC CACHE falhou");
  return false;
}

static DSTATUS dStatus(BYTE) { return dev && !saiu ? 0 : STA_NOINIT; }
static DRESULT dLe(BYTE, BYTE *b, uint32_t s, UINT n) { return le(s, b, n) ? RES_OK : RES_ERROR; }
static DRESULT dGrava(BYTE, const BYTE *b, uint32_t s, UINT n) { return escreve(s, b, n) ? RES_OK : RES_ERROR; }
static DRESULT dIoctl(BYTE, BYTE c, void *b) {
  switch (c) {
    case CTRL_SYNC: return sincroniza() ? RES_OK : RES_ERROR;
    case GET_SECTOR_COUNT: *(LBA_t *)b = blocos; return RES_OK;
    case GET_SECTOR_SIZE: *(WORD *)b = tamBloco; return RES_OK;
    default: return RES_PARERR;
  }
}

static void fecha() {
  exfatrw::desmonta();
  f_mount(nullptr, RAIZ, 0);
  ff_diskio_unregister(UNIDADE);
  if (dev) { usb_host_interface_release(cliente, dev, itf); usb_host_device_close(cliente, dev); }
  dev = nullptr; saiu = false; blocos = 0; temFat = temEx = false;
}

// Abre o dispositivo que chegou. Devolve nullptr se montou, ou o motivo da falha.
static const char *abre() {
  uint8_t end = novo; novo = 0; saiu = false;
  if (usb_host_device_open(cliente, end, &dev) != ESP_OK) { dev = nullptr; return "não abriu o dispositivo"; }
  const usb_config_desc_t *cd = nullptr;
  usb_host_get_active_config_descriptor(dev, &cd);
  bool achou = false; int off = 0;
  const usb_standard_desc_t *d = (const usb_standard_desc_t *)cd;
  while (d && !achou && (d = usb_parse_next_descriptor_of_type(d, cd->wTotalLength, USB_B_DESCRIPTOR_TYPE_INTERFACE, &off))) {
    const usb_intf_desc_t *i = (const usb_intf_desc_t *)d;
    if (i->bInterfaceClass != 0x08 || i->bInterfaceSubClass != 0x06 || i->bInterfaceProtocol != 0x50) continue;
    itf = i->bInterfaceNumber; epIn = epOut = 0;
    for (int k = 0; k < i->bNumEndpoints; k++) {
      int o = off; const usb_ep_desc_t *e = usb_parse_endpoint_descriptor_by_index(i, k, cd->wTotalLength, &o);
      if (!e || (e->bmAttributes & 3) != 2) continue;
      if (e->bEndpointAddress & 0x80) { epIn = e->bEndpointAddress; mps = e->wMaxPacketSize & 0x7FF; }
      else epOut = e->bEndpointAddress;
    }
    achou = epIn && epOut;
  }
  if (!achou || usb_host_interface_claim(cliente, dev, itf, 0) != ESP_OK) {
    usb_host_device_close(cliente, dev); dev = nullptr; return "não é compatível";
  }
  const uint8_t pronto[6] = {0}, sense[6] = {0x03, 0, 0, 0, 18, 0}, cap[10] = {0x25};
  uint8_t r[18]; bool ok = false;
  for (int k = 0; k < 20 && !ok && !saiu; k++) {        // o primeiro comando costuma dar "unit attention"
    ok = comando(pronto, 6, nullptr, 0);
    if (!ok) { comando(sense, 6, r, 18); delay(100); }
  }
  if (!ok) { fecha(); return "não ficou pronto"; }
  if (!comando(cap, 10, r, 8)) { fecha(); return "não informou o tamanho"; }
  blocos = ((uint32_t)r[0] << 24 | r[1] << 16 | r[2] << 8 | r[3]) + 1;
  tamBloco = (uint32_t)r[4] << 24 | r[5] << 16 | r[6] << 8 | r[7];
  if (tamBloco < 512 || tamBloco > 4096 || (tamBloco & (tamBloco - 1))) { fecha(); return "setor não suportado"; }
  static const ff_diskio_impl_t disco = {dStatus, dStatus, dLe, dGrava, dIoctl};
  ff_diskio_register(UNIDADE, &disco);
  temFat = f_mount(&fs, RAIZ, 1) == FR_OK;
  static uint8_t mbr[4096];                             // exFAT: no inicio do disco ou numa particao MBR tipo 07
  uint32_t exInicio = 0;
  temEx = exfat::monta(ex, le, 0, tamBloco);
  if (!temEx && le(0, mbr, 1) && mbr[510] == 0x55 && mbr[511] == 0xAA)
    for (int i = 0; i < 4 && !temEx; i++) {
      const uint8_t *e = mbr + 446 + 16 * i;
      exInicio = exfat::u32(e + 8);
      if (e[4] == 0x07) temEx = exfat::monta(ex, le, exInicio, tamBloco);
    }
  if (temEx && !exfatrw::monta(le, escreve, sincroniza, exInicio, tamBloco)) Serial.printf("exfat rw: falha %d\n", exfatrw::ultimoErro());
  if (temFat || temEx) return nullptr;
  fecha();
  return "sem FAT nem exFAT";
}

// Devolve IO19/IO20 ao GPIO: passa o PHY interno para o USB-Serial-JTAG (pad desligado).
static void soltaPhy() {
  RTCCNTL.usb_conf.sw_hw_usb_phy_sel = 1; RTCCNTL.usb_conf.sw_usb_phy_sel = 0;
  USB_SERIAL_JTAG.conf0.usb_pad_enable = 0;
}

static bool ativo() { return rodando; }

// Desliga o USB e devolve IO19/IO20 para GPIO (a tela usa os dois como D4/D5).
static bool termina() {
  if (!rodando) { soltaPhy(); return true; }
  fecha();
  parar = true; usb_host_client_unblock(cliente);
  if (!xSemaphoreTake(parou, pdMS_TO_TICKS(7000))) return false;
  rodando = false;
  if (usb_host_uninstall() != ESP_OK) return false;
  soltaPhy();
  return true;
}

}  // namespace pendrive
