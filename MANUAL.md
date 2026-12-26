# CyberDeck — Manual completo da versão 1.24.2

Este manual descreve o estado atual do firmware, sua instalação, navegação, módulos, arquivos, segurança, validação e diagnóstico. O histórico de alterações e medições por versão está em `NOTAS.md`. As regras de desenvolvimento estão em `AGENTS.md` e o mapa visual de telas está em `design/navegacao.md`.

## 1. Visão geral

O CyberDeck usa um ESP32-S3 N16R8 com 16 MB de flash, 8 MB de PSRAM, tela paisagem de 320×240, toque resistivo e botões físicos NEXT/OK. Tem Wi-Fi 2,4 GHz, BLE, NFC, IR e pendrive USB.

Uso autorizado: somente em redes e aparelhos do próprio dono ou em laboratório com autorização explícita. Nenhuma ferramenta de ataque deve ser usada contra terceiros.

Princípios atuais:

- Operações longas são assíncronas, com estado, progresso, timeout e botão `parar`.
- Ataques com confirmação exibem alvo, rede, domínio, IP falso e risco antes de começar.
- Resultados e históricos ficam no pendrive, não na flash interna.
- Credenciais capturadas ficam fora do MCP e dos logs de eventos.
- Dados temporários usam PSRAM sob demanda e são liberados ao parar ou sair.

## 2. Build, testes e binário

Comandos padrão:

```sh
cd firmware
pio test -e native
pio run -e cyberdeck
```

Estado da versão 1.24.2:

- 198 testes nativos aprovados.
- Build `cyberdeck` aprovado.
- RAM estática: **113.984 B (34,8%)**.
- Flash: **1.835.771 B (28,0%)**.
- Binário: **1.865.136 B**.
- MD5: `e92c3f215bd7994367ffad04db9c5cbf`.
- Code Review, Pentest e QA de código independentes: aprovados (validação física pendente, ver §22).

Arquivo gerado:

```text
firmware/.pio/build/cyberdeck/firmware.bin
```

## 3. Instalação e atualização OTA

### 3.1 Pelo AP temporário

1. Compile o firmware.
2. Abra **Ajustes → Atualizar por WiFi**.
3. Conecte o PC ou celular ao AP aberto `CyberDeck_OTA`.
4. O aparelho ficará em `192.168.4.1`; o PC ficará sem internet.
5. Envie o binário:

```sh
cd firmware
MD5=$(md5sum .pio/build/cyberdeck/firmware.bin | cut -d' ' -f1)
curl --fail -F "f=@.pio/build/cyberdeck/firmware.bin;type=application/octet-stream" \
  "http://192.168.4.1/update?md5=$MD5"
```

6. Espere `GRAVADO ... - reiniciando`. Se falhar, a versão anterior continua disponível.
7. Reconecte o PC à rede normal após o reboot.

Escritas no AP exigem que o aparelho esteja fisicamente na tela **Atualizar por WiFi**. Scanner e captura permanecem funcionais, mas rejeitam upload enquanto essas operações estão ativas.

### 3.2 Pelo Monitor na rede normal

Ao abrir o Monitor:

- Se a NVS não tiver SSID, ele usa a conexão manual atual.
- Se não houver chave, cria uma chave local de 12 caracteres e a salva na NVS.
- A chave aparece na tela do Monitor.
- A nova chave manual precisa ter pelo menos 8 caracteres.
- `/update` e `/wifi` exigem a chave atual, comparada por XOR.
- O upload aceita `Authorization: Bearer` e `?key=` legado. A página usa Bearer.
- `/log` exige o mesmo acesso do MCP.
- Se não houver SSID conhecido, o Monitor orienta o provisionamento pelo AP `CyberDeck_OTA`.

Exemplo com placeholders:

```sh
CD_IP=IP_MOSTRADO_NA_TELA
CD_KEY='CHAVE_LOCAL'
cd firmware
MD5=$(md5sum .pio/build/cyberdeck/firmware.bin | cut -d' ' -f1)
curl --fail -F "f=@.pio/build/cyberdeck/firmware.bin;type=application/octet-stream" \
  "http://$CD_IP/update?key=$CD_KEY&md5=$MD5"
```

O aparelho informa a próxima tentativa de conexão em segundos. A reconexão manual e o Monitor usam espera progressiva de 1 a 30 s, sem desligar o rádio nem exigir nova digitação.

## 4. Identidade e descoberta na rede

- Hostname DHCP: `cyberdeck`.
- Nome mDNS: `cyberdeck.local`.
- Serviço: `_mcp._tcp`, porta 80, TXT `path=/mcp` e `version=<versão>`.
- Endpoint MCP: `http://cyberdeck.local/mcp` ou `http://<IP>/mcp`.
- `/estado` e `device_status` incluem `"id":"cyberdeck"` e a versão.
- O IP aparece em **Ajustes → Monitor WiFi**.
- O MAC base é localmente administrado, unicast, aleatório e persistente na NVS (`wifimac/mac`). A STA usa esse valor; o AP usa uma cópia com o último byte alterado por `^= 1`, mantendo os dois endereços distintos sem mudar a base.

Descoberta pelo PC:

```sh
getent hosts cyberdeck.local
avahi-browse -rt _mcp._tcp
```

Se mDNS falhar, use o IP mostrado no aparelho ou o hostname `cyberdeck` no roteador. Para IP fixo, reserve o MAC atual no DHCP.

## 5. Navegação e home

A home mostra, em tempo real:

- SSID em até duas linhas.
- IP.
- RSSI em dBm.
- `conectado` ou `reconectando…`.
- Pendrive pronto, ausente ou travado.
- Reconhecimento `inativo`, `buscando`, `parado` ou quantidade de hosts após concluir.
- Bateria e calibração, quando disponível.

Atualização acontece a cada segundo. O antigo gráfico de canais foi substituído por esse painel operacional. Cartões prontos usam verde; vermelho fica reservado para ataque/alerta e a ação `Rede > conectar` aparece uma única vez.

Mapa principal:

```text
INÍCIO
├─ Rede
│  ├─ Wi-Fi
│  ├─ Operações na rede
│  └─ Bluetooth
├─ NFC
├─ IR
├─ Pendrive
├─ Ajustes
└─ Jogos
```

Todas as telas têm um único voltar no cabeçalho. Em Operações, o retorno é detalhe → ferramenta → Operações → origem. Reconhecimento, MITM e seletores de alvo voltam à tela real de origem.

## 6. Wi-Fi

### 6.1 Redes próximas

Mostra SSID, segurança, WPS, RSSI, conexão atual e indicador de senha guardada. Filtros: todas, abertas, WPS e WPA3.

O detalhe permite conectar, usar no Evil Twin, deauth e capturar WPA/WPS. O estado e seu valor aparecem separados. A senha salva fica mascarada; `mostrar senha` revela somente na tela local e `ocultar senha` volta a protegê-la. Sair ou trocar de rede também oculta o valor.

### 6.2 Redes salvas

Usa as credenciais já armazenadas e mostra:

- `ativa` com RSSI, se a rede foi encontrada pelo scan.
- `fora de alcance`, se não apareceu.
- `conectada`, com o IP atual.

Um toque conecta usando SSID e senha guardados, inclusive para rede aberta. O scan atualiza a disponibilidade sem apagar as credenciais.

As redes salvas (até 50, deduplicadas por SSID e gravadas só após conectar) ficam em um **cofre cifrado** no pendrive: `/cyberdeck/wifi/redes.json`, cabeçalho `CDW1`, array JSON protegido por AES-256-GCM via PSA Crypto. A chave de 32 bytes é gerada uma vez e guardada na NVS (`wifiredes/chave`), separada da chave do Monitor/OTA, e pode ser revelada localmente em **Ajustes (página 3)**. Chave, senhas e o conteúdo do cofre nunca entram em MCP, HTTP ou eventos. Sem pendrive a lista fica volátil; sem autoconexão. Esse cofre é separado das credenciais capturadas por Evil Twin/MITM.

### 6.3 Conexão manual

SSID e senha são digitados no teclado. A conexão é assíncrona. A tentativa inicial e as quedas seguintes continuam com espera progressiva, sem desligar o rádio nem exigir redigitação. É possível cancelar.

## 7. Ataques Wi-Fi

O menu inicial separa as ferramentas em **Interromper e falsificar** (deauth e beacon flood), **Observar clientes** (probes) e **Capturar e verificar** (WPA/WPS, PMKID ativo e dicionário). O retorno preserva a categoria ou o detalhe da rede que originou a ação.

### 7.1 Desconectar aparelhos (deauth)

Envia desconexões para o BSSID escolhido, mostra SSID, BSSID, canal e total de quadros. Deve ser usado somente na rede de testes autorizada.

### 7.2 Criar várias redes falsas (beacon flood)

Anuncia SSIDs falsos abertos, com nome atual, canal e total de beacons. Serve para testar visibilidade e comportamento de clientes próximos.

### 7.3 Ver redes procuradas (probes)

Mostra aparelhos únicos, total de pedidos, SSID procurado e MAC do cliente. Mantém 12 resultados e apresenta dois por página com `mais`. Serve para entender quais redes os aparelhos estão procurando.

### 7.4 Captura WPA/WPS

No detalhe da rede, a captura é oferecida somente fora de redes abertas e WEP. WPA3/transição continuam disponíveis, com aviso de que PMF pode impedir Evil Twin, deauth e captura ativa. Pelo menu, `selecionar rede` abre somente alvos compatíveis; `escuta passiva` observa sem enviar deauth.

Com alvo escolhido:

- Canal do alvo e escuta promíscua.
- Deauth periódico, até 40 envios de 400 ms.
- Mostra SSID, RSSI, contagem de deauth, quadros WPS e eventos.
- Mostra `WPS M1`, `WPS M2` e `WPS M3`.
- Após 10 s sem quadros WPS, mostra `sem resposta WPS`.
- Finaliza com M1+M2 de WPA ou PMKID completo. WPS M1+M2 é somente progresso e não encerra a captura como ataque pronto.
- Cada EAPOL é preservado integralmente até 1024 bytes; mensagens maiores são descartadas com evento de erro e não entram no PCAP/JSONL.
- A fila de oito registros não bloqueia o progresso de handshake. Se um quadro válido não couber, o progresso continua e a tela/evento registra a perda de evidência.
- Quatro progressos separados por STA+BSSID impedem que clientes intercalados apaguem os pares uns dos outros; com todas ocupadas, a entrada mais antiga é reutilizada para permitir novos clientes.
- Sem alvo, faz escuta passiva.

Formatos atuais validados:

- EAPOL-Key com corpo mínimo de 95 bytes.
- Key Information nos offsets reais.
- Vendor-Type WSC de quatro bytes e flags.
- Replay, ANonce, SNonce e MIC não nulos para concluir.
- PMKID resolvido por BSSID mesmo em escuta passiva; KDE truncado não é aceito.
- PCAP com `addr3` correto em FromDS.
- WSC truncado é rejeitado antes da leitura.

Para Pixie Dust, M1+M2 não basta: E-Hash1/E-Hash2 vêm de M3 e o `pixiewps` também exige AuthKey ou um fluxo compatível com chaves DH pequenas. Use uma sessão Reaver/Bully no PC para produzir os dados e execute o `pixiewps` no PC. PCAP, JSONL e `pmkid.22000` ficam no pendrive. `wsc.jsonl` exporta apenas metadados públicos observados; o campo `Authenticator` não é AuthKey. O aparelho não calcula o PIN localmente.

Limitação: EAP/WSC fragmentado não é reagrupado; um M2 fragmentado pode exigir nova captura. MIC é validado de forma definitiva apenas offline.

### 7.5 PMKID ativo (WPA2)

Em **Capturar e verificar → PMKID ativo**, escolha um alvo WPA2-PSK/CCMP. O aparelho envia autenticação e associação RSN com PMKID dummy, sem deauth, e aguarda M1 com PMKID endereçado ao próprio STA. Faz no máximo três tentativas e informa quando o alvo não responde.

A captura reutiliza PCAP, `handshakes.jsonl` e `pmkid.22000`. Redes abertas, WEP, WPA3 puro e Enterprise não entram no seletor. A aceitação desse fluxo varia por AP e ainda precisa ser validada no hardware de laboratório.

### 7.6 Verificar por dicionário

A captura de um PMKID ou de um par M1/M2 válido também grava `/cyberdeck/credenciais/verif.txt`, substituindo o alvo anterior. Para testar senhas:

1. Coloque `/cyberdeck/credenciais/dicionario.txt` no pendrive, com uma senha ASCII de 8–63 bytes por linha.
2. Abra **Capturar e verificar → Verificar por dicionário**.
3. Inicie e acompanhe candidatos testados, ignorados e bytes lidos. `parar` cancela e libera a sessão.

LF, CRLF e última linha sem newline são aceitos. Linhas longas ou com caracteres fora de ASCII imprimível são ignoradas. O resultado pode ser `senha encontrada` ou fim sem senha; a senha fica mascarada até `mostrar` e é novamente ocultada ao sair. Ela não aparece nos eventos.

A verificação usa PMKID ou MIC de WPA/WPA2-PSK. Não cobre SAE/WPA3 nem Enterprise. O processamento é incremental, em PSRAM, e depende do pendrive durante a leitura do dicionário.

## 8. Operações na rede conectada

O menu fica entre Wi-Fi e Bluetooth e abre mesmo sem conexão, oferecendo conectar.

Página 1:

- Reconhecimento.
- Serviços expostos.
- Superfície HTTP.
- Interceptar tráfego (MITM).

Página 2:

- Monitorar dispositivos.
- Ataques disruptivos, somente explicação.
- Dados capturados.

Somente uma ferramenta ARP/RX fica ativa por vez. Queda de Wi-Fi interrompe a operação e oferece `ver conexão`. Pendrive ausente mostra `resultado só na tela`, sem impedir a busca.

### 8.1 Reconhecimento automático

Ao abrir Operações, inicia sozinho. Também reinicia quando o IP muda ou ao sair e retornar ao fluxo. Todos os atalhos abrem esse hub completo.

Faz:

- ARP sweep da subrede, até 254 endereços e 24 hosts em PSRAM.
- 19 portas TCP por host, com socket não bloqueante.
- Banner HTTP `Server` e `<title>`.
- Consultas mDNS unicast.
- Quatro hosts por página e log em `recon/scan.jsonl`.

Os resultados ficam temporariamente em PSRAM dentro do fluxo para escolher alvos.

### 8.2 Serviços expostos

Ferramentas:

- **SSDP/UPnP:** M-SEARCH para `239.255.255.250:1900`, espera de 3 s e até 16 itens.
- **mDNS:** nome, serviço, IP e porta SRV.
- **Banners:** portas 21, 22, 23, 25, 110, 143, 1883, 554 e 8080, até 120 bytes e 800 ms por porta, sem login.
- **SNMP:** v2c e fallback v1, somente GET `sysDescr.0`, com `public`, `private` e `admin`, somente no alvo escolhido.
- **MQTT:** CONNECT anônimo MQTT 3.1.1, sem usuário/senha, sem assinatura e sem publicação.

Banners, SNMP e MQTT exigem escolha explícita do alvo. Desconectar ou trocar de rede apaga a seleção de alvo/porta, exigindo nova escolha no reconhecimento atual. Cancelar o seletor retorna à ferramenta que o abriu. Timeout ou ausência de resposta não gera achado nem item `sem resposta` no JSONL; sem resultados, a tela informa `nenhum achado`. Respostas CONNACK válidas continuam registradas, inclusive recusa com código. Resultados são paginados em três itens e têm detalhe completo em cinco páginas. Gravação em `recon/servicos.jsonl`.

### 8.3 Superfície HTTP

Exige alvo e porta HTTP encontrados pelo Reconhecimento.

Executa:

- OPTIONS e HEAD na raiz.
- GET em `/`, `/admin`, `/login`, `/status`, `/config`, `/api`, `/setup` e `/debug`.
- Timeout de 2 s por requisição e pausa de 150 ms.
- Exibe status, `Server`, título, `Allow`, redirecionamento e tamanho por cabeçalho ou contagem limitada.
- HTTPS só é indicado por porta 443 ou `Location`; não há TLS no ESP32.

O aviso `Alguns acessos podem aparecer no log do aparelho.` antecede `testar HTTP`.

### 8.4 MITM (interceptar tráfego)

Fluxo:

1. Explicação com IP local e gateway.
2. Sugestão do primeiro host unicast válido da subrede, excluindo gateway e CyberDeck.
3. Campos `aparelho alvo`, `site a redirecionar` e `endereço falso`.
4. Validação em português.
5. Confirmação com alvo, SSID e risco.
6. Operação com contadores DNS/HTTP e ações `parar` ou `parar e ver dados`.
7. Parada com três rodadas ARP assíncronas e `restaurando rede…`; ao abrir dados, a gravação pendente é concluída antes da leitura da lista.

O alvo sugerido nunca substitui um campo preenchido e não inicia ataque. O MITM revalida os dados antes de confirmar. Logins HTTP ficam apenas na memória durante o encaminhamento; ao parar, são gravados no pendrive junto com o resumo e o DNS, sem abrir o USB no caminho dos pacotes. A fila de oito pacotes é drenada com orçamento de 4 ms por passagem; a tela ativa atualiza no máximo a cada 250 ms. A restauração libera a fila depois do envio e evita nova captura durante a limpeza. A parada apresenta resumo com contadores e mostra `salvando evidências…`, sucesso ou falha USB no próprio aparelho. Trocar de rede limpa alvo e IP falso.

### 8.5 Monitorar dispositivos

ARP contínuo de baixa taxa. A primeira passagem cria a base; as seguintes registram aparelhos novos.

- Até 24 conhecidos e 16 eventos em PSRAM.
- Exibe IP, MAC e `entrou às HH:MM` em uptime.
- Grava `recon/monitor.jsonl`.
- Para e libera callback pelo loop.

### 8.6 Ataques disruptivos

A tela explica DHCP rogue/starvation, LLMNR/NBNS spoof e inundação ARP, com aviso de queda de rede e somente `voltar`. Não inicia esses ataques.

## 9. Leitura de capturas

Disponível em Leitura e na segunda página de Ataques, sem exigir Wi-Fi. Abrir e voltar dessas telas preserva o reconhecimento atual para escolher outro alvo sem repetir a varredura.

Categorias:

| Categoria | Conteúdo apresentado |
|---|---|
| Reconhecimento | IP, portas, servidor e título |
| Serviços e HTTP | nome, endereço, porta, detalhe e método/caminho HTTP |
| Monitor | aparelho novo, MAC e horário de uptime |
| DNS e MITM | domínio, resposta falsa e resumo de `sessoes.jsonl` |
| Credenciais | site/SSID, usuário e senha, somente na tela local |
| WPS e handshakes | tipo de mensagem, BSSID e PMKID |

A leitura é incremental, sem carregar o arquivo inteiro. Mantém os últimos 16 resumos em PSRAM, três por página, com detalhe completo. Credenciais não são expostas pelo MCP.

## 10. Monitor WiFi

Mostra:

- IP e URL do Monitor.
- Eventos ao vivo no navegador.
- Chave atual.
- Próxima tentativa em segundos.
- Ação Operações na rede.
- Ação desligar.

A tela redesenha nas transições conectando/conectado/erro/reconectando; Operações aparece sem exigir toque ou atualização forçada.

Provisionamento:

- Usa NVS quando já existe.
- Usa a conexão manual quando a NVS está sem SSID.
- Gera chave local quando necessário, com estado de 64 bits.
- Regrava NVS apenas quando algo muda.

O servidor e o AP OTA permanecem disponíveis durante a captura WPA/WPS. O AP acompanha o canal e pode pedir uma reconexão breve. A página retoma sozinha.

## 11. Logs ao vivo e MCP

A página do AP e do Monitor atualiza eventos a cada segundo, com pausa e limpar visualização.

- Buffer circular de 24 mensagens de até 128 bytes em RAM.
- Não contém senhas ou chaves.
- `GET /eventos?depois=N` retorna eventos posteriores, `ultimo` e `perdidos`.
- A tela de captura mostra os três eventos mais recentes.
- A tela global **Eventos**, na Home, em Operações e no cabeçalho dos ataques, apresenta três por página com uptime, origem, filtros rede/MITM/Wi-Fi/BLE/NFC/IR/USB/erros e detalhe com anterior/próximo.
- Abrir o log preserva reconhecimento e operações BLE/IR/NFC/Wi-Fi/MITM; o retorno restaura a origem e o estado da operação.
- `pausar` congela somente a apresentação na sequência atual; aquisição, ataques e capturas continuam. `retomar` volta ao tempo real. O redraw local é limitado a 250 ms.
- BLE, IR, NFC e ataques Wi-Fi alimentam o anel em eventos operacionais seguros, sem segredos ou registros por pacote.

MCP é Streamable HTTP stateless, read-only, sem SSE, sessão, thread ou SDK:

- Entrada máxima: 4 KB; excesso retorna 413.
- Resposta: até 8 KB + 2 KB de dados, com 10 KB de PSRAM temporários.
- `GET /mcp` retorna 405.
- Host deve ser IP local ou `cyberdeck.local`; Origin, se presente, deve corresponder.
- Em estação, todas as chamadas exigem `Authorization: Bearer <chave>`.

Recursos:

- `cyberdeck://status`
- `cyberdeck://redes`
- `cyberdeck://mitm/status`
- `cyberdeck://eventos`
- `cyberdeck://logs/bateria.csv`

Ferramentas:

- `device_status`
- `wifi_scan`
- `wifi_scan_results`
- `logs_read`
- `mitm_status`
- `events_read`, com `depois` e `limit` de 1 a 8; usa o mesmo JSON incremental do `/eventos`

Não há ferramentas MCP para iniciar ataques, parar MITM ou gravar firmware. Credenciais e handshakes não têm resource/tool.

## 12. Bluetooth

A varredura usa `ble_gap_ext_disc` e `ble_gap_disc_cancel`, com timeout e ordenação por sinal. Mostra nome, MAC, RSSI, conectividade e fabricante quando conhecido. Abrir um dispositivo para o scan antes de mostrar o detalhe, evitando troca de aparelho na lista final.

Ataques disponíveis:

- `Jammer BLE (Fast Pair)`: anúncios falsos de fones.
- `Jammer BLE (várias marcas)`: Apple, Samsung, Microsoft e Google/Android.
- Param aos 30 s e exibem total de anúncios.

O ESP32-S3 oferece BLE, não Bluetooth clássico. Os jammers são por anúncios BLE, não um jammer Bluetooth genérico.

## 13. NFC

Recursos atuais:

- Identificar cartões.
- Ler MIFARE Classic.
- Ler etiquetas NTAG.
- Guardar até seis cartões com UID, tipo, chaves e dump.
- Exportar, apagar e clonar cartões compatíveis.
- Descobrir chaves com Darkside.
- Trocar UID somente em cartões Gen1a compatíveis.
- Emular cartões e vCard.
- Gravar NDEF URL, texto e contato.

A interface orienta encostar o cartão somente quando a operação exigir. Clones comuns preservam o UID do destino; Gen1a permite copiar o UID quando suportado.

## 14. Infravermelho (IR)

Recursos:

- Aprender comandos.
- Guardar até 16 capturas.
- Repetir, apagar e renomear.
- Descobrir comandos NEC.
- Jammer IR.
- TV-B-Gone para Samsung, LG, Sony, Philips e Panasonic.

Capturas brutas podem receber um **nome** (ASCII imprimível de até 32 caracteres), guardado no arquivo como sufixo ` nome="..."` em `/cyberdeck/ir/capturas.txt`. Linhas antigas sem nome continuam válidas; recapturar o mesmo sinal preserva o nome. Firmware anterior à 1.24.2 rejeita esse sufixo — atualize antes de nomear capturas reais.

O rodapé genérico foi removido. A interface mostra frequência de 38 kHz e estado de emissão/falha.

## 15. Pendrive e armazenamento

### 15.1 Navegador e autoteste

O navegador abre pastas, texto, HTML, BMP e PNG. Texto e HTML têm `anterior`/`próxima`; a tela marca `limitado` quando mostra somente os primeiros 32 KB ou 65 páginas. Listas operacionais usam três resultados por página e paginação de 38 px. Cada tela mantém um único `voltar` no cabeçalho.

`Testar gravação`:

1. Cria `/cyberdeck/.teste`.
2. Lê e confere o conteúdo.
3. Remove o arquivo.
4. Mostra etapa e código de erro se falhar.
5. Em sucesso, abre `teste concluído` com `gravação, leitura e remoção OK` e `voltar à lista`.

O contador de itens fica no cabeçalho. Não altera dados do usuário.

A finalização USB espera até 7 s, cobrindo o timeout real de 5 s do bulk e a limpeza. Sessões consecutivas encerram qualquer host anterior e aguardam 100 ms de debounce antes de reinstalar; falha de encerramento permite tentar de novo. A recuperação por reespete tenta encerrar a trava e evita reboot quando o barramento responde.

### 15.2 Arquivos atuais

```text
/cyberdeck/credenciais/capturas.jsonl
/cyberdeck/credenciais/handshakes.jsonl
/cyberdeck/credenciais/captura_<hex>.pcap
/cyberdeck/credenciais/pmkid.22000
/cyberdeck/credenciais/verif.txt
/cyberdeck/credenciais/dicionario.txt
/cyberdeck/credenciais/wsc.jsonl
/cyberdeck/mitm/sessoes.jsonl
/cyberdeck/mitm/dns.jsonl
/cyberdeck/recon/scan.jsonl
/cyberdeck/recon/servicos.jsonl
/cyberdeck/recon/monitor.jsonl
/cyberdeck/wifi/redes.json
/cyberdeck/ir/capturas.txt
/cyberdeck/bateria/log.csv
/cyberdeck/jogos/milhao.txt
/cyberdeck/jogos/milhao.sav
```

Não envie esses arquivos para serviços externos sem autorização. Eles contêm dados sensíveis.

## 16. Jogos

### 16.1 Blackjack

Aposta, dar cartas, pedir, parar e dobrar. Fichas e recorde ficam na NVS, portanto aparecem sem pendrive.

### 16.2 Do Zero ao Milhão

Só aparece com pendrive. Textos, desenhos e save ficam em:

```text
/cyberdeck/jogos/milhao.txt
/cyberdeck/jogos/milhao.sav
```

O firmware instala o conteúdo quando falta ou difere. Abertura e save fazem no máximo duas tentativas, regravando os mesmos bytes de forma atômica. Se o erro persistir, use o autoteste USB para obter etapa e código.

O save usa arquivo temporário, rename e backup, sem alterar outros arquivos.

## 17. Bateria e calibração

Sem divisor no IO4/A5, a porcentagem por tensão não existe. A estimativa usa tempo médio de descargas completas:

1. Carregue o power bank a 100%.
2. Abra **Ajustes → Bateria e calibração → iniciar carga cheia** sem o carregador.
3. Deixe descarregar até o power bank cortar.
4. No próximo boot, valide a descarga completa ou descarte reboot/OTA.
5. Faça quatro descargas completas. A estimativa usa a média móvel das últimas quatro.

A home mostra `~NN%` apenas com ciclo ativo e média válida. `bat_cal`: 0 parado, 1 medindo, 2 descarga pendente. O CSV contém `ciclo,uptime_s,heap_livre,bat_mv,bat_pct`.

No power bank, um único LED aceso indica pouca carga e um único LED piscando indica carga crítica/descarregando. Durante a recarga, os níveis atingidos ficam acesos e o próximo pisca: 1, 2, 3 acesos e então o quarto piscando. Esses LEDs orientam o procedimento, mas não fornecem tensão ou porcentagem ao ESP32.

## 17.1 Energia

Depois de 60 segundos ocioso na Home e sem operações ou gravações, o painel entra em DISPOFF+SLPIN. Com Wi-Fi estação, o firmware usa Modem-sleep e mantém a associação; offline, usa Light sleep com wake por NEXT/OK. Se o BLE já tiver sido inicializado, o descanso offline usa polling seguro. No Light sleep, apenas NEXT/OK acordam; no polling, o toque também acorda. O primeiro toque/botão apenas acorda e não executa ações. MCP, log ou OTA autorizados pelo Monitor acordam o aparelho antes de scan, USB ou escrita.

**Ajustes → Energia → desligar preparado** exige confirmação, salva o ciclo da bateria, desliga rádio/periféricos e entra em Deep sleep. NEXT/OK não acordam desse modo; religue por reset ou ciclo de energia. Wi-Fi/BLE desconectam e eventos em RAM se perdem. A retomada intencional não apresenta falsa descarga pendente e inclui o sono medido pelo RTC; uma pendência real anterior é preservada para validar/descartar. Após corte total de energia, o intervalo desligado não é estimado. Se a descarga ocorrer durante Deep sleep intencional, aquela amostra não é validável: inicie uma nova carga cheia.

O backlight permanece fixo até a instalação de um MOSFET/chave com GPIO confirmado. Medições de corrente e novas descargas são necessárias para recalibrar a autonomia.

## 18. Ajustes e latência

**Ajustes → Latência da tela e botões** mede:

- Toque → realce.
- Realce.
- Ação.
- Troca de tela.
- Montagem.
- Envio total.
- Botão físico.

`piscaTroca` usa 2 ms por passo. O botão `medir tela` força envio completo.

## 19. Segurança e privacidade

- Use somente em equipamentos próprios ou laboratório autorizado.
- MITM exige confirmação com alvo, SSID, domínio, IP falso e risco.
- Comunidades SNMP padrão são testadas apenas no alvo escolhido, nunca na subrede inteira.
- MQTT usa apenas CONNECT anônimo; não assina nem publica.
- Credenciais e handshakes ficam fora do MCP e dos eventos.
- Host/Origin e Bearer protegem as chamadas em estação.
- Chaves são comparadas por XOR sem early-exit no conteúdo.
- Upload OTA aceita Bearer e query legada; a página evita chave na URL.
- As redes salvas ficam em cofre AES-256-GCM no pendrive (`wifi/redes.json`), com a chave na NVS; senhas do cofre não aparecem em claro em arquivos temporários nem em MCP/HTTP/eventos.
- A chave do Monitor/OTA e o SSID/senha provisionados seguem em NVS em texto claro. Leitura física do flash expõe esses campos e a chave do cofre; não há flash encryption.
- HTTPS em alvos é apenas indicado, sem carregar TLS no ESP32.
- MIC dos handshakes precisa de validação offline.

## 20. Recursos de memória

- Framebuffer e sombra em PSRAM.
- Reconhecimento: 24 hosts em PSRAM, liberados fora do fluxo.
- Serviços: 16 itens em PSRAM.
- Monitor: 24 conhecidos e 16 eventos.
- Capturas: 16 resumos recentes.
- MITM: fila de 8 pacotes de até 1600 B.
- Captura WPA/WPS: fila de 8 registros em PSRAM, até 1024 bytes de EAPOL por registro, liberada ao esvaziar.
- Dicionário WPA/WPA2: alvo, bloco de 4 KB e estado PBKDF2 temporários em PSRAM, liberados/zerados ao parar ou sair.
- MCP: 10 KB temporários por resposta.
- Logs USB são fatiados, uma linha por iteração, sem bloquear o loop.

## 21. Diagnóstico

### Wi-Fi desconecta ou não conecta

1. Confira RSSI e disponibilidade da rede.
2. Use `Rede > conectar` ou `Redes salvas`.
3. Aguarde a próxima tentativa exibida; o aparelho continua tentando sozinho.
4. Se a rede estiver inativa, confira canal 2,4 GHz, senha e alcance.
5. Se o Monitor não abrir, veja se há SSID conhecido; a tela informa a causa ou oferece provisionamento.

### Bluetooth não mostra aparelhos

1. Abra `Ver aparelhos próximos` e aguarde o scan terminar.
2. Aproxime o dispositivo e deixe o anúncio ativo.
3. Use detalhe para conferir nome/MAC/RSSI.
4. Se falhar, a tela mostra `o Bluetooth falhou` em vez de ficar sem resposta.

### Captura WPS não mostra M1/M2

1. Confirme que o alvo tem WPS habilitado e responde.
2. Aproxime o aparelho do alvo.
3. Aguarde a indicação de 10 s `sem resposta WPS`.
4. Se necessário, capture novamente: EAP/WSC fragmentado não é reagrupado.
5. Use PCAP/JSONL no PC para validar os quadros.
6. Para Pixie, produza M3 e AuthKey com Reaver/Bully no PC; M1+M2 não é suficiente.

### Pendrive falha ao salvar

1. Retire e reconecte o pendrive para reabrir a sessão.
2. Execute `Pendrive > testar gravação`.
3. Anote etapa e código exibido.
4. Confirme espaço livre e sistema exFAT/FAT suportado.
5. O save do jogo repete uma vez; falhas persistentes continuam visíveis e precisam do código.

### MITM sem dados

1. Aguarde o Reconhecimento encontrar o alvo.
2. Confirme IP, gateway e subrede.
3. Abra `dados` para ver DNS e demais capturas.
4. Se não houver tráfego HTTP claro, apenas contadores DNS/estado serão visíveis.

### Rede salva inativa

`ativa` exige que o SSID apareça no scan atual. `fora de alcance` não apaga a credencial; ela poderá ser usada quando o sinal voltar.

## 22. Validação física pendente

A suíte local está aprovada, mas estes pontos ainda exigem o aparelho real:

- Coleta completa da calibração com toques reais, comparação antes/depois e primeiro NEXT físico; abertura, primeiro alvo e mira ao vivo já foram confirmados pela serial.
- Mostrar/ocultar senha com uma credencial real carregada do pendrive; na validação atual o cofre não abriu por falha de enumeração USB.
- Sessão MITM persistida aparecendo em DNS; o resumo e o erro USB já foram confirmados, mas o pendrive impediu comprovar a leitura da sessão.
- Origem de Operações, captura passiva, retorno dos seletores e páginas de Probes.
- Abrir/sair/salvar repetidamente o jogo sem reespetar o pendrive.
- Autoteste USB com tela de sucesso/contador visíveis e leitura de todas as categorias.
- Sair, salvar e reabrir o Milhão repetidamente sem retirar o pendrive; se falhar, registrar a mensagem e o log serial.
- Captura disponível em WPA3 e aviso PMF; captura desabilitada em rede aberta já foi confirmada.
- Um único voltar no toque/NEXT, anterior e aviso de limite em textos longos.
- Toque em voltar/atualizar, paginação ampliada e comandos adjacentes sem selecionar outro botão.
- Dispositivos reais no scan BLE estendido; os dois jammers já foram iniciados/parados pela serial.
- Estabilidade Wi-Fi prolongada e reconexão após quedas reais.
- Scanner/captura pelo AP OTA com MACs AP/STA distintos e rádio estável.
- Sessão Reaver/Bully com M3/AuthKey, clientes intercalados, mais de quatro clientes incompletos seguidos de um quinto válido, fila cheia seguida de handshake real, mensagens de 513–1024 bytes, rejeição acima disso, PMKID completo e PCAP validado no PC.
- MITM com login e persistência ao parar; DNS falso, HTTP, ICMP e restauração ARP já foram confirmados.
- Troca de SSID sem reutilizar alvo antigo e template do Evil Twin terminado em `{{`.
- Resposta HTTP atrasada e ausência real de SNMP/MQTT sem falsos achados.
- Antena, calibração de bateria, toque/NEXT/OK e reconhecimento em outras redes.
- Descoberta mDNS/DHCP automática; o Monitor com provisionamento automático já foi confirmado.
- IDs NFC/IR/HTML na tela física.

Nenhuma dessas pendências deve ser tratada como aprovação física da versão atual.

## 23. Toque, navegação e memória

Menus Wi-Fi, Ataques Wi-Fi, Ajustes e Operações apresentam no máximo três ações principais de 48 px por página, separadas por 8–10 px, com paginação no cabeçalho. O primeiro NEXT apenas revela o foco âmbar; os próximos navegam e OK executa. A borda usa `#48484F`, e vermelho permanece reservado para ataque/risco.

Abrir detalhe/log empilha até seis quadros de tela, página, foco, filtro e seleção. Voltar desempilha e restaura exatamente o estado anterior, inclusive página 4 de Eventos. Paginação, logs, detalhes e NEXT/OK usam atualização imediata; somente mudanças de módulo mantêm a transição curta.

Na Home, `Rede` abre Operações quando conectado e Conectar quando desconectado. `Rede` e `Eventos` são botões reais de 48 px.

**Ajustes → Calibrar toque** coleta nove alvos em grade 3×3 e duas confirmações independentes. A amostragem usa os quantis do toque normal e rejeita contato insuficiente ou instável. O ESP32 ajusta os seis coeficientes por mínimos quadrados com pivoteamento e só permite salvar se o erro RMS de confirmação diminuir. A NVS guarda versão e coeficientes (`toque/v=1`, `toque/coef`), com validação no boot. Mira retorna ao resultado ou à introdução; resultado retorna à introdução. Descartar trabalho não salvo e restaurar o padrão exigem confirmação explícita; os coeficientes atuais só são substituídos após uma validação melhor. A coleta precisa de toques de referência; erro persistente alto indica reparo da tela.

O olho usa RLE de dois bytes por sequência, decodificado durante o desenho e sem framebuffer adicional. Os oito frames ocupam **19.030 B**, contra 57.600 B crus: economia de **38.570 B**, com todos os 57.600 pixels conferidos após decodificação.

## 24. Estrutura do código

Principais arquivos:

- `firmware/src/sistema.cpp`: UI, navegação, conexões e módulos.
- `firmware/src/atualiza_wifi.h`: OTA, Monitor e HTTP/MCP.
- `firmware/src/mcp_server.h`: JSON-RPC/MCP.
- `firmware/src/rede_mitm.h`: ARP/IPv4/DNS puros.
- `firmware/src/recon.h`: reconhecimento, HTTP e mDNS.
- `firmware/src/rede_servicos.h`: SSDP, SNMP e MQTT puros.
- `firmware/src/texto_layout.h`: medida de fontes e quebra UTF-8.
- `firmware/src/portal_parse.h`: parsing e montagem segura dos templates do portal.
- `firmware/src/captura_json.h` e `capturas_tela.h`: resumos e telas de capturas.
- `firmware/src/rede_*_tela.h`: fluxos conectados assíncronos.
- `firmware/src/wifi_mac.h` e `wifi_mac_endereco.h`: persistência do MAC base e derivação AP/STA.
- `firmware/src/wifi_reconexao.h`: backoff e regras de Monitor.
- `firmware/src/ble_scan.h`: unidades do scan estendido.
- `firmware/src/eventos.h`: anel global, filtros e JSON incremental.
- `firmware/src/rle.h` e `olho_sprites.h`: decoder e frames RLE do olho.
- `firmware/src/navegacao.h`: pilha fixa de retorno com página, foco, filtro e seleção.
- `firmware/src/toque_ajuste.h` e `calibracao_tela.h`: ajuste e calibração guiada na NVS.
- `firmware/src/pendrive.h` e `armazenamento_usb.h`: USB e persistência.
- `firmware/test/`: testes Unity nativos.

`index.html` é gerado por `parts/`, `shell/` e `build.sh`; não edite diretamente.

## 25. Referências internas

- `AGENTS.md`: regras de desenvolvimento, build, OTA, identidade, MCP e estado atual.
- `NOTAS.md`: histórico de decisões, correções e medições por versão.
- `design/navegacao.md`: mapa visual de telas e retornos.
- `design/ataques_rede.md`: requisitos e ajustes de UX/rede.
- `HANDOFF_USB.md`: diagnóstico histórico e restrições do USB.

Fim do manual da versão 1.24.2.
