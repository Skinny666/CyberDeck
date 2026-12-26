# Hardware

Referência de hardware do CyberDeck: placa, módulos, pinagem e fiação.
O histórico de montagem e as medições físicas completas ficam em [`../NOTAS.md`](../NOTAS.md).

## Lista de componentes (BOM)

| Componente | Detalhe |
| --- | --- |
| MCU | ESP32-S3 UNO N16R8 — 16 MB flash (QIO), 8 MB PSRAM octal, Wi-Fi 2,4 GHz + BLE |
| Tela | Shield TFT 2,4" ILI9341, 320×240, toque resistivo (slot micro-SD do shield não usado) |
| NFC | PN532 V3 (I²C, DIP 1 ON / 2 OFF, endereço 0x24, 3,3 V) |
| Receptor IR | KY-022 (saída ativa em nível baixo) |
| Emissor IR | KY-005 (2 fios; resistor série **obrigatório de 120 Ω em 3,3 V**) |
| Botões | 2× push-button momentâneo 1NO (NEXT/OK), `INPUT_PULLUP` interno |
| Antena | Pigtail U.FL Ø1,2, 144 mm, no conector U.FL do módulo ESP32 |
| Armazenamento | Porta USB-A fêmea para pendrive |
| Alimentação | Power bank (cabo lateral, junto das portas) |
| Caixa | Patola PB-114 |

## Mapa UNO → GPIO

```text
D0=IO44  D1=IO43  D2=IO18  D3=IO17  D4=IO19  D5=IO20  D6=IO3  D7=IO14
D8=IO21  D9=IO46  D10=IO10 D11=IO11 D12=IO13 D13=IO12
SDA=IO8  SCL=IO9
A0=IO2   A1=IO1   A2=IO7   A3=IO6   A4=IO5   A5=IO4
```

### Pinos reservados — **não usar**

- **Strapping:** IO0, IO3, IO45, IO46
- **PSRAM octal (N16R8):** IO35, IO36, IO37
- **USB nativo:** IO19, IO20
- **UART0 (CH340):** IO43, IO44

Fileiras internas de furos banhados (não existem no UNO padrão) que ficam livres:
**IO42, IO41, IO40, IO39, IO38** (lado digital) e IO48/IO47/IO16/IO15 (IO45 é strapping).

## O que o shield TFT ocupa

O shield ILI9341 usa praticamente todo o barramento: **D2–D9** (dados), **A0–A3** em
RD/WR/RS/CS, **A4 em LCD_RESET** e **D10–D13** no micro-SD (não utilizado). Sobram
**D0, D1 e A5**.

Nesta placa **SDA (IO8) e SCL (IO9) são GPIOs próprios**, então o problema clássico de
"o shield mata o I²C" (curto com A4/A5 no UNO clássico) **não se aplica** — o PN532
pode compartilhar o aparelho com a tela.

## Fiação implementada

| Módulo | Sinal | Destino | Obs. |
| --- | --- | --- | --- |
| PN532 | SDA | IO8 (SDA) | header em L: GND, VCC, SDA, SCL |
| | SCL | IO9 (SCL) | |
| | VCC | 3V3 | |
| | GND | GND (header power) | |
| KY-022 (RX IR) | S | **IO39** | pino do meio é sempre VCC; externos trocam entre clones |
| | + | 3V3 | |
| | − | GND | |
| KY-005 (TX IR) | S | **IO38** | resistor série 120 Ω; evitar IO17/IO18 para a portadora RMT |
| | − | GND (header power) | sem pino VCC (2 fios) |
| Botão NEXT | sinal / GND | **IO41** / GND | 1NO momentâneo |
| Botão OK | sinal / GND | **IO40** / GND | 1NO momentâneo |
| Antena | pigtail U.FL | U.FL do módulo ESP32 | 144 mm |

Fio 26 AWG (Ø1,3 mm). As pontas dos fios no modelo 3D vêm do mapa de pinos da placa
(`ESP_PINS`) e dos pinos de cada módulo (`userData.pins`), não de números digitados.

## Notas elétricas

- **PN532 V3:** alimentar em 3,3 V; serigrafia da frente é I²C, a do verso HSU nos
  mesmos pinos. Chaves DIP para I²C: 1 ON, 2 OFF.
- **KY-022:** o pino central é VCC; ligue pela serigrafia, não pela foto.
- **KY-005:** não tem VCC. Dos 3 pinos, o do meio é GND pelo pad do resistor (fica em
  aberto se o resistor não vier soldado); o `−` é GND direto. Meça continuidade entre
  `S` e o pino do meio antes de ligar. Resistor série de 120 Ω é obrigatório.
- **Emissor IR:** a portadora de 38 kHz precisa sair pelo periférico **RMT**. Evite
  IO17 e IO18 (drive de 10 mA em vez de 20).

## Identidade na rede

O MAC base é localmente administrado, unicast e aleatório, gerado uma vez e guardado na
NVS (`wifimac/mac`); permanece entre sessões, reboots e OTAs. A interface AP usa uma
cópia com o último byte alterado (`^= 1`), para que AP e STA nunca compartilhem o mesmo
endereço.

- Hostname DHCP: `cyberdeck`
- mDNS: `cyberdeck.local`, serviço `_mcp._tcp` na porta 80
- Endpoint MCP: `http://cyberdeck.local/mcp`

Para descobrir o aparelho na rede sem o IP:

```sh
getent hosts cyberdeck.local
avahi-browse -rt _mcp._tcp
```
