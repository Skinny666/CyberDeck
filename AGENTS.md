# CyberDeck — guia para agentes

## Objetivo e limites

CyberDeck pessoal baseado em ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM), tela 320×240, Wi-Fi 2,4 GHz, BLE, NFC, IR e pendrive USB. Ferramentas de segurança somente em redes/equipamentos do dono ou laboratório autorizado.

O firmware deve continuar enxuto: sem tarefas, dependências ou buffers permanentes desnecessários. Capturas e históricos ficam no pendrive, não na flash interna. Não grave senhas, chaves ou tokens reais no repositório.

Versão atual do código: **1.24.1**. O estado detalhado e a validação física pendente estão em `NOTAS.md`.

## Arquivos principais

- `firmware/src/sistema.cpp`: UI, navegação, conexões e módulos.
- `firmware/src/atualiza_wifi.h`: OTA, Monitor WiFi e servidor HTTP/MCP.
- `firmware/src/mcp_server.h`: parser JSON-RPC e serialização MCP.
- `firmware/src/eventos.h`: anel global de eventos, filtros e JSON incremental.
- `firmware/src/energia.h` / `bateria.h`: política pura de descanso e retomada da calibração, testadas no host.
- `firmware/src/rle.h` / `olho_sprites.h`: decoder RLE e frames comprimidos do olho.
- `firmware/src/navegacao.h`: pilha fixa de página, foco, filtro e seleção para retorno composto.
- `firmware/src/toque_ajuste.h` / `calibracao_tela.h`: ajuste dos seis coeficientes e calibração guiada na NVS.
- `firmware/src/rede_mitm.h`: ARP/IPv4/DNS puros.
- `firmware/src/recon.h` / `rede_servicos.h`: parsers puros de reconhecimento, HTTP, mDNS, SSDP, SNMP e MQTT.
- `firmware/src/texto_layout.h`: medida de fontes e quebra UTF-8 por palavras, testada no host.
- `firmware/src/portal_parse.h`: parsing e montagem de templates do portal, testados no host.
- `firmware/src/captura_json.h` / `capturas_tela.h`: leitura paginada dos JSONL de captura no aparelho.
- `firmware/src/ble_scan.h`: unidades da descoberta BLE estendida, testadas no host.
- `firmware/src/rede_*_tela.h`: fluxos não bloqueantes de serviços, HTTP e monitor conectados.
- `firmware/src/wifi_mac.h` / `wifi_mac_endereco.h`: MAC base localmente administrado, aleatório e persistente na NVS; derivação distinta de AP testada no host.
- `firmware/src/wifi_reconexao.h`: espera progressiva testada para conexão manual e Monitor STA.
- `firmware/src/wifi_crypto.h` / `wifi_verif.h` / `wifi_wps.h`: WPA PMKID/MIC incremental, dicionário e quadros/WSC puros, testados no host.
- `firmware/src/armazenamento_usb.h`: armazenamento no pendrive.
- `firmware/src/milhao.h` / `tela_milhao.h`: jogo Do Zero ao Milhão (regras puras / telas).
- `firmware/test/`: testes Unity nativos.
- `index.html` é gerado; não editar diretamente. Fontes em `parts/`, `shell/` e `build.sh`.

## Build e testes

```sh
cd /mnt/dados/CyberDeck/firmware
/home/skinny/.platformio/penv/bin/pio test -e native
/home/skinny/.platformio/penv/bin/pio run -e cyberdeck
```

Binário gerado:

```text
/mnt/dados/CyberDeck/firmware/.pio/build/cyberdeck/firmware.bin
```

Depois de mudanças, rodar testes e build, medir RAM/flash, revisar segurança e atualizar `NOTAS.md`. Se este guia mudar de comportamento, atualizar o próprio `AGENTS.md`.

## Worktrees e integração obrigatória

- Cada alteração de firmware usa um worktree/branch próprio, derivado da versão mais recente, incluindo mudanças ainda não commitadas. Não editar uma versão antiga isolada nem descartar funcionalidades fora do escopo.
- Depois dos testes, build e gates aplicáveis, integrar o resultado à pasta principal `/mnt/dados/CyberDeck`, preservando arquivos alheios e validações físicas pendentes. Não apagar arquivos para igualar árvores.
- A versão integrada é a fonte atual do projeto. Gerar o binário novamente em `/mnt/dados/CyberDeck/firmware/.pio/build/cyberdeck/firmware.bin`; esse é o caminho padrão entregue ao usuário.
- Depois de integrar e validar a pasta principal, remover os worktrees e branches temporários dessa entrega, mantendo somente a árvore principal e branches ainda necessários. Confirmar antes que nenhuma mudança existe apenas no temporário.
- Commit, merge de commits, push e OTA exigem autorização explícita. Integração local não transforma validação física pendente em aprovada.

## Identidade na rede

O MAC base é localmente administrado, unicast e aleatório, gerado uma única vez e guardado na NVS (`wifimac/mac`). A STA usa esse valor, que permanece entre sessões, reboots e OTAs para o DHCP reconhecer o aparelho. A interface AP usa uma cópia com o último byte alterado por `^= 1`, sem modificar a base, para que AP e STA nunca compartilhem o mesmo endereço. Identificar também pelos identificadores lógicos:

- Hostname DHCP: `cyberdeck`.
- Nome mDNS: `cyberdeck.local`.
- Serviço mDNS: `_mcp._tcp`, porta 80, TXT `path=/mcp` e `version=<versão>`.
- Endpoint MCP: `http://cyberdeck.local/mcp` ou `http://<IP>/mcp`.
- `/estado` e `device_status` incluem `"id":"cyberdeck"` e a versão.
- O IP atual aparece em **Ajustes → Monitor WiFi**.

PC e CyberDeck precisam estar na **mesma rede** para o modo Monitor. Para descobrir sem usar o IP:

```sh
getent hosts cyberdeck.local
avahi-browse -rt _mcp._tcp
```

Se mDNS não funcionar no PC, usar o IP mostrado na tela ou o hostname `cyberdeck` no roteador/DHCP. Para IP fixo, reservar no DHCP o MAC atual; ele não muda a cada sessão. Na primeira ativação da 1.14.2 o IP ainda pode mudar uma última vez.

## OTA sem USB

### Caminho recomendado: AP temporário do CyberDeck

1. Compilar o firmware com o comando acima.
2. No CyberDeck, abrir **Ajustes → Atualizar por WiFi**.
3. No PC, conectar ao AP aberto `CyberDeck_OTA`. O aparelho fica em `192.168.4.1`; o PC não terá internet nesse modo.
4. Enviar o binário:

```sh
cd /mnt/dados/CyberDeck/firmware
MD5=$(md5sum .pio/build/cyberdeck/firmware.bin | cut -d' ' -f1)
curl --fail -F "f=@.pio/build/cyberdeck/firmware.bin;type=application/octet-stream" \
  "http://192.168.4.1/update?md5=$MD5"
```

5. Esperar resposta `GRAVADO ... - reiniciando`. Em falha, a versão anterior continua disponível.
6. Reconectar o PC à rede Wi-Fi normal depois do reboot.

O AP OTA também expõe `/mcp` em `192.168.4.1`, sem Bearer, mas `wifi_scan` fica indisponível nesse modo. Não usar MCP durante o upload.

### OTA pelo Monitor, na rede normal

Primeiro provisionar uma vez pelo AP: abrir `http://192.168.4.1/wifi` e informar SSID 2,4 GHz, senha e uma chave local. Depois abrir **Ajustes → Monitor WiFi**.

```sh
CD_IP=192.168.1.138  # exemplo: usar o IP atual da tela
CD_KEY='SUA_CHAVE'
cd /mnt/dados/CyberDeck/firmware
MD5=$(md5sum .pio/build/cyberdeck/firmware.bin | cut -d' ' -f1)
curl --fail -F "f=@.pio/build/cyberdeck/firmware.bin;type=application/octet-stream" \
  "http://$CD_IP/update?key=$CD_KEY&md5=$MD5"
```

Ao abrir o Monitor, se a NVS não tiver SSID, o aparelho usa a conexão manual atual; se não houver chave, gera uma local de 12 caracteres e salva tudo na NVS. A chave aparece na tela do Monitor e continua obrigatória no modo estação. `/update` e alterações em `/wifi` exigem a chave atual, comparada por XOR, e o formulário exige uma nova chave de pelo menos 8 caracteres. O upload aceita `Authorization: Bearer` e `?key=` legado; a página usa Bearer. `/log` exige o mesmo acesso do MCP. Sem qualquer SSID conhecido, o Monitor orienta o provisionamento pelo AP `CyberDeck_OTA`; escritas estação sem chave são recusadas. No modo estação, `/update` e alterações em `/wifi` exigem a chave atual. No AP OTA, essas escritas só são aceitas com o aparelho fisicamente na tela **Atualizar por WiFi**; durante scanner/captura respondem erro sem interromper a operação. O MCP não executa OTA.

## Logs ao vivo sem USB

A página `http://192.168.4.1/` no AP OTA e a página do Monitor mostram os eventos recentes com atualização a cada segundo, pausa e limpar a visualização. Se o Monitor tiver chave, informá-la no campo da página; `GET /eventos` exige `Authorization: Bearer <chave>`, Host e Origin válidos, como o MCP.

`GET /eventos?depois=N` retorna somente eventos com sequência maior que `N`, além de `ultimo` e `perdidos`. O buffer circular em RAM guarda 24 mensagens de até 128 bytes e não contém senhas/chaves. Ele sobrevive à navegação, mas não ao reboot. A tela global **Eventos**, na Home, em Operações e no cabeçalho dos ataques, mostra três por página com uptime, origem, filtros rede/MITM/Wi-Fi/BLE/NFC/IR/USB/erros, detalhe e pausa/retomada por sequência; a aquisição continua durante a pausa e o redraw é limitado a 250 ms. O detalhe permite anterior/próximo dentro do filtro. Abrir o log preserva reconhecimento e operações BLE/IR/NFC/Wi-Fi/MITM; o retorno restaura a origem e o estado da operação. BLE, IR, NFC e ataques Wi-Fi alimentam o anel somente em eventos operacionais seguros, sem logs por pacote ou segredos. A captura WPA/WPS também mostra os três eventos mais recentes. A home e o scanner indicam em verde o SSID conectado, tanto na conexão manual quanto no Monitor; o detalhe mostra o IP correspondente.

O AP OTA e o Monitor permanecem disponíveis ao navegar por **Wi-Fi → detalhe → Captura WPA/WPS**. As telas OTA e Monitor têm **Abrir scanner**; voltar do menu Wi-Fi retorna à tela de origem sem reiniciar o servidor. No AP OTA, o scan usa AP+STA e o PC continua conectado ao `CyberDeck_OTA`. Se o alvo estiver em outro canal, o AP acompanha esse canal: pode haver uma reconexão breve ao mesmo SSID, e a página retoma sozinha. O servidor é derrubado ao trocar a conexão, abrir outro AP ou sair do fluxo compatível. O upload encerra scan/captura antes de gravar.

## MCP read-only

O endpoint existe enquanto o servidor do Monitor/OTA estiver aberto. É Streamable HTTP stateless: uma requisição `POST /mcp` produz um JSON e fecha. Não há SSE, sessão, thread ou SDK MCP.

- Entrada máxima: 4 KB; excesso retorna HTTP 413.
- Resposta: até 8 KB + 2 KB de dados, em 10 KB de PSRAM temporários.
- `GET /mcp` retorna 405.
- Com chave no modo estação, todas as chamadas precisam de `Authorization: Bearer <chave>`.
- `Host` deve ser o IP local ou `cyberdeck.local`; `Origin`, se presente, deve corresponder ao Host.
- Sem chave, somente as funções read-only/scan ficam disponíveis na rede local.
- Não existem ferramentas MCP para iniciar ataques, parar MITM ou gravar firmware.

Em todos os exemplos com chave, acrescentar:

```sh
-H "Authorization: Bearer SUA_CHAVE"
```

### Inicialização

```sh
curl -s http://cyberdeck.local/mcp \
  -H 'Content-Type: application/json' \
  -H 'Accept: application/json, text/event-stream' \
  -d '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"agente-local","version":"1"}}}'
```

Confirmar a inicialização; HTTP 202 sem corpo é esperado:

```sh
curl -s http://cyberdeck.local/mcp \
  -H 'Content-Type: application/json' \
  -H 'Accept: application/json, text/event-stream' \
  -d '{"jsonrpc":"2.0","method":"notifications/initialized"}'
```

Teste simples:

```sh
curl -s http://cyberdeck.local/mcp \
  -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":2,"method":"ping"}'
```

### Descobrir recursos e ferramentas

```sh
curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":3,"method":"resources/list"}'

curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":4,"method":"tools/list"}'
```

| Recurso | Conteúdo |
|---|---|
| `cyberdeck://status` | ID, versão, uptime, calibração/bateria, memória, tela e pendrive |
| `cyberdeck://redes` | Scan, SSID, RSSI, canal, BSSID, aberta e conectada |
| `cyberdeck://mitm/status` | Estado, alvo, domínio e contadores; nunca altera o ataque |
| `cyberdeck://eventos` | Mesmo JSON incremental do anel global, sem credenciais/handshakes |
| `cyberdeck://logs/bateria.csv` | Faixa do CSV de autonomia no pendrive |

| Tool | Uso |
|---|---|
| `device_status` | Mesmo estado do recurso `status` |
| `wifi_scan` | Inicia scan assíncrono, somente no Monitor STA |
| `wifi_scan_results` | Lista redes; `offset` e `limit`, máximo 10 por chamada |
| `logs_read` | Lê CSV; `offset` em bytes e `limit`, máximo 1024 |
| `mitm_status` | Lê estado/contadores, sem controle do ataque |
| `events_read` | Lê eventos após `depois`; `limit` de 1 a 8, padrão 8, mesmo JSON do `/eventos` |

### Ler estado

```sh
curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"device_status","arguments":{}}}'
```

### Fazer scan e ler resultados

```sh
curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":6,"method":"tools/call","params":{"name":"wifi_scan","arguments":{}}}'

curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":7,"method":"tools/call","params":{"name":"wifi_scan_results","arguments":{"offset":0,"limit":10}}}'
```

Se `"scanning":true`, esperar e consultar novamente. Para mais de 10 redes, avançar `offset` de 10 em 10 até cobrir `total`.

### Ler log paginado

```sh
curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":8,"method":"tools/call","params":{"name":"logs_read","arguments":{"offset":0,"limit":1024}}}'
```

O CSV vem em `.result.content[0].text`. Para a próxima parte, avançar `offset` pela quantidade de bytes recebida. Offsets grandes ainda fazem leitura sequencial do arquivo no pendrive.

### Ler um resource diretamente

```sh
curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":9,"method":"resources/read","params":{"uri":"cyberdeck://status"}}'
```

O texto vem em `.result.contents[0].text`.

## Calibração da bateria por tempo

Sem divisor no IO4/A5, não existe porcentagem real por tensão. A calibração usa a duração de descargas completas confirmadas pelo usuário.

1. Carregar o power bank até 100%, preferencialmente com o aparelho desligado.
2. Ao iniciar o uso sem carregador, abrir **Ajustes → Bateria e calibração → iniciar carga cheia**.
3. Deixar descarregar até o power bank cortar a energia.
4. No próximo boot, abrir a mesma tela. A duração anterior aparece como pendente.
5. **Validar** somente se houve descarga completa; em reboot/OTA sem descarga, **descartar**.
6. Faça quatro descargas completas. A estimativa usa a média móvel das últimas quatro; depois disso, cada nova amostra substitui a mais antiga.

A home mostra `~NN%` somente com um ciclo de carga cheia ativo e média válida. Sem isso mostra `--`. `bat_cal` no status/MCP: `0=parado`, `1=medindo`, `2=descarga pendente`. `bat_media_s` é a média em segundos e `bat_n` o número de amostras.

O CSV passa a ter `ciclo,uptime_s,heap_livre,bat_mv,bat_pct`; linhas antigas com quatro campos continuam válidas para análise manual. A calibração é feita pela tela; o MCP permanece read-only.

## Erros

- HTTP 401: Host/Origin ou Bearer recusado.
- HTTP 405: GET/stream não oferecido.
- HTTP 413: corpo acima de 4 KB.
- HTTP 503: memória temporária indisponível.
- JSON-RPC `-32700`: JSON inválido.
- JSON-RPC `-32601`: método desconhecido.
- JSON-RPC `-32602`: ferramenta, recurso ou parâmetro inválido/indisponível.
- JSON-RPC `-32603`: resposta excedeu o buffer; reduzir `limit`.

## Dados no pendrive

```text
/cyberdeck/credenciais/capturas.jsonl
/cyberdeck/credenciais/handshakes.jsonl
/cyberdeck/credenciais/captura_<hex>.pcap
/cyberdeck/credenciais/pmkid.22000
/cyberdeck/credenciais/verif.txt       (último alvo PMKID/MIC para verificação)
/cyberdeck/credenciais/dicionario.txt  (wordlist do usuário, uma senha por linha)
/cyberdeck/credenciais/wsc.jsonl       (metadados WSC públicos; não contém AuthKey derivado)
/cyberdeck/mitm/sessoes.jsonl
/cyberdeck/mitm/dns.jsonl
/cyberdeck/recon/scan.jsonl
/cyberdeck/recon/servicos.jsonl
/cyberdeck/recon/monitor.jsonl
/cyberdeck/bateria/log.csv
/cyberdeck/jogos/milhao.txt   (textos e desenhos do jogo; o próprio firmware grava)
/cyberdeck/jogos/milhao.sav   (jogo salvo)
```

Os jogos ficam em **Jogos**, na home. O Milhão só aparece ali com pendrive espetado e nada dele é salvo na placa; o Blackjack salva em NVS e aparece sempre. `milhao.txt` e o gabarito do teste são gerados: mudou `design/milhao/regras.js` ou `arte.js`, rodar `node design/milhao/exporta.js`. O arquivo vai embutido no firmware (`embed_txtfiles`) e é gravado no pendrive sozinho quando falta ou está diferente.

Não enviar esses arquivos para serviços externos sem autorização. O MCP atual expõe pela rede somente o CSV de bateria; credenciais e handshakes não têm resource/tool.

## Captura ativa, recon e MITM (1.22.9)

- **Captura WPA/WPS**: com alvo escolhido, promíscuo no canal + deauth periódico (até 40, 400 ms). M1+M2 de WPA e PMKID completo finalizam sozinhos; WPS M1+M2 é somente progresso e não finaliza nem habilita `pixiewps`, que precisa de M3 e AuthKey de uma sessão Reaver/Bully no PC. No detalhe, a captura só é oferecida fora de redes abertas/WEP; WPA3 mantém a opção e avisa que PMF pode afetar Evil Twin/deauth/captura. Pelo menu, `selecionar rede` e `escuta passiva` são opções explícitas; o seletor omite aberta/WEP. Quatro progressos por STA+BSSID evitam que clientes apaguem WPA/WPS uns dos outros; cada entrada guarda `visto=millis()` e, com a tabela cheia, a mais antiga é reutilizada, inclusive com wrap-around. KDE de PMKID truncado é rejeitado. EAPOL usa até 1024 bytes por registro; mensagens maiores são descartadas antes do progresso e geram evento de erro, sem truncamento em PCAP/JSONL. Oito registros pendentes não impedem progresso posterior; quadros que não cabem na fila são contados e exibidos como perda de evidência. A tela mostra SSID/sinal, deauth, WPS M1/M2/M3 e eventos; metadados públicos vão para `wsc.jsonl`, sem AuthKey derivado. após 10 s sem WPS mostra `sem resposta WPS`. PCAP/JSONL e `pmkid.22000` ficam no pendrive. Sem alvo, escuta passiva. Fila em PSRAM liberada ao esvaziar; gravação fatiada no loop.
- **Reconhecimento** (Wi-Fi conectado): inicia automaticamente ao abrir Ataques/Leitura e ao mudar o IP; ARP sweep da subrede (24 hosts em PSRAM), 19 portas TCP com socket não bloqueante, banner HTTP (`Server`/`<title>`) e mDNS unicast. `EAGAIN/EWOULDBLOCK` na leitura HTTP aguarda nova passagem ou timeout; telas didáticas paginadas, `recon/scan.jsonl`; sockets/callback liberados ao parar ou sair do fluxo. Resultados concluídos permanecem temporariamente em PSRAM dentro de Ataques/Leitura, inclusive ao abrir Dados capturados, para escolher alvos sem nova varredura.
- **Serviços expostos**: SSDP (3 s, 16 itens), mDNS com SRV/porta, banners por alvo (120 bytes/800 ms), SNMP v2c→v1 somente GET de `sysDescr.0` com `public`/`private`/`admin` em um alvo escolhido e MQTT CONNECT anônimo em um alvo escolhido. Timeout/ausência de resposta não vira achado nem item JSONL; zero achados produz `VAZIO`. Desconectar/trocar de rede invalida o alvo e a porta escolhidos. Tudo não bloqueante, três resultados por página, detalhe completo e `recon/servicos.jsonl`.
- **Superfície HTTP**: OPTIONS/HEAD na raiz e GET em oito caminhos explícitos de um alvo/porta encontrado; 2 s por requisição, pausa de 150 ms, status, `Server`, título, `Allow`, redirecionamento e tamanho limitado. HTTPS só é indicado por 443/`Location`, sem TLS. Também grava em `recon/servicos.jsonl`.
- **Monitorar dispositivos**: ARP contínuo de baixa taxa com varredura inicial de referência; até 24 conhecidos e 16 eventos em PSRAM, horário `HH:MM` de uptime, `recon/monitor.jsonl` e parada/liberação pelo loop.
- **MITM**: reconhecimento sugere o primeiro host unicast da subrede, excluindo gateway e CyberDeck, sem substituir um alvo digitado nem iniciar ataque. Campos didáticos, validação em português, confirmação com alvo/SSID/domínio/IP falso/risco e restauração ARP assíncrona em três rodadas antes da limpeza. A parada entra no resumo com contadores, estado do flush e erro USB; trocar de rede limpa alvo/IP. Captura HTTP texto claro (porta 80, login/senha de formulário) além do DNS. Logins ficam somente no anel RAM durante o encaminhamento e são persistidos ao parar, na mesma sessão USB do resumo/DNS, com `mitm/sessoes.jsonl` e `mitm/dns.jsonl`. `parar e ver dados` deixa a parada explícita e conclui a gravação pendente antes de carregar a lista. A fila de oito pacotes é drenada com orçamento de 4 ms por passagem e a tela ativa é atualizada no máximo a cada 250 ms, sem alterar a restauração imediata.
- **Dados capturados**: entrada em Leitura e na segunda página de Ataques; lê offline os JSONL de recon/serviços/monitor/DNS/credenciais/handshakes e inclui `mitm/sessoes.jsonl` em DNS/MITM, mantém os 16 registros recentes em PSRAM e mostra três por página com detalhe completo. Não expõe esses dados por MCP.
- **Home**: painel com SSID em duas linhas, IP, RSSI, estado de conexão, pendrive, Reconhecimento, Eventos e bateria, atualizado a cada segundo; o gráfico de canais foi removido. Reconhecimento mostra `inativo`, `buscando`, `parado` ou o total após concluir, sem truncamento; cartões prontos usam verde. `Rede` abre Operações quando conectado e Conectar quando desconectado; Rede e Eventos são ações reais de 48 px.
- **Pendrive**: botão `testar gravação` cria, lê e remove `/cyberdeck/.teste`, mostrando etapa/código de erro; sucesso abre tela própria com retorno e o contador fica no cabeçalho, sem sobreposição pelos botões. Sessões consecutivas encerram qualquer host anterior e respeitam 100 ms de debounce antes de reinstalar; falha de encerramento permite nova tentativa sem exigir reboot. Trava USB pode ser recuperada ao retirar e reespetar o pendrive, sem exigir reboot quando o barramento responder.
- **Bluetooth**: scan usa `ble_gap_ext_disc` e `ble_gap_disc_cancel`, com timeout e resultados por sinal; `Jammer BLE (Fast Pair)` e `Jammer BLE (várias marcas)` abrem a partir de Bluetooth → Ataques Bluetooth e deixam claro que o ataque é por anúncios BLE; ESP32-S3 não oferece Bluetooth clássico.
- **Redes salvas**: menu Wi-Fi mostra credenciais com `ativa`/RSSI, `fora de alcance` ou `conectada`; um toque conecta com SSID/senha já guardados, inclusive rede aberta.
- **Ataques disruptivos**: tela explicativa com risco e voltar; não inicia ataques.
- **Texto/UI**: `textoQuebradoPalavras` quebra UTF-8 por palavra/separadores, preserva IP/MAC e usa as métricas reais das fontes; instruções fixas têm teste anti-reticências. O toque prioriza `dy` e desempata por `dx`, mantendo a tolerância vertical. Há um único `voltar` no cabeçalho; listas operacionais usam três resultados e rodapé de 38 px. Textos têm anterior/próxima e aviso de conteúdo limitado a 32 KB/65 páginas. Menus Wi-Fi, Ataques Wi-Fi, Ajustes e Operações têm no máximo três ações de 48 px por página, com 8–10 px de separação e paginação no cabeçalho. O primeiro NEXT só revela o foco âmbar; OK executa e o toque esconde o foco. Borda `#48484F`; vermelho fica para ataque/risco. SSID/IP não sobrepõem os botões de Operações/Leitura; Latência usa `->`; o detalhe separa estado/valor e mascara a senha salva, revelada somente por ação local explícita e novamente ocultada ao trocar de rede/tela. O olho usa RLE de 19.030 B em vez de 57.600 B crus, sem framebuffer adicional.
- **Toque e calibração**: Ajustes → Calibrar toque coleta nove alvos em grade 3×3 e duas confirmações, com os mesmos quantis da leitura normal e rejeição de contato instável/insuficiente. O ajuste calcula os seis coeficientes no ESP32 com pivoteamento e só permite salvar se o erro RMS de confirmação melhorar. Coeficientes válidos ficam versionados na NVS (`toque/v=1`, `toque/coef`). Mira retorna ao resultado/introdução; resultado retorna à introdução. Descarte de trabalho não salvo e restauração do padrão exigem confirmação explícita; os coeficientes atuais só são substituídos após validação. A coleta real depende de toques de referência; erro alto continua indicando reparo da tela.
- **Navegação**: seletor de alvos retorna à tela anterior via `alvoVolta`; Probes mostra dois resultados por página com o rodapé padrão. Abrir detalhe/log empilha no máximo seis quadros de tela, página, foco, filtro e seleção; voltar desempilha e restaura. Paginação, logs, detalhes e NEXT/OK atualizam sem animação; somente mudanças de módulo usam a transição curta.
- Estação Wi-Fi sem bloqueio: tentativas iniciais de 15 s continuam com espera progressiva e cancelamento disponível, sem desligar o rádio nem exigir nova digitação; sem delays fixos em MITM/toque/botões.
- **Conexão persistente**: conexão manual e Monitor STA continuam ativas nas telas livres; só param em rádio exclusivo ou ao desconectar. Depois de conectar, quedas são retomadas continuamente com espera de 1–30 s e a próxima tentativa aparece no Monitor; fora do descanso, o Monitor usa `WIFI_PS_NONE`.
- **IDs de botões**: `B_REDE=206`, após os IDs nomeados até 205. `B_OTA_PARA=1218`/`B_CAPTURA_ALVO=1219`/`B_CAPTURA_PASSIVA=1220`/`B_SENHA_MOSTRA=1221`; Eventos usa 1222–1224, calibração 1225–1229, `B_HOME_REDE=1230`, confirmações 1231–1233, Energia 1234–1237 e `B_EVENTO_ITEM=1340`, antes dos itens de rede em 1240 e do teclado em 1500, conforme o intervalo de cada um. Categorias/PMKID/dicionário usam 1400–1406. `static_assert` protege as faixas de senha e Eventos; itens NFC/IR/HTML voltam ao `switch` correto.
- **Operações na rede**: todos os atalhos de Leitura/Ataques abrem o mesmo hub completo em três páginas, com Reconhecimento, Serviços, HTTP, MITM, Monitor, tela disruptiva, Dados e Eventos. A origem é preservada no retorno. Aceita conexão manual ou Monitor STA; sem conexão, oferece conectar. Só uma ferramenta com captura ARP/RX fica ativa por vez; queda de Wi-Fi interrompe a operação e oferece `ver conexão`. Pendrive ausente não bloqueia resultados na tela.
- **Latência**: Ajustes → Latência da tela e botões (`TOQUE`) mede toque→realce, realce, ação, troca de tela, montagem, envio total e botão físico; "medir tela" força envio completo. `piscaTroca` usa 2 ms por passo.

## Ataques Wi-Fi e verificação offline (1.24.0)

- **Categorias**: Ataques Wi-Fi abre Interromper e falsificar (deauth/beacon), Observar clientes (probes) e Capturar e verificar (WPA/WPS, PMKID ativo e dicionário). Atalhos do detalhe, seleção de alvo, NEXT/OK e retorno à origem continuam preservados. PMKID e dicionário oferecem `log` com filtro Wi-Fi e continuam ativos ao abrir Eventos.
- **PMKID ativo**: somente alvos WPA2-PSK/CCMP oferecidos pelo seletor; auth open-system + association RSN com PMKID dummy, sem deauth, no canal/BSSID escolhidos e no máximo três tentativas. Respostas de gerenciamento são processadas no loop; a conclusão exige M1 com PMKID do STA local e BSSID alvo. Reutiliza fila PSRAM, PCAP, JSONL e `pmkid.22000`.
- **Alvo offline**: a captura grava `verif.txt` atomicamente ao obter PMKID ou par M1/M2 com replay correspondente, ANonce/SNonce, MIC e EAPOL M2 completo. A evidência bruta continua preservada se a gravação auxiliar falhar; retransmissões/clientes intercalados podem exigir nova captura para gerar o alvo MIC.
- **Dicionário**: `dicionario.txt` fica no pendrive e é fornecido pelo usuário, uma senha ASCII de 8–63 bytes por linha. LF/CRLF e última linha sem newline são aceitos; entradas inválidas/longas são contadas e ignoradas. Leitura por offset em blocos de 4 KB, alvo e sessão em PSRAM, PBKDF2-HMAC-SHA1 em fatias de 32 iterações e redraw limitado a 250 ms. PMKID e MIC WPA/WPA2-PSK são suportados; SAE/WPA3 e Enterprise não. Senha fica mascarada, exige ação local para revelar e nunca entra em eventos/logs. Cada bloco abre uma sessão USB; throughput e responsividade real ficam pendentes de medição física.
- **WSC/Pixie**: `wsc.jsonl` guarda somente metadados públicos observados, com `Authenticator` separado de AuthKey; a tela mostra WPS M1/M2/M3. Captura passiva não deriva AuthKey e não habilita Pixie/PIN brute/NULL/default PIN local. M3/AuthKey continuam exigindo fluxo Reaver/Bully no PC. Esses arquivos não têm resource/tool MCP.
- **Recursos**: sem tarefas ou dependências novas; buffers de dicionário/alvo são temporários em PSRAM e zerados ao sair. RAM estática e flash permanecem abaixo de 50%.

## Energia (1.23.0)

- **Descanso na Home**: após 60 s ociosos e sem operações, gravações, USB ou OTA, o ILI9341 recebe DISPOFF+SLPIN e o clock cai para 80 MHz. Em STA usa `WIFI_PS_MIN_MODEM`; ações remotas autorizadas de MCP/log/OTA acordam antes de scan, USB ou escrita. Offline usa Light sleep com NEXT/OK em IO41/IO40; se NimBLE já foi inicializado, o descanso fica em polling seguro sem Light sleep. No Light sleep só NEXT/OK acordam; no polling o toque também acorda. O primeiro contato só acorda e é retido até soltar. Redraws ficam suspensos com o painel em SLPIN; ao acordar, SLPOUT espera 150 ms antes de DISPON e o clock/rádio volta ao estado ativo.
- **Desligar preparado**: Ajustes → Energia exige confirmação e fica bloqueado durante operações ou persistências. Salva o checkpoint, encerra rádio/periféricos e entra em Deep sleep; NEXT/OK não são fontes RTC de wake nesse modo. Religar por reset/ciclo de energia produz boot, com perda dos eventos em RAM.
- **Bateria NVS v2**: `autonomia/v=2`, `base`, `ult`, `off`, `pen` e `rtc` preservam tempo acumulado, pendência real e desligamento intencional. A retomada intencional consome `off`, não cria descarga pendente e soma o sono medido pelo RTC somente quando não havia pendência anterior; `pen` continua exigindo validar/descartar sem somar sono nem perder a amostra. Após corte total de energia, o intervalo desligado não é estimado; uma descarga durante Deep sleep intencional não gera amostra validável e exige iniciar nova carga cheia. Boot inesperado continua exigindo validar/descartar. Registros antigos `ini`/`ult` continuam compatíveis. CSV/USB e checkpoints periódicos ficam suspensos no descanso.
- **Limites atuais**: o backlight continua fixo até um MOSFET/chave e GPIO serem confirmados; o registrador 0x51 não é considerado controle do shield. Auto Light-sleep conectado depende de habilitar `CONFIG_PM_ENABLE` e tickless idle na toolchain, fora desta entrega. Medições de corrente, sono físico, PWM e novas descargas completas continuam pendentes.

## Validação atual

- 182 testes nativos, incluindo 20 de ataques Wi-Fi/WPA/WSC, 9 de exFAT, 11 MCP, 6 de bateria, 3 de energia, 3 de calibração, 4 do jogo, 6 de eventos, 5 de texto, 5 de serviços, 6 de recon, 7 de rede/MITM, 11 de portal, 3 de capturas, 3 de reconexão/Monitor, 1 de scan BLE, 1 de derivação MAC, 1 de RLE, 2 de ajuste de toque e 2 de navegação composta.
- Build `cyberdeck` aprovado.
- RAM estática: 109.840 B (33,5%); flash: 1.847.463 B (28,2%). Binário principal 1.876.848 B, MD5 `9817369a515935edccf72bbe9c95ea7b`.
- A 1.24.1 foi gravada pela serial e o boot foi confirmado. Categorias/retornos, `log` durante PMKID, estado sem alvo e autoteste exFAT foram aprovados na placa. `SKO` aceitou auth/assoc, mas não enviou PMKID; PMKID completo, dicionário real, FAT32, throughput e APs diversos continuam BLOCKED.
- A 1.24.0 passou Code Review e Pentest white-box independentes; Pentest incluiu 450 mil iterações de fuzz ASAN/UBSAN sem erro. QA independente aprovou 7/7 aceites de host/código, sem regressões.
- A 1.23.0 passou Code Review e Pentest white-box independentes após a correção da pendência NVS; QA independente aprovou 8/8 aceites de host/código. Foi gravada pela serial CH340 e o boot 1.23.0 foi confirmado. QA físico permanece BLOCKED para corrente, SLPIN, Modem/Light/Deep sleep, wake, Monitor/mDNS, PSRAM/toque e retomadas da bateria.
- Review, Pentest e QA de código das 1.16.0, 1.17.0, 1.19.0, 1.20.0 e 1.21.0 aprovados; a 1.22.1 também tem Review, Pentest e QA independentes aprovados no estado final. As 1.22.2–1.22.7 passaram por Review, Pentest white-box e QA em passes sequenciais, sem achados bloqueantes. A 1.22.8 passou Review/Pentest; QA está BLOCKED até validar a reabertura USB do Milhão no aparelho. A 1.22.9 passou Review/Pentest; QA físico aprovou os dois jammers BLE, Monitor conectado/Operações, resumo e erro USB do MITM, DNS falso, HTTP, ICMP, restauração ARP, screenshots e layouts. A medição MITM caiu de 40,4% no relato para 3,7% (119/3.205). QA permanece BLOCKED para mostrar/ocultar senha com credencial real e para as pendências anteriores não exercitadas. Na segunda etapa da 1.22.9, Review/Pentest foram aprovados; a tela global, filtros/pausa/detalhe, MCP `cyberdeck://eventos`/`events_read`, layouts, RLE e mira foram validados na placa. QA permanece BLOCKED para a coleta completa da calibração e o primeiro NEXT físico. Na etapa de navegação composta, Review/Pentest foram aprovados e a placa confirmou preservação do reconhecimento, ataque BLE ativo durante o log, ações Rede, anterior/próximo, retorno à página 4 e confirmação de restauração. Página de eventos também exercitada em navegador com mock local. A 1.16.0 foi gravada pelo usuário via AP OTA e confirmada em `/estado`; `/eventos` sem Bearer no Monitor retornou 401.
- OTA concluído com resposta `GRAVADO 1795888 bytes, MD5 058356ca00fc5b9099d0a133ea13abf0 - reiniciando`; o binário enviado era 1.14.0 e inclui as mudanças anteriores. A 1.14.1 corrigiu o lixo após o `initialize`; a 1.14.2 foi gravada por OTA e respondeu `/estado` em `192.168.1.153`. A reativação manteve `192.168.1.153`; POST sem chave e Host inválido retornaram 401, GET 405. O lote autenticado passou na placa: initialize limpo, ping, device_status, resources/read, mitm_status, logs_read, wifi_scan e resultados com 8 redes.
- Versão 1.14.2 e MCP confirmados fisicamente. A 1.15.1 usa quatro descargas e foi gravada por OTA (`GRAVADO 1807760 bytes`, MD5 `18fce1ca83fbd5db94f3edf9656b6cfc`). A 1.16.0 foi gravada pelo AP `CyberDeck_OTA` e confirmada no Monitor `192.168.1.153`. O scanner físico com eventos foi validado em `SKO`: 13 redes e conexão mantida. A 1.22.9 foi gravada pela serial CH340; falta validar a coleta completa da calibração com toques reais e o primeiro NEXT físico, mostrar/ocultar senha com credencial real carregada do pendrive, sessão Reaver/Bully com M3/AuthKey, sair/salvar/reabrir o Milhão repetidamente sem reespetar o pendrive, sessão MITM persistida visível em DNS, origem de Operações, captura passiva, retorno do seletor e páginas de Probes, aviso PMF, voltar único, anterior/limite em textos e paginação ampliada, retenção do reconhecimento ao consultar capturas, desempate do toque e tela de sucesso/contador do autoteste USB, sessão longa com mais de quatro clientes e conclusão do quinto, fila cheia seguida de handshake real, WPS de 513–1024 bytes e rejeição acima disso, MITM com login e persistência na parada, invalidação do alvo na troca de SSID, template do portal terminado em `{{`, AP+STA pelo OTA com MACs distintos, captura com clientes intercalados, resposta HTTP atrasada, PMKID/PCAP e ausência real de SNMP/MQTT, antena, recon em outras redes, calibração de bateria, jogo Milhão, descoberta mDNS/DHCP automática e, na tela real, scan BLE estendido, redes salvas com sinal/conexão, IDs NFC/IR/HTML, reconexão contínua após quedas reais, autoteste de gravação USB, leitura de capturas, toque/NEXT/OK, SSDP/SNMP/MQTT/HTTP, monitor e pendrive ausente.
