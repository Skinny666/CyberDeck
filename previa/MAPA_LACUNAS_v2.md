# Re-auditoria firmware 1.24.1 vs protótipo (info_app.js) — 31/12

5 subagentes Opus confirmaram firmware **1.24.1**. Protótipo já cobre o grosso; abaixo só o que **ainda falta ou divergiu**. `[ ]` = pendente.

## STATUS DA IMPLEMENTAÇÃO (31/12) — Tiers A+B+C concluídos

**Tier A (fidelidade):** feito — WPS M1/M3, Monitor sem "saiu", TV-B-Gone 5 códigos, Milhão R$100, Captura/jammer rótulos, LOGS sem LIMPAR morto, Dicionário→Wi-Fi, rótulos de Dados, Beacon com canal/beacons/último SSID.

**Tier B (telas/estados):** feito —
- Wi-Fi: Evil Twin 2 modos (clonar×falsa) + SSID picker (14) + painel "Escolha de conta"; EVIL_AP com toggle de deauth + último evento; ficha da rede com estado/PMF/senha-salva/REVELAR + captura só em não-aberta; Conectar com conectando/erro/conectado; seletor de alvo (deauth/captura/pmkid) + escuta passiva; Captura/PMKID/Dicionário com estados finais + senha + log; scanner com filtro/barras/chave/WPS/conectada.
- Rede/MITM: MITM intro + contadores reais (tx/descartes/MAC-gw/estados) + resumo com salvando/salvo; Serviços com progresso/VAZIO/nova-busca; HTTP com porta+progresso 10 caminhos; serviço-detalhe 5 páginas; Monitorar intro/base/monitorando; Eventos no hub; Disruptivos DHCP/LLMNR/ARP.
- Sistema: OTA recebendo/sucesso-MD5; Monitor conectando/caiu/não-conectou; Calibrar coleta(9)/confirma(2)/resultado; Bateria pendente (validar/descartar); Energia texto/gating; teclado com título por origem.
- NFC/IR: telas dedicadas Clonar e Trocar-UID (barra por blocos/bloco 0); Darkside com fases; IR detalhe NEC×sinal-bruto + emissor.
- BLE/Pendrive/Jogos: BLE re-escanear + iniciando/sem-nome; pendrive navegando em pastas (pilha) + ver-código HTML + teste-ok; jogos lado a lado.

**Tier C (jogos):** feito — Blackjack máquina de estados completa (aposta -/+, dar, pedir/parar/dobrar, resultados, 3:2, recarga); Do Zero ao Milhão loop (início/escolha/dia/mercado/produção/missão/relatório/imprevisto/fim).

**Decisões intencionais (não feitas, documentadas):** Ataques Wi-Fi em 3 sub-hubs — mantido o grid plano por decisão de layout do usuário; REDE_LEITURA separada — o hub cobre; recon com hosts clicáveis — UX do protótipo mantida; micro-itens Tier D de baixa relevância.

---

## TIER A — Divergências / dados inventados / botão morto (corrigir, rápido)

- [ ] **LOGS: botão LIMPAR sem handler** — remover (no aparelho só existe filtro+pausar; "limpar" é só na página web do Monitor). `info_app.js:616`
- [ ] **Filtro de Eventos: "Dicionário" deve cair em Wi-Fi** (1.24.1 reclassificou). `eventos.h:49`
- [ ] **MITM ativo inventa "TRÁFEGO"** (= HTTP*3). Firmware mostra **tx / descartes / DNS·falsos / HTTP·logins** + "MAC ok/gw ok" + estados. `info_app.js:396`
- [ ] **Monitor inventa evento "saiu"** — firmware só registra ENTRADA de aparelho novo. `info_app.js:76,181`
- [ ] **Reconhecimento: hosts clicáveis** abrindo ações — no firmware recon NÃO é tocável (alvo se escolhe em REDE_ALVO). Reavaliar interação. `info_app.js:24,90`
- [ ] **Captura: rótulo "WPS M1/M2 (Pixie exige PC)"** → firmware é **M1–M3**. `info_app.js:19`
- [ ] **Beacon inventa lista "CyberDeck_01..06"** → usar canal + total + último SSID real. `info_app.js:137`
- [ ] **TV-B-Gone: "200 códigos"** inventado → firmware são **5** (Samsung/LG/Sony/Philips/Panasonic). `info_app.js:523`
- [ ] **Milhão: "R$ 50"** → firmware começa com **R$ 100**. `info_app.js:749`
- [ ] **Jammer Fast Pair** sem "30 s máx / início manual" (o de marcas tem — inconsistência). `info_app.js:163`
- [ ] **Dados capturados: rótulos** "Monitor de aparelhos" e "WPS e handshakes"; DNS lê 2 arquivos (dns.jsonl + sessoes.jsonl). `capturas_tela.h:6,47`

## TIER B — Lacunas funcionais de alto valor (telas/estados que faltam)

### Wi-Fi
- [ ] **Evil Twin — dois modos**: clonar rede real × "criar rede falsa" (SSID fixo + social direto). `sistema.cpp:1119-1147`
- [ ] **SSID_ESCOLHA**: nomear o AP falso entre 15 nomes (McDonald's, Vivo Fibra, #CLARO-WIFI…).
- [ ] **PAINEL_ESCOLHA**: 5º painel social **"Escolha de conta"** (hoje só 4).
- [ ] **EVIL_AP**: estado parado/falhou + **toggle de deauth** + "último evento" real (+/- MAC, senha).
- [ ] **WIFI_DETALHE**: campo **estado** (IP/WPS/desconectada), **mostrar senha salva** (ícone chave), **aviso PMF** (WPA3), captura desabilitada em aberta/WEP, rótulo do conectar variável.
- [ ] **Conectar manualmente**: 6 mensagens de erro + "conectando…" + estado **conectado** (SSID/IP/MAC + Operações/MITM/desconectar) + "Wi-Fi caiu/reconectando".
- [ ] **Seletor de alvo**: reusar lista para **Deauth** e **Captura** (selecionar rede × escuta passiva).
- [ ] **Ataques Wi-Fi em 3 sub-hubs** (Interromper/falsificar · Observar · Capturar/verificar) + WIFI_MODULOS em 2 páginas.
- [ ] **Captura**: estados finais (concluída/perdidos/salvando/salva, "sem resposta WPS") + nota WSC + log na tela.
- [ ] **Dicionário**: tela iniciar + erro (verif.txt/alvo) + **mostrar/ocultar senha** + progresso bytes + evidência PMKID×handshake.
- [ ] **PMKID**: pré-requisito (WPA2-PSK) + falha ("não respondeu com PMKID").
- [ ] **Scan**: filtro todas/abertas/WPS/WPA3 + ícone chave/tag WPS/barras de sinal/"conectada" verde.

### Rede / Operações / MITM
- [ ] **Hub "Operações na rede" em 3 páginas** + entrada **Eventos** + cabeçalho SSID/IP + rótulo "buscando" ao vivo.
- [ ] **REDE_LEITURA**: intermediária com status recon/MITM ao vivo.
- [ ] **Serviços lista**: progresso (porta X/9, consulta X/6) + estados (buscando/parado/VAZIO/sem-pendrive) + botão iniciar/parar.
- [ ] **HTTP**: alvo por **porta** (não só host) + OPTIONS/HEAD/8 caminhos + progresso X/10 + 443/HTTPS + timeout.
- [ ] **Serviço detalhe em 5 páginas** (tipo/nome/endereço/detalhe/extra).
- [ ] **MITM**: intro (alvo sugerido/gateway) + estado de erro validação + resumo com linha de alvo e **estado salvando/salvo/erro**.
- [ ] **Monitor**: intro + base×monitorando + "N conhecidos · M novos".
- [ ] **Recon**: fases ARP/PORTA/mDNS + progresso + portas por host.
- [ ] **Textos de estado** (rede_textos.h): Wi-Fi caiu / sem-pendrive / restaurando / timeout / vazio.
- [ ] **Disruptivos**: citar DHCP/LLMNR-NBNS/ARP.

### Sistema
- [ ] **OTA**: estados RECEBENDO (barra + KB) / SUCESSO (MD5, reinicia) / FALHOU.
- [ ] **Monitor WiFi**: conectando / caiu / não-conectou.
- [ ] **Calibrar toque**: fases coleta(9)/confirmação(2)/resultado(erro antes-depois, salvar só se melhorar)/mira + 2 diálogos.
- [ ] **Bateria**: estado **pendente** (validar/descartar) + ativo×parado.
- [ ] **Energia**: texto exato (RAM/BLE) + gating "pare as operações".
- [ ] **Teclado por origem**: título contextual + cor (NFC/IR/Wi-Fi) + máscara de senha.

### NFC / IR
- [ ] **NFC_ALVO** (clonar p/ destino): encostar destino + barra por blocos + Gen1a×comum.
- [ ] **NFC_UID** (trocar ID): campo hex + gravar/conferir bloco 0 + estados.
- [ ] **Scan NFC**: progresso real (setor X/Y, páginas NTAG) + fases **Darkside** (nonces/candidatas).
- [ ] **Estado "sem leitor" + pinout I2C** (SDA IO8/SCL IO9) em todas as telas NFC.
- [ ] **NFC_FIM**: tela de resultado com falhas específicas (NDEF inválido, não cabe…).
- [ ] **Ficha NFC**: NDEF tipado (texto/URL/vCard) + variantes de clonabilidade.
- [ ] **IR detalhe**: NEC × **sinal bruto (pulsos)** + emisor IO38 + enviando/falha.
- [ ] **IR descobrir**: campo de endereço editável + erro + "256 enviados".
- [ ] Sub-hubs Ler/Criar/Ataques (NFC) e Ataques IR.

### Bluetooth / Pendrive
- [ ] **BLE**: botão re-escanear + estados iniciando/falhou/vazio + "sem nome" fallback.
- [ ] **Pendrive: navegação em pastas de verdade** (pilha) + cabeçalho da pasta.
- [ ] **Pendrive estados**: lendo / erro / teste-ok.
- [ ] **HTML "ver código"** (hoje o botão volta, não mostra o código).
- [ ] **Jogos**: esconder Milhão sem pendrive; cartões lado a lado.

## TIER C — Jogos profundos (grandes; decidir se replica)

- [ ] **Blackjack**: máquina de estados — fase de aposta (-/+), resultados reais (estourou/empate/blackjack 3:2/venceu), recarga ao zerar, estados da mesa.
- [ ] **Do Zero ao Milhão (~16 telas)**: início(continuar/novo), escolha de negócio, dia/"rua", mercado, produção, melhorar/equip/fase, missão, relatório, imprevisto, fim, avisos.

## TIER D — Detalhe / polimento (baixa)

- [ ] Latência rótulos ("realce (2 áreas)", "envio total à tela").
- [ ] BLE: modelo em ciclo (não só marca), paginação 3/3, 4 tipos de endereço.
- [ ] Pendrive: tamanho B/KB/MB, "sem extensão", bytes crus, erros do visualizador de imagem, "ver código"/paginação real do texto, atualizar/contador/"pasta vazia".
- [ ] NFC: EXPORTAR×SALVAR, paginação derivada, apagar com UID.
- [ ] Importar cartao.nfc do pendrive para a ficha NFC.
