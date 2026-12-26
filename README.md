<div align="center">

# CyberDeck

**Cyberdeck de bolso baseado em ESP32-S3 — ferramenta pessoal de teste de segurança (pentest) de redes e dispositivos.**

[![Versão](https://img.shields.io/badge/firmware-1.24.2-00b894)](NOTAS.md)
[![Plataforma](https://img.shields.io/badge/MCU-ESP32--S3%20N16R8-informational)](firmware/platformio.ini)
[![Build](https://img.shields.io/badge/PlatformIO-build%20ok-orange)](firmware/platformio.ini)
[![Testes](https://img.shields.io/badge/testes%20nativos-198-success)](firmware/test)
[![Licença](https://img.shields.io/badge/licen%C3%A7a-GPLv2%2B-blue)](#licença)

<img src="docs/img/painel-home.png" alt="Tela inicial do CyberDeck" width="48%"> <img src="docs/img/menu-wifi.png" alt="Menu Wi-Fi do CyberDeck" width="48%">

*Interface monocromática e densa em 320×240, navegável por toque resistivo e por dois botões físicos (NEXT/OK).*

</div>

---

> [!IMPORTANT]
> **Uso autorizado apenas.** Este projeto é uma ferramenta de segurança destinada a
> testes em redes e equipamentos **do próprio dono** ou em laboratório com
> **autorização explícita**. Usar qualquer função de ataque contra terceiros é ilegal
> na maioria das jurisdições. O autor e os contribuidores não se responsabilizam por
> uso indevido. Leia [Uso responsável](#uso-responsável) antes de qualquer coisa.

## Sobre

O CyberDeck é um dispositivo portátil faça-você-mesmo construído sobre um ESP32-S3
(16 MB de flash, 8 MB de PSRAM) dentro de uma caixa Patola PB-114, com tela de 2,4",
NFC, infravermelho, antena Wi-Fi externa e porta USB-A para pendrive. O firmware é
escrito em C++ sobre o framework Arduino/ESP-IDF, com foco em **ser enxuto**: sem
tarefas, buffers permanentes ou dependências desnecessárias. Capturas e históricos
ficam no pendrive, nunca na flash interna, e segredos nunca entram em logs ou na rede.

Todo o código de parsing, criptografia e lógica de interface é coberto por uma suíte
de **198 testes nativos** que roda no host, sem placa.

## Funcionalidades

| Área | O que faz |
| --- | --- |
| **Wi-Fi** | Scanner, conexão manual/por redes salvas, captura WPA (handshake/PMKID), PMKID ativo, teste de dicionário offline (PBKDF2), Evil Twin com portal cativo, beacon flood, deauth e observação de probes. |
| **Rede / MITM** | Reconhecimento da sub-rede (ARP sweep, portas, banners, mDNS), descoberta de serviços (SSDP, SNMP, MQTT), varredura de superfície HTTP, monitoramento de dispositivos e MITM com captura de DNS e credenciais em texto claro. |
| **Bluetooth LE** | Scan estendido por sinal e jammers BLE didáticos (Fast Pair e multimarca). |
| **NFC** | Leitura e clonagem, escrita de URL/texto NDEF, emulação de etiqueta Type 4, recuperação de chave MIFARE (darkside) e navegação hex dos blocos salvos. |
| **Infravermelho** | Captura de sinais brutos e NEC, nomeação das capturas e retransmissão. |
| **Sistema** | OTA por Wi-Fi (sem cabo), servidor MCP/HTTP read-only, log de eventos ao vivo, cofre de redes cifrado (AES-256-GCM), calibração de toque e de bateria, gestão de energia (descanso/deep sleep) e jogos (Blackjack e *Do Zero ao Milhão*). |

O estado detalhado e o que falta validar na placa ficam em [`NOTAS.md`](NOTAS.md);
o manual completo de uso em [`MANUAL.md`](MANUAL.md).

## Hardware

- **MCU:** ESP32-S3 UNO N16R8 (16 MB flash QIO, 8 MB PSRAM octal), Wi-Fi 2,4 GHz + BLE.
- **Tela:** shield TFT 2,4" ILI9341, 320×240, toque resistivo.
- **NFC:** PN532 V3 (I²C, endereço 0x24).
- **IR:** receptor KY-022 + emissor KY-005 (38 kHz via periférico RMT).
- **Entrada:** dois botões físicos (NEXT/OK) + toque.
- **Outros:** antena Wi-Fi externa via pigtail U.FL, porta USB-A fêmea para pendrive, alimentação por power bank.
- **Caixa:** Patola PB-114.

A pinagem completa, a fiação e os detalhes elétricos de cada módulo estão em
[`docs/HARDWARE.md`](docs/HARDWARE.md). O modelo 3D técnico 1:1 está em `index.html`
(Three.js; sirva com `python3 -m http.server` na raiz).

## Build e testes

Pré-requisitos: [PlatformIO](https://platformio.org/). Os testes nativos de exFAT
exigem `mkfs.exfat`/`fsck.exfat` instalados.

```sh
cd firmware
pio test -e native      # 198 testes de host, sem placa
pio run -e cyberdeck     # compila o firmware
```

O binário sai em `firmware/.pio/build/cyberdeck/firmware.bin`.

Para gravar pela serial (CH340), use o ambiente padrão do PlatformIO (`pio run -e cyberdeck -t upload`).

## Atualização por Wi-Fi (OTA)

Sem cabo, pelo AP temporário do próprio aparelho:

1. No CyberDeck, abra **Ajustes → Atualizar por WiFi**.
2. No PC, conecte-se ao AP aberto `CyberDeck_OTA` (o aparelho fica em `192.168.4.1`).
3. Envie o binário:

```sh
cd firmware
MD5=$(md5sum .pio/build/cyberdeck/firmware.bin | cut -d' ' -f1)
curl --fail -F "f=@.pio/build/cyberdeck/firmware.bin;type=application/octet-stream" \
  "http://192.168.4.1/update?md5=$MD5"
```

Também há OTA pela rede normal, pelo Monitor Wi-Fi (exige chave). Detalhes em
[`MANUAL.md`](MANUAL.md) e [`AGENTS.md`](AGENTS.md).

## Acesso pela rede (MCP / HTTP)

Enquanto o Monitor Wi-Fi ou o AP OTA estão abertos, o aparelho expõe um endpoint
**MCP read-only** (Streamable HTTP stateless) em `http://cyberdeck.local/mcp` ou
`http://<IP>/mcp`. Ele só **lê** estado, redes, eventos e logs — não existem
ferramentas MCP para iniciar ataques ou gravar firmware.

```sh
curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"device_status","arguments":{}}}'
```

Recursos e ferramentas completos, autenticação por Bearer e exemplos estão em
[`AGENTS.md`](AGENTS.md).

## Estrutura do repositório

```text
firmware/
  src/            Firmware (sistema.cpp + módulos .h por área)
  test/           36 suítes de testes nativos (Unity)
  platformio.ini  Ambientes: cyberdeck (placa) e native (host)
docs/
  HARDWARE.md     Pinagem, fiação e BOM
  img/            Capturas da interface
design/           Mockups de interface, mapa de navegação e protótipos
previa/           Protótipos HTML da tela (info.html espelha o firmware)
shell/ + parts/   Fontes do modelo 3D (index.html é gerado por build.sh)
MANUAL.md         Manual completo de uso
NOTAS.md          Caderno de desenvolvimento (histórico por versão)
AGENTS.md         Guia de desenvolvimento, build e protocolo MCP/OTA
```

> `index.html` e alguns headers (`jogos/milhao.txt`) são **gerados** — não edite à mão.
> Veja `build.sh` e as notas em `.gitignore`.

## Uso responsável

Este firmware inclui capacidades ofensivas (deauth, beacon flood, Evil Twin, captura
de handshake, MITM, jammers BLE). Elas existem para que o dono possa **auditar a
própria infraestrutura** e aprender sobre segurança de redes. Antes de usar:

- Opere **somente** em redes e dispositivos que você possui ou foi **explicitamente
  autorizado por escrito** a testar.
- Interferência em espectro de rádio e interceptação de comunicações de terceiros são
  crimes em quase todos os países. A responsabilidade legal é inteiramente do operador.
- O aparelho usa um MAC localmente administrado e aleatório; mesmo assim, não há
  anonimato — registre e respeite o escopo de cada teste.
- Credenciais capturadas em laboratório são dados sensíveis: mantenha-as no pendrive,
  fora de repositórios e serviços externos.

## Licença

O firmware incorpora componentes de terceiros sob licenças diversas — entre eles
`crapto1`/`crypto1`/`darkside_recover` sob **GPLv2+**. Por isso o binário combinado é
uma obra derivada e deve ser distribuído sob **GPLv2 ou posterior**. Os avisos e
licenças dos componentes de terceiros estão em
[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md).

> **Ainda falta adicionar o arquivo `LICENSE`.** A escolha recomendada, compatível com
> os componentes embutidos, é a **GPL-3.0** (ou GPL-2.0-or-later).

## Créditos

Projeto pessoal de hardware e firmware. Componentes de terceiros creditados em
[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md).
