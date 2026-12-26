# CyberDeck v1.24.1 — Navegação atual (base v1.8.0 + pós-exploração)

Tela 320×240 paisagem. Cabeçalho com ‹ voltar + título. Olho animado nos estados
(buscando / falhou / ok / normal). Tudo que existe hoje está aqui.
Home mostra SSID em duas linhas, IP, RSSI, conexão, pendrive, Reconhecimento, Eventos e bateria.

## Árvore de menus → módulos

```
INÍCIO ─ Rede · NFC · IR · Pendrive · Ajustes · Jogos · Eventos
```

### Rede
- **Wi-Fi**
  - Ver redes próximas            → lista de redes (busca) → detalhe da rede
  - Redes salvas                  → sinal/ativa/fora de alcance/conectada → toque para conectar
  - Conectar manualmente          → teclado (SSID/senha) → conectar
  - Criar rede falsa (Evil Twin)  → painel/tema + iniciar; Credenciais capturadas
  - **Ataques Wi-Fi**
    - Interromper e falsificar
      - Desconectar aparelhos (deauth)
      - Criar várias redes falsas (beacon flood)
    - Observar clientes
      - Ver redes procuradas (probes)
    - Capturar e verificar
      - Captura WPA/WPS (deauth + PCAP/PMKID 22000 + WPS M1/M2/M3 + WSC público; AuthKey no PC)
      - PMKID ativo WPA2 (auth/assoc, três tentativas, sem deauth)
      - Verificar por dicionário (PMKID/MIC, `verif.txt` + `dicionario.txt`)
  - Conectar a uma rede
    - Conectado → Reconhecimento (ARP/portas/HTTP/mDNS) · Interceptar tráfego (MITM) · desconectar
- **Operações na rede (conectado)**
  - Página 1: Reconhecimento · Serviços expostos · Superfície HTTP
  - Página 2: Interceptar tráfego (MITM) · Monitorar dispositivos · Ataques disruptivos (somente explicação)
  - Página 3: Dados capturados · Eventos
  - Serviços expostos → SSDP/UPnP · banners · SNMP · MQTT · mDNS → alvo quando necessário → resultado → detalhe
  - Superfície HTTP → escolher aparelho/porta HTTP → testar → resultados
  - Sem Wi-Fi → conectar; voltar da conexão retorna a Operações na rede
- **Bluetooth**
  - Ver aparelhos próximos        → lista BLE → detalhe do dispositivo
  - **Ataques Bluetooth**
    - Jammer BLE (Fast Pair)
    - Jammer BLE (várias marcas)

### NFC
- Ler cartões
  - Identificar qualquer cartão
  - Ler MIFARE Classic
  - Ler etiqueta NTAG
- Cartões salvos                  → detalhe (dados / exportar / apagar / clonar)
- Criar e emular
  - Gravar etiqueta
  - Emular cartão
- **Ataques NFC**
  - Descobrir chaves de acesso (Darkside)
  - Copiar um cartão salvo
  - Trocar a identificação (UID Gen1a)

### IR (Infravermelho)
- Aprender comando
- Comandos salvos                 → detalhe (repetir / apagar)
- **Ataques IR**
  - Descobrir comandos
  - Bloquear controles (jammer)
  - Desligar TVs

### Pendrive
- Navegador de arquivos           → detalhe → texto / imagem / html

### Ajustes
- Atualizar (OTA)                 → "Atualizar por WiFi"
- Monitor WiFi
- Latência da tela e botões
- Bateria e calibração
- Calibrar toque                  → 9 alvos + 2 confirmações · salvar só se melhorar · restaurar padrão · mira ao vivo
- Energia                         → estado do descanso · desligar preparado com confirmação

### Blackjack
- Aposta (− / +) → dar cartas → pedir / parar / dobrar → resultado (fichas e recorde na NVS)

## Telas de ação / status (folhas) e seus controles

| Tela | Título | Controles |
|---|---|---|
| Ver redes | Wi-Fi | ícone buscar · lista · chips: todas/abertas · mais X/Y |
| Detalhe rede | Rede Wi-Fi | Evil Twin · deauth · captura WPA/WPS · conectar · mostrar/ocultar senha · estado/valor separados |
| Redes salvas | Redes salvas | ativa/RSSI · fora de alcance · conectada · toque para conectar |
| Conectar | Conectar Wi-Fi | teclado · conectar/cancelar/desconectar |
| Evil Twin | Rede falsa (Evil Twin) | Credenciais · iniciar/parar |
| └ escolher tela | Tela da rede falsa | temas (páginas) · mais |
| └ criar direto | Criar rede falsa | SSID · painel · usar no Evil Twin |
| └ nome | Nome da rede falsa | lista SSIDs · mais |
| └ painel | Painel | lista de painéis |
| Credenciais | Senhas capturadas | lista → detalhe (apagar/conectar/salvar) |
| Deauth | Desconectar aparelhos | iniciar/parar |
| Beacon | Criar várias redes falsas | iniciar/parar |
| Probes | Ver redes procuradas | 12 registros · 2/pág. · iniciar/parar · mais |
| Captura WPA/WPS | Captura WPA/WPS | selecionar rede ou escuta passiva · sem aberta/WEP · aviso PMF · deauth 0–40 · WPS M1/M2/M3 · `wsc.jsonl` sem AuthKey derivado |
| PMKID ativo | PMKID ativo (WPA2) | seletor WPA2-PSK/CCMP · auth/assoc · 3 tentativas · sem deauth · iniciar/parar |
| Dicionário | Dicionário WPA | PMKID/MIC · `verif.txt` + `dicionario.txt` · progresso/cancelamento · mostrar/ocultar senha |
| Conectado | Wi-Fi conectado | Reconhecimento · Interceptar tráfego (MITM) · desconectar |
| Operações na rede | Operações na rede | três páginas · até três ações de 48 px · conectar quando sem Wi-Fi |
| Reconhecimento | Reconhecimento | início automático ao abrir Ataques/Leitura ou mudar IP · iniciar/parar/nova busca · hosts (3/pág.) · salva no pendrive |
| Serviços expostos | Serviços expostos | SSDP · banners · SNMP · MQTT · mDNS |
| Serviço | (ferramenta) | explicação · escolher alvo quando necessário · procurar/testar/parar · 3 itens/pág. |
| Detalhe serviço | Detalhe do serviço | campos completos em 5 páginas · mais · voltar |
| Superfície HTTP | Superfície HTTP | escolher alvo/porta · testar/parar · OPTIONS/HEAD/GET · resultados |
| Monitor rede | Monitorar dispositivos | iniciar/parar · base ARP · novos aparelhos com uptime |
| Disruptivos | Ataques disruptivos | explicação e risco · voltar |
| Capturas | Dados capturados | 6 categorias · 16 recentes · 3/pág. · detalhe completo · leitura offline |
| Eventos | Eventos | 3/pág. · filtros rede/MITM/Wi-Fi/BLE/NFC/IR/USB/erros · pausar/retomar · detalhe · mais |
| Evento | Detalhe do evento | origem · uptime · seq · texto completo · anterior/próximo · voltar com página/foco restaurados |
| Calibrar | Calibrar toque | iniciar · 9 alvos + 2 confirmações · salvar só se melhorar · mira volta ao estado anterior · descarte/restauração exigem confirmação |
| Energia | Energia / Desligar preparado | descanso na Home · Modem-sleep em STA · Light sleep offline · confirmação antes do Deep sleep |
| MITM config | Interceptar tráfego | explicação/IP/gateway · alvo sugerido pelo Reconhecimento · configurar · revisar |
| MITM confirma | Confirmar ataque | alvo/rede/domínio/IP falso/risco · cancelar/confirmar |
| MITM ativo | Interceptar tráfego | contadores HTTP/DNS · parar · parar e ver dados · flush antes da lista · restaurando rede… |
| MITM parado | Resumo da sessão | alvo/contadores · salvando/sucesso/erro USB · dados · configurar |
| Aparelhos BLE | Aparelhos BLE | ícone buscar · lista · mais |
| Detalhe BLE | Dispositivo | (info) |
| Fast Pair | Jammer BLE (Fast Pair) | iniciar/parar |
| Multi-marca | Jammer BLE (várias marcas) | iniciar/parar |
| Ler cartão | (filtro) | cancelar (escaneando) |
| Cartões salvos | Cartões salvos | escanear · lista → detalhe |
| Detalhe cartão | Etiqueta/Cartão | dados · exportar · apagar · clonar |
| Dados do cartão | Dados do cartão | anterior · próximo · voltar |
| Clonar | Clonar | cancelar |
| Trocar ID | Trocar identificação | limpar · gravar · cancelar |
| Emular | Emular cartão NFC | trocar cartão/UID padrão · iniciar/parar |
| Gravar etiqueta | Gravar etiqueta | cancelar · gravar |
| vCard | Contato vCard | gravar · voltar |
| Resultado | Resultado | ok |
| Aprender IR | Aprender comando | (aponte o controle) |
| Comandos salvos | Controles salvos | aprender · lista → detalhe |
| Detalhe IR | Controle IR / Sinal bruto | repetir · apagar |
| Descobrir IR | Descobrir comandos | iniciar/parar |
| Jammer IR | Bloquear controles | iniciar/parar |
| TV-B-Gone | Desligar TVs | iniciar/parar |
| Teclado | (contexto) | modo · espaço · apagar · ok |
| Monitor | Monitor WiFi | provisiona da conexão atual/chave local · eventos/IP/chave · próxima tentativa · Operações na rede · desligar |
| OTA | Atualizar por WiFi | tentar de novo · parar OTA |
| Toque | Testar o toque | (toca pra calibrar) |

## Controles comuns (candidatos a otimizar/padronizar)
- **‹ voltar** (cabeçalho) · **buscar** (ícone canto sup. dir.)
- **mais X/Y** (paginação) · **todas/abertas** (filtro) · **ok** · **cancelar**
- **iniciar/parar** (ações contínuas) — texto muda conforme o estado
- **NEXT** revela foco âmbar na primeira vez e navega nas seguintes; **OK** executa; toque esconde o foco
- Menus principais: até três ações de 48 px, separação de 8–10 px e paginação no cabeçalho; borda `#48484F`

## Voltar (mapa de retorno)
Cada tela sobe pro pai: detalhe→lista, lista→módulo, módulo→categoria,
categoria→início. Ataques→módulo da categoria. OTA/Monitor→Ajustes.
Credenciais→Evil Twin. Pendrive: texto/imagem/html→detalhe→Pendrive.
Em Ataques: detalhe→serviço→Serviços expostos→Ataques→Rede; alvo→ferramenta de origem; monitor/HTTP/disruptivos→Ataques. Reconhecimento e MITM voltam à origem real (`redeLeituraVolta`). Voltar de WIFI_CONECTA retorna a Ataques quando a conexão foi aberta por esse fluxo. No hub Wi-Fi, cada ferramenta retorna à sua categoria; PMKID/dicionário→Capturar e verificar; atalhos do detalhe continuam retornando ao detalhe.

Abrir detalhe/log empilha até seis quadros de tela, página, foco, filtro e seleção; voltar desempilha e restaura. Eventos também está no cabeçalho dos ataques e preserva a operação. Paginação, log, detalhes e NEXT/OK não usam animação; somente mudanças de módulo mantêm a transição curta.
