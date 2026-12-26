# HANDOFF — teste de USB host (ler pendrive) — 2026-12-26

Estado exato pra outro agente continuar. **Regra histórica até a 0.9.8: SÓ LEITURA.**
Na 1.0.0 o usuário autorizou gravação, restrita pelo software a `/cyberdeck`. Continua
proibido formatar, reparticionar ou apagar dados; a cópia física exige o pendrive montado.

## Armazenamento persistente — 1.0.0

- Estrutura: `/cyberdeck/templates/{roteadores,sociais}` + `splash.html`,
  `/cyberdeck/credenciais/capturas.jsonl`, `/cyberdeck/credenciais/handshakes.jsonl`,
  `/cyberdeck/nfc/cartoes.bin` e `/cyberdeck/ir/capturas.txt`.
- Preparar: `python3 firmware/prepara_pendrive.py /caminho/do/pendrive --mover`.
  O `--mover` remove os HTMLs-fonte do repositório somente após conferir a cópia.
- Regenerar metadados/prévias: `CYBERDECK_USB=/caminho/do/pendrive firmware/gera.sh`.
- O Evil Twin só inicia depois de carregar e validar os templates em PSRAM. Sem pendrive
  ou template inválido, a tela mostra o motivo.
- Credenciais são acrescentadas em JSONL e sincronizadas; a tela guarda as 16 recentes,
  enquanto o arquivo conserva o histórico. Falha deixa a entrada em RAM como “não salva”,
  com retry no detalhe. Excluir uma credencial salva regrava o JSONL sem o registro
  via `.apagar` + rename. O arquivo é legível por quem tiver acesso físico ao pendrive.
- NFC salva até 6 cartões (dump/chaves) em `nfc/cartoes.bin`; IR salva até 16 capturas
  NEC em `ir/capturas.txt`. Ambas as listas permitem reutilizar e apagar com confirmação.
- Captura handshake (1.2.0): cada EAPOL-Key detectado vira uma linha JSONL em
  `credenciais/handshakes.jsonl` (msg, pmkid, sta, bssid, quando, hex). A fila em RAM é
  drenada pelo loop, nunca pelo callback do rádio.
- exFAT leitura/escrita usa FatFs R0.16 + patches oficiais 1 e 2 em `src/fatfs_exfat`,
  isolado do FatFs do Arduino. O leitor sequencial antigo continua na navegação.
- Validação local: 47/47 testes nativos com imagem exFAT e `fsck.exfat`; build e OTA da
  1.0.0 passaram (`GRAVADO 1588304 bytes`).
- Na placa é necessário retirar/reespetar o pendrive após o boot para enumerar. Com esse
  procedimento, os 17 templates foram gravados e relidos com sucesso. A tela confirmou
  `/cyberdeck`, `credenciais`, `templates`; o portal iniciou com splash + 4 painéis do USB.
- O portal exigia mais que os 8 KB originais de pilha; a tarefa principal agora tem 16 KB.
  Medição após carregar os modelos: 7.712 bytes livres no pior ponto observado.
- Este pendrive responde `ILLEGAL REQUEST` para SYNCHRONIZE CACHE. O firmware aceita somente
  essa indicação de comando não suportado e relê os dados; outras falhas continuam erro.
- QA de credencial aprovado: após envio pelo celular e retorno ao início, a tela recarregou
  `credenciais: 1 recentes` do pendrive. Os HTMLs-fonte locais foram removidos após a cópia
  física verificada. Remoção do pendrive no instante exato de uma escrita não foi simulada.

## Visualizador de arquivos — 1.2.0

- O detalhe oferece “abrir texto” para extensões textuais e “ver foto” para BMP/PNG.
- Texto UTF-8: 32 KB por arquivo, 14 linhas por página e botão “mais”.
- BMP 24 bits sem compressão e PNG até 4 MB; PNG é decodificada por Pngle 1.1.0
  (commit `b1c6819`, MIT, `src/pngle`), sem framebuffer extra. BMP/PNG usam PSRAM.
- QA na placa: `capturas.jsonl` abriu como texto; uma PNG real de `Alcatraz` foi
  redimensionada e exibida. O cálculo de escala usa IHDR, não os passos do callback Adam7.
- Suíte nativa completa inclui BMP/PNG válidos, inválidos e truncados.

## Onde paramos (diagnóstico em andamento)

Fazendo um **teste de enumeração USB host** pra validar a solda do USB-A antes de
implementar leitura de pendrive (MSC+FAT).

- **VBUS (5V) e GND: OK** — confirmado porque o celular do usuário **carrega** quando
  espetado na USB-A soldada.
- **Dados (D+/D−): NÃO funcionam** — o host instala (`usb_host_install: ESP_OK`) mas
  **não enumera nenhum dispositivo**. Testados e nenhum apareceu no serial:
  pendrive, celular (reespetado) e **dongle de mouse sem fio** (HID, teste confiável).
- Usuário inspecionou: branco e verde **firmes**, preto no GND, **sem ponte** aparente
  entre IO19 e IO20.

### CONCLUÍDO — tela Pendrive no firmware normal 0.9.8 (2026-12-26, noite)
- `src/tela_pendrive.h` + `sistema.cpp`; `build_src_filter` normal restaurado; **gravado na placa**.
- Branco (IO19) ressoldado: 160 de 160 ciclos OK no `teste_tela_usb.cpp`. Causa mais provável da trava
  antiga: mau contato no branco (não provado). Se travar de novo, reespetar e suspeitar da solda.
- Na placa, por comandos no cabo: 19 de 19 entradas na tela (445 ms cada, sem perda de memória), pasta,
  voltar, detalhes, uso depois de Wi-Fi e de Bluetooth, 0 de 3669 pontos errados, NFC achado em 0x24.
- **Falta testar com a mão:** toque nos itens; tirar e espetar o pendrive com a tela aberta.
- Nesta revisão 0.9.8 o pendrive era **somente leitura**; ver a seção 1.0.0 acima.

### RESOLVIDO (2026-12-26, 20h) — pendrive detectado
- `VID=0781 PID=5571`, interface `classe=08 sub=06 proto=50` (Mass Storage, SCSI, Bulk-Only).
  Detectado em 2 de 2 reinícios. **Os "próximos passos" de solda abaixo estão superados.**
- **Causa: software.** Nesta lib (`espressif__usb` 1.6.1, compilada com
  `USB_HOST_ENABLE_ENUM_FILTER_CALLBACK`), sem `usb_host_config_t.enum_filter_cb` o dispositivo
  é descartado no meio da enumeração, sem log. Com um filtro que devolve `true` e configuração 1,
  funciona. Os testes negativos anteriores, portanto, **não provavam solda ruim**.
- IO19 estava frouxo e foi ressoldado. Verificado depois: sem curto, D+ alto só com o pendrive,
  D- responde ao reset (chirp).
- **IO19/IO20 também são D4/D5 da tela**: os dois revezam os pinos (ver abaixo).
- **Leitura de arquivos na 0.9.8:** `src/pendrive.h` (USB + Mass Storage + FatFs) e
  `src/exfat.h` (leitor exFAT próprio; a lib vem sem exFAT). Naquela revisão `comando()` só
  aceitava consulta/leitura; a 1.0.0 adiciona WRITE/SYNC. Teste: `src/teste_pendrive.cpp`, no `build_src_filter` quando for usar. Pendrive do usuário: Ventoy, partição 1 exFAT 31 GB + partição 2 FAT16 32 MB.
  Medido: ~490 KB/s (FAT16) e ~1 MB/s (exFAT).
- Outros testes: `teste_usbhost.cpp` (detecção) e `teste_usbpinos.cpp` (nível dos pinos).
- Sequência do revezamento: tela em GPIO → CS/RD/WR altos e IO19/20 em entrada →
  `pendrive::inicia()/abre()` → ler → `pendrive::termina()` → IO19/20 em saída. A tela mantém a
  imagem, mas não pode ser desenhada com o USB ligado. Abrir e listar leva ~0,7 s.
- Pegadinha já resolvida: depois de `usb_host_uninstall()` os pinos só soltam passando o PHY
  interno ao USB-Serial-JTAG (`RTCCNTL.usb_conf`), feito em `pendrive::termina()`.
- Sem suporte: NTFS. Não testados: GPT com exFAT, hubs.

### Próximos passos (nesta ordem) — usuário está esquentando o ferro
1. **Reforçar as soldas de dados**: reflow em IO19 e IO20 com um tiquinho de solda nova
   (contato "firme" visual pode ser frio). Reconfirmar que IO19 e IO20 **não estão em
   curto** entre si.
   → Reespetar o **dongle do mouse** e capturar o serial (ver comando abaixo).
   → Se aparecer `usb: DISPOSITIVO DETECTADO ... interface classe=03` = dados OK.
2. **Se continuar nada**: trocar **branco ↔ verde** (cabo pode não seguir o padrão de
   cores; D+/D− invertidos). Reespetar o dongle e capturar de novo.
3. Se nem assim: suspeitar de mau contato oculto / pino errado. Confirmar que os pinos
   onde o branco/verde estão soldados são mesmo IO19/IO20 do chip.

## Fiação (do NOTAS.md)
USB-A fêmea (cabo OTG cortado) no **USB nativo do S3**:
`vermelho → 5V, preto → GND, branco → IO19 (D−), verde → IO20 (D+)`.
Gravação/serial é pelo **CH340C (USB-C, IO43/IO44)** — independente do USB nativo.

## Como testar (comandos)
Pasta: `/mnt/dados/CyberDeck/firmware`. Python do PlatformIO: `~/.platformio/penv/bin`.

- Arquivo de teste: `src/teste_usbhost.cpp` (só leitura: instala host, abre device,
  imprime VID/PID e classe da interface; **não** monta FAT, **não** lê setores).
- `platformio.ini` está **temporariamente** com
  `build_src_filter = -<*> +<teste_usbhost.cpp>` (era `+<sistema.cpp> +<crapto1.c>
  +<crypto1.c> +<darkside_recover.c>`).

Compilar e gravar o teste:
```
cd /mnt/dados/CyberDeck/firmware && ./gravar.sh --sem-tela
```

Capturar o serial por 18s SEM reset (pra ver o evento ao reespetar o dispositivo):
```
~/.platformio/penv/bin/python - <<'PY'
import time, serial
s=serial.Serial(); s.port='/dev/ttyUSB0'; s.baudrate=115200; s.timeout=0.3
s.dtr=False; s.rts=False; s.open()
t=time.time(); buf=b''
while time.time()-t<18: buf+=s.read(4096)
s.close()
print(buf.decode('utf-8','replace')[-3000:])
PY
```
Procurar no serial: `DISPOSITIVO DETECTADO`, `interface classe=`, `removido`.

## Viabilidade (já confirmada) de ler pendrive
- Framework: **ESP-IDF 6.1** (arduino-esp32 recente).
- **Disponível**: `usb/usb_host.h` (host core) e **FatFs** (`fatfs/src/ff.h`,
  `esp_vfs_fat.h`).
- **AUSENTE**: o componente pronto `usb_host_msc` (`msc_host_install` /
  `msc_host_vfs_register`). Para ler arquivos será preciso **ou** vendorar esse
  componente (risco: IDF 6.1 é muito novo), **ou** escrever o MSC na mão
  (Bulk-Only Transport + SCSI READ) e plugar no FatFs. Trabalho de horas + teste.

## Como RESTAURAR o firmware normal (quando terminar o teste)
1. `platformio.ini`: voltar o filtro para
   `build_src_filter = -<*> +<sistema.cpp> +<crapto1.c> +<crypto1.c> +<darkside_recover.c>`.
2. (Opcional) remover `src/teste_usbhost.cpp`.
3. `cd /mnt/dados/CyberDeck/firmware && ./gravar.sh --sem-tela`.

## Já feito e COMMITADO LOCAL (commit `9481fd5`, sem push — fica só local por decisão do usuário)
- Receptor IR (IO39): solda fria refeita, lê NEC estável (EC2C/4D).
- Emissor IR (IO38): LED salvo de controle + resistor 51 Ω, emissão confirmada na câmera.
- USB-A host soldado (IO19/IO20 + 5V) — é o que este handoff está testando.
- Detalhes em `NOTAS.md`. Patches de teste do IR já revertidos (sistema.cpp limpo).

> ATENÇÃO: `src/teste_usbhost.cpp` e a mudança do `build_src_filter` em `platformio.ini`
> são do teste e **ainda não estão commitados**. Não commitar o estado de teste como se
> fosse o firmware normal.
