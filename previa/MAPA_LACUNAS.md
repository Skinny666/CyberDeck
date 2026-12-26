# CyberDeck — Mapa de lacunas (firmware v1.24.0 ↔ protótipo)

Auditoria read-only por 3 subagentes Opus (2026-12-30). Firmware tem ~84 estados (`enum Tela`).
Tudo abaixo é **só front-end**: espelhar visualmente funções que já existem e rodam no firmware. Funcionalidade não muda.

## Decisões de estrutura (a confirmar com o usuário)
- **Home 1.24 mudou:** não há mais "categorias soltas". Home = painel de status (esq.) + **6 cartões: Rede, NFC, IR, Pendrive, Ajustes, Jogos** + botões Rede/Eventos + bateria. Wi-Fi/Operações/Bluetooth ficam **dentro do cartão Rede** (`REDE_MODULOS`).
- **Hierarquia real é aninhada** (hub → submenu → tela), não lista plana:
  - Wi-Fi = 2 páginas; **Ataques Wi-Fi** = 3 sub-hubs (Interromper e falsificar / Observar clientes / Capturar e verificar).
  - Operações na rede = hub de 3 páginas.
  - Serviços expostos = submenu de 5 + escolher alvo + detalhe (5 páginas).
  - NFC/IR/BLE = hub → submenu (Ler/Criar/Ataques).
- Placement livre pedido pelo usuário: ex. subir Bluetooth pro início.

## Novidades da 1.24.0 (vs 1.23 que o protótipo espelhava)
- Ataques Wi-Fi reorganizados em 3 sub-categorias.
- **PMKID ativo** (tela própria `WIFI_PMKID`).
- **Verificar por dicionário** (`WIFI_DICIONARIO`, lê verif.txt/dicionario.txt do pendrive).

---

## WI-FI / REDE (relatório 1)
**Cobertura boa:** scanner+detalhe de rede, redes salvas, probes, beacon, deauth (exec), recon→host→ações, monitor (nível), disruptivos (só explica), dados (nível hub).
**Faltando — ALTA:**
1. Verificar por dicionário (tela nova, inexistente).
2. Evil Twin completo: status do AP (`EVIL_AP`: estado/canal/IP/portal/clientes/último evento/deauth), escolher nome de SSID falso, escolher painel social, modo direto social. Hoje só portais+exec.
3. MITM multi-etapa: form (alvo/site/IP falso) → confirmação (resumo+risco) → ativo (contadores) → resumo da sessão parada. Hoje só exec contínuo.
4. Serviços como submenu (SSDP/Banners/SNMP/MQTT/mDNS) + escolher alvo + lista por serviço + detalhe (5 páginas).
5. Superfície HTTP com escolher alvo+porta + progresso/status/HTTPS.
6. Captura WPA/WPS detalhada: selecionar rede vs escuta passiva, máscaras handshake M1–M4 e WPS M1–M3, deauth x/40; **PMKID como tela separada**.
**Faltando — MÉDIA:** hierarquia Ataques Wi-Fi (3 sub-hubs + 2 páginas); CRED_DETALHE (conectar/salvar + confirmar apagar); Dados capturados drill-down (lista por categoria → detalhe); REDE_LEITURA/REDE_MODULOS intermediários; teclado real; Monitor de rede com estados; detalhe de evento + botão "log" nas telas de ataque.
**Faltando — BAIXA:** estados erro/vazio/sem-pendrive/Wi-Fi-caiu (rede_textos.h); aviso PMF + mostrar/ocultar senha no detalhe; reaproveitar lista como seletor de alvo.

## NFC / IR / BLE (relatório 2)
**Cobertura boa:** menus, listas (cards/ircmds/ble), jammers simples, ficha de ataque.
**Faltando — ALTA / reconstruir fiel:**
- NFC: tela de scan com progresso real (lendo setor X/Y, páginas NTAG, darkside chave A/B + nonces, barra, cancelar); **ficha do cartão** com decode NDEF (texto/URL/vCard), variantes "só UID"/"não dá p/ clonar", renomear, botão dados, confirmar apagar; **NFC_DADOS hex dump paginado** (novo); **NFC_EMULA** real (UID emulado, preview NDEF, APDUs, trocar cartão); gravar etiqueta com progresso + **subform vCard** (nome/tel/email); **NFC_UID** (campo hex) e **NFC_ALVO** (encoste destino + barra de blocos); resultado `NFC_FIM`; estado "sem leitor" + pinout.
- IR: Aprender com contador de transições + "falha no receptor"; Descobrir com campo de endereço NEC; **Desligar TVs** com marca em ciclo + contadores + iniciar/parar; detalhe NEC × sinal bruto + renomear + "enviando…".
- BLE: scan com **barras de sinal** + "conectável/só anúncio" + re-escanear; detalhe com **fabricante** + tipo (público/aleatório/ID); jammer marcas com marca em ciclo.
- Sub-hubs intermediários (Ler/Criar/Ataques) — hoje achatados.

## SISTEMA (relatório 3)
**Cobertura boa:** Home-painel (difere da 1.24), LOGS (anel+filtros), menus Ajustes/Pendrive/Jogos (mas botões internos sem handler = stub).
**Faltando — ALTA (ajustes internos):** Calibrar toque (9 alvos + 2 confirmações, mira, resultado erro antes/depois, salvar/refazer, restaurar padrão); Energia (descanso + confirmar desligar preparado); Bateria (~N%, carga cheia, pendente validar/descartar, média+durações); OTA/Atualizar por WiFi (ocioso/recebendo/sucesso MD5/falhou); Monitor WiFi (conectado URL/chave, conectando, caiu, não conectou); Latência (7 métricas + medir tela).
**Faltando — ALTA (pendrive):** navegador de arquivos real (pilha de pastas, ícones, tamanho, paginação, estados); visualizador texto; visualizador imagem BMP/PNG; visualizador HTML (ver página/código); detalhe de arquivo (ação por tipo, inclui importar p/ NFC).
**Faltando — ALTA (jogos):** Blackjack (mesa, mãos, aposta −/+, pedir/parar/dobrar, resultados, fichas/recorde); Do Zero ao Milhão (dia/mercado/produção/melhorias/equipe/missão/relatório/imprevisto/fase/fim/novo + "requer pendrive").
**Faltando — MÉDIA:** detalhe de evento (anterior/próximo); teclado real (4×10, abc/ABC/123); Conectar Wi-Fi completo + Redes salvas com alcance.

## Reorganização sugerida (placement; funcionalidade intacta)
- Home: espelhar os 6 cartões + atalho Eventos + bateria (ou híbrido com atalhos no topo, ex. Bluetooth).
- Wi-Fi em 2 páginas; Ataques Wi-Fi nos 3 sub-hubs; Operações em 3 páginas; Serviços como submenu + escolher alvo; PMKID e Dicionário como irmãs de Captura.
- Dados capturados: hub de 6 → lista de registros → detalhe.
- Ajustes: agrupar Sistema (OTA/Monitor/Energia) e Tela/Hardware (Latência/Calibrar/Bateria).
- Teclado e "confirmar apagar" e "resultado" como componentes reutilizáveis.
