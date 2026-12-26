# Cyberdeck ESP32-S3 — caderno do projeto

## Objetivo

Montar um **cyberdeck de bolso** (ESP32-S3 + tela 2.4" + PN532 NFC + infravermelho +
botões, caixa Patola PB-114) e escrever o firmware dele. A finalidade é uma
**ferramenta pessoal de teste de segurança (pentest) para redes e equipamentos do
próprio dono**, usada só com autorização. Exemplos legítimos já no alvo: varrer
redes, modo monitor com a antena externa, analisar o próprio tráfego, testar a
própria rede Wi-Fi (o dono é o responsável).

**Requisito que vale para tudo:** o firmware tem que ser **enxuto e rápido**, usando
pouco da placa (memória, flash e tempo de CPU), porque o ESP32 é limitado e as
animações e o toque precisam continuar fluidos. Medir na placa antes de dar por
pronto (ver os números na seção do firmware).

## Estado em 2026-12-23

- **Placa:** testada e aprovada (ESP32-S3 N16R8, 16 MB flash, 8 MB PSRAM, Wi-Fi OK).
- **Tela:** funciona; toque resistivo tem um defeito de fábrica numa folha, contornado
  no firmware (ver seção do firmware). 9 de 9 na prova de acerto.
- **Firmware v0.3 gravado:** tela inicial com caveira ROOT (olhos vermelhos), uma cor
  por função e chuva de código. Wi-Fi abre um menu de módulos antes de qualquer scan:
  Scanner, Evil AP, Portal cativo e Monitor handshake (estes dois últimos ainda futuros).
  O Evil AP cria a rede aberta de laboratório `CyberDeck_Lab` (canal 1, 192.168.4.1,
  até 4 clientes), sem internet nesta etapa. Scanner tem atualização no cabeçalho e
  filtro Todas/Abertas. Desempenho medido na placa.
- **Protótipo da interface:** `previa/previa.html`, aprovado antes de gravar.
- **Próximos passos combinados:** Portal cativo com contas fictícias, captura de handshake
  do próprio laboratório e deauth autorizado; conectar numa rede Wi-Fi (senha via
  celular/QR, sem teclado na tela); NFC, IR e botões quando as peças chegarem.

---

Modelo 3D técnico 1:1 em `index.html` (arquivo único, Three.js via CDN).
Servir com `python3 -m http.server 8731` na pasta do arquivo.

Fontes: `shell/head.html` + `parts/a.js` + `parts/b.js` + `parts/c.js` + `shell/tail.html`,
montados por `./build.sh`. **Nunca editar `index.html` direto** — ele é gerado.

---

## 1. Estado atual do modelo

### Caixa — Patola PB-114

| Item | Valor |
| --- | --- |
| Externo | 148 × 97 × 55 mm |
| Orientação no modelo | **retrato**: X = 97 (largura), Z = 148 (altura), Y = 55 (profundidade) |
| Interior útil | X ±46,5 · Z ±72 · Y 2…52 |
| Paredes | 2 mm · fundo 2 mm · tampa 3 mm (y 52…55) |

### Posições (coordenadas do mundo, Y=0 no fundo externo)

| Peça | Posição | Observação |
| --- | --- | --- |
| Power bank PN-952 | (0, 2, 0) rotY −90° | corpo x ±34, z ±63,5, y 2…11 |
| Espuma EVA | (0, 11, −31,5) | 60 (X) × 70 (Z) × 3 |
| ESP32-S3 UNO | (0, 34, −33) rotY +90° | 4 espaçadores de 20 mm nos furos reais da placa |
| Shield TFT 2.4" | (0, 38,6, −33) rotY +90° | PCB 11 mm acima do ESP; deslocado 1,26 mm para o USB |
| Janela da tampa | centro (0, −33,2) | 49,6 (X) × 61 (Z) |
| Botões NEXT / OK | x −28 e −1, z 12 | 27 mm entre centros |
| NFC PN532 V3 | (14,2; 47,4; 45) | saiu do canto: batia no poste |
| Base RP-SMA / antena | (−31, 34, −74 / −79) | saiu de x −36: a porca batia no poste |
| KY-022 receptor | eixo óptico (−20, 24) | placa em pé, sensor atrás de furo Ø7 |
| KY-005 emissor | eixo óptico (5, 24) | placa em pé, LED dentro do furo Ø5,2 |
| Adaptador USB | (−12,5; 33,7; 10,1) | 15 × 14 × 7 estimado |
| Portas do power bank | face em z = +63,5 | USB-A em x ±19,5 · micro-USB em x 0, y 6,2 |
| Rasgo de recarga | parede z = +74 | 11,5 × 7,8 mm, aberto até a borda do fundo |

### Altura da pilha ESP + shield

Header fêmea 8,5 + espaçador dos pinos 2,5 = **11 mm** entre o topo do ESP e o
PCB do shield. O DC jack tem 11 mm, ou seja, **encosta no verso do shield**:
pôr fita isolante em cima do jack. Por isso o ESP desceu de y 37 para 34.

### Mira dos dois módulos IR (refeita pelas fotos)

Nos dois módulos o header em L sai para trás e o componente olha para a frente,
no plano da placa. As duas placas ficam em pé, perpendiculares à parede.

- **KY-005**: o LED tem pernas dobráveis e passa da borda; a ponta fica no furo.
- **KY-022**: o sensor fica no **meio** da placa (soldado, 7 mm atrás da borda).
  Ele **não chega ao furo**: olha através dele. O furo foi para Ø7 para não
  estreitar demais o ângulo (~±20°). Para encostar no furo é preciso
  dessoldar e puxar as pernas do sensor.

### Recarga do power bank

O micro-USB fica em x 0, y 6,2; o rasgo da parede (11,5 × 7,8 mm) está centrado
nele e desce até o fundo, porque um filete de 0,9 mm embaixo quebraria. São
8,5 mm entre a face das portas e a parede, então a capa do plug
(~10,5 × 6,5 mm) entra pelo rasgo.

### Orçamento do eixo longo (144 mm internos)

| | mm |
| --- | --- |
| Janela / tela | 61 |
| Botões (flange Ø13,8) | 13,8 |
| NFC (45 de placa + 5,5 do header em L) | 50,5 |
| **Soma** | **125,3** |
| Folga total | 18,7 |

---

## 2. Fiação

### Pinagem real da placa (lida na serigrafia das fotos)

Barramentos, com o USB-C como referência:

| Borda | Header | Contatos | Rótulos na ordem física |
| --- | --- | --- | --- |
| digital, **longe** do USB | `DIGITAL` | 8 | D0…D7 |
| digital, **perto** do USB | `SPI` | 10 | SCL, SDA, RST, GND, D13…D8 |
| power, **perto** do USB | — | 8 | IO0, 5V, RST, 3V3, 5V, GND, GND, VIN |
| analógico, **longe** do USB | `ANALOG` | 6 | IO2, IO1, IO7, IO6, IO5, IO4 (= A0…A5) |

Fileiras internas de furos banhados (não existem no UNO padrão):

- lado digital: **IO42 (lado da antena) → IO35 (lado do USB)**, 8 furos
- lado power: **IO48 (lado da antena), IO47, IO15, IO16, IO45 (lado do USB)**, 5 furos

Posição medida na foto da placa, usando os 4 furos de fixação do UNO como
referência (erro estimado ±0,7 mm): a 18,45 mm do eixo da placa, IO35 em
x 0,75 e IO42 em x 18,5. A versão anterior tinha a ordem **invertida**.
Livres: IO42, IO41, IO40, IO39, IO38 (IO37/36/35 são a PSRAM; IO45 é strapping).

Mapa UNO → GPIO: D0=IO44, D1=IO43, D2=IO18, D3=IO17, D4=IO19, D5=IO20,
D6=IO3, D7=IO14, D8=IO21, D9=IO46, D10=IO10, D11=IO11, D12=IO13, D13=IO12,
SDA=IO8, SCL=IO9, A0=IO2, A1=IO1, A2=IO7, A3=IO6, A4=IO5, A5=IO4.

**Não usar:** IO0, IO3, IO45, IO46 (strapping) · IO35, IO36, IO37 (PSRAM octal
do N16R8) · IO19, IO20 (USB nativo) · IO43, IO44 (UART0 do CH340).

### O que o shield TFT ocupa

Praticamente tudo: D2–D9 no barramento de dados, A0–A3 em RD/WR/RS/CS,
**A4 em LCD_RESET**, D10–D13 no micro-SD. Sobram D0, D1 e A5.

Dois fatos que destravam o projeto:

1. Nesta placa **SDA e SCL são GPIOs próprios (IO8 e IO9)**, não há o curto
   com A4/A5 do UNO clássico. O problema histórico "shield mata o I2C" não se
   aplica aqui.
2. Pela foto do verso, o shield tem **8+8 pinos** do lado digital (cobre GND e
   AREF) e 6+6 do outro. **SDA e SCL continuam livres.** Como a solda é por
   baixo do ESP, cobrir o GND por cima não atrapalha.

### Ligações implementadas (13 fios + emenda + pigtail)

As pontas dos fios **não são mais números digitados**: vêm do mapa de pinos da
placa (`ESP_PINS`) e dos pinos de cada módulo (`userData.pins`). Mudou a peça, o
fio acompanha. Antes disso, mover os módulos IR deixou 5 fios soltos.

| Módulo | Fio | Destino | Comprimento |
| --- | --- | --- | --- |
| PN532 | SDA | IO8 (pino SDA) | 73 mm |
| | SCL | IO9 (pino SCL) | 75 mm |
| | VCC | 3V3 | 59 mm |
| | GND | GND (header power) | 64 mm |
| KY-022 | S | **IO39** | 33 mm |
| | + | 3V3 | 59 mm |
| | – | emenda | 16 mm |
| KY-005 | S | **IO38** | 30 mm |
| | – | GND (header power) | 32 mm |
| Botão NEXT | sinal / GND | **IO41** / emenda | 76 / 39 mm |
| Botão OK | sinal / GND | **IO40** / emenda | 75 / 60 mm |
| Emenda | rabo | GND (header digital) | 7 mm |
| Antena | pigtail Ø1,2 | U.FL do módulo ESP32 | 144 mm (peça de 150) |

Fio 26 AWG, Ø1,3 mm; comprimento medido na curva do modelo. Cortar com ~15 mm
de sobra. PN532, KY-022 e KY-005 usam conector Dupont fêmea (2,54 × 14 mm).

**Cabo do power bank.** 5 × 2 mm, sai pela **lateral** junto do canto das portas
(foto), do lado +X, com plug em ângulo reto de ~22 × 22 × 8 mm. O trajeto do
modelo usa 74 mm; o cabo real tem ~80 mm segundo o briefing. Os "123 mm e
4,2 × 1,4" que constavam aqui eram suposição, não medida.

### Detalhes elétricos dos módulos

- **PN532 V3**: header em L na ordem **GND, VCC, SDA, SCL**. Chaves DIP para
  I2C = **1 ON, 2 OFF**. Endereço **0x24**. Alimentar em 3,3 V. A serigrafia da
  frente é I2C, a do verso é HSU, nos mesmos pinos.
- **KY-022**: o pino do **meio é sempre VCC**; os dois externos trocam de
  posição entre clones — ligar pela serigrafia, não pela foto. Saída ativa em
  nível baixo.
- **KY-005**: **não tem VCC**, são 2 fios. Dos 3 pinos, o do meio é GND através
  do pad do resistor (fica em aberto se o resistor não vier soldado) e o `−` é
  GND direto. Resistor em série **obrigatório: 120 Ω em 3,3 V**. Medir
  continuidade entre `S` e o pino do meio antes de ligar.
- Portadora de 38 kHz do emissor precisa sair pelo periférico **RMT**. Evitar
  IO17 e IO18 para ele (drive de 10 mA em vez de 20).
- **Botões**: 2 terminais, 1NO momentâneo. `INPUT_PULLUP` interno basta.

---

## 3. O que as fotos mostraram

### Caixa PB-114

- Corpo cinza-escuro/preto fosco, **tampa marfim embutida** num rebaixo: o corpo
  forma uma moldura em volta dela. **No modelo a tampa está sobreposta — pendente.**
- 4 parafusos nos cantos da tampa.
- A face da tampa é a de 148 × 97; os 55 mm são a profundidade.

### ESP32-S3 UNO (placa roxa)

- Módulo marcado **"ESP32-S3-N16R8 Module / WIFI+BT"** — é clone, não um
  WROOM-1 da Espressif. Por isso tem antena impressa **e** U.FL ao mesmo tempo,
  combinação que não existe nos módulos oficiais.
- **U.FL fica sobre o próprio módulo**, na ponta da antena. Já corrigido no modelo.
- Serigrafia usa **IOxx**, não D0–D13.
- Rótulos de grupo impressos: `DIGITAL`, `SPI`, `ANALOG`, `USB`, `ESP32-S3 UNO`.
- Botão táctil 6×6 ao lado do USB-C. CH340 em SOP-16. Jack DC de barril, a peça
  mais alta da placa (11 mm acima do PCB).
- Confirmado: header de **10 do lado do USB** e de **8 do lado oposto** na borda
  digital — o modelo estava invertido e já foi corrigido.

### Power bank PN-952

- **12,6 × 6,8 × 0,9 cm** impresso na arte do fabricante (você passou 127 × 68 × 9;
  o fabricante arredonda para 126). **5000 mAh**, não 10000.
- **2 saídas USB-A + 1 entrada micro-USB**, agrupadas na mesma face, na ordem
  **USB-A | micro-USB | USB-A** — a entrada no meio, em x = 0 no mundo.
  No modelo as portas existiam mas ficavam **dentro** do corpo maciço e não
  apareciam. Agora são 3 recortes reais num painel de 7 mm; USB-A em ±19,5 mm (foto).
- **Cabo chato verde fixo** terminando em **plug USB-A macho**, guardado num
  rebaixo na lateral. Acompanha um adaptador verde **USB-A fêmea → micro-USB macho**
  (é o que você substitui pelo USB-A fêmea → USB-C macho).
- Textura de losangos em relevo no topo, 4 LEDs indicadores perto das portas.
- **Liga/desliga: confirmado sem botão físico** (Luan, 2026-12-27) — liga ao
  tocar/balançar ("Shake & Start"). O símbolo na lateral é só gravação. Pode
  fixar em qualquer posição, sem necessidade de acesso a botão.
- Cantos arredondados (~6,5 mm), trama xadrez, logo na ponta oposta às portas,
  4 LEDs em fila paralela à face das portas, recorte num dos cantos.
- **Indicação observada dos LEDs (Luan, 2026-12-30):** um único LED aceso indica pouca carga; um único LED piscando indica que está descarregando/carga crítica. Na recarga, os níveis atingidos ficam acesos e o próximo pisca: 1, depois 2, depois 3 acesos, até o quarto LED piscar.

**Decisão de alimentação (2026-12-27):** fica o power bank, **não** a célula 18650
("bateria azul") crua — a 18650 exigiria placa de carga/proteção (TP4056) + conversor
boost 3,7→5V e solda perto de lítio, sem voltímetro. O PN-952 já traz carga, proteção
e saída 5V prontas, e liga ao toque.
- **Carga do power bank:** só pela entrada **micro-USB** (não tem USB-C). Troca por
  USB-C só com adaptador externo USB-C fêmea→micro-USB macho (abrir o PB foi descartado).
- **Ligação na placa:** cortar o cabo verde (saída USB-A extra, não atrapalha carga nem
  as 2 USB-A) perto do plug e soldar 5V/GND direto na placa. Cabo tem **2 fios**:
  **vermelho = 5V**, o outro = **GND**. Cortar com o PB em repouso
  (apaga sozinho sem carga), um fio de cada vez / em alturas diferentes p/ não dar curto.
  Curto momentâneo na saída só desarma a proteção; perigo real é furar/esquentar a célula.
- **5V no pino + USB-C juntos? (verificado 2026-12-27 no esquemático oficial v1.1)**
  Na DevKitC-1 **genuína** há diodo Schottky D1/D7 (1N5819) entre VBUS e o net VCC_5V
  (= pino 5V), que **bloqueia backfeed** → power bank no 5V + USB-C no PC ao mesmo tempo
  é seguro. **MAS esta placa é CLONE N16R8**, e clones costumam omitir/alterar esse diodo.
  Sem voltímetro p/ medir, tratar como sem diodo: **usar uma fonte por vez** (gravar só
  pelo USB-C; uso normal só pelo power bank) **ou** pôr um **diodo Schottky 1N5819 em série
  no fio vermelho (5V)** do power bank. (Texto oficial da Espressif também lista as 3 formas
  de alimentar como "mutuamente exclusivas" — prática, não exigência elétrica na genuína.)
  Fonte: SCH_ESP32-S3-DevKitC-1_V1.1; user_guide_v1.1; esp32.com viewtopic p=135762.
  ⚠️ Confirmar antes de fechar a caixa que o PB **continua alimentando enquanto carrega**
  (nem todo faz passthrough) e que ele **liga sozinho** ao conectar a placa (toque/shake —
  dentro da caixa fechada não dá pra alcançá-lo).
- **Autonomia:** 5000 mAh. Estimativa 8–20 h (placa+tela ~150–250 mA; menos com WiFi/brilho
  alto). Medir de fato: carregar cheio, ligar a placa em uso normal, anotar quando apaga.

#### Medidor de autonomia (firmware v1.3.0, 2026-12-28)

Não há sensor de bateria (o ESP é alimentado pelos 5 V regulados; o B+ da célula não
chega a nenhum pino). Então medimos **tempo ligado por ciclo de carga**, não a tensão:

- **NVS** (não precisa de pendrive, custo ~zero): a cada 5 min grava `ult` (uptime atual) e
  `rec` (recorde de tempo ligado). `ciclos` conta os boots (cada morte do power bank = +1).
  Visível em **Ajustes → "recorde: NNhMM  Nx"**. Sobrevive ao reset — é o número limpo de
  autonomia ociosa.
- **CSV no pendrive** (opcional, só quando plugado): `/cyberdeck/bateria/log.csv`, uma linha
  a cada 5 min: `ciclo,uptime_s,heap_livre,bat_mv`. Mover pro PC e analisar. Agrupar por
  `ciclo`; o maior `uptime_s` de cada ciclo = quanto durou aquela carga.
  Obs.: o pendrive plugado consome ~30–50 mA, então o CSV mede "com pendrive" (pessimista);
  pro consumo ocioso real use o recorde da NVS (sem pendrive).
- **Estimativa de %** (depois da semana): com a média de duração por carga (T), dá pra exibir
  uma % **por tempo**: `% ≈ 100 · (1 − uptime/T)`. É grosseira (não é tensão real), mas é o
  melhor possível sem soldar o divisor do B+ no A5/IO4.
- O **modo descanso** (tela preta + 80 MHz após 60 s ocioso no INÍCIO) corta só ~20–40 mA; o
  backlight é fixo (sem pino de controle) e continua aceso — economia parcial.
- **Estado por WiFi (v1.4.0):** no modo OTA (AP `CyberDeck_OTA` no ar), o device serve
  `GET http://192.168.4.1/estado` em JSON (`v, up_s, rec_s, ciclos, pen, csv, bat_mv, tela,
  descanso, heap, psram`) — dá pra inspecionar o estado por `curl`/navegador sem o cabo USB-C.

**Pendência (rever ~2027-01-04):** medir a autonomia uma semana (anotar o recorde e puxar o
`log.csv`), analisar a duração por carga, e **completar o módulo de bateria** soldando o
divisor do B+ no A5 (hoje `bat_mv` é lixo porque o A5 está solto).

**Log da semana (preencher):**

| Data | ciclo | Duração da carga | Observação |
| --- | --- | --- | --- |
|  |  |  |  |

#### Monitor WiFi / acesso pela rede (firmware v1.5.0, 2026-12-28)

Pra uma IA/PC ver o estado e baixar o log **sem cabo e sem ficar trocando de rede**, o device
pode entrar na **rede WiFi do usuário** (modo estação, STA) e servir HTTP nela. Reaproveita o
servidor do OTA (`atualiza_wifi.h`); o OTA por AP (`CyberDeck_OTA`) continua existindo.

- **IMPORTANTE — 2,4 GHz:** o ESP32-S3 **só tem rádio 2,4 GHz**. A rede provisionada **tem que
  ser 2,4 GHz**; um SSID só-5 GHz (ex.: a rede "5GHz") **nunca conecta** e o Monitor dá "Nao
  conectou". Usar o SSID 2,4 GHz do roteador.
- **Provisionar (uma vez):** entrar em *Ajustes → Atualizar (OTA)*, conectar no AP
  `CyberDeck_OTA`, abrir **`http://192.168.4.1/wifi`** e preencher SSID + senha + uma **chave**
  (livre, p/ OTA e MCP). Salva na NVS (namespace `monitor`). A senha/chave ficam só no
  device, fora do git.
- **Usar:** *Ajustes → Monitor WiFi* conecta na rede e mostra o IP + `cyberdeck.local` na tela.
  **Só fica no ar enquanto essa tela está aberta**: ao voltar (botão voltar/`B_VOLTA`), desconecta o
  STA e derruba o servidor, pra soltar o rádio e poupar bateria. Logo, pra ler de fora, deixe o
  aparelho parado nessa tela. É sob demanda de propósito (não fica ligado sempre).
- **Endpoints** (na rede local, via `cyberdeck.local` ou o IP):
  - `GET /estado` → JSON `{v,up_s,rec_s,ciclos,pen,csv,bat_mv,tela,descanso,heap,psram}` (leitura).
  - `GET /log` → baixa o `/cyberdeck/bateria/log.csv` do pendrive (leitura).
  - `POST /update?key=<chave>` → grava firmware pela rede (exige a chave do provisionamento).

#### Como usar (resumo de 3 linhas)

1. **Gravar sem cabo:** Ajustes → Atualizar (OTA) → conecta no WiFi `CyberDeck_OTA` → manda o `.bin` em `192.168.4.1` (ou `curl -F f=@firmware.bin "http://192.168.4.1/update?md5=<md5>"`).
2. **Navegar:** toque nos botões, ou os físicos **NEXT** (anda) e **OK** (confirma); após 60 s ocioso no início a tela descansa (toque/botão acorda).
3. **Monitorar pela rede (2,4 GHz):** provisione em `CyberDeck_OTA` → `/wifi`; depois Ajustes → Monitor WiFi e leia `http://cyberdeck.local/estado` e `/log`.

### Montagem física (2026-12-28, durante a montagem real)

- **Power bank sem carcaça:** removida a carcaça plástica do PN-952 p/ a caixa fechar
  (ganho ~4 mm). Célula de lítio solta no fundo, **horizontal**, presa com dupla face;
  fios da bateria estendidos/ressoldados com jumper (**vermelho→B+, marrom→B−**). Não
  furar/prensar a célula; nenhuma solda encostando nela.
- **Ligação 5V confirmada na prática:** **roxo→OUT+ (5V)**, **preto→OUT− (GND)** do PB,
  direto no header power da placa (5V e GND — nunca 3V3/VIN). Um dos pinos 5V já ocupado
  pelo vermelho do pendrive; o roxo divide o mesmo pino/rail. (Houve inversão de
  polaridade na 1ª tentativa — OUT− no 5V — corrigida antes de energizar.)
- **Gravar vs. power bank (clone, tratar como sem diodo):** decidido pôr um **conector
  destacável (pino macho/fêmea) no meio do fio roxo (5V)**, perto da tampa, p/ soltar o PB
  na hora de gravar pelo USB-C. Melhor futuro: **mini chave no fio roxo** (gangorra KCD11
  ou deslizante SS12D00) acessível por fora — serve tb. p/ **desligar tudo** (o PB liga
  sozinho ao sentir consumo e, com ESP+tela, fica ligado direto até a bateria acabar; RST
  do ESP não corta energia). Alternativa adiada: OTA por WiFi (grava 1ª vez pelo USB-C um
  firmware que já aceite WiFi, depois nunca mais precisa do cabo). Usuário não quis mexer
  no firmware agora.
- **Botões:** o furo de 12 mm da tampa teve que ser **alargado** (rosca Ø11,7 não passava);
  botão entra **pela frente**, porca por trás. Furo que ficou grande demais → arruela
  improvisada (plástico/cartão furado) por fora. Fiação a soldar de novo (tiveram que sair
  p/ passar pelo furo): **OK = laranja + marrom**, **NEXT = azul + emenda do marrom**;
  pontas no ESP **laranja→IO40, azul→IO41, marrom→GND**.
- **Recarga:** pelo **rasgo lateral** (11,5 × 7,8 mm) alinhado ao **micro-USB** do PB.
  ⚠️ Nunca carregar por aí com o USB-C no PC ao mesmo tempo (backfeed).
- **Fechamento:** só **2 parafusos** disponíveis (pequenos) → usar em **cantos opostos
  (diagonal)**; outros 2 cantos com dupla face/elástico até arranjar mais.
- **Antena:** conector de painel RP-SMA no furo, porca por dentro, U.FL no módulo;
  base colável com cola de contato só na base (longe da rosca e do U.FL).
- **Ordem p/ fechar:** soldar botões → encaixar no ESP → ressoldar PB (roxo 5V/preto GND)
  → antena → bateria isolada/colada → conferir verde do NFC → **testar com a tampa aberta**
  (acende sem esquentar?) → fechar.

### Antena e pigtail

- Kit: antena preta dobrável, pigtail U.FL → conector de painel, **porca, arruela
  lisa e arruela de pressão dentada**.
- O conector de painel é **RP-SMA fêmea** (rosca por fora, pino no centro) — é o
  que casa com antena WiFi dobrável genérica. SMA puro não encaixa.
- Montagem: flange e O-ring **do lado de fora**, painel, arruela de pressão e
  porca **por dentro**.

---

## 4. Pendências

| # | Item | O que falta |
| --- | --- | --- |
| 1 | ~~Liga/desliga do power bank~~ | **Resolvido (2026-12-27):** sem botão físico, liga ao tocar/balançar. Fixar em qualquer posição |
| 2 | Adaptador USB-A F → USB-C M | 15 × 10 × 6 não fecha: o plug USB-A já tem 12 mm de largura. Modelado 15 × 14 × 7 até medir |
| 3 | Cabo verde | comprimento livre real e tamanho do plug |
| 4 | Interior da PB-114 | posição e diâmetro dos postes; o modelo usa Ø7,2 em (±40,5; ±66), estimado |

Resolvido: o Ø13,8 do botão é o **anel** que assenta na tampa (atuador Ø9, rosca
Ø11,7 × 11,4, furo 12 mm, 140 mm com os rabichos). A porca vai por baixo.

### Riscos do projeto, não do modelo

1. **O adaptador USB-A fêmea → USB-C macho pode não alimentar a placa.** Um plug
   USB-C precisa de 5,1 kΩ de CC1 e CC2 para GND; adaptadores baratos omitem.
   Medir ~5,1 kΩ de cada CC ao GND. Alternativas, em ordem: cabo USB-A → USB-C
   pronto, ou 5 V e GND direto nos pinos 5V/VIN e GND.
2. **Antena interna é a configuração oficial desta etapa.** Duas antenas externas foram
   testadas no U.FL, mas o RSSI da mesma rede ficou igual (médias de aproximadamente
   −60 dBm com e sem antena). O seletor R6 não foi identificado com segurança no clone e
   não houve alteração de solda. **2026-12-26: o usuário decidiu que a antena externa É requisito.**
   **Seletor identificado por foto (sem multímetro):** resistor preto no quadrado branco inclinado, à direita
   do U.FL. Três pads em "V": o comum (rádio) é o canto junto da blindagem; embaixo à esquerda, com a peça,
   vai à antena impressa (trilha visível); em cima à esquerda, vazio com bolinha de solda, fica ao lado do
   U.FL. Mudança: tirar a peça e unir comum + pad de cima (peça girada 90° ou ponte de solda). A ligação
   sob a blindagem não é visível, então confirmar com `teste_antena.cpp` antes e depois. **Ainda não feito.**
3. **O KY-005 pode vir sem o resistor.** Medir antes de ligar.

## Firmware e testes na placa real (2026-12-23)

Pasta `firmware/` (PlatformIO, Arduino). O teste compilado é escolhido em `build_src_filter`, no `platformio.ini`.

- **Placa:** ESP32-S3 rev 0.2, 240 MHz, flash 16 MB, PSRAM 8 MB (metade testada, OK). Wi-Fi achou 27 redes.
- **Tela:** ILI9341 (ID 9341), pinos confirmados lendo os pixels de volta: D0–D7 = IO21, 46, 18, 17, 19, 20, 3, 14; RD=2, WR=1, RS=7, CS=6, RST=5. Tela cheia em 87 ms. `USB_SERIAL_JTAG.conf0.usb_pad_enable = 0` libera IO19/20.
- **Gravação:** a tela segura o IO46 e impede o modo de gravação normal. `./gravar.sh` envia pela serial para o firmware que já está rodando (exige `ouveAtualizacao()` no loop, de `atualiza_serial.h`), com a tela encaixada. `./gravar.sh --sem-tela` é o plano B: tirar a tela e gravar pela ROM. Forçar o modo de gravação por software trava a ROM: não usar.
- **Toque:** resistivo. Folha D7–WR inteira. Da outra folha só a ponta D6 responde; a ponta que deveria ir ao RS não aparece em nenhum pino (provável solda ou trilha aberta na tela). Contorno em `toque.h`: a largura é estimada pela resistência, com coeficientes de `ajusta_toque.py` + `dados_toque.txt` (17 pontos). Teste 7: 9 de 9 quadros de 80 px; pior erro 33 px na largura e 9 px no comprimento. Usar botões de 80 px ou mais de largura e aperto firme (~0,3 s). Trocar a tela exige refazer o teste 8.
- **Fita isolante** sobre o conector de energia redondo, embaixo da tela.
- **microSD:** comando serial `SD` na v0.3, sem escrita/formatação. O cartão respondeu por SPI como SDHC (tipo 3), mas com 0 setores e falha ao montar FAT. Pinos confirmados: CS=IO10, MOSI=IO11, MISO=IO13, SCK=IO12. Revisar o assentamento e testar o cartão no computador antes de prosseguir.
- **NFC (2026-12-25):** PN532 responde em 0x24 com a tela montada; 4 fios soldados por baixo do ESP (3V3, GND, IO8, IO9), porque o jumper não cabe sob a tela. A falha inicial era curto entre SDA e SCL no lado do módulo/fios. Comando serial `NFC` diagnostica (níveis, curto, I2C e HSU nas duas ordens). Leitura na 0.8.0: `cuidaNfc()` alterna busca ISO 14443-A e B sem travar o loop e mostra UID, tipo, ATQA/SAK e se o número é fixo; quadros e tipos em `nfc_parse.h`, testados com `pio test -e native -f test_nfc_parse`. Lidos na placa: 2 cartões MIFARE Classic 1K. A prévia (`previa/desenho.js`) ainda não tem essa tela. Não lê o conteúdo do cartão, nem 125 kHz.
- **Recuperação de chave MIFARE — integrada na 0.9.0 em 2026-12-25:** motor `crapto1.{c,h}`, `crypto1.c`, `darkside_recover.c` (GPLv2) incluído no build e ligado ao fim do dicionário em `L_AUTH_R`.
  - **Host:** 23/23 testes nativos (`pio test -e native`). `test_nfc_darkside` cobre CRC_A, raw com paridade, cache com 80 candidatos, ida e volta do LFSR, cancelamento e o vetor público do Proxmark3 (`uid=e9cadd9c`, `nt=a8bf4a12`, chave `fc00018778f7` presente na lista de candidatos). Candidatos precisam autenticar no cartão; só então entram na loja reutilizável.
  - **PN532:** máquina de estados coleta `Nt`, NACK de 4 bits e paridades com `InCommunicateThru`; lê `CIU_Control` (0x633C), restaura CRC após cada sonda e também na entrada de scan/clone se houver cancelamento no meio do raw. Cálculo roda em tarefa no núcleo 0, cede CPU, aceita cancelamento e limita sondas, mudanças de nonce e tempo. Candidatos ficam em buffer fixo de 24; chaves confirmadas, em loja fixa de 64 com cache de 16.
  - **Correção relacionada:** blocos de leitura/clone passaram a `uint16_t`; o contador de 8 bits nunca terminaria um MIFARE Classic 4K (256 blocos).
  - **Build/placa:** `pio run` e `./gravar.sh` aprovados; boot 0.9.0, PN532 presente, framebuffer interno, heap livre 105 356 B. RAM estática 80 144 B; o binário gravado tem 1 548 608 B. Dois cartões ISO 14443-4 (SAK 0x20 e 0x28, UID de 7 e 4 bytes) foram detectados e guardados só com UID/tipo, como previsto.
  - **Hardware:** darkside em PN532 clone por I2C é lento e incerto mesmo quando implementado. A prova com MIFARE Classic de chave não padrão continua necessária para declarar a recuperação validada de ponta a ponta.

### Auditoria geral e scans — 0.9.1 gravada (2026-12-25)

- **25/25 testes nativos, `pio run`, ROM e OTA passam.** RAM estática 67 872 B (−12 KB da 0.9.0); flash 1 533 724 B; binário 1 549 312 B. Review, Pentest e QA independentes aprovaram os aceites cobertos.
- **Bugs corrigidos:** paridade darkside voltou a variar 5 bits (a redução para 4 impediria a fase 1); trailer de clone não grava mais a outra chave como zero e o Gen1a deriva a chave pelo setor de cada bloco; a chave da origem tem prioridade no destino; ATQA segue low/high do PN532 e DESFire tem teste; POST grande de login reexibe o formulário; pacotes de scan BLE encerrado são descartados; reentrada BLE pelo cabo é tratada; nome BLE completo prevalece sobre o curto; portal/deauth/BLE continuam durante toque segurado; senha não vai mais ao log serial.
- **Scans na placa:** Wi-Fi caiu do baseline de 3 806 ms para 1 969/1 892 ms, com 17 redes nas duas passagens. BLE caiu de 9 815 ms para 4 808 ms, com 9 dispositivos. Sequência Wi-Fi → BLE → Wi-Fi terminou sem reboot. NFC usa I2C 400 kHz e polling de 10 ms; após ressolda, o diagnóstico achou o PN532 em 0x24 e não indicou curto.
- **Memória:** framebuffer e sombra ficam em PSRAM para Wi-Fi e BLE funcionarem em sequência. Heap livre no boot 273 132 B. Medição: tela inteira 39 538 µs, montar quadro 11 956 µs, animação média 6 852 µs e pior 12 407 µs. Custo principal fica na animação; a tela cheia permanece na faixa histórica.
- **OTA:** o buffer de 4 KB usa PSRAM sob demanda. Ao mudar de array para ponteiro, `sizeof(buf)` virou 4 e corrompeu a contagem; a capacidade agora é explícita. `./gravar.sh --sem-tela` instalou a correção e `./gravar.sh` posterior terminou em `GRAVADO`.
- **Pendente de hardware-alvo:** leitura/clone/cancelamento/darkside com MIFARE Classic, inclusive o cartão de chave não padrão. Portal com POST grande e clone físico foram validados por código/testes, mas não por cliente/cartão nesta rodada.
- **Falta testar:** LED colorido da placa e botões. Receptor infravermelho implementado;
  falta acionar um controle remoto. Emissor KY-005 ainda não implementado.

### Interface (decisão de 2026-12-23)
- O usuário quer visual **hacker com personagem** e quer **aprovar a prévia no computador antes de gravar** na placa.
- Prévia: `previa/previa.html` (gerada por `previa/gera.py`; desenho em `previa/desenho.js`). Escolhas do usuário: caveira ROOT com olhos vermelhos, sem interface toda vermelha, sem título no topo. Em aberto: combinação de cores (padrão: uma cor por função).
- **Na placa: versão 0.3** (`firmware/src/sistema.cpp`), com o visual aprovado: caveira ROOT, uma cor por função e chuva de código. Wi-Fi abre módulos antes do scan; Evil AP de laboratório funcional; atualização no cabeçalho e filtro Todas/Abertas. Mudou o desenho na prévia → rodar `firmware/gera_graficos.py` (caveira, ícones, letras) e portar o layout.
- Medido em 2026-12-23: tela inteira 37–39 ms (era 88), troca de tela 27–41 ms, botão 7–9 ms, animação da caveira com chuva 6 ms por quadro, radar 13–15 ms por quadro. `envia()` só manda os pontos que mudaram. Leitura de volta: 3669 pontos conferidos, 0 errados.
- **Validação da v0.3:** boot e gravação OTA confirmados; AP iniciado/parado; telefone associado ao `CyberDeck_Lab` (sem internet, como projetado); nova atualização encontrou 19 redes; filtro de abertas e navegação aprovados; 3669 pontos, 0 errados; tela inteira 36,95 ms e quadro parcial 5,07 ms. A contagem de clientes na tela não chegou a ser registrada antes de o telefone sair da rede.
- Falta: conectar em uma rede Wi-Fi (precisa de um jeito de digitar a senha). `firmware/fotos.py` copia a tela da placa pelo cabo.

### Teste de antena (2026-12-23)
`firmware/src/teste_antena.cpp`: fixa a rede mais forte pelo BSSID e mostra o dBm
dela grande na tela, para comparar sinal com e sem a antena rosqueada. Primeira
leitura do dono: rede "SKO", canal 9, ~-50 dBm. Comparado com/sem antena:
-48 vs -47 dBm -> sem diferença. **O RF está na antena de PCB; o seletor de 0 Ω
do módulo precisa ser movido para o U.FL.** Enquanto não mover, a antena externa não entra no circuito. Depois de usar, regravar o sistema
com `build_src_filter = -<*> +<sistema.cpp>`.

---

## Lotes A-E — polimento de interface e economia (2026-12-24)

Cinco lotes de mudanças partindo da v0.3. Firmware gravado via `./gravar.sh`
(OTA pelo cabo, sem modo de gravação). Medido na placa com os comandos serial
`MEDE`, `TROCA`, `APERTA n`, `RADAR`. Guia para o Claude: filosofia de design do
Emil Kowalski (motion, feedback, hierarquia).

### Memória (baseline v0.3 vs 2026-12-24)

| Item | Baseline | Agora | Variação |
| --- | --- | --- | --- |
| `firmware.bin` (flash do app) | 1 175 828 B | **1 145 320 B** | −30 508 B (−2,6%) |
| RAM em build (BSS+DATA) | 59 516 B | 59 516 B | igual |
| Flash livre no .app (6,5 MB) | 82,1% | **82,5%** | +30 KB livres |
| `portal_gerado.h` | 12 051 B | 8 195 B | −32% |
| `MAPAS` (bitmap das fontes, binário) | ~75 KB | **35 305 B** | −53% |
| Glifos por fonte | 192 (ASCII + Latin-1 inteiro) | 105 (subset usado) | — |
| Heap livre no boot | (não medido) | **148 932 B** (~145 KB) | — |
| Framebuffer `fb` | SRAM interna (rápida) | SRAM interna | igual |

`VERSAO` no `sistema.cpp:19` continua `"0.6.4"` apesar das mudanças — bump para
`0.7.0` seria coerente antes da próxima gravação se quiser separar no boot log.

Pra comparar depois: `./gravar.sh` imprime bytes do `firmware.bin`; `pio run`
reporta RAM/Flash %; `ler_serial.py` captura o boot que mostra heap livre e se
o framebuffer caiu na SRAM interna (rápida) ou foi para PSRAM (mais lenta).

### Desempenho na placa (comando `MEDE` / `TROCA` / `APERTA`)

| Medida | Baseline (v0.3) | 2026-12-24 | Variação |
| --- | --- | --- | --- |
| Tela inteira (envia DMA) | 38 936 µs | 38 971 µs | ±0 |
| Montar quadro (desenha) | 10 339 µs | 10 450 µs | +1% |
| Animação média/quadro (`redesenha(TOPO)` × 40) | 5 775 µs | 6 090 µs | +5,5% |
| Animação pior | 8 250 µs | 9 021 µs | +9,3% |
| Pontos por quadro | 392 | 602 | +53% |
| Troca INÍCIO | 41 849 µs | 42 880 µs | +2,5% |
| Troca NFC | 40 622 µs | 41 526 µs | +2,2% |
| Troca IR | 26 609 µs | 27 936 µs | +5,0% |
| Troca AJUSTES | 35 452 µs | 36 826 µs | +3,9% |
| APERTA volta (destaca parcial) | 6 173 µs | 6 161 µs | ±0 |
| APERTA Scanner | 13 999 µs | 13 981 µs | ±0 |

**Regressões (2-5% nas trocas, +53% em pontos/quadro):** vêm da trilha espacial
de profundidade (strip 2-6 px na borda esquerda, redesenhada em cada `desenha()`)
e da chamada extra de `profundidade()` no fim do switch. Trade intencional por
indicação visual de "onde estou".

**Ganhos NÃO medidos (analíticos):**
- Chuva de código: 15 FPS → 10 FPS no `anima()`. ~−30 ms/s de CPU na tela INÍCIO.
- Ondas do radar: 3 círculos → 2. ~−33% CPU durante scan (não reproduzido via
  serial: scan termina antes do `MEDE` rodar).
- Latência do toque (press-first, `sistema.cpp:373`): ~20-25 ms → ~1-3 ms entre
  o dedo encostar e o botão pintar apertado. Só perceptível tocando a tela;
  `APERTA` mede `destaca()` puro, por isso não aparece acima.

**Trade intencional que piora latência:** `delay(80)` segurando o apertado antes
de `executa()` nos botões que navegam (assimetria enter/exit, Emil). Cliques de
navegação ficam 80 ms "mais lentos" em troca de sensação de commit deliberado.

### O que mudou — por lote

**A. Portais cativos + subset de glifos**
- Portais: 7 HTMLs duplicados em PROGMEM → 1 modelo `PORTAL_HTML_MODELO` +
  struct `PortalTema[7]` com dados por tema. Handler faz chunked substitution em
  runtime via buffer de 256 B em stack (`enviaPortal`, `sistema.cpp:236`).
- Detecção automática do fabricante alvo: OUI do BSSID primeiro (determinístico
  pelo fabricante físico), padrão SSID como fallback, "Padrão" se nenhum bater.
  Resolve SSID renomeado e rebrand de operadora (Vivo em cima de Huawei, Claro
  em cima de ZTE). Tabela em `portal_gerado.h` gerada por `gera_portal.py` a
  partir de `previa/portal_temas.json`.
- Layouts por fabricante: headband (TP-Link, Intelbras, ZTE, D-Link), logo
  centralizado flat (Huawei, Tenda), card simples (Padrão). Mobile-first: input
  16px (iOS não zooma), `button:active scale(.97)`,
  `-webkit-tap-highlight-color:transparent`, `env(safe-area-inset-top)` pro
  notch, `autocomplete/autocapitalize/spellcheck` no password, `aria-busy` no
  submit. SSID da rede alvo no cabeçalho do card. `escapaHtml` no SSID.
- Fontes: `firmware/gera_graficos.py` escaneia os `.cpp/.h/.json` e gera MAPAS
  só com os bitmaps dos chars realmente usados. Ordem posicional preservada em
  `ui.h:glifo()` — glifos não-usados ficam com `w=h=0`, zero mudança em C++.

**B. Popup legível + press-first + dead code + WCAG**
- `shell/head.html:124-125,133`: `#pop .n/.d/.x:hover` ileg­íveis (texto branco
  sobre painel branco) → `#111827` / `var(--fg-dim)`.
- `sistema.cpp:373`: condição de amostragem do toque de `n >= 6 && n % 4 == 2`
  para `n == 1 || (...)`. Press-first.
- `sistema.cpp`: enum `B_LIMPA_AP`, `case` do switch e `limpaEventosAp()`
  removidos. −40 B flash. O sistema de eventos do AP continua.
- `ui.h:13`: `APAGADO = cor(0x4A505C)` → `cor(0x687082)`. Contraste sobre
  `PAINEL (#14171D)` subiu de 2,34:1 (reprova WCAG) para 3,82:1 (passa AA Large
  Text). Afeta texto disabled nos botões filtro/mais, "sem a peça" nos cards
  NFC/IR e ícones desabilitados.

**C. Trilha espacial + assimetria + humor NFC**
- `sistema.cpp:168`: função `profundidade()` com mapa `atual → (nível, cor)`.
  Strip na borda esquerda abaixo do cabeçalho, 2 px por nível de profundidade,
  cor da função. INÍCIO 0 · módulos/NFC/IR/AJUSTES 1 · WI-FI/EVIL_AP/TOQUE 2 ·
  WI-FI_DETALHE/TEMA_AP 3. Replicado em `previa/desenho.js` pra bater pixel-a-pixel.
- `sistema.cpp:380`: `delay(80)` segurando o apertado antes de `executa()` em
  botões que navegam (lista explícita por id). Assimetria enter/exit.
- `previa/desenho.js`: `nfcSim` alterna com "procurar de novo"; firmware já fazia
  `nfcOk ? FELIZ : FALTA` em `:178`.

**D. Viewer 3D**
- Shadow map 2048² → 1024² (`shell/tail.html:61`). −75% VRAM, visual idêntico.
- `focus-visible` em `button.v` e `#pop .x` (`shell/head.html:101,133`).
- `prefers-reduced-motion`: antes `*{transition-duration:60ms !important}`
  (tapa-buraco), agora zera movimento e preserva fades de opacity em `#hint`,
  `#pop`, `#loading` (`shell/head.html:140`).
- Render sob demanda (`shell/tail.html:470`): `renderer.render()` só quando
  `controls.change`, tween ativo, elemento selecionado, input/change/click na
  UI, ou resize. GPU vai pra idle quando parado. rAF continua.

**E. Performance**
- `sistema.cpp:458`: chuva 15 FPS → 10 FPS (trocar `d >= 66` por `d >= 100`).
- `sistema.cpp:92`: ondas 3 círculos → 2 (trocar `q < 3` por `q < 2`, ajustar
  deslocamento pra `q * 51`).

### Scripts e comandos

- Medir na placa: `python3 /tmp/claude-1000/s/639228762825/scratchpad/mede.py`
  (ou refazer em `firmware/mede.py` se permanente). Usa `MEDE`, `TROCA`,
  `BOTAO 0`, `APERTA 100`, `APERTA 105`.
- Gravar: `cd firmware && ./gravar.sh` (OTA) ou `--sem-tela` (ROM).
- Ler boot: `python3 firmware/ler_serial.py` (reinicia a placa via RTS e lê até
  `=== FIM ===`).

### Arquivos tocados

Firmware: `firmware/src/sistema.cpp`, `ui.h`; `firmware/src/graficos.h` e
`firmware/src/portal_gerado.h` (gerados); `firmware/gera_graficos.py`.

Prévia e portais: `previa/portal_modelo.html`, `previa/portal_temas.json`,
`previa/gera_portal.py`, `previa/desenho.js`; `previa/portal_*.html` (gerados).

Viewer 3D: `shell/head.html`, `shell/tail.html`; `index.html` (gerado por
`./build.sh`).

---

## Redesign visual com olho — Modelo A (2026-12-24, iteração 2)

Segunda rodada de design feita no mesmo dia. **Personagem trocado** (caveira ROOT → olho animado estilo cyberpunk) e **todo o visual repintado em Modelo A** — "Bone pura", inspirado em Carrion + Emil Kowalski minimalism. Zero cores vívidas por função; só a paleta do olho (osso + sangue + cinzas + preto). Firmware gravado e validado.

### Memória (baseline Lotes A-E vs 2026-12-24 iter 2)

| Item | Baseline iter 1 | Agora iter 2 | Variação |
| --- | --- | --- | --- |
| `firmware.bin` | 1 145 320 B | **1 202 424 B** | +57 104 B (+5,0%) |
| RAM em build | 59 516 B | 59 548 B | +32 B (paletas do olho) |
| Flash livre no .app (6,5 MB) | 82,5% | **81,7%** | 0,8 pp a menos |
| Heap livre no boot | 148 932 B | ~148 KB (não remedido) | — |

O ganho de −30 KB da iter 1 foi diluído pelos **+57 KB do bitmap do olho** (8 frames × 120×60 px × 1 byte, descompactados). Resultado líquido vs placa pré-tudo: +26 KB de flash, trocado por visual muito mais sofisticado.

### Personagem: olho animado (substitui caveira ROOT)

- **Origem:** sprite gerado por IA de imagem com prompts em `previa/prompt_personagem*.md` (v1, v2, v3). V3 é o usado — pedido de sprite sheet com 5 poses mais piscar. Resultado final em `eye_preview.gif` fornecido pelo dono (8 frames 128×64 + timing ciclo idle).
- **Formato na placa:** `firmware/src/olho_sprites.h` (gerado). Array `OLHO_FRAMES[8][60][120]` de bytes, cada byte = índice de paleta (0..4). 57 600 B de bitmap puro, zero compressão.
- **Paleta (5 cores):** 0 preto (skip), 1 `#2B303A` cinza, 2 `#A39D8C` osso escuro, 3 `#E9E4D6` osso, 4 `#FF3347` sangue.
- **Ciclo idle:** centro 1400 ms → esq 700 ms → centro 500 ms → dir 700 ms → centro 700 ms → pisca (70 + 120 + 70 ms). Total ~4260 ms por loop. Timing + função `olhoFrame(ms)` no header gerado.
- **Função em C++:** `olho(x, y, k, Humor h, ms, div=1, op100=100)` em `sistema.cpp`. Humores:
  - NORMAL: cicla os 8 frames (só INÍCIO usa)
  - BUSCA: frame 0 + ghost dot vermelho orbitando o centro (WI-FI scan)
  - FELIZ: arco vermelho grosso (NFC conectado — derivado programaticamente até chegar frame nativo)
  - FALTA: frame 0 em paleta dessaturada + pálpebra cinza (NFC/IR sem peça)
- **Opacidade:** `op100<100` usa paleta pré-calculada `OLHO_PAL_OP70` (mistura 70% com fundo preto). Usado no scan Wi-Fi pra deixar as ondas do radar em primeiro plano.
- **Divisor:** `div=2` amostra o sprite em 60×30 (metade), pra caber ao lado do texto no NFC.

### Modelo A — "Bone pura"

Estética escolhida depois de 3 iterações de sandbox (`previa/design_botoes.html`, `design_botoes_v2.html`, `design_botoes_v3.html`). Decisão: zero cor função por botão, só osso + sangue + cinzas (mesma paleta do olho). Função é lida pelo ícone + nome. Vermelho reservado pra status "vivo" / indicador de alvo / trilha de profundidade / olho.

**Aplicado em:**

| Elemento | Antes | Agora |
| --- | --- | --- |
| Cards INÍCIO: borda | cor função (ciano/roxo/laranja/verde) | `BORDA` (cinza sutil) |
| Cards INÍCIO: ícone | cor função | `TEXTO` (osso branco) |
| Cards INÍCIO: status dot (pronto) | `OK` verde | `cor(0xFF3347)` sangue |
| Cards INÍCIO: tamanho | 110×100 em 2 linhas de 104 | 110×80 em 2 linhas de 84 (abrem espaço pro olho grande) |
| Botões `acao()`: borda | cor função | `MUDO` (osso escuro) |
| Botões `acao()`: press | cor função + texto `FUNDO` | `TEXTO` + texto `FUNDO` (inversão limpa) |
| `cabeca()`: accent 72px | cor função | `MUDO` |
| Lista redes: "aberta" | `OK` verde | `OLHO` sangue (alerta pentest) |
| Lista redes: barras sinal | `C_WIFI` ciano | `TEXTO` osso |
| Ícone ATUALIZA no cabeça Wi-Fi | `C_WIFI` | `TEXTO` |
| Ícone DEAUTH no cabeça Evil AP | `C_WIFI` quando inativo | `TEXTO` quando inativo (mantém `OLHO` quando ativo — ataque em curso) |
| Pontos de "iniciando" no Evil AP | `C_WIFI` | `TEXTO` |
| Ondas do radar (scan Wi-Fi) | `C_WIFI` | `TEXTO` |
| Trilha espacial de profundidade | cor função por tela | `OLHO` sempre (coerência com o olho) |

### Tela INÍCIO — layout novo

- Chuva de código removida (`chuva()` deletada do `sistema.cpp`; `caveira()` deletada do `ui.h`, dead code eliminado).
- Olho grande (k=2 → 240×120 pixels, ocupa 37% da altura) centralizado no topo em `(0, 10)`.
- 4 cards 110×80 em grid 2×2 começando em y=150 (step 84). Cabem em 310 px totais na tela 320.

### Scripts e assets gerados nesta iteração

- `firmware/src/olho_sprites.h` — gerado via script Python no scratchpad a partir do `eye_preview.gif` (8 frames extraídos + resize pra 120×60 com `PIL.Image.NEAREST`).
- `previa/prompt_personagem.md`, `prompt_personagem_v2.md`, `prompt_personagem_v3.md` — prompts usados pra IA gerar o olho e a sprite sheet. v3 é o atual.
- `previa/prompt_botoes.md` — prompt pra gerar sprite sheet de botões (não foi usado; Modelo A acabou implementado via código direto).
- `previa/design_personagem.html` — sandbox com 3 personagens alternativos propostos (robô, olhão, gato pixel). Deprecado, mas fica documentado.
- `previa/design_botoes.html`, `design_botoes_v2.html`, `design_botoes_v3.html` — 3 sandboxes iterativos com modelos de botão. v3 foi a escolhida (Modelo A).
- `previa/design_novo.html`, `design_telas.html` (não entregue) — propostas de direções estéticas das telas. Deprecadas.

### Arquivos tocados nesta iteração

Firmware:
- `firmware/src/sistema.cpp` — 12 edits. Função `olho()` nova, `acao()` reescrita (Modelo A), `cabeca()` accent neutro, `cartao()` novo tamanho, `desenhaCartao()` Modelo A + posições internas pra h=80, `desenhaWifi()` em 3 pontos (ícone atualiza, aberta, barras sinal, ondas), `desenhaEvilAp()` em 2 pontos (deauth, iniciando), `profundidade()` cor fixa `OLHO`, case INICIO (chuva removida, caveira→olho), 5 substituições `caveira()`→`olho()`.
- `firmware/src/ui.h` — função `caveira()` removida, `enum Humor` preservado.
- `firmware/src/olho_sprites.h` — novo arquivo gerado.

Prévia:
- `previa/desenho.js` — todas as mudanças Modelo A espelhadas antes de portar pro firmware. `OLHO_FRAMES` embutido no JS (string template), `olho()` em JS, `olhoFrame(ms)` em JS.
- `previa/previa.html` — regerado via `python3 previa/gera.py`.

### Como refazer / iterar

- Trocar o olho por outro: o GIF original está em `/home/skinny/.config/Claude/scratch-workspaces/.../mascote/eye_preview.gif`. Gere novo PNG → extraia 8 frames → salve em novo `olho_sprites.h` seguindo o mesmo formato (120×60 × 8, valores 0-4).
- Trocar paleta do olho: editar `OLHO_PAL` em `sistema.cpp` (5 cores) e as constantes de mapeamento no gerador Python.
- Validar na placa: `cd firmware && ./gravar.sh` (OTA via serial), depois `python3 fotos.py /tmp/fotos "BOTAO 0=teste.png"` pra capturar screenshots reais.

### Documentação visual

Fotos reais da placa estão em `/tmp/claude-1000/s/711947451350/scratchpad/fotos/` (gerado nesta sessão): `01_inicio.png`, `02_modulos.png`, `03_wifi.png` (busca), `04_nfc.png`, `05_ir.png`, `06_ajustes.png`, `07_wifi_lista.png`, `08_detalhe.png`. Capturadas via `firmware/fotos.py`. Se o scratchpad for limpo, regerar com os comandos acima.

## Bluetooth LE e módulo de Redes (2026-12-24, v0.7.0)

- Tela inicial: cartão WI-FI virou **REDES**. Abre **Módulos de Rede**: Scanner Wi-Fi,
  Evil Twin, Credenciais e **Bluetooth** (novo).
- Placa é ESP32-S3: tem **BLE 5.0 (NimBLE)**, sem Bluetooth Classic (sem SPP/A2DP/HID clássico).
- **Scanner BLE** (tela Bluetooth): radar igual ao de Wi-Fi; lista com nome (ou
  "sem nome"+MAC), conectável/beacon, dBm e barras de sinal; 5 por página. Detalhe do
  dispositivo: nome, endereço, tipo (público/aleatório), sinal, anúncio e fabricante
  (company id em hex).
- Otimizações (pedido do projeto: leve na CPU/RAM sem perder função):
  - Pilha BLE sobe só na 1ª vez que entra na tela (`BLE.begin` ~1 s), depois fica
    residente; scan para ao sair da tela.
  - Scan de 10 s com **filtro de duplicados** + active scan (pega nomes via scan
    response) e janela 90/150 ms (~60% de tempo de rádio).
  - Lista fixa de 24 dispositivos em array estático (mac, tipo, sinal, conectável,
    fabricante, nome 23). Callback da tarefa NimBLE só anota; UI lê sem alocar.
    Cheio: entra só quem é mais forte que o mais fraco. `clearResults()` devolve a
    memória da pilha ao fim.
  - Evil Twin ativo não divide a antena com BLE: entrar no Bluetooth derruba o AP.
    BLE também não roda junto com scan Wi-Fi.
  - Rede de segurança: se a pilha não devolver o scan em 15 s, força `stop()`.
- Cor nova `C_BT` #4E9CFF. Previa (`desenho.js`/`previa.html`) atualizada com mock.
- Teste pelo cabo: comando serial **BLE** lista os dispositivos achados.
- Build: RAM 21,0% (68848 B, +2,6 KB estáticos), Flash 23,3% (1526688 B de 6,5 MB,
  +236 KB com toda a pilha NimBLE). BLE.begin usa heap interno na 1ª execução
  (~50 KB) — se faltar, a tela mostra "o Bluetooth falhou".

### Diagnóstico dos nomes BLE (2026-12-24, tarde)

Sintoma: o scanner achava os dispositivos mas nenhum nome chegava.

- Instrumentado pelo cabo (`BLESCAN`, `BLEDBG`, `BLEP`, `BLEADDR`): 130 pacotes em 20s
  com janela contínua e **zero scan response**. A biblioteca só oferece
  `ble_gap_ext_disc`, e neste controlador o scan estendido não envia SCAN_REQ.
- Correção: o firmware chama **`ble_gap_disc` (scan legado do HCI) direto**,
  com handler próprio (`eventoBleGap` cobre DISC e EXT_DISC) e parser de AD
  structures próprio (nome 0x08/0x09, fabricante 0xFF). Nada de patch na
  biblioteca; tudo autocontido em `sistema.cpp`. Build até encolheu 14 KB.
- Prova de que o scan ativo voltou a funcionar: chegou response `pl0` (a Apple
  responde vazio). Os 6-8 dispositivos da vizinhança são todos Apple + beacons —
  **iPhone/iPad não publicam o nome no anúncio** (privacidade da Apple), então
  "sem nome" é o esperado aqui. Nome aparece quando há por perto um dispositivo
  que de fato anuncia nome: caixa de som/fone no modo pareamento, Android com a
  tela de Bluetooth aberta, pulseira/smartwatch, TV.
- Padrão: janela contínua (150/150 ms, scan de 5 s desde a 0.9.1) — a troca de
  ADV→SCAN_REQ→RSP acontece dentro da mesma janela.
- Comandos de cabo: `BLEP ativo int_ms jan_ms dur_ms`, `BLEDBG` (loga pacote a
  pacote), `BLESCAN`, `BLEADDR 0|1`, `BLE` (lista final).

### Módulo NFC (escanear e clonar) — 2026-12-25

- PN532 em I2C (SDA IO8, SCL IO9, endereço 0x24), máquina de estados não bloqueante
  (transporte + motor em `sistema.cpp`; funções puras em `src/nfc_parse.h`, 10 testes
  nativos em `test/test_nfc_parse`).
- Fluxo: NFC → **escanear** lê o cartão e guarda; tocar num cartão guardado pergunta
  "Quer clonar este cartão?"; **clonar** espera o cartão destino, grava e confere.
- Anel de 6 cartões guardados (dump em PSRAM, 64/256 blocos). Sempre guarda: cartão
  fora do MIFARE Classic fica só com UID/tipo ("só UID"); leitura sem todas as chaves
  ou cartão retirado guarda os setores lidos (parcial, não clona).
- MIFARE Classic: autenticação precisa de **chave + UID** no InDataExchange (`40 01 60
  bloco chave[6] uid[uidN]`); lista pública de 8 chaves (Key A e B), cache da chave que
  abriu o setor, para no 1º setor sem chave (não insiste nos outros 16). ~1,8–3,4 s
  por cartão de 1K.
- Clone: só com leitura completa. Destino Gen1a (UID de 4 bytes) tenta desbloqueio
  mágico (WriteRegister/InCommunicateThru) e grava todos os blocos inclusive bloco 0
  → "Cartão clonado" (UID + dados). Destino comum: pula o bloco 0 (UID não muda),
  grava dados e trailer, confere relendo → "Dados copiados". Se o desbloqueio mágico
  falha, o firmware desliga/religa o campo RF (RFConfiguration 01 00/01 01) porque o
  HALT da tentativa deixa o cartão dormindo e o InListPassiveTarget não o acha.
- Trailer lido: a chave usada na autenticação é recolocada no campo dela (Key A ou B);
  a outra volta zerada porque não é legível. No clone, esse campo desconhecido é
  preenchido com a chave conhecida para não deixar o destino com uma chave zero.
- Campo RF é desligado e respostas drenadas ao sair da tela e antes de atualizar por
  serial (`antesDeAtualizar` em `atualiza_serial.h`).
- Cuidado de hardware: se uma transação I2C do PN532 for interrompida no meio (ex.:
  gravação via serial durante operação), o módulo pode **segurar SDA/SCL em nível
  baixo** até ser desligado da energia. Só sai desligando/religando o USB da placa.
- Comandos seriais de teste: `NFCEST` (estado do motor), `NFCDEMO` (injeta cartão
  Classic 1K falso na lista), `NFCFIM` (tela de resultado).

### Receptor infravermelho — 0.9.2 (2026-12-26)

- KY-022 em IO39 usa canal RMT RX de 1 MHz e buffer estático de 96 símbolos. A recepção é
  one-shot: o ISR publica a contagem; o loop copia, decodifica e só então rearma. O canal é
  criado ao entrar em Infravermelho e destruído ao sair ou antes do OTA.
- O decoder NEC puro (`ir_nec.h`) aceita endereço/comando, inclusive NEC estendido, e rejeita
  timings inválidos e inverso de comando errado. `test_ir_nec` cobre quadro válido e lixo.
- A tela mostra espera, endereço/comando NEC, formato desconhecido ou falha do receptor. O
  cartão INFRAVERMELHO do início aparece como pronto. Repetições NEC aparecem como não NEC.
- Limites do core medidos na placa: `signal_range_min_ns=3000` e `max=30000000`; os valores
  iniciais maiores impediam `rmt_receive`. Depois da correção, o receptor iniciou em IO39.
- **27/27 testes, build e OTA passam.** Review, Pentest e QA aprovaram o código. RAM estática
  68 272 B; flash 1 536 704 B no build. Chegou um quadro de 34 símbolos, ainda não NEC;
  a serial passou a registrar as durações para diagnóstico. **Depois o dono testou o controle e
  confirmou que a recepção está funcionando.** A pilha palito foi provida e o receptor está validado.

### Emissor infravermelho NEC — 0.9.7 (2026-12-26)

- O receptor foi confirmado funcionando pelo dono. Depois de receber um NEC, a tela oferece
  **enviar último** e usa o KY-005 em IO38 com RMT TX, carrier de 38 kHz e duty 50%.
- `montaNec` gera leader, 32 bits LSB-first, inverso do comando e marca final. O teste faz ida
  e volta pelo decoder, além de limites de buffer. O envio é manual e único, sem repeat.
- O done callback libera canal/encoder; sair da tela ou atualizar também interrompe a emissão.
  Falha de qualquer etapa aparece na tela. RX e TX usam canais independentes.
- **34/34 testes, build e OTA passam.** RAM estática 68 512 B; flash 1 551 692 B no build.
  Review, Pentest e QA independentes aprovaram os aceites cobertos.
- **Falta a prova física de emissão:** enviar a um alvo real ou confirmar o quadro pelo próprio
  receptor. O receptor continua validado; a emissão ainda não foi acionada com alvo à vista.

### Teste de bancada do receptor IR — 2026-12-26

- **Sintoma:** IO39 (sinal do KY-022) estava com solda fria/solta. O LED do receptor acendia
  (alimentação OK), mas o sinal não chegava ao ESP e não decodificava.
- **Correção:** refeita a solda do IO39 (fio do cabo verde). Receptor confirmado lendo.
- **Captura confirmada** (controle de teste, repetida e estável): **NEC endereço=EC2C comando=4D**.
- Teste feito sem a tela: gravei um firmware temporário que arma o IR no boot
  (`atual = IR; iniciaIr();` em `setup()`), capturei pelo serial e **reverti** o patch.

### Teste físico do emissor IR — 2026-12-26

- **Emissor confirmado emitindo.** O módulo KY-005 veio **sem o resistor** (pad vazio); em vez
  dele foi usado um **LED IR salvo de um controle remoto** + resistor **51 Ω** (R1 tirado de um
  mouse) em série: perna **+** → resistor → **IO38**; perna **−** → **GND**. Sem transistor.
- Teste sem a tela: patch temporário auto-enviava EC2C/4D a cada 2 s pelo IO38; confirmado no
  serial (`ir: enviando NEC EC2C/4D pelo IO38` / `ir: envio concluido`) e visto na **câmera do
  celular** (o IR aparece como luz roxa piscando). Patch **revertido**.
- **Pendências:** 51 Ω é um pouco baixo (pico ~40 mA no IO38, pulsado a 38 kHz); trocar por
  **100–120 Ω** quando der. Alcance curto sem transistor — serve pra apontar de perto.

### Fiação dos botões, lado da placa — 2026-12-26

- Soldado, segundo o usuário: **laranja → IO40 (OK), azul → IO41 (NEXT), marrom → GND** (comum aos dois,
  no mesmo furo do fio azul de GND do LED emissor). Pontas com conector fêmea.
- **Falta:** ligar os dois botões, testar e programar no firmware (`INPUT_PULLUP`, apertado = 0).
- O fio verde de GND do NFC soltou do conector e foi reencaixado; confirmar com o comando `NFC`.

### USB-A fêmea para pendrive — hardware montado — 2026-12-26

- Cabo OTG cortado e soldado como USB host no **USB nativo do S3**: **vermelho → 5V, preto → GND,
  branco → IO19 (D−), verde → IO20 (D+)**.
- **Não conflita com a gravação:** nesta placa o USB-C vai pro **CH340C (IO43/IO44)** — confirmado
  pela marcação do chip e pela porta `/dev/ttyUSB0`. O USB nativo (IO19/20) fica livre, e gravar
  pela tela montada ou com o pendrive espetado funciona normal.
- **Firmware pronto na 0.9.8** (ver "Tela Pendrive" abaixo). Histórico: exigia USB host MSC + FAT. Antes
  de prometer, confirmar se o ESP-IDF da versão do projeto suporta USB host no S3.

### Tela Pendrive — 0.9.8 (2026-12-26)

- Cartão novo no Início (5 cartões; Ajustes ocupa a linha de baixo). Lista pastas e arquivos com tamanho,
  5 por página; pasta entra, arquivo mostra nome completo, tamanho e tipo. **Na 0.9.8: somente leitura;
  a partir da 1.0.0, gravação restrita a `/cyberdeck`.**
- FAT16/32 e exFAT. Até 300 itens por pasta (mostra "300+") e 12 níveis de pastas.
- IO19/IO20 são também D4/D5 da tela: cada leitura é uma sessão USB de ~0,45 s em que nada desenha; a
  lista fica na memória. Uma vez por segundo, no Início e na lista, os dois fios são lidos para notar
  pendrive espetado ou tirado.
- Resultado dos testes e o que falta conferir: `HANDOFF_USB.md`.
- A prévia em `previa/` ainda não tem essa tela nem o quinto cartão.

### BLE spam Fast Pair — 0.9.3 (2026-12-26)

- Entrada em REDES → **BLE spam**. O anúncio só começa ao tocar **iniciar**. O módulo emite
  service data Fast Pair (UUID 0xFE2C) com oito modelos conhecidos, não conectáveis, trocados
  a cada 200 ms. O limite rígido é 30 s.
- Para ao tocar parar, sair da tela, iniciar `BLESCAN`, atualizar por OTA ou falhar. O voltar
  retorna a Módulos de Rede. Erros da pilha/advertising aparecem na tela.
- Payload puro em `ble_fastpair.h`, com vetor exato e limites testados em `test_ble_fastpair`.
  **29/29 testes, build e OTA passam.** RAM estática 68 288 B; flash 1 538 100 B no build.
  Review, Pentest e QA independentes aprovaram os aceites cobertos.
- **Correção física:** o HCI direto retornou `BLE_HS_ENOTSUP(8)`; o módulo agora usa
  `BLEAdvertising`/`BLEAdvertisementData` com o mesmo payload e iniciou sem esse erro.
- **Teste externo REPROVADO até agora:** o A10 não mostrou popup e o nRF Connect/BlueZ não
  encontraram o MAC público `98:C3:77:AD:59:85` nem `FE2C`. O advertising padrão sem payload
  customizado apareceu como `CyberDeck`, comprovando o rádio. Foram testados os modos legado,
  extended, conectável/escaneável e `setServiceData`/`addRaw`. O módulo permanece em correção;
  não considerar Fast Pair funcional nem o contador como prova de transmissão.

### Módulos de NFC — 0.9.6 (2026-12-26)

- O cartão NFC abre **Módulos NFC**: Escanear e ler, MIFARE Classic, NTAG/NDEF, Ataque
  Darkside e Clonar cartão. Cada leitura tem título e filtro próprios; Clonar abre o anel.
- `nfcp::aceita` tem testes nativos. O filtro só atua no escaneamento, nunca no destino do
  clone. Clone continua restrito a Classic completo. Darkside continua sendo usado quando as
  chaves públicas se esgotam; não é forçado em cartões já abertos.
- Voltar/cancelar retorna ao menu; a trilha BOTAO 1 → 124 → 119 foi validada pela serial.
- **33/33 testes, build e OTA passam.** Flash 1 550 712 B no build. Review, Pentest e QA
  independentes aprovaram os aceites cobertos. Testes com Classic/NTAG reais seguem pendentes.

### NTAG/Ultralight e NDEF — 0.9.5 (2026-12-26)

- Tags com SAK 0 agora são lidas, em vez de guardar só UID. O firmware lê páginas 0..255 em
  grupos de 4 (comando 0x30), com três tentativas por grupo e buffer PSRAM de 1024 B. O fim do
  cartão/NAK encerra guardando as páginas lidas; falha na primeira página guarda só UID/tipo.
- `ndef.h` interpreta TLV NDEF, texto UTF-8 e URL com prefixos HTTP/HTTPS, com limites de
  entrada e saída. A lista mostra páginas; o detalhe mostra UID, tipo, quantidade e texto/URL.
- Clone continua restrito a MIFARE Classic. Escrita em NTAG ainda não foi adicionada.
- **32/32 testes, build e OTA passam.** RAM estática 68 352 B; flash 1 550 248 B no build.
  Review, Pentest e QA independentes aprovaram os aceites cobertos.
- **Falta hardware-alvo:** apresentar uma Ultralight/NTAG real para validar paginação, fim da
  memória e conteúdo NDEF. Próximos recursos possíveis: NDEF adicionais, DESFire e FeliCa.

### Nomes claros dos ataques NFC — 0.9.4 (2026-12-26)

- UI e prévia (`previa/desenho.js` → `previa.html`) passam a nomear a técnica em cada
  etapa: "testando chaves públicas", "ataque Darkside · chave A/B" com sub-linhas
  "coletando nonces do cartão", "calculando chaves candidatas…" e
  "testando candidata N/M"; leitura normal mostra "lendo setor X de Y".
- Confirmação/gravação/resultado distinguem "Gen1a" (copia UID + dados) de "comum"
  (copia só os dados, UID do destino fica). Resultados: "Clone Gen1a completo" e
  "Clone comum (dados)". "Leitura incompleta" virou "Leitura parcial".
- Prévia ganhou o fluxo NFC completo (lista, escanear com Darkside, confirmação,
  destino, resultado) para aprovação; **não gravar na placa antes da aprovação visual**.
- `NFCFIM` e textos de resultado atualizados. Darkside e clonagem física continuam
  pendentes de validação com cartão real.
- **29/29 testes nativos e build `cyberdeck` passam.** RAM 68 320 B; flash 1 548 828 B.
  `previa.html` regerada (212 652 B); fluxo da prévia validado por script Node.

---

## Redesign de interface — 3 modelos navegáveis (2026-12-26)

Exploração **só de front-end** (não mexe no firmware). Prévia viva em `previa/redesign.html`,
gerada por `previa/gera_redesign.py` a partir de:
- `previa/redesign_shell.html` — página (3 "telefones" lado a lado, input por ponteiro, loop rAF, controles).
- `previa/redesign_app.js` — motor `Tela` (mesma API da placa: px/bloco/sprite/escreve), 3 skins e o
  controlador `Deck` (navegação, toque com commit ~90 ms, transições com easing, stagger).
- Reusa do `desenho.js`: `olho()` + frames, `ICONES`, `rgb/junta`, dados (`REDES/BT_DEV/CREDS`).

Motor único + 3 skins trocáveis (é um design system com 3 variantes). Fluxo completo em cada
modelo: Início → Wi-Fi · NFC · IR · Ajustes. Olho (personagem) e tom escuro mantidos nos três.

**Modelos:**
1. **Terminal** — evolução do atual. Uma cor por função, cantos cortados (chapa), hairlines,
   olho no canto, chuva de código. Transição fade+subida (ease-out).
2. **Vault** — brutalista, um vermelho só sobre osso/grafite. Tipografia grande (fonte D 26),
   índice 01/02, blocos duros 2px, olho grande "vigia". Transição push/pop horizontal (ease-drawer).
3. **HUD** — grade/aeroespacial, verde ácido. Colchetes de canto, micro-rótulos (fonte N 10),
   Início em grade 2×2. Transição clip-wipe (ease-in-out).

**Framework do Emil Kowalski aplicado no que a placa aguenta:** feedback de toque imediato
(botão apertado muda de cor na hora), commit deliberado ~90 ms no release (igual à decisão dos
Lotes A-E), ease-out/ease-in-out/drawer com curvas fortes (cubic-bezier amostrado em JS), stagger
nas listas (não-uniforme, 40-55 ms), durações curtas (210 ms; 120 ms no modo reduzido), e
respeito a `prefers-reduced-motion` (só fade). Tudo em `transform`/opacidade equivalentes
(offset/alpha/clip) — portável pro firmware sem custo de layout.

**Sincronizar navegação** espelha por AÇÃO (não por pixel), porque cada modelo põe os alvos em
posições diferentes. Fontes bitmap: as 4 da placa (T18/G13/L12/P12) + 2 extras (D26, N10) — se um
modelo for escolhido, só a fonte extra dele entra no atlas da placa (custo de flash a medir).

**Pendente:** escolher 1 modelo → portar a linguagem (cores/layout/motion) pro `desenho.js` e depois
pro firmware (`ui.h`/`sistema.cpp`), medindo FPS/CPU na placa como de praxe.

### Redesign — lote 2, conceitos autorais (2026-12-26)

Lote 1 achado "simples demais". 3 conceitos novos em `previa/redesign2.html`
(build `previa/gera_redesign2.py`, skins em `previa/redesign2_app.js`). Reusa o motor,
o `Deck` e o olho do lote 1; dois ganchos adicionados ao `Deck` em `redesign_app.js`:
`sk.pos(d,im,ms)` (pós-processo da imagem) e `sk.compor(d,A,B,p)` (transição própria).

1. **Fósforo** — monitor CRT: scanlines + vignette + flicker (pós-processo), bloom no texto,
   cursor piscando, menu em linha de comando, vídeo invertido no toque, olho em fósforo com
   rastro, leader pontilhado nos Ajustes, diagrama em ASCII no scan. Transição: roll vertical.
2. **Íris** — organismo: olho GRANDE no centro, 4 módulos num anel radial com veias pulsando
   (a navegação é a íris), anéis respirando, membrana (painel) crimson. Transição: íris circular.
3. **Esquemático** — blueprint: papel com grade de pontos, moldura + bloco de título (SHEET x/5),
   cotas, chamadas (leaders), olho em wireframe ciano anotado, tabela de nós, **diagrama de tempo
   NEC** no IR, checkboxes nos Ajustes. Transição: caneta plotter (varredura lateral).

Olho protagonista nos três. "Sincronizar navegação" espelha por AÇÃO. Correções: `—`/`█`/`›`
fora da fonte → ASCII; direção da máscara de stagger no Fósforo. Fontes: 4 da placa + D26/N10.

### Redesign — lote 3 "tela viva", o olho é a tela (2026-12-26)

Carrion foi descartado (massa de carne ficou feia/confusa). Nova pista do dono: a interface
tem que "fazer parte da tela", com o olho. 3 skins em `previa/redesign4.html`
(build `gera_redesign4.py`, skins `redesign4_app.js`). Ganchos do motor: `sk.pos`, `sk.compor`,
`sk.dur`. Olho grande via `olho(div=1,k=2)` = 240×120 (preenche a largura).

1. **Atrás do vidro** — olho enorme no fundo, UI mínima; troca = PISCADA (pálpebras). **ESCOLHIDO pelo dono.**
2. **Tela viva (CRT)** — fósforo âmbar, scanlines/flicker; troca = colapso/ligar de tubo.
3. **Gravado no display** — UI limpa + olho "etched" fantasma no vidro, luz passando; troca = varredura.

Feedback do dono sobre o #1: removido o título "CYBERDECK" do topo e a frase "ele está te vendo";
barra de módulos (Wi-Fi/NFC/IR/Ajustes) refeita como prateleira de vidro (ícones maiores + rótulos +
separadores + estado ativo no vermelho). Próximo: focar só no #1, refinar telas internas e portar.

### Modelo 01 "Atrás do vidro" — navegação em camadas (2026-12-26)

Página agora SÓ do modelo 01 (`previa/redesign4.html`, shell `redesign_solo.html`, aparelho grande).
Motor (`redesign_app.js`) passou a usar **pilha de navegação** (`Deck.pilha`/`voltar()`, set `TELAS`) no lugar
de PROF — permite submenus. Compatível com os lotes antigos.

Mudanças pedidas pelo dono no 01:
- **Wi-Fi virou "Rede"** (categoria). Rede → [Scanner Wi-Fi, Evil AP, Portal cativo, Bluetooth, Deauth] —
  os módulos de rede que o CyberDeck já tem (mesma funcionalidade, só o front). Scanner = lista REDES;
  Bluetooth = lista BT_DEV; Evil AP/Portal/Deauth = telas representativas (status + ação) por ora.
- **Ícones novos**: Ajustes=engrenagem, NFC=cartão+ondas, Bluetooth=runa BT (em `M8.ico`); Rede=leque Wi-Fi.
- Olho menor (mascote no Início; olhinho no canto do header vigiando). Efeito de clique mantido;
  fundo estático (vinheta 1×) = leve na placa.

Pendente: encher as telas Evil AP/Portal/Deauth com o fluxo real (hoje são mockup de status) e portar.

### Modelo 01 — port COMPLETO do dispositivo (2026-12-26)

Pedido: "copiar todas as funcionalidades do atual para o novo", mudando só o front; reorg:
Rede → [Scanner Wi-Fi, Bluetooth, Desautenticação]. Feito em `redesign4_app.js` (M8), página solo
`redesign_solo.html` (expõe `window.__deck` p/ testar via JS). Deck ganhou `troca()`, estado do
Sistema (pag, redeEscolhida, apAtivo, deauth, temaPortal, nfcSel, nfcIni, nfcRes, ptr...) e um gancho
`sk.acao(d,id)` (se a skin devolve true, controla toda a navegação; senão cai no genérico).

Telas portadas, iguais ao `desenho.js` Sistema de hoje, com a pele "Atrás do vidro": Início (dock
Rede/NFC/IR/Ajustes + olho pequeno), Rede, Scanner (radar→lista paginada→filtro), detalhe→"usar no
Evil Twin", Evil Twin (estado/SSID/canal/IP/clientes + deauth toggle + Portal/temas + Credenciais +
iniciar/parar), temas (7), credenciais, Bluetooth (radar→lista→detalhe), Desautenticação, NFC
(lista→escanear[Darkside]→confirma→alvo[grava Gen1a/comum]→resultado), IR, Ajustes (info+testar+
reiniciar), Testar toque. Transição = piscada; fundo = vinheta estática (leve).

## Port pro firmware — modelo 01 "Atrás do vidro"
Descoberta: desenho.js (base do protótipo) é um retrato ANTIGO/parcial do firmware. O firmware tem mais (IR funcional NEC, BLE spam/FastPair, Evil direto, SSID/painel escolha, cred detalhe, NFC módulos) e já tinha iniciando/último-evento/portal-clientes no Evil Twin. Logo o port = restyle das telas REAIS do firmware mantendo tudo, não copiar o protótipo. Firmware já usa o MESMO motor do protótipo (ui::fb/sombra/envia diff, bloco/icone/escreve/cabeca/acao/olho).

Fase 1 (feito, compila): paleta ajustada em ui.h (FUNDO 06070B, PAINEL 121620, TEXTO ECE6DC, MUDO 7C8696, + VIDRO/TAMPA). Vignette "assado" em sistema.cpp: vigMask/vigCru/vigOut (ps_malloc), iniciaVidro() no setup, vidro() no fim de desenha() (dentro do corte) -> escurece bordas, só re-vignette pixel que mudou. Deauth coupled ao Evil Twin (armaDeauth exige apDeauth+apLigado+alvoValido).

Fase 2 (feito, compila): menu Rede = [Scanner Wi-Fi, Evil Twin, Bluetooth]. Credenciais -> botão dentro do Evil Twin (volta EVIL_AP). BLE spam -> botão dentro do Bluetooth (B_BT_SPAM agora de BT_SCAN; volta BT_SCAN). Evil direto e deauth-toggle mantidos. Backup dos originais em scratchpad.

Falta Fase 3: piscar (pálpebras TAMPA) na troca de tela, olho menor no Início, renomear cards (REDES->Rede etc.), polimento fino por tela. Sem placa aqui: só compile-check (pio run -e cyberdeck); usuário grava (-t upload) e confere.

Fase 3 (feito, compila): olho do Início menor (olho(60,16,1) = k1 centrado, era k2 240x120). Cards subidos (cartao y 150->96) e renomeados REDES->Rede / INFRAVERMELHO->IR / AJUSTES->Ajustes (F_L tem minúsculas). Piscar (pálpebras TAMPA + cílio OLHO) em piscaTroca(): fecha sobre o frame atual, desenha() o novo, abre; bombeia cuidaPortal/Deauth/Ble/Ir/SpamBle a cada passo pra não travar; buffer piscaBuf (ps_malloc). Flag PISCAR=true desliga fácil. IR no Início fica "pronto" (firmware tem IR funcional, ao contrário do protótipo). RAM interna 20.9%, Flash 23.7%. Falta: gravar na placa e conferir visual/timing (sem hardware aqui).

## Armazenamento USB — 1.0.0

- Todo HTML usado pela placa fica em `/cyberdeck/templates`; a flash guarda só IDs, nomes,
  caminhos e regras OUI/SSID. São 12 roteadores, 4 painéis sociais e splash, até 32 KB cada.
- `firmware/prepara_pendrive.py /caminho/do/pendrive --mover` copia, confere e então remove
  as fontes locais. Sem `--mover`, atualiza/valida o pendrive sem apagar as fontes.
- `CYBERDECK_USB=/caminho/do/pendrive firmware/gera.sh` regenera metadados e prévias.
- Credenciais ficam em `/cyberdeck/credenciais/capturas.jsonl`, em texto UTF-8 legível por
  quem tiver o pendrive. O arquivo guarda o histórico; a interface carrega as 16 recentes.
  Captura faz append + sync; erro marca “não salva” e oferece retry no detalhe.
- O portal carrega templates em PSRAM antes de subir o AP e não inicia se faltar/invalidar
  o modelo. A troca de tema recarrega pelo USB. Nenhuma senha vai ao log serial.
- `pendrive.h` aceita SCSI WRITE(10)/SYNCHRONIZE CACHE. exFAT R/W usa FatFs R0.16 com
  patches oficiais 1/2 em `fatfs_exfat/`, com símbolos separados do FatFs do Arduino.
- Caminhos de escrita/leitura da camada nova são restritos a `/cyberdeck`, sem `..`.
- Validação local e limites de hardware: ver `HANDOFF_USB.md`. A cópia física e a prova na
  placa exigem o pendrive; não formatar nem alterar arquivos fora de `/cyberdeck`.

## Organização dos módulos e listas de capturas — 1.2.0

- Títulos didáticos: menu "Ataques de rede" (Escanear Wi-Fi, Criar Evil Twin,
  Bluetooth BLE); Bluetooth virou submenu próprio com "Escanear aparelhos BLE" e
  "Ataque: Spam Fast Pair". NFC usa "Ataques NFC" e "Cartões salvos"; IR usa
  "Controles IR"; credenciais usam "Senhas capturadas".
- Senhas: o detalhe da credencial tem "apagar" com confirmação. Remove do anel em RAM
  e, se estava salva, reescreve `/cyberdeck/credenciais/capturas.jsonl` sem o registro
  (arquivo temporário `.apagar` + rename; funciona em exFAT e FAT).
- NFC: cartões salvos persistem em `/cyberdeck/nfc/cartoes.bin` (cabeçalho `CDN1`,
  até 6 cartões; UID, tipo, chaves, dump e metadados). Carrega ao abrir a lista, grava
  a cada leitura e permite apagar com confirmação; clonar continua disponível.
- IR: capturas NEC salvas em `/cyberdeck/ir/capturas.txt` (até 16, linha por
  endereço/comando/quando). Ao receber NEC entra no topo da lista (sem duplicar),
  selecionar abre detalhe para enviar pelo IO38 ou apagar com confirmação. A lista
  continua acessível mesmo se o receptor falhar.
- Armazenamento: `exfat_rw` ganhou `remove`/`renomeia`; `armazenamento_usb.h` expõe
  `usbGrava`, `usbRemove` e `usbRenomeia` para exFAT e FAT, e `usbPrepara` cria
  `/cyberdeck/nfc` e `/cyberdeck/ir`. Testes nativos novos: `test_nfc_store`,
  `test_ir_store` e remoção/renomeação em `test_exfat_rw` (60 casos passando).
- Pendrive: o detalhe abre texto UTF-8 com paginação (até 32 KB por arquivo) e fotos BMP
  24 bits ou PNG (até 4 MB). `conteudo_pendrive.h` copia o conteúdo para PSRAM e libera ao
  sair; PNG usa Pngle 1.1.0, commit `b1c6819`, incremental, sem framebuffer extra e sem
  correção gama. A redução para 240×274 usa as dimensões do IHDR. QA real: JSONL e PNG
  abertos corretamente na placa. Testes de parser e decoder em `test_arquivo_view`.
- Ataques Wi-Fi independentes (menu Ataques de rede → Ataques Wi-Fi): Deauth direto
  (escolhe rede e envia deauth ao cliente/broadcast no canal), Beacon flood (redes
  abertas falsas em 1–13), Sniffer de sondagem (lista probes de celulares) e Captura
  handshake (EAPOL-Key M1–M4 e PMKID passivos). Os quadros EAPOL detectados são
  gravados em `/cyberdeck/credenciais/handshakes.jsonl` (mensagem, STA, BSSID e bytes
  em hexadecimal), fora do callback de rádio.
- Bluetooth BLE: menu com Escanear aparelhos BLE, Spam Fast Pair e Spam multi-marca
  (16 anúncios falsos de Apple, Samsung, Microsoft e Google, 30 s por início).
- NFC: menu ganhou Emular cartão (target mode PN532, ISO 14443-4 NDEF tipo 4 vazio,
  UID fixo 08:xx:xx:xx) e Gravar NTAG (lê CC, grava NDEF URI em NTAG/Ultralight e
  confere a leitura; URLs pré-definidas). Darkside e cartões salvos continuam.
- IR: módulo tem Aprender controle (NEC/BRUTO salvo), Controles IR (reproduzir/apagar),
  Bloquear controle (jammer 38 kHz) e Desligar TVs (NEC).
- Limites de hardware: Wi-Fi só 2,4 GHz; BLE 5.0 LE (sem Classic); NFC PN532 só
  13,56 MHz (sem 125 kHz; cartões seguros/DESFire só UID/tipo); IR curto alcance
  (receptor até 96 símbolos). Antena externa RP-SMA só ativa após mod R6.
- Testes nativos novos: `test_wifi_ataques`, `test_ble_spam` e `test_ntag_write`
  (68 casos passando no total). Firmware 1.2.0 compila em `cyberdeck`.

## Interface em paisagem 320×240 (2026-12-28)

Conversão da UI inteira de retrato (240×320) para paisagem/horizontal (320×240).
Não é rotação: cada tela foi re-desenhada para o novo formato (mais larga, mais
baixa). Compila em `cyberdeck` (SUCCESS, RAM 29,6%, Flash 24,5%).

Camada de driver/geometria (a parte que precisa estar certa):
- `tela.h`: MADCTL agora `0x28` (bit MV ativo = troca linha/coluna). **Valor a
  confirmar na gravação**: se a orientação/espelho sair errado, trocar por `0xE8`
  (180°), `0x68` ou `0xA8` — comentário no código. Janela de endereço 0x2A/0x2B e
  `lePixel()` agora mandam byte alto do X (coluna 0–319). `ret()` recorta em
  320×240.
- `ui.h`: framebuffer com stride `LARG=320` (antes 240); `TUDO`, `bloco`, `px` e o
  `envia(Ret)` (diff incremental) em 320×240. Alocação total igual (76 800 px).
- `sistema.cpp`: vinheta "atrás do vidro" recentrada em (160,120); `vidro()`,
  `profundidade()`, `piscaTroca()` (pálpebras LIM=124), `FOTO` ("FOTO 320 240"),
  autoteste `MEDE`/`CONFERE`, `desenha()` fundo, consts `CABECA/CORPO/TOPO/RADAR`,
  `NFC_OLHO/NFC_PROG` e as regiões de animação do `anima()` — tudo em 320×240.

Toque (também precisa de conferência na mão):
- `toque.h ponto()`: os eixos do painel resistivo não mudaram, só a imagem rodou.
  O eixo longo (preciso, ~9 px) vira X e o curto (impreciso, ~33 px) vira Y.
  Default `x=py; y=px` — se o toque sair espelhado/rodado, inverter para
  `319-py` e/ou `239-px` junto com o MADCTL (comentário no código).
- `botaoEm()`: agora exige X dentro do botão (eixo preciso) e pega o botão mais
  perto em Y com folga de 30 px (eixo impreciso). Antes era o contrário (retrato).

Layout, tela por tela (46 px de cabeçalho em cima, corpo 46–240):
- Início: olho grande no topo (escala 2, centrado) + fileira única de 5 cartões
  verticais (ícone+nome+status) embaixo. `TOPO` cobre o olho p/ a piscada animar.
- Menus de ação (Redes, Ataques Wi-Fi, BT, IR): botões empilhados mais baixos
  (1 coluna) ou grade 2 colunas (NFC 7 itens, temas, SSID, painéis).
- Listas (Wi-Fi, BLE, NFC, IR, Senhas, Pendrive): `POR_PAG`/`NFC_POR_PAG`/
  `CRED_POR_PAG`/`irPorPag` reduzidos de 4–5 para 3; linhas mais largas (304 px),
  ícone de sinal em x=286, botão "mais"/filtro no rodapé (y≈196).
- Telas de detalhe/status (DetalheRede, Credencial, EvilAp, BtDetalhe): duas
  colunas (rótulo/valor à esquerda e à direita) com botão(ões) no rodapé.
- Telas com olho+texto (spam BLE, ataques Wi-Fi, NFC escanear/clonar/emular/gravar,
  IR aprender/detalhe/jammer/tvgone, pendrive lendo/erro): olho menor no topo,
  textos centrados em x=160, barra de progresso 240 px centrada, botão em y=196.
- Visualizadores de pendrive: BMP/PNG escalam para o corpo 320×194; texto quebra
  em 296 px, ~9 linhas por página.

A tampa da caixa PB-114 ainda está em retrato — a UI vai ficar desalinhada com os
furos atuais até a tampa ser refeita (decisão já aceita). OTA serial intacto.

## Atualização de firmware por WiFi — OTA sem cabo (2026-12-28)

Novo modo dedicado de OTA por WiFi, além do OTA serial. Compila em `cyberdeck`
(SUCCESS, Flash 24,9% — +0,4% do WebServer, RAM igual).

`firmware/src/atualiza_wifi.h` (namespace `otawifi`):
- Sobe um AP próprio **`CyberDeck_OTA`** (aberto) e um `WebServer` na porta 80 —
  separado do portal de ataque (`portalHttp`), que não foi tocado.
- `GET /` serve uma página de upload (campo de arquivo + barra de progresso por
  XHR); `POST /update` recebe o `.bin` por multipart e faz streaming direto para
  `Update.write()`. Qualquer outra URL cai na página (`onNotFound`).
- Reaproveita o mesmo motor do OTA serial: `Update.begin(UPDATE_SIZE_UNKNOWN)` →
  `Update.write()` por chunk → `Update.end(true)`. O `end(true)` confere tamanho e
  integridade e **só marca a partição nova se a imagem for válida** — é a trava
  anti-brick: upload corrompido → `end` falha → `abort()` → não troca de partição,
  o firmware atual continua. Em caso de erro, não reinicia.
- MD5: calcula e mostra o MD5 da imagem gravada (`Update.md5String()`) na tela e na
  resposta HTTP; se o cliente mandar `/update?md5=<32hex>`, é exigido via
  `Update.setMD5()` antes de gravar.
- Sucesso → responde "GRAVADO" e reinicia 1,5 s depois (dá tempo da resposta sair);
  o bootloader passa a bootar a partição nova (app0/app1 da `default_16MB.csv`).
- Hooks: `otawifi::antes` desliga BLE/IR/NFC antes de gravar (o WiFi fica de pé, é o
  transporte); `otawifi::progresso` redesenha a tela ~4x/s durante o upload (o
  `handleClient()` bloqueia o loop, então o progresso ao vivo vem desse callback).

`sistema.cpp`:
- Nova `Tela OTA_WIFI` (fim do enum; entrada em `NIV`/`static_assert` de
  `profundidade()` atualizada), botão `B_OTA_WIFI`, tela `desenhaOtaWifi()`
  (instruções de conexão/IP → progresso em KB → "Firmware gravado!"/erro).
- Item **"Atualizar por WiFi (OTA)"** no menu Ajustes.
- `vai(OTA_WIFI)` para o EvilAP/BLE e chama `otawifi::inicia()`; sair chama
  `otawifi::para()` (derruba AP e servidor). `cuida()` no `loop()`; animação no
  `anima()`; voltar (B_VOLTA) de OTA_WIFI → Ajustes.

**OTA serial intacto**: `atualiza_serial.h`, `recebeFirmware`, `ouveAtualizacao` e
`./gravar.sh` não foram tocados e continuam rodando no `loop()` — rede de segurança
se o OTA WiFi falhar com a caixa fechada.

Validação feita: compila; partições OTA conferidas (app0/app1 0x640000 cada);
lógica de anti-brick via `Update.end(true)`. **Falta testar na placa** (gravar um
`.bin` real por WiFi) — só dá pra confirmar na mão, como o resto da montagem.

## Módulos de rede: textos, BLE, conectar Wi-Fi e WPS (2026-12-28, v1.6.0)

Pedido: limpar os textos de Ataques Wi-Fi, melhorar a lista BLE (nomes/"sem nome",
sinal fraco, "beacon"), conectar usando credencial capturada e digitar rede/senha na
tela, e avaliar WPS "Pixie Dust" no hardware.

### Interface e textos

- Menu **Redes** (`desenhaModulosRede`): 5 botões objetivos — *Escanear redes Wi-Fi*,
  *Evil Twin*, *Ataques Wi-Fi*, *Conectar manual*, *Bluetooth BLE*; rodapé
  "2,4 GHz · apenas laboratório".
- **Ataques Wi-Fi** (`desenhaWifiAtaques`): *Deauth direto*, *Beacon flood*,
  *Sniffer de probes*, *Captura handshake/WPS* (nome curto, sem promessa de "tudo em
  um"; cada tela mantém o rodapé/instrução do que faz).
- **Captura handshake/WPS** (`desenhaWifiHandshake`): mostra M1–M4, PMKID e contador
  de quadros WPS, além dos handshakes já salvos.

### BLE

- `DispBle.nome` passou a 32 bytes; parser de AD structures separa nome completo
  (0x09, tem prioridade) e nome curto (0x08, normalmente vem no scan response). Nome
  longo não é mais sobrescrito por curto; resposta de scan não apaga o nome já achado.
- Fabricante (company id 0xFF) ganhou tabela de nomes comuns (`nomeFabricante`:
  Apple, Microsoft, Samsung, Google, Nordic, Sony, TI, Garmin, CSR, Broadcom) usada na
  lista e no detalhe. Sem nome: mostra "Apple · sem nome" (ou "sem nome XX:XX").
- Anúncio não conectável agora aparece como **"só anúncio"** (era "beacon").
- Entrada nova com RSSI menor que -90 dBm é ignorada (ruído de dispositivos distantes,
  ex.: os -93 dBm que poluíam a lista); o sinal de um dispositivo existente guarda o
  maior RSSI visto no scan. Ordenação por sinal continua no fim.
- Diagnóstico: o problema de sinal fraco é físico — a antena externa RP-SMA só entra
  depois de mover o resistor R6 para U.FL (ver seção de antena); com a antena interna
  da PCB o Wi-Fi fica ~-50 dBm, mas BLE de aparelhos longe/atrás de parede cai fácil
  para -85/-95 dBm. O scanner segue em modo ativo (scan legado `ble_gap_disc`, janela
  contínua 150/150 ms, 5 s); iPhone/iPad continuam sem nome por privacidade da Apple.

### Conectar Wi-Fi (credencial capturada ou teclado na tela)

- Nova tela `WIFI_CONECTA` (`desenhaWifiConecta`) com campos **SSID** e **senha**,
  botão **conectar/desconectar** e estado (conectando, conectado + IP, falhou: sem
  SSID/rede/senha/tempo de 15 s). Ao sair da tela a estação é desligada
  (`paraConexao`), liberando a antena para os outros módulos.
- **Teclado na tela** (`WIFI_TECLADO` / `desenhaTeclado`): 4 linhas de 10 teclas
  (letras, números e símbolos) + `abc/ABC/123`, `espaço`, `apagar`, `ok`; o campo
  mostra os caracteres digitados (com cursor `_`, rolando para o fim se passar da
  largura). Limites: SSID 32 caracteres, senha 64. Atalho: navegação física NEXT/OK
  percorre as teclas.
- Onde conectar:
  - **Redes → Conectar manual** (campos vazios para digitar);
  - **Detalhe de uma rede** com senha guardada → botão **conectar** (ao lado de
    *usar no Evil Twin*);
  - **Senhas capturadas → detalhe** → botão **conectar** (usa SSID e senha do
    registro; funciona tanto para credencial salva no pendrive quanto em memória).
- Observação: no Evil Twin o campo de "senha" do portal captura o que a vítima
  digitou; a placa tenta conectar com esse valor. Só conecta de fato se for a senha
  real da rede (ou se o SSID/senha forem digitados manualmente).

### WPS / "Pixie Dust": o que é viável neste hardware

- Implementado: `analisaWps` em `wifi_ataques.h` (função pura, testada em
  `test_wifi_ataques`) detecta EAP-WSC sobre EAPOL (vendor WFA `00:37:2A`, tipo 0x04)
  e extrai o atributo 0x1022 (tipo da mensagem WSC). A **Captura handshake/WPS** agora
  também grava quadros WPS em `/cyberdeck/credenciais/handshakes.jsonl` com
  `"tipo":"wps"` e o EAPOL completo em hexadecimal (buffer aumentado para 512 bytes
  por quadro, o suficiente para M1/M2). É captura **passiva**: só pega M1/M2 se
  houver uma sessão WPS acontecendo na rede (ex.: botão WPS do roteador + celular
  pareando).
- O que falta para Pixie Dust completo: iniciar a sessão WPS ativamente exige
  auth/assoc 802.11 + EAPOL-Start + troca WSC M1..M8 (Diffie-Hellman 1536 bits,
  AES-CBC, HMAC-SHA1, E-Hash1/2). Dá para fazer no ESP32-S3 em tese (mbedTLS tem
  bignum, há 8 MB de PSRAM e 16 MB de flash), mas é um estado complexo, consome
  heap/RAM e tempo de CPU; além disso Pixie Dust só quebra APs com aleatoriedade
  fraca de E-S1/E-S2 (chipsets antigos Ralink/MediaTek/Realtek etc.) e muitos
  roteadores atuais já corrigiram.
- Caminho prático adotado: **capturar e exportar** os quadros WSC (JSONL no
  pendrive) e rodar `pixiewps`/`reaver`/`hashcat` no PC. O firmware não calcula o PIN
  nem a PSK a bordo.

### Validação

- `pio run -e cyberdeck`: SUCCESS.
- `pio test -e native`: 69 casos em 14 suítes, todos passando (inclui 5 casos de
  `test_wifi_ataques` com o novo teste de WPS).
- Falta confirmar na placa: digitação no teclado, conexão STA real e captura de
  WPS/M1/M2 com um roteador de laboratório.

### Correção v1.6.1: falha no pendrive corrompia a tela

- Sintoma: imagem "arranhada"/com faixas, botões sem realce e sensação de travamento;
  `/estado` continuava respondendo (`csv:400`, `pen:1`), mostrando que o loop estava vivo.
- Causa: a tela ILI9341 usa IO19/IO20 como D4/D5. Quando `penIniciaSessao()` conseguia
  subir o USB host mas falhava em enumerar/montar o pendrive (ex.: reespetar após
  boot), retornava erro sem chamar `pendrive::termina()` nem `toque::prepara()`.
  Os IO19/IO20 ficavam no USB/INPUT e o desenho perdia 2 bits de dado.
- Correção: `pendrive::inicia()` limpa instalação parcial; `pendrive::termina()` é
  idempotente (`rodando`); `penIniciaSessao()` em qualquer erro desliga o USB se
  ativo e devolve os pinos com `toque::prepara()`; `penTerminaSessao()` só desliga
  se o USB estiver ativo. Firmware **1.6.1** gravado por OTA.
- Se o pendrive não responder após o boot, agora a tela volta ao normal e o CSV fica
  com diagnóstico 400; basta reespetar o pendrive.

### v1.6.2 — NFC: gravar URL ou texto NDEF personalizado

- **Truque:** o `Gravar NTAG` deixou de alternar só 4 URLs fixas. Agora tem modo
  **URL** e modo **texto**; tocar no campo abre o teclado da tela (o mesmo do
  Wi-Fi, agora genérico com `tecTitulo`/`tecVolta`) para digitar qualquer URL ou
  texto UTF-8 até 95 caracteres. O TLV/NDEF é remontado na hora e conferido
  página a página antes de gravar no NTAG/Ultralight.
- **NDEF texto:** `ntagw::montaTexto()` gera registro bem conhecido `T` com
  idioma `pt`, status `0x02` (UTF-8 + 2 bytes de idioma, corrigido antes de
  gravar). Teste `test_texto_roundtrip` cobre acentos e símbolos.
- **Validação:** `pio test -e native` 70/70; `pio run -e cyberdeck` OK; firmware
  **1.6.2** gravado por OTA.

### v1.6.3 — NFC: emular etiqueta NDEF (Type 4) com URL ou texto

- **Truque:** `Emular cartão NFC` agora responde como cartão NFC Forum Type 4 com
  um arquivo NDEF real, usando a URL ou o texto configurados em `Gravar NTAG`
  (mostrados na tela como `NDEF: ...`). Ao encostar o celular/leitor, ele lê o
  NLEN + mensagem NDEF (registro `U` ou `T`) e pode abrir o link / mostrar o texto.
- **`nfca::respondeApdu()`:** recebe a mensagem NDEF opcional, devolve `NLEN`
  (2 bytes big-endian) + mensagem no arquivo E104, respeita o `MLe` do CC
  (84 bytes por leitura) e preenche o resto com zero. Buffer de resposta subiu
  de 80 para 128 bytes (cabe 84 + SW1/SW2). Testes novos em `test_nfc_ataques`
  cobrem SELECT CC/NDEF, leitura de NLEN, mensagem URI/texto, offsets e `Le=0`.
- **Validação:** `pio test -e native` 73/73; `pio run -e cyberdeck` OK; firmware
  **1.6.3** (1.705.856 bytes) gravado por OTA.

### v1.6.4 — NFC: escolher qual cartão salvo emular

- **Truque:** a tela `Emular cartão NFC` agora tem o botão `trocar cartão`, que
  percorre os cartões salvos no anel (mais recente primeiro) e também a opção
  `UID padrão` (`08:DE:AD:BE:EF`). O rótulo mostra `cartão N/M` ou `padrão` e o
  UID emulado é atualizado na hora, sem precisar entrar/sair da tela.
- A escolha (`nfcEmOrdem`) é normalizada se o cartão salvo for apagado; quando
  não há cartões salvos o botão fica desativado e só o UID padrão aparece.
- **Validação:** `pio test -e native` 73/73; `pio run -e cyberdeck` OK; firmware
  **1.6.4** (1.706.224 bytes) gravado por OTA.

### v1.6.5 — NFC: ver blocos/páginas do cartão salvo (hex navegável)

- **Truque:** botão `ver dados` no detalhe do cartão salvo abre um visualizador
  hex navegável. Em MIFARE Classic cada linha é um bloco (`Bloco N`), com os 16
  bytes em grupos de 4; em NTAG/Ultralight cada linha junta 4 páginas
  (`Pág. N-M`), então cada grupo de 4 bytes é uma página.
- O topo mostra UID, quantidade de blocos/páginas e a página atual (`1/16`).
  Botões `anterior`/`próximo` andam de 4 em 4 linhas (16 bytes cada) dentro do
  dump guardado (respeitando o limite de 4 KB), com `voltar` retornando ao
  detalhe do cartão. Cartões que só têm UID ou leitura parcial sem dados não
  mostram o botão.
- **Validação:** `pio test -e native` 73/73; `pio run -e cyberdeck` OK; firmware
  **1.6.5** gravado por OTA.

### v1.6.6 — NFC: gravar contato vCard no NTAG

- **Truque:** `Gravar NTAG` ganhou o modo `contato`, com uma tela própria
  (`Contato vCard`) para editar NOME, TELEFONE e EMAIL pelo teclado na tela.
  O NDEF é gravado como registro MIME `text/vcard` (vCard 3.0, `FN`/`TEL`/`EMAIL`)
  e conferido página a página com o mesmo fluxo de gravação existente.
- `Gravar NTAG` agora tem três modos (URL, texto, contato) e mostra a prévia do
  contato; se não houver nome ou o conteúdo não couber na etiqueta/cartão, o
  botão/gravação é bloqueado com aviso.
- O conteúdo do contato também é usado na **emulação Type 4** (`Emular cartão
  NFC` passa a anunciar `NDEF: contato ...`) e o detalhe de cartões NTAG salvos
  reconhece vCard, mostrando `Nome · Telefone · Email`.
- `ntag_write.h`: novo `montaVCard()` (registro NDEF MIME `text/vcard`, escapa
  `\ ; ,` no nome, campos opcionais, limite de capacidade). `ndef.h`: novo tipo
  `VCARD` e `resumoVCard()`. Testes novos em `test_ndef`, `test_ntag_write` e
  `test_nfc_ataques` (inclusive leitura T4T de vCard em dois blocos de 84 bytes).
- **Validação:** `pio test -e native` 76/76; `pio run -e cyberdeck` OK; firmware
  **1.6.6** gravado por OTA.

### v1.6.7 — NFC: gravar UID manual em cartão Gen1a

- **Truque:** novo item `Gravar UID Gen1a` em `Ataques NFC`. A tela
  `UID manual Gen1a` aceita um UID de 4 bytes (8 dígitos hexadecimais), monta o
  bloco 0 com UID + BCC + SAK/ATQA do cartão destino e grava em cartões MIFARE
  Classic Gen1a (desbloqueio mágico 0x40/0x43 já usado no clone).
- O fluxo encosta o cartão, testa o desbloqueio Gen1a, grava o bloco 0, lê o
  bloco de volta e confere UID/BCC; se o cartão não for Gen1a ou não aceitar a
  gravação, mostra o motivo e volta para a tela de edição. O campo aceita
  somente `0-9 A-F` no teclado (modo hex), com botões `limpar` e `gravar`.
- `nfc_ataques.h`: novos `nibbleHex()` e `leUidHex()` (UID exato de 8 dígitos,
  maiúsculo/minúsculo). Testes novos em `test_nfc_ataques` cobrindo parser,
  montagem do bloco 0 (BCC/SAK/ATQA) e limites.
- **Validação:** `pio test -e native` 77/77; `pio run -e cyberdeck` OK; firmware
  **1.6.7** gravado por OTA.

### v1.6.8 — NFC: exportar e importar cartão salvo pelo pendrive

- **Truque:** o detalhe de um cartão salvo ganhou o botão `exportar`. Ele grava
  um arquivo `.nfc` avulso em `/cyberdeck/nfc/<UID>.nfc` (UID em hexadecimal,
  sem `:`), com o mesmo formato `CDN1` do `cartoes.bin`, mas contendo apenas
  aquele cartão (UID, tipo, chaves, setores e dump). Funciona também para
  cartões guardados só com UID/tipo.
- **Importar:** no navegador de arquivos do pendrive, um arquivo `.nfc` aparece
  com o botão `importar para NFC`. O firmware valida o arquivo (um único
  cartão, UID, mapa de memória e dump do tamanho esperado), guarda na lista de
  cartões salvos (substitui se já existir o mesmo UID) e regrava o
  `cartoes.bin`. Dá para importar e depois emular ou clonar sem ter o cartão
  original em mãos.
- `nfc_store.h`: novos `validaRegistro()`, `uidHex()`, `nomeArquivo()`,
  `escreveArquivoUnico()` e `leArquivoUnico()`. Testes novos em `test_nfc_store`
  cobrindo ida/volta, truncado, byte extra, dump inválido, cartão só com UID,
  NTAG por páginas e nome do arquivo.
- A tela de cartão salvo ficou com quatro botões compactos
  (`apagar` / `dados` / `exportar` / `voltar` ou `não`).
- **Validação:** `pio test -e native` 78/78; `pio run -e cyberdeck` OK; firmware
  **1.6.8** gravado por OTA.

### v1.6.9 — NFC: emular cartão salvo com o NDEF real

- **Truque:** ao escolher um cartão NTAG salvo/importado em `Emular cartão NFC`
  (`trocar cartão`), a emulação Type 4 passa a anunciar o NDEF que está no dump
  do cartão (TLV `03` a partir da página 4), em vez de usar o texto/URL/contato
  digitado em `Gravar NTAG`. A tela mostra a prévia do conteúdo do cartão.
  Cartões sem NDEF ou não-NTAG continuam usando o NDEF digitado.
- Fecha o ciclo exportar → importar → emular: o cartão lido uma vez pode ser
  emulado depois só pelo UID e conteúdo guardados.
- `ndef.h`: novos `decodificaMensagem()`, `extraiMensagem()` (TLV da página 4,
  tamanho curto/longo, pula TLVs de lock/memória/NULL) e `decodificaCartao()`;
  o detalhe do cartão salvo também usa `decodificaCartao()` (antes varria o dump
  desde o offset 0 e podia confundir o UID com TLV).
- `nfc_ataques.h`: emulação T4T aceita NDEF maior que 253 bytes (buffer de
  1 KB); o CC passa a anunciar o tamanho real do arquivo quando necessário.
  Testes novos em `test_ndef` e `test_nfc_ataques` (NDEF de 700 bytes em blocos
  de 84 bytes do MLe).
- **Validação:** `pio test -e native` 80/80; `pio run -e cyberdeck` OK; firmware
  **1.6.9** gravado por OTA.

## Organização didática, ataques IR e HTML — v1.7.0 (2026-12-28)

- **Rede:** abre Wi-Fi ou Bluetooth. Wi-Fi separa ver redes, conectar, criar rede
  falsa e ataques; Bluetooth separa ver aparelhos e ataques. Os nomes dos ataques
  dizem o efeito (desconectar aparelhos, criar redes falsas, ver redes procuradas,
  capturar dados de acesso e mostrar notificações), deixando os termos técnicos
  para os detalhes. Voltar e NEXT/OK acompanham a nova hierarquia.
- **NFC:** agrupado em Ler cartões, Cartões salvos, Criar e emular e Ataques NFC.
  Darkside aparece como Descobrir chaves de acesso; Gen1a como Trocar a
  identificação. A leitura voltando dos cartões salvos retorna à lista; resultados
  de gravação/emulação retornam a Criar e emular.
- **IR:** agrupado em Aprender comando, Comandos salvos e Ataques IR. Comando salvo
  tem Repetir. Ataques reúne Descobrir comandos NEC (endereço editável, 256
  comandos, início/parada e parada ao sair), Bloquear controles e Desligar TVs.
  `ir_tv.h` substitui as 132 combinações NEC genéricas por códigos conhecidos de
  Samsung, LG, Sony, Philips e Panasonic; gera NEC, SIRC 12 bits, RC5 e Panasonic
  48 bits e escolhe portadora de 36–40 kHz no RMT. A lista é deliberadamente curta
  e não promete cobrir todos os modelos.
- **HTML no pendrive:** `.html`/`.htm` oferece Ver página e Ver código. `html_view.h`
  converte títulos, parágrafos, quebras, listas, texto pré-formatado, separadores e
  entidades em linhas com estilo; scripts, estilos e comentários não aparecem.
  Não executa JavaScript nem busca recursos externos. O original usa até 32 KB em
  PSRAM e a página usa um buffer limitado adicional; no máximo 64 páginas, com
  anterior/próxima e aviso de conteúdo limitado. Preparação, desenho, heap/PSRAM e
  liberação têm log serial.
- **Ajustes:** somente Atualizar (OTA) e Monitor WiFi. Informações de memória e
  autonomia continuam disponíveis pelo endpoint de estado e pelo log, sem ocupar
  o menu.
- **Validação:** 91/91 testes nativos, incluindo 5 vetores de `test_ir_tv` e 6 de
  `test_html_view`; `pio run -e cyberdeck` OK. Firmware 1.7.0 gravado pelo AP OTA,
  resposta `GRAVADO 1723920 bytes` e MD5 `36c1ad2c7e3a76f4e22d59543e6c48fb`
  conferido. Após o reinício, o Monitor WiFi respondeu `/estado` com `v=1.7.0`,
  heap livre de 168112 bytes e PSRAM livre de 7503620 bytes. **Falta a validação
  física/visual dos menus novos, HTML em FAT/exFAT e emissão IR nos aparelhos-alvo.**

---

# HANDOFF ATUAL — onde o projeto parou (2026-12-28)

## 1. Estado resumido

- O CyberDeck está ligado e rodando **firmware 1.7.0**. A gravação foi feita pelo
  AP `CyberDeck_OTA`, com resposta `GRAVADO 1723920 bytes`, MD5 conferido e reinício.
- O Monitor WiFi foi aberto novamente depois do boot e respondeu `GET /estado` com
  `v=1.7.0`. Na última leitura: heap livre **168104 bytes**, PSRAM livre
  **7503652 bytes**, `ciclos=24`, `pen=1`, `csv=400`.
- O firmware compila e os **91 testes nativos passam**. O ponto pendente é a
  validação visual/física das mudanças; não há teste nativo vermelho conhecido.
- O trabalho está **não commitado**. Há alterações deste lote e alterações anteriores
  do outro agente (até a 1.6.9). Preservar tudo; não usar reset/checkout/stash para
  limpar o diretório.

## 2. Artefato gravado

- Fonte da versão: `firmware/src/sistema.cpp` com `#define VERSAO "1.7.0"`.
- Binário: `firmware/.pio/build/cyberdeck/firmware.bin`.
- Tamanho: **1723920 bytes**.
- MD5: **`36c1ad2c7e3a76f4e22d59543e6c48fb`**.
- Build final: RAM estática **32,0%** (104704/327680 bytes); flash **25,9%**
  (aprox. 1,70 MB de 6,55 MB).

## 3. O que a 1.7.0 mudou

### Rede e Bluetooth

- Início → Rede abre **Wi-Fi** ou **Bluetooth**.
- Wi-Fi: **Ver redes próximas**, **Conectar a uma rede**, **Criar rede falsa
  (Evil Twin)** e **Ataques Wi-Fi**.
- Ataques Wi-Fi: **Desconectar aparelhos**, **Criar várias redes falsas**, **Ver
  redes procuradas** e **Capturar dados de acesso**. As telas internas explicam o
  efeito sem depender dos nomes Deauth/Beacon/Probe/Handshake.
- Bluetooth: **Ver aparelhos próximos** e **Ataques Bluetooth**, com notificações
  Fast Pair ou de várias marcas. O hardware continua limitado a BLE e Wi-Fi 2,4 GHz.

### NFC

- Menu principal: **Ler cartões**, **Cartões salvos**, **Criar e emular** e
  **Ataques NFC**.
- Ataques: **Descobrir chaves de acesso**, **Copiar um cartão salvo** e **Trocar a
  identificação** (Gen1a). Os motores NFC da 1.6.9 foram preservados.
- Os retornos de leitura e gravação foram ajustados para voltar ao menu de origem.

### Infravermelho

- Menu: **Aprender comando**, **Comandos salvos** e **Ataques IR**.
- Um comando salvo pode ser repetido. Ataques: **Descobrir comandos**, **Bloquear
  controles** e **Desligar TVs**.
- Descobrir comandos percorre os 256 comandos NEC de um endereço editável, com
  início/parada e parada ao sair da tela.
- `firmware/src/ir_tv.h`: códigos conhecidos de Samsung, LG, Sony, Philips e
  Panasonic; NEC, SIRC 12 bits, RC5 e Panasonic 48 bits; portadoras de 36–40 kHz.
  A lista tem 5 códigos e precisa ser ampliada somente com vetores conhecidos/testados.
- Só uma transmissão IR deve ficar ativa; sair da tela desliga o RMT TX.

### Pendrive e HTML

- `.html`/`.htm` agora oferece **Ver página** e **Ver código**.
- `firmware/src/html_view.h` faz parsing sem DOM: títulos, parágrafos, quebras,
  listas, pré-formatado, separadores e entidades. Scripts, estilos e comentários são
  ignorados; não executa JavaScript nem busca recursos externos.
- Limite de entrada: **32 KB**. Página renderizada em buffer PSRAM adicional,
  no máximo **64 páginas**, com anterior/próxima e aviso de conteúdo limitado.
- `firmware/src/conteudo_pendrive.h` faz layout/paginação, mantém estilo em linhas
  quebradas, libera os buffers ao sair e loga preparação, desenho, heap e PSRAM.
- A sessão USB continua curta porque IO19/IO20 são compartilhados com a tela.

### Ajustes

- A tela tem somente **Atualizar (OTA)** e **Monitor WiFi**.
- Versão/memória/autonomia seguem disponíveis por logs e `/estado`; teste de toque e
  reiniciar foram retirados desse menu.

## 4. Arquivos deste lote e testes

- Novos: `firmware/src/html_view.h`, `firmware/src/ir_tv.h`,
  `firmware/test/test_html_view/test_html_view.cpp` e
  `firmware/test/test_ir_tv/test_ir_tv.cpp`.
- Integração principal: `firmware/src/sistema.cpp` e
  `firmware/src/conteudo_pendrive.h`.
- `test_html_view`: 6 casos (tags, entidades/UTF-8, listas, pré-formatado,
  scripts/estilos/comentários, malformado e truncamento).
- `test_ir_tv`: 5 casos (tabela, equivalência NEC, Sony, RC5 e Panasonic).
- Suíte completa: **17 suítes, 91/91 casos**. `git diff --check` limpo.

Comandos para repetir:

```sh
cd /mnt/dados/CyberDeck/firmware
~/.platformio/penv/bin/pio test -e native
~/.platformio/penv/bin/pio run -e cyberdeck
md5sum .pio/build/cyberdeck/firmware.bin
```

## 5. OTA e Monitor — procedimento que funcionou

### Atualizar pelo AP (caminho usado na 1.7.0)

1. No aparelho: **Ajustes → Atualizar (OTA)**.
2. Conectar o PC ao Wi-Fi `CyberDeck_OTA` e permanecer nele durante todo o envio.
3. O endpoint fica em `http://192.168.4.1`. O PC pode trocar de rede sozinho se o
   usuário demorar; quando isso aconteceu, o upload expirou e a 1.6.9 continuou.
4. Envio que funcionou:

```sh
cd /mnt/dados/CyberDeck/firmware
MD5=$(md5sum .pio/build/cyberdeck/firmware.bin | cut -d' ' -f1)
curl -F "f=@.pio/build/cyberdeck/firmware.bin;type=application/octet-stream" \
  "http://192.168.4.1/update?md5=$MD5"
```

5. Esperar `GRAVADO ... - reiniciando`. Depois reconectar o PC à rede normal.
6. No aparelho, abrir **Ajustes → Monitor WiFi** outra vez para confirmar `/estado`.

### Monitor WiFi

- Só existe servidor enquanto a tela **Monitor WiFi** está aberta.
- O IP atual observado é **192.168.1.138**, mas é dinâmico; preferir o IP mostrado
  na tela. Neste PC, `cyberdeck.local` não resolveu, enquanto o IP respondeu.
- Leitura: `curl http://192.168.1.138/estado` e `/log`.
- `POST /update` pelo modo estação exige a chave provisionada em `/wifi`. A tentativa
  sem chave foi recusada antes de gravar. A chave não está no repositório.
- Pelo AP `CyberDeck_OTA`, o update acima funcionou sem a chave do modo estação.

## 6. Cartão e tag que vieram com o PN532

- Os dois itens do kit foram identificados anteriormente na placa como
  **MIFARE Classic 1K**, NFC **13,56 MHz**, **ISO 14443-A**. Cartão e tag/chaveiro
  mudam o formato físico, não a tecnologia.
- Memória de 1 KB em 16 setores, protegidos por chaves. Servem para ler dados,
  testar chaves, estudar segurança e testar cópia em equipamentos próprios.
- Destino MIFARE comum: dados podem ser copiados, UID permanece o do destino.
  Destino Gen1a: permite também trocar/copiar o UID quando o desbloqueio funciona.
- Eles não são NTAG. Para criar etiquetas físicas de link/texto/contato para o
  celular, comprar **NTAG213 ou NTAG215**.
- A emulação Type 4 pode ser testada sem etiqueta física: configurar link/texto/
  contato em **Criar e emular → Gravar etiqueta**, voltar, abrir **Emular cartão**
  e encostar o celular.
- Se não houver catraca/cartão MIFARE real para testar, os itens do kit são amostras
  de laboratório; o uso cotidiano com celular depende de NTAG ou da emulação.

## 7. Validação que falta — próxima sessão começa aqui

1. **Navegação visual:** conferir todos os menus novos na 1.7.0 por toque e NEXT/OK;
  voltar de cada submenu; observar se Wi-Fi/BLE/IR param ao sair das telas ativas.
2. **HTML real:** colocar no pendrive um HTML pequeno com acentos/listas e outro
  perto de 32 KB; abrir Ver página/Ver código, páginas anterior/próxima e voltar.
  Repetir em FAT e exFAT se disponíveis. Medir logs, heap/PSRAM antes/depois e verificar
  watchdog, fluidez e liberação de memória. O valor `csv=400` observado no Monitor
  também deve ser conferido com o pendrive antes de confiar no log de autonomia.
3. **IR físico:** aprender/repetir um comando; descobrir comandos NEC com início/
  parada; bloquear somente um controle de laboratório; testar os códigos de TVs nos
  aparelhos autorizados. Confirmar emissão pela câmera do celular e comportamento do
  receptor. Os 5 códigos não cobrem todos os modelos.
4. **NFC visual:** conferir a nova navegação com o cartão e a tag MIFARE; os motores
  de leitura/gravação/emulação não foram reescritos neste lote.
5. **Depois do QA:** revisar o diff inteiro (inclui o trabalho do outro agente),
  decidir o agrupamento dos commits e registrar qualquer correção adicional.

**Ponto exato de parada:** 1.7.0 compilada, testada em host, gravada e confirmada
pelo Monitor WiFi. Aguardando QA visual/físico de menus, HTML no pendrive e IR.

## Correções da auditoria aprovada — integradas à 1.8.0 (2026-12-28)

- **S1:** o callback EAPOL não desenha mais pela tarefa Wi-Fi. Ele marca `hsSujo`;
  o loop principal faz o redraw, evitando corrida no framebuffer, vetor de botões e SPI.
- **S3:** `armazenamento_usb.h` ganhou troca com `.tmp`/`.bak` e restauração. Credenciais
  não apagam mais o original antes da troca; gravações de cartões NFC, exportações e
  controles IR usam `usbGravaAtomica`. Em erro, o temporário/backup fica preservado.
- **S4:** a fila de handshakes usa uma sessão USB por lote. Só remove um quadro depois
  de gravá-lo; falha mantém o restante e tenta novamente após 2 s.
- **S5:** `escreveRegistro` exige `cap >= FIXO + dumpN`; teste com buffer curto e
  canários adicionado.
- **S6:** `ProgressoHandshake` acumula M1–M4/PMKID por par `(STA, BSSID)`. Ao trocar
  de cliente/rede, zera o progresso anterior. Teste nativo cobre a troca.
- **S7:** emulação NFC diferencia espera de falha. Três erros ao configurar/iniciar
  o modo alvo param a operação e mostram que o PN532 não iniciou o modo cartão.
- **S9:** BLE multi-marca usa vetores públicos identificados: Apple Continuity
  (AirPods/AirPods Pro/Max/Beats Flex), Samsung EasySetup Watch, Microsoft SwiftPair
  com nome ASCII e Google Fast Pair com IDs correspondentes aos rótulos. O anúncio
  Apple omite flags para caber em 31 bytes. Testes fixam os bytes dos modelos.
- **S10:** Sony SIRC envia 3 quadros com 25 ms entre eles; códigos completos mantêm
  130 ms de intervalo. A tela mostra o código realmente emitido.
- **Fora do escopo aprovado:** S2 (autorização de `/wifi`) e S8 (timeout USB) não foram
  alterados.
- **Integração paralela:** o outro agente adicionou `personagem_frames.h` e a máscara
  N3 animada, elevando o flash para cerca de 2,37 MB; esse aumento não veio das correções.
- **Validação:** 93/93 testes nativos e `pio run -e cyberdeck` verdes. RAM estática
  32,0%; flash 36,2% na build da auditoria. Depois, uma build paralela mais recente
  da 1.8.0 (3030704 bytes, MD5 `a95bd83b16f7fad8d02bce81cdef0148`) foi enviada pelo
  AP OTA e respondeu `GRAVADO ... - reiniciando`. Aguardando confirmação pelo Monitor
  após o boot e QA físico das correções.

## Blackjack — 1.9.0 (2026-12-28)

- 6º cartão da tela inicial. Regras puras em `blackjack.h` (teste em `test/test_blackjack`), tela em
  `tela_blackjack.h`, sem nenhuma imagem: cartas e figuras são desenhadas por código em RGB565.
- Custo: 3,4 KB de flash e 64 bytes de RAM estática.
- Regras: 1 baralho novo por mão, banca para em todo 17, blackjack paga 3:2, dobra só com 2 cartas, sem dividir
  nem seguro. Fichas e recorde ficam na NVS (`blackjack`), gravados só no fim da mão; quem zera ganha 1000.
- Falta validar na placa: toque, NEXT/OK e o ritmo das cartas (`BJ_RITMO`, 380 ms).

## Rede local: MAC aleatório, ARP/MITM e DNS — 1.11.0 (2026-12-29)

- Entrada em **REDES → Wi-Fi → Conectar a uma rede**. Depois de `CON_OK`, a própria tela mostra SSID, IP, MAC e **Testes na rede local**. A conexão também permanece ao navegar entre menu Wi-Fi, lista e detalhe; a lista marca **conectada** e o detalhe mostra o IP. Sair do subsistema ou abrir outro ataque/AP desconecta.
- O detalhe da rede oferece **Evil Twin**, **Deauth**, **Pixie Dust** e **Conectar**. Usa credencial do cofre, conecta rede aberta ou abre o teclado com SSID preenchido. Uma senha manual que conecta entra no cofre sem duplicar uma senha já conhecida.
- **Pixie Dust** abre a captura WPS passiva existente, filtrada pelo BSSID e fixa no canal da rede escolhida. Não é uma sessão WPS ativa nem quebra a chave na placa; M1/M2 são salvos para análise no PC.
- Toda nova sessão STA/AP recebe MAC localmente administrado, unicast e aleatório via `esp_random()`, sem OUI Espressif, NVS ou alteração de eFuse. Cobre scans, conexão manual, Evil AP e OTA/Monitor. Falha de `esp_wifi_set_mac()` impede a sessão.
- O módulo aceita um alvo IPv4 unicast na mesma sub-rede, resolve alvo/gateway com ARP e exige confirmação. Envenena somente o par alvo ↔ gateway a cada 2 s, reencaminha IPv4 e responde seletivamente DNS UDP A/IN do domínio configurado. Outros nomes seguem adiante.
- Ao parar/sair/desconectar ou iniciar OTA pelo cabo, envia três restaurações ARP bidirecionais com os mapeamentos reais, restaura o callback original do `esp_netif` e libera a fila. Sem captura de credenciais, descriptografia HTTPS ou persistência dos campos.
- Implementação: `wifi_mac.h`, `rede_mitm.h` e integração em `sistema.cpp`; testes em `test/test_rede_mitm`.
- Validação local: **105/105 testes nativos**, `pio run -e cyberdeck`, RAM estática 105.040 B (32,1%) e flash 1.713.788 B (26,2%). Code Review e Pentest independentes aprovados após correção da corrida no teardown e do redraw no timeout.
- **Falta QA físico:** nenhuma porta serial estava disponível. Gravar e testar em rede isolada WPA2 e aberta com um alvo autorizado: conectividade durante forwarding, DNS falso apenas no domínio escolhido, MAC novo por sessão e restauração ao parar/sair/derrubar Wi-Fi. O driver Ethernet interno foi conferido estaticamente, mas o ataque ainda não foi comprovado na placa.

## MCP read-only no Monitor WiFi — 1.12.0 (2026-12-29)

- `POST /mcp` no mesmo `WebServer` do Monitor/OTA. Streamable HTTP **stateless**: JSON único, sem SSE, sessões, tarefa extra ou dependência externa. `GET /mcp` responde 405.
- Métodos: `initialize`, `notifications/initialized`, `ping`, `resources/list`, `resources/read`, `tools/list` e `tools/call`.
- Resources: `cyberdeck://status`, `cyberdeck://redes`, `cyberdeck://mitm/status` e `cyberdeck://logs/bateria.csv`.
- Tools: `device_status`, `wifi_scan`, `wifi_scan_results`, `logs_read` e `mitm_status`. Não há start/stop de ataques nem OTA pelo MCP. `wifi_scan` é assíncrono e só roda no Monitor em modo estação.
- Limites: corpo 4 KB; resposta 8 KB + dados 2 KB em uma alocação PSRAM de 10 KB, liberada ao responder. Redes paginam até 10 itens; logs até 1024 bytes por `offset`/`limit`. A fatia do log é copiada de blocos do pendrive, sem montar o arquivo inteiro em RAM. Offsets grandes ainda percorrem o CSV desde o início.
- Identificação independente do MAC aleatório: hostname DHCP `cyberdeck`, mDNS `cyberdeck.local` e serviço `_mcp._tcp` com TXT `path=/mcp` e versão. `/estado` inclui `"id":"cyberdeck"`. O guia completo de OTA/descoberta/MCP para agentes está em `AGENTS.md` (227 linhas).
- Host aceito: IP local ou `cyberdeck.local` (com/sem `:80`). `Origin`, se presente, tem que corresponder ao Host. Com chave provisionada no modo estação, exigir `Authorization: Bearer <chave>`; sem chave, o MCP read-only fica aberto na rede local. `/wifi` no modo estação agora também exige a chave atual em `?key=` antes de alterar NVS.

### Chamada local

```sh
# Se houver chave, acrescente: -H "Authorization: Bearer SUA_CHAVE"
curl -s http://cyberdeck.local/mcp \
  -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"curl","version":"1"}}}'

curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","method":"notifications/initialized"}'

curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"device_status","arguments":{}}}'

curl -s http://cyberdeck.local/mcp -H 'Content-Type: application/json' \
  -d '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"wifi_scan_results","arguments":{"offset":0,"limit":10}}}'
```

- Validação local: **114/114 testes nativos**, incluindo 9 MCP; `pio run -e cyberdeck`. RAM estática 105.072 B (32,1%) e flash 1.723.720 B (26,3%). Code Review, Pentest e QA de código aprovados após correções de BSSID, terminação NUL, Host e `/wifi`.
- **Falta QA físico:** endpoint com Monitor aberto, Bearer/Host, corpo >4 KB, scan durante STA, paginação real de redes/CSV e `/log` legado. Sem placa/serial nesta rodada.

## Calibração de bateria por tempo — 1.13.0 (2026-12-29)

- **Ajustes → Bateria e calibração**: iniciar/reiniciar uma carga cheia, validar ou descartar a duração pendente após reboot. Só entram na média descargas confirmadas entre 5 min e 7 dias.
- NVS guarda ativo/início, última duração, média e as últimas três descargas. `ciclos` continua contando boots e não é tratado como descarga completa.
- Com média válida e ciclo ativo, a home mostra `~NN% = 100 × (1 − decorrido/média)`. Sem calibração/ciclo mostra `--`; uma leitura válida do divisor futuro no IO4 continua tendo prioridade.
- `/estado` e `device_status` incluem `bat_pct`, `bat_media_s`, `bat_n` e `bat_cal` (`0=parado`, `1=medindo`, `2=pendente`). O CSV acrescenta `bat_pct` como quinto campo; linhas antigas não são reescritas.
- Procedimento completo para usuário/agentes em `AGENTS.md` (242 linhas, abaixo do limite de 500).
- Validação local: **117/117 testes nativos**, 3 novos de bateria; `pio run -e cyberdeck`. RAM estática 105.104 B (32,1%) e flash 1.726.324 B (26,3%).
- OTA pelo AP respondeu `GRAVADO 1795888 bytes, MD5 058356ca00fc5b9099d0a133ea13abf0 - reiniciando`. A confirmação da versão ativa e do MCP após o boot ainda é necessária.
- Falta QA físico da persistência e das três telas/estados antes de confiar na estimativa. A porcentagem por tempo permanece aproximada e não mede carga durante o carregamento.

## Jogo Do Zero ao Milhão — 1.14.0 (2026-12-29)

- Porte do protótipo `design/milhao/` (fonte da verdade). Regras em `src/milhao.h`, telas em `src/tela_milhao.h`, ligação e sessão USB em `sistema.cpp` (`milLe`, `milAbre`, `milGrava`, `milToca`).
- **Só existe com pendrive**: a home mostra o 7º cartão quando `penLinhas == 1` (a fileira de baixo vira Ajustes, 21 e Milhão). Tirou durante a partida: após 2 leituras (~2 s) volta à home. Perde só o dia em andamento.
- `/cyberdeck/jogos/milhao.txt` (11 KB: textos, desenhos, números) vai embutido no firmware, que o grava no pendrive ao espetar (junto do log de bateria) ou ao abrir o jogo, se faltar ou estiver diferente (`milPoe`); `milhao.sav` tem 704 B com versão e soma. Nada em NVS. ~19 KB de PSRAM só enquanto o jogo está aberto.
- Cada acesso ao pendrive para a tela (IO19/IO20 divididos), por isso salva só ao começar, fechar o dia e sair. Ordem de leitura: `.sav`, `.sav.bak`, `.sav.tmp`. Erro de leitura nunca oferece "começar" por cima do jogo existente.
- A fonte do aparelho não tem Á, É, ô, â e `largura()` vale zero para elas: o jogo usa `letras()`/`larg()` próprios. Sem vinheta nesta tela.
- Validação no PC: regras idênticas ao HTML em 9.600 dias; 64 mil toques comparados quadro a quadro com o HTML, sem diferença; 36 quedas de energia simuladas no salvamento sem perder o jogo; 60 casos de pendrive vazio/arquivo cortado/estragado/antigo com falha no meio, sempre refeito sem tocar nos outros arquivos; 121/121 testes nativos; build ok. RAM estática 105.120 B (32,1%), flash 1.781.448 B (27,2%; +55 KB, 11 deles do arquivo embutido).
- **OTA:** enviado junto com as mudanças anteriores; resposta `GRAVADO 1795888 bytes, MD5 058356ca00fc5b9099d0a133ea13abf0 - reiniciando`.
- **Falta na placa após o boot:** confirmar a versão ativa; cartão aparecer/sumir, tempo real de abrir/salvar, precisão do toque em comprar/vender (botões de 43 px, um em cima do outro) e NEXT/OK.

## Correção MCP initialize — 1.14.1 (2026-12-29)

- Na 1.14.0, `initialize` retornava o JSON correto seguido de bytes de memória. Causa comprovada: o builder interno não terminava `dados` com NUL antes de `mcp::resultado`, que lê texto até o terminador.
- `mcp::initializeJson()` agora produz e termina esse JSON. Todos os demais produtores foram varridos: `snprintf`, literais ou NUL explícito.
- Regressão preenche o buffer com `0xA5`, exige NUL no fim, `strlen == n`, JSON exato e envelope sem bytes extras. **122/122 testes nativos**, build, Review, Pentest e QA de código aprovados.
- RAM estática 105.120 B (32,1%); flash 1.781.564 B (27,2%). Binário OTA com 1.807.168 B e MD5 `dda23c0da0cd75b29a782aee81b5e85b`.
- Correção física confirmada na 1.14.2: `initialize` autenticado veio limpo, sem bytes após o JSON, com `serverInfo.version=1.14.2`.

### Milhão: mercado novo no protótipo (2026-12-29, ainda fora do firmware)

- `design/milhao/` ganhou o mercado "caminhão e prateleira" (tocar em cima compra, embaixo vende, segurar repete), produto que estraga (flores 3 dias, sorvete 4, metade no calor), oferta do dia e sombra do que a missão pede. Missão de entrega agora paga sozinha.
- **O firmware 1.14.0 segue com o mercado e as regras antigas.** Não rodar `exporta.js` antes de portar: o gabarito do teste nativo passaria a cobrar as regras novas.
- Para portar: `lote`, `oferta` e `viu` entram no save (nova versão), `trataToque()` precisa repetir enquanto o dedo está na tela, só neste jogo.

## MAC persistente para IP estável — 1.14.2 (2026-12-29)

- O Monitor mudava de IP porque cada sessão recebia outro MAC. Agora `wifi_mac.h` gera um MAC localmente administrado/unicast uma única vez e salva em NVS (`wifimac/mac`), reutilizando em STA/AP, reboots e OTAs.
- Primeiro uso trata namespace inexistente em leitura como necessidade de gerar. NVS inválida gera outro; falha de gravação ou `esp_wifi_set_mac` bloqueia a sessão sem expor o MAC de fábrica.
- Trade-off intencional: o aparelho fica identificável pelo AP entre sessões. `cyberdeck`, `cyberdeck.local` e `_mcp._tcp` continuam disponíveis. Para IP fixo, reservar o MAC atual no DHCP. Na primeira ativação da 1.14.2 o IP pode mudar uma última vez.
- Build e 122/122 testes nativos; RAM estática 105.120 B (32,1%), flash 1.781.796 B (27,2%). Review, Pentest e QA de código aprovados. OTA concluído e versão 1.14.2 confirmada em `/estado` pelo IP `192.168.1.153`. A reativação manteve o IP `192.168.1.153`. POST sem chave e Host inválido retornaram 401; GET `/mcp` retornou 405. O lote autenticado passou na placa: initialize limpo, ping, device_status, resources/read, mitm_status, logs_read, wifi_scan e resultados com 8 redes.

## Módulo Jogos — 1.15.0 (2026-12-29)

- O 6º cartão da home passa a ser **Jogos** (`JOGOS`, `desenhaJogos()`), com Blackjack e Milhão dentro. A home volta à grade fixa de 6 cartões.
- Blackjack salva em NVS (`blackjack`: fichas e recorde) e aparece sempre. Milhão mora no pendrive e some em ~1 s sem ele; tirado durante a partida, volta para Jogos. "Voltar" dos dois jogos leva a Jogos.
- Feito sobre a 1.14.2 sem alterar MCP/MAC. O Milhão do firmware segue com o mercado antigo.
- 122/122 testes nativos e build aprovados (em cópia separada); RAM estática 105.120 B (32,1%), flash 1.782.072 B (27,2%). Telas conferidas no PC. **Não gravado na placa**; faltam toque, NEXT/OK e aparecer/sumir com o pendrive real.

## Quatro descargas na calibração — 1.15.1 (2026-12-29)

- `bat::HIST_N` passou de 3 para 4; a rotação usa `memmove` genérico. A média usa as quatro últimas descargas e cada nova substitui a mais antiga.
- Tela mostra as quatro durações. `AGENTS.md` orienta quatro ciclos completos antes de confiar na média.
- O histórico NVS com tamanho da versão antiga é descartado no boot por incompatibilidade de tamanho; ainda não havia amostras válidas do usuário.
- Teste cobre a quarta inserção, a rotação na quinta e a média correta. **122/122 testes nativos**; build aprovado, RAM estática 105.120 B (32,1%), flash 1.782.128 B (27,2%).
- OTA da 1.15.1 concluído: `GRAVADO 1807760 bytes`, MD5 `18fce1ca83fbd5db94f3edf9656b6cfc`. Iniciar a calibração física com quatro ciclos completos.

## Logs ao vivo no OTA/Monitor — 1.16.0 (2026-12-29)

- A página HTTP do AP OTA e do Monitor mostra eventos recentes com consulta incremental a cada 1 s, pausa e limpar somente a visualização. Em Monitor com chave, o campo da página envia Bearer para `GET /eventos`.
- `GET /eventos?depois=N` devolve sequência, `millis`, texto, último evento e indicação de eventos sobreescritos. O buffer circular guarda 24 mensagens de 128 bytes em RAM (~3,2 KB), sem persistência em flash e sem senhas/chaves.
- Scan, conexão, início/parada da captura Pixie Dust, M1/M2, contador WPS, gravação e erros alimentam o buffer e continuam na serial. Os eventos do sniffer são emitidos pelo loop principal, sem formatar texto no callback.
- O AP OTA e o Monitor permanecem ativos em Wi-Fi → detalhe → Pixie Dust/WPS, com **Abrir scanner** na tela de origem e retorno sem reiniciar o servidor. No OTA, o scan usa AP+STA e o PC permanece no `CyberDeck_OTA`, sem trocar para SKO.
- Se o alvo estiver em outro canal, o AP OTA acompanha o canal e o PC pode fazer uma reconexão breve ao mesmo SSID; a página informa a queda e retoma. Fora da tela OTA, `/update` e `/wifi` POST são recusados sem interromper scan/captura. Na tela OTA, o upload original permanece disponível e encerra scan/captura antes de gravar.
- O Monitor STA segue suportado. O formulário OTA usa a chave informada na página e uma rotação de chave é aplicada ao voltar ao Monitor.
- Validação local: **126/126 testes nativos**, incluindo rotação, truncamento, escaping JSON, paginação e buffer pequeno. Build `cyberdeck` aprovado; RAM estática **108.416 B (33,1%)**, flash **1.786.900 B (27,3%)**.
- Code Review, Pentest e QA de código independentes aprovados. A página real foi servida por mock local e exercitada no navegador: 401 sem chave, eventos autenticados e incrementais, pausa/retomar e limpar.
- O usuário gravou a 1.16.0 pelo AP OTA e reiniciou. `/estado` confirmou `v=1.16.0`, boot novo e Monitor em `192.168.1.153`; a página contém os eventos e `/eventos` sem Bearer retornou 401. Binário final: **1.812.704 B**, MD5 `57f7e0085d5957403497517fa7b9be42`.
- QA físico confirmou página autenticada, eventos chegando enquanto o usuário digitava, scan com **13 redes** e conexão mantida em `SKO` (`192.168.1.153`). Falta validar captura Pixie Dust/WPS, pausa/limpar, reconexão ao mudar de canal e bloqueio de escritas fora da tela OTA.


## Ofensiva completa: captura ativa, recon e MITM — 1.18.0 (2026-12-29)

- **Captura WPA/WPS ativa**: o antigo rótulo passivo "Pixie Dust" virou **Captura WPA/WPS**. Com rede alvo escolhida (BSSID/canal), inicia promíscuo no canal e envia deauth periódico (até 40 tentativas, a cada 400 ms) até obter **M1+M2** ou **PMKID**; depois finaliza sozinha em ~500 ms e para. Sem alvo, continua escuta passiva. A quebra fica no PC (`pixiewps`/`hashcat`).
- Saídas no pendrive: `credenciais/captura_<hex>.pcap`, `credenciais/handshakes.jsonl` (campo `pmkid` para EAPOL), `credenciais/pmkid.22000` (hashcat 22000, uma vez) e a dica do PC na tela. Fila de captura (8 registros) em PSRAM, liberada quando esvazia; gravação continuada uma linha por loop (~25 ms) para não prender o toque.
- Scanner/análise de beacon: SSID/privacidade/WPA/WPA3/PMF/WPS/bloqueio WPS no filtro, badges na lista e aviso de PMF no Evil Twin; filtro de segurança por chip.
- **Pós-exploração (Reconhecimento)** em Wi-Fi conectado: varredura ARP da subrede (até 254 hosts, 24 na tabela em PSRAM), portas TCP das mais comuns (19 portas, socket não bloqueante com timeout curto), banner HTTP (`Server`/`<title>`) nas portas HTTP e consultas mDNS (`_http`, `_https`, `_ssh`, `_smb`, `_printer`, `_workstation`, `_ftp`, `_telnet`) com resposta unicast (bit QU). Lista paginada (4 por página), iniciar/parar/nova busca, liberação de socket/callback ao sair ou desconectar. Grava `recon/scan.jsonl` em PSRAM, uma linha por vez.
- **MITM**: captura HTTP em texto claro (porta 80, POST/GET, Host, caminho, login/senha de formulário) com contador e última URL; log de DNS consultado com marcação de resposta falsa; resumo da sessão em `mitm/sessoes.jsonl` e DNS em `mitm/dns.jsonl`.
- Estação Wi-Fi (`iniciaEstacao`) não bloqueia mais o loop: inicia/cancela em até 15 s e a tela Monitor mostra/cancela a tentativa; removidos atrasos fixos (`delay`) do MITM, toque e botões.
- **Conexão persistente**: sair para telas livres (home, NFC, IR, BT, pendrive, jogos, leitura da rede, teclado) não derruba mais a conexão manual nem o Monitor STA; só encerram ao entrar em rádio exclusivo (OTA/Monitor de outro modo, Evil Twin/AP, deauth/beacon/probes/captura). O Monitor STA também tenta reconectar sozinho por até 15 s e a conexão manual faz o mesmo (retry a cada 3 s) antes de marcar queda. `B_CONECTA` aberto pelo menu apenas mostra a conexão atual ou o formulário, sem apagar SSID/senha; campos só cancelam conexão em andamento.
- **Módulo Leitura da rede** em Wi-Fi → Leitura da rede e na tela de conexão/Monitor: agrupa Reconhecimento, MITM e estado das operações, funcionando com conexão manual ou Monitor STA; volta para a tela de origem.
- **Módulo Ataques na rede** no menu Rede (entre Wi-Fi e Bluetooth): dedicado a ataques com Wi-Fi conectado, exige conexão ativa (ou oferece conectar) e reúne Reconhecimento e MITM; volta para Rede.
- **Latência visível**: Ajustes → Latência da tela e botões (tela `TOQUE`) mostra aquisição do toque, realce, execução da ação, troca de tela, montagem do quadro, envio total e botão físico; o botão "medir tela" força um envio completo. `piscaTroca` reduz o atraso de 8 ms para 2 ms por passo.
- Validação local: **133/133 testes nativos** (novos: 4 recon, HTTP em `rede_mitm`, IE/PCAP/hashcat em `wifi_ataques`), build `cyberdeck` aprovado. RAM estática **105.840 B (32,3%)**, flash **1.801.672 B (27,5%)**. Binário **1.828.224 B**, MD5 `c1f68191898b20f6214e7b5c102ca029`.
- Pendente de validação física: antena, captura ativa WPS/PMKID real, recon/MITM em rede real, calibração de bateria e toque/jogo Milhão.

## Conexão visível e logs no aparelho — 1.17.0 (2026-12-29)

- Home mostra `Wi-Fi: <SSID>` em verde para conexão manual ou Monitor e mantém somente o gráfico de canais, sem os resumos de redes/abertas/BLE/canal cheio. Scanner mostra `Wi-Fi · <SSID>` verde no cabeçalho e `conectada` na linha da rede; detalhe mostra o IP da conexão ativa.
- Conexão manual e Monitor continuam ativos em home/Ajustes/Rede/Wi-Fi. Na 1.17 entrar em outro subsistema encerrava a conexão manual (corrigido na 1.18.0); trocar OTA ↔ Monitor reinicia o servidor no modo correto.
- Pixie Dust mostra os três eventos mais recentes na própria tela, incluindo início/parada, M1/M2, WPS, salvamento e erros. `eventos::recente` tem regressão para buffer parcial e cheio; quadros relevantes e gravação redesenham a tela no loop principal.
- A captura continua **passiva**: não cria sessão WPS nem executa o ataque ativo do OneShot/pixiewps. Sem outro aparelho pareando por WPS, os contadores permanecem em zero. A tela agora explicita essa condição.
- Validação: **126/126 testes nativos**, build, Code Review, Pentest e QA de código aprovados. RAM **108.416 B (33,1%)**, flash **1.787.104 B (27,3%)**. Binário **1.813.024 B**, MD5 `22ab8727e0f95eb353853105a240e789`.
- Falta validar fisicamente a legibilidade da home/scanner, o painel durante captura, a navegação com conexão preservada e a reconexão do Monitor após queda.


## UX e ferramentas conectadas — 1.19.0 (2026-12-29)

- **Base de UI**: `texto_layout.h` separa UTF-8/métricas de fontes e faz quebra por palavras, separadores e caractere apenas como fallback; IP/MAC não quebram. `rede_textos.h` centraliza os textos fixos e o teste garante instruções sem reticências e títulos dentro de 280 px. Componentes padronizam explicação, vazio, erro, confirmação e paginação.
- **Ataques na rede**: duas páginas com Reconhecimento, Serviços expostos, Superfície HTTP, MITM, Monitorar dispositivos e tela disruptiva somente explicativa. Sem Wi-Fi oferece conectar e preserva o retorno. `Leitura da rede` continua disponível e compartilha Reconhecimento/MITM.
- **Serviços expostos**: SSDP/UPnP por 3 s (máx. 16), mDNS com nome/serviço/IP/porta SRV, banners por alvo (120 bytes/800 ms), SNMP v2c→v1 somente GET `sysDescr.0` e MQTT 3.1.1 CONNECT anônimo. Banners/SNMP/MQTT exigem alvo explícito; as comunidades `public`/`private`/`admin` só são testadas nesse alvo. Resultados em quatro por página, detalhe completo e `recon/servicos.jsonl`.
- **Superfície HTTP**: alvo/porta do Reconhecimento, OPTIONS e HEAD na raiz e GET em `/`, `/admin`, `/login`, `/status`, `/config`, `/api`, `/setup`, `/debug`; 2 s por requisição, 150 ms entre chamadas e parada imediata. Mostra status, `Server`, título, `Allow`, redirecionamento HTTPS e tamanho por cabeçalho ou contagem limitada. Grava no mesmo `servicos.jsonl`; não carrega TLS.
- **MITM**: introdução com IP/gateway, campos `aparelho alvo`, `site a redirecionar`, `endereço falso`, validação em português e confirmação com alvo/SSID/risco. Parada usa `MITM_RESTAURANDO`, três rodadas ARP espaçadas no loop e limpeza posterior, sem `delay(1)` nem duplicação do resumo. Reconhecimento/monitor não registram RX enquanto essa restauração está pendente.
- **Monitor**: ARP contínuo com uma varredura a cada 20 ms/endereço e pausa entre ciclos; a primeira passagem cria a referência e as seguintes registram novos aparelhos. Até 24 conhecidos e 16 eventos em PSRAM, `HH:MM` de uptime e `recon/monitor.jsonl`.
- **Recursos/falhas**: uma ferramenta ARP/RX por vez; sockets/callbacks são liberados ao parar, sair ou perder Wi-Fi. Resultados concluídos do Reconhecimento ficam em PSRAM apenas dentro do fluxo Ataques/Leitura para escolher alvos. Queda de Wi-Fi mostra `ver conexão`; pendrive ausente informa `resultado só na tela` e interrompe a fila de escrita sem prender a busca.
- Validação local: **144/144 testes nativos**, incluindo cinco de texto, cinco de serviços/operação e cinco de recon; build `cyberdeck` aprovado. RAM estática **106.064 B (32,4%)**, flash **1.823.412 B (27,8%)**. Binário **1.851.088 B**, MD5 `fc0b0adabd15255c6d55683f0e91b93b`.
- Code Review, Pentest e QA independentes aprovados após correções de concorrência PSRAM, gate de aprendizado ARP e acabamento de UI. Pentest incluiu 400 mil pacotes mutados sob ASan/UBSan sem violações; validação física continua separada.
- Achado pré-existente fora do escopo: `B_REDE=200` colide com IDs de Ataques NFC/IR, descoberta IR e abrir HTML, capturados pelo ramo de redes em `executa()`. Não alterado nesta entrega; correção sugerida para tarefa própria é mover `B_REDE` para 206.
- Pendente de validação física em laboratório autorizado: legibilidade/toque/NEXT/OK, duração e parada das buscas, SSDP/mDNS/banners/SNMP/MQTT/HTTP reais, monitor, pendrive ausente, queda/reconexão e restauração ARP. Permanecem pendentes também antena, captura WPA/WPS ativa, calibração e jogo Milhão.


## IDs, reconexão, Pixie Dust e reconhecimento automático — 1.20.0 (2026-12-29)

- **Colisão de IDs corrigida**: `B_REDE` passou de 200 para 206, acima de `B_ABRE_HTML=205`; `static_assert` protege a separação. Ataques NFC/IR, descoberta IR e abrir HTML deixam de ser capturados pelo ramo de redes.
- **Relato físico tratado**: o usuário informou quedas e necessidade de recolocar credenciais, com conexão intermitente. A tentativa inicial agora faz até três ciclos de 15 s, preservando SSID/senha e informando as novas tentativas no log. Depois de conectar, a conexão manual e o Monitor STA não abandonam mais após 15 s: tentam continuamente com espera progressiva de 1, 2, 4, 8, 16 e 30 s, sem desligar o rádio. O Monitor também usa `WIFI_PS_NONE`. A estabilidade real ainda precisa ser confirmada na placa/rede do usuário.
- **Pixie Dust na tela**: alvo WPS muda o título para `Pixie Dust (WPS)`, mostra início, contadores, `WPS M1`/`WPS M2` e os três eventos mais recentes. M1+M2 de WPS conclui a captura ativa; os quadros continuam em PCAP/JSONL no pendrive e o PIN é calculado no PC com `pixiewps`. Não há cálculo local do PIN no ESP32.
- **Leitura automática**: abrir Ataques/Leitura inicia Reconhecimento sem toque adicional; uma nova varredura ocorre quando o IP muda ou ao sair e retornar ao fluxo. O MITM sugere o primeiro host unicast da subrede, excluindo gateway e CyberDeck, sem sobrescrever o campo nem iniciar ataque.
- `wifi_reconexao.h` tem testes de espera/teto/reset; `wifi_ataques.h` tem teste de progresso Pixie e `rede_mitm.h` tem testes de elegibilidade do alvo.
- Validação local: **147/147 testes nativos** e build `cyberdeck` aprovados. RAM estática **106.688 B (32,6%)**, flash **1.832.948 B (28,0%)**. Binário **1.861.152 B**, MD5 `cc8aa7334505c2c4b9fd8250a7edcbfb`.
- Review, Pentest e QA independentes aprovados após limitar todas as faixas de botões, parear WPS por STA/BSSID, exigir M1→M2 e proteger a fila em PSRAM. Monitor STA agora recusa chave vazia; `/update` e `/wifi` exigem chave atual, a nova chave é obrigatória e a comparação usa XOR. Provisionamentos antigos sem chave devem ser refeitos pelo AP.
- Limitação atual: EAP/WSC fragmentado não é reagrupado; um M2 fragmentado pode ficar incompleto para o `pixiewps` e exige nova captura.
- Pendente de confirmação física: navegação NFC/IR/HTML, estabilidade/reconexão na rede real, captura Pixie/WPS, início automático e sugestão de alvo, além das pendências anteriores de toque, protocolos, bateria, antena e restauração ARP.


## USB, capturas legíveis, home e Monitor — 1.21.0 (2026-12-29)

- **Relato de gravação USB**: o usuário informou falha em jogos e demais escritas. A revisão confirmou que o FatFs exFAT independente usa volume `0:` (o leitor FAT usa `1:` para separar o microSD) e os testes de imagem exFAT passam em escrita, append, remontagem, leitura, remoção e rename. A causa física ainda não foi confirmada sem o aparelho/pendrive do usuário.
- Pendrive agora tem `testar gravação`: cria `/cyberdeck/.teste`, lê e remove, mostrando etapa/código de falha. Isso permite distinguir preparo, escrita, leitura e remoção. A recuperação de `penTravado` tenta encerrar o USB ao reespetar e evita exigir reboot quando o barramento responde.
- **Dados capturados** em Leitura e Ataques: seis categorias (`scan`, `servicos`, `monitor`, `dns`, `capturas`, `handshakes`). Lê por blocos, guarda somente os últimos 16 resumos em PSRAM e mostra quatro por página com detalhe completo. Credenciais aparecem somente na tela local e continuam fora do MCP.
- Home substitui o gráfico de canais por SSID em duas linhas, IP, RSSI, conexão/reconexão, estado USB, Reconhecimento e bateria, atualizada por segundo.
- Monitor usa a conexão manual se a NVS estiver sem SSID e gera uma chave local de 12 caracteres quando necessário, salvando ambos na NVS. A tela mostra IP, eventos e chave, além de Leitura e desligar; o atalho `scanner Wi-Fi` foi removido. Se não houver SSID conhecido, continua orientando provisionamento pelo AP.
- Rodapé `aponte o controle ou o emissor para o aparelho` removido de Infravermelho. Ataques Bluetooth agora se chamam `Jammer BLE (Fast Pair)` e `Jammer BLE (várias marcas)`, deixando explícito que são anúncios BLE; ESP32-S3 não oferece Bluetooth clássico.
- Validação local: **151/151 testes nativos**, incluindo 3 de resumos JSONL e 3 de reconexão/Monitor. Build `cyberdeck` aprovado. RAM estática **106.976 B (32,6%)**, flash **1.838.636 B (28,1%)**. Binário **1.866.960 B**, MD5 `00afac57f38b5dbcddf906553314328c`.
- Code Review, Pentest e QA independentes aprovados no estado final. Monitor STA exige chave; a manual exige 8+ caracteres, `/log` exige Bearer e o upload aceita Bearer ou query legada. NVS só é regravada quando há mudança; a chave local usa estado de 64 bits.
- Pendente físico indispensável: rodar o autoteste USB e informar etapa/código se falhar, confirmar jogos/capturas após reespete, abrir as seis categorias, conferir a home e abrir o Monitor com NVS vazia. Demais pendências anteriores continuam: antena, Pixie/WPS real, MITM/restauração, toque, bateria e protocolos reais.


## BLE estendido, redes salvas e telas operacionais — 1.22.0 (2026-12-30)

- **Relato Bluetooth**: scan vazio e jammers sem resposta. A versão NimBLE instalada documenta entrega por `BLE_GAP_EVENT_EXT_DISC`; a varredura agora usa `ble_gap_ext_disc` com janela/intervalo e `ble_gap_disc_cancel`, mantendo timeout e listagem por sinal. `ble_scan.h` tem teste de unidades de 0,625 ms/10 ms.
- **Redes salvas**: menu Wi-Fi mostra as credenciais existentes, `ativa` com RSSI, `fora de alcance` ou `conectada`; toque conecta usando a senha guardada, inclusive rede aberta. O scan atualiza a disponibilidade, sem apagar SSID/senha durante o fluxo.
- **Conexão contínua**: tentativas iniciais não desligam mais o rádio após três ciclos; manual e Monitor seguem com espera de até 30 s e cancelamento. Monitor mostra `nova tentativa em N s`. Estabilidade física continua pendente de confirmação na rede do usuário.
- **Pixie**: alvo mostra SSID e RSSI, `deauth N/40`, WPS M1/M2 e `sem resposta WPS` após 10 s sem quadros. Probes informa aparelhos únicos e total de pedidos; beacon mostra SSID/canal/beacons.
- **MITM**: botão `dados` na introdução e na tela ativa abre DNS diretamente, com as outras categorias acessíveis pelo retorno. Captura WPA/WPS preserva OTA/Monitor.
- Validação local: **152/152 testes nativos**, agora incluindo `test_ble_scan`. Build `cyberdeck` aprovado. RAM estática **106.992 B (32,7%)**, flash **1.840.100 B (28,1%)**. Binário **1.868.480 B**, MD5 `0d4fd753b381ec939f678545ea4b14a0`.
- Code Review, Pentest e QA independentes aprovados no estado final. O parser usa o layout real EAPOL de 95 bytes e WSC de 26 bytes, Vendor-Type de 4 bytes, replay/nonce/MIC e PMKID passivo. WSC truncado é rejeitado antes da leitura.
- Pendente físico: dispositivos reais no scan BLE, jammers sem travar, conexão de redes salvas com sinal, retenção Wi-Fi prolongada, Pixie/WPS real, USB e demais pendências anteriores.


## Finalização USB e save do jogo — 1.22.1 (2026-12-30)

- `pendrive::termina` aguarda até 7 s pelo fim das tarefas USB, cobrindo o timeout real de 5 s do bulk mais a limpeza. Isso evita marcar `penTravado` durante uma transferência lenta ainda válida.
- `milAbre` e `milGrava` fazem no máximo duas tentativas por abertura/save. A repetição regrava os mesmos bytes por `usbGravaAtomica` (tmp + rename + backup), sem duplicar estado nem alterar o formato do save. Falhas persistentes continuam visíveis na tela e no log por tentativa.
- Code Review, Pentest e QA independentes aprovaram a correção. Suíte: **152/152 testes** e build `cyberdeck`. RAM estática **106.992 B (32,7%)**, flash **1.840.164 B (28,1%)**. Binário **1.868.544 B**, MD5 `c4828b465659f716b32026a22603e593`.
- Pendente físico: abrir/sair/salvar repetidamente no jogo real e confirmar que não é mais necessário reespetar o pendrive. Se a falha persistir, usar o autoteste USB para informar etapa/código.


## MAC AP/STA, captura por cliente e timeouts — 1.22.2 (2026-12-30)

- O MAC base continua único na NVS (`wifimac/mac`) e é aplicado sem alteração à STA. O AP recebe uma cópia com o último byte invertido por `^= 1`; os bits local/unicast são preservados e a base não muda. `wifi_mac_endereco.h` tem teste nativo de diferença, estabilidade e preservação.
- WPA e WPS mantêm quatro progressos estáticos indexados por STA+BSSID. M1 A → M1 B → M2 A conclui A sem apagar B; um quinto par não sobrescreve os quatro ativos. Tela e logs só declaram Pixie pronto quando M1+M2 pertencem à mesma entrada.
- O reconhecimento HTTP trata `EAGAIN/EWOULDBLOCK` como nova espera até dados ou o prazo existente; outros erros encerram o socket. O helper tem teste nativo.
- PMKID só é aceito com o KDE completo de 22 bytes; assinatura com dados truncados permanece ausente e zera o ID no resultado.
- Timeout, recusa de conexão ou EOF sem CONNACK não geram mais itens MQTT `sem resposta`; timeouts SNMP também não entram na lista nem no JSONL. Sem achados, a operação termina como `VAZIO`. CONNACK válido, inclusive recusa com código, continua registrado.
- Validação local: **154/154 testes nativos** e build `cyberdeck` aprovados. RAM estática **107.120 B (32,7%)**, flash **1.840.484 B (28,1%)**. Binário **1.868.864 B**, MD5 `96f9803dcea6d73fbc672a004cbb17d6`.
- Code Review, Pentest white-box e QA em passes sequenciais aprovaram os cinco fixes, sem achados bloqueantes. Não houve OTA nem gravação física.
- Pendente físico: abrir scanner/captura pelo AP OTA e confirmar os dois MACs e o rádio, capturar clientes intercalados, atrasar resposta HTTP, validar PMKID/PCAP no PC e conferir ausência de serviço SNMP/MQTT. Demais pendências da 1.22.1 continuam.


## WPS integral, parada MITM e parser do portal — 1.22.3 (2026-12-30)

- `HS_MAX_DADOS` passou a 1024 bytes. EAPOL maior é descartado antes de progresso/conclusão, gera um evento de erro por captura e nunca entra no PCAP/JSONL. Não há mais `min()` truncador; testes montam PCAP com 600 e 1024 bytes e rejeitam 1025.
- Login HTTP durante MITM usa somente `guardaCredencialMemoria()`, sem abrir USB no encaminhamento. Ao parar, as credenciais MITM ainda não salvas são anexadas na mesma sessão USB do resumo e DNS; `salva=true` só após encerramento sem erro. O buffer de serialização é compartilhado com `credPersiste()`, sem novo buffer permanente.
- `paraConexao()` zera `redeserv::alvoPronto` e `alvoPorta`, impedindo que HTTP/SNMP/MQTT reusem o IP escolhido depois de desconectar ou trocar de rede.
- `montaCorpoPainel()` e seus helpers foram movidos para `portal_parse.h`. A substituição usa `strncmp(p, "{{SSID}}", 8)`, que para no NUL; o teste cobre marcador válido seguido de `{{` no final e escape HTML.
- Validação local: **156/156 testes nativos** e build `cyberdeck` aprovados. RAM estática **108.656 B (33,2%)**, flash **1.840.888 B (28,1%)**. Binário **1.869.264 B**, MD5 `56f738644d126c12291dee50006a5037`.
- Code Review, Pentest white-box e QA em passes sequenciais aprovaram os quatro fixes, sem achados bloqueantes. Não houve OTA nem gravação física.
- Pendente físico: captura WPS real acima de 512 bytes e rejeição acima de 1024, continuidade do MITM com login e gravação na parada, troca de SSID com alvo antigo e abertura do Evil Twin com template parcial no final. Demais pendências da 1.22.2 continuam.


## Reuso do progresso de clientes — 1.22.4 (2026-12-30)

- Cada progresso WPA/WPS guarda `visto`, atualizado por `millis()` a cada quadro do par STA+BSSID. Entradas livres continuam preferidas; com quatro ocupadas, `progressoCliente()` seleciona a de maior idade usando subtração unsigned, inclusive com wrap-around.
- A entrada escolhida passa pelo reset já existente antes de acumular o novo cliente. O quinto cliente não é mais descartado e pode concluir M1+M2; os outros três permanecem intactos. O teste cobre quatro entradas antigas, M1+M2 do quinto e wrap do contador.
- Mudança feita no worktree/branch `fix/1.22.4-captura-clientes`, sobre a base completa 1.22.3. Não houve commit, OTA nem gravação física.
- Validação local: **156/156 testes nativos** e build `cyberdeck` aprovados. RAM estática **108.688 B (33,2%)**, flash **1.841.036 B (28,1%)**. Binário **1.869.424 B**, MD5 `e1bdcb598490138676ac3765aca61277`.
- Code Review, Pentest white-box e QA em passes sequenciais aprovaram a correção, sem achados bloqueantes.
- Pendente físico: sessão longa com mais de quatro clientes incompletos seguida de um novo handshake válido. Demais pendências da 1.22.3 continuam.


## Navegação operacional, toque e autoteste USB — 1.22.5 (2026-12-30)

- A tela MITM ativa separa `parar` de `parar e ver dados`. A saída continua usando restauração ARP assíncrona; antes de `capturas::carrega()`, qualquer resumo/credencial/DNS pendente tem o prazo zerado e é concluído por `cuidaMitmResumo()`. Assim a lista é lida depois da tentativa de gravação da sessão atual.
- `REDE_CAPTURAS`, `REDE_CAPTURA_LISTA` e `REDE_CAPTURA_DET` entraram em `fluxoAlvosRede()`: consultar evidências não libera mais a topologia em PSRAM nem obriga nova varredura ao voltar.
- `botaoEm()` mantém a tolerância vertical de 45 px e prioridade por `dy`, mas desempata pelo menor `dx`; botões adjacentes com o mesmo `dy` não dependem mais da ordem de registro.
- O autoteste USB aprovado usa `PEN_TESTE_OK`, com tela própria e `voltar à lista`. O contador de itens foi movido para o cabeçalho; resultado e contador não ficam mais sob os botões.
- Mudança feita no worktree/branch `fix/1.22.5-operacoes`, sobre a base completa 1.22.4. Não houve commit, OTA nem gravação física.
- Validação local: **156/156 testes nativos** e build `cyberdeck` aprovados. RAM estática **108.688 B (33,2%)**, flash **1.841.288 B (28,1%)**. Binário **1.869.696 B**, MD5 `6444b1a59ceee00bfc94b2af55f82362`.
- Code Review, Pentest white-box e QA em passes sequenciais aprovaram os quatro fixes, sem achados bloqueantes.
- Pendente físico: confirmar que a sessão MITM recém-parada aparece na lista, voltar de capturas sem nova varredura, tocar voltar/atualizar e áreas adjacentes sem troca de comando, e ler o sucesso/contador no autoteste USB. Demais pendências da 1.22.4 continuam.


## Captura compatível e navegação por toque — 1.22.6 (2026-12-30)

- Detalhe da rede habilita `Captura WPA/WPS` somente fora de `SEG_ABERTA` e `SEG_WEP`. WPA3/transição continuam disponíveis e mostram que PMF pode impedir Evil Twin, deauth e captura ativa.
- Todas as chamadas redundantes `acao(..., B_VOLTA)` foram removidas. `telaVazia()` omite ação quando ela é somente voltar, restando o cabeçalho como controle único. `parar OTA` usa o novo `B_OTA_PARA=1218`, fora dos intervalos de itens e com `static_assert`; o handler vai a Ajustes.
- `PEN_TEXTO` tem `anterior` junto de `próxima`, usando `B_MENOS` como HTML. `penTextoPaginasTruncado` sinaliza conteúdo além de 65 páginas; arquivo acima de 32 KB também aparece como `limitado`.
- Capturas, registros, Serviços, seletor de alvos, HTTP, Monitor e Reconhecimento usam três resultados por página. Alvos de Serviços passaram de 23 para 32 px; seletores usam 38 px. Ataques e categorias usam `rodapePagina()` de 38 px, sem botão compacto de 20 px. Handlers usam o mesmo fator de paginação.
- A revisão detectou e corrigiu a primeira escolha de ID 207 para `parar OTA`, que seria capturada pelo intervalo das redes; o valor final 1218 é alcançado pelo `switch`.
- Mudança feita no worktree/branch `fix/1.22.6-ui-seguranca`, sobre a base completa 1.22.5. Não houve commit, OTA nem gravação física.
- Validação local: **156/156 testes nativos** e build `cyberdeck` aprovados. RAM estática **108.704 B (33,2%)**, flash **1.840.548 B (28,1%)**. Binário **1.868.928 B**, MD5 `9f3b87a43aadb4b043e7ed43aec26f83`.
- Code Review, Pentest white-box e QA em passes sequenciais aprovaram os quatro fixes, sem achados bloqueantes.
- Pendente físico: botão de captura ausente em aberta/WEP e disponível em WPA3, aviso PMF, único voltar no toque/NEXT, anterior/limite em textos longos e seleção/paginação nas listas reais. Demais pendências da 1.22.5 continuam.


## Revisão MITM e fluxos operacionais — 1.22.7 (2026-12-30)

- A confirmação MITM mostra alvo, rede, domínio e IP falso em quatro linhas F_P separadas, sem reticências. `paraConexao()` também limpa alvo/IP do MITM ao trocar ou encerrar a conexão.
- A parada com atividade cria resumo pós-parada com alvo, TX, DNS, falsos, HTTP, logins e descartes. A tela mostra `salvando evidências…` enquanto pendente e redesenha ao concluir; erro USB fica visível no aparelho. `sessoes.jsonl` é lido junto de `dns.jsonl` na categoria DNS/MITM, e o parser de resumo tem regressão nativa.
- Todos os atalhos de Leitura/Ataques abrem o hub completo `Operações na rede`; `leituraVolta` preserva a origem no retorno.
- Captura pelo menu oferece `selecionar rede` ou `escuta passiva`. O seletor usa `wifiEscolha=2`, omite aberta/WEP, preenche alvo e retorna à captura; a opção passiva é explícita e não inicia deauth.
- `redeserv::alvoVolta` guarda quem abriu o seletor. Voltar de Banners/SNMP/MQTT/HTTP retorna à ferramenta/tela anterior, em vez do menu geral de Serviços.
- Probes mostra dois registros por página, reutilizando `rodapePagina()`/`B_MAIS` e o buffer existente de 12.
- Revisão adicional evitou sucesso antes do flush e substituiu a quebra automática da confirmação por quatro linhas sem reticências. A mensagem de erro não promete retenção após falha de gravação.
- Mudança feita no worktree/branch `fix/1.22.7-fluxos`, sobre a base completa 1.22.6. Não houve commit, OTA nem gravação física.
- Validação local: **156/156 testes nativos** e build `cyberdeck` aprovados. RAM estática **108.800 B (33,2%)**, flash **1.842.320 B (28,1%)**. Binário **1.870.704 B**, MD5 `46b1263aba1fabfbcc3ce13dbd186557`.
- Code Review, Pentest white-box e QA em passes sequenciais aprovaram os seis fixes, sem achados bloqueantes.
- Pendente físico: conferir quatro campos/erros do MITM e resumo na categoria DNS, origem do hub, captura ativa/passiva, retorno de cada seletor e páginas de Probes. Demais pendências da 1.22.6 continuam.


## Reabertura USB do Milhão e primeira bateria validada — 1.22.8 (2026-12-30)

- Relato físico na 1.22.7 instalada: ao sair/reabrir o Milhão, recorre `não respondeu: reespete`. O log mostra falha de enumeração; a causa eletrônica/lógica exata ainda não foi comprovada.
- `penIniciaSessao()` agora exige que qualquer host anterior tenha terminado antes de reinstalar. Falha de encerramento mostra `USB travou: tente de novo`, sem exigir reboot. Um timestamp compartilhado garante 100 ms de debounce entre liberação e nova instalação, usando subtração unsigned. Aberturas após esse intervalo não atrasam.
- `penTerminaSessao()` e a limpeza após erro registram a liberação. Não houve mudança no formato do jogo salvo nem no acesso a arquivos.
- Bateria: usuário confirmou descarga contínua de **4h33 (16.380 s)**, com o power bank desligando sozinho, e validou a amostra no aparelho. É a primeira amostra da média; não houve reboot/OTA durante a descarga.
- Mudança feita no worktree/branch `fix/1.22.8-milhao-usb`, sobre a base completa 1.22.7. Não houve commit nem OTA nesta etapa.
- Validação local: **156/156 testes nativos** e build `cyberdeck` aprovados. RAM estática **108.800 B (33,2%)**, flash **1.842.412 B (28,1%)**. Binário **1.870.784 B**, MD5 `f977fe9836e66290ddcc249a264dcfcc`.
- Code Review e Pentest aprovados sem bloqueantes. **QA: BLOCKED** até sair e reabrir o Milhão repetidamente na placa, incluindo salvar, fechar e abrir sem retirar o pendrive. Se continuar, registrar a mensagem/etapa e os eventos seriais para separar enumeração de montagem/leitura.
- Diagnóstico serial pelo CH340 (`/dev/ttyUSB0`, 115200, DTR/RTS desligados, sem reset): a primeira janela de 35 s recebeu 0 bytes; a segunda, de 60 s, recebeu 1.162 bytes com 21 avisos `scsi: SYNC CACHE nao suportado; dados serao relidos`. Esse aviso é esperado para este pendrive. Não apareceu `milhao:` nem falha de enumeração no log. O usuário ainda precisa informar se a tela mostrou o erro durante essa captura; por isso o teste não altera o bloqueio de QA.


## Navegação, captura, Monitor, MITM e UI — 1.22.9 (2026-12-30)

- **BLE**: `BT_ATAQUES` agora é origem válida dos dois jammers. Pela serial, Fast Pair abriu/iniciou/parou/voltou (10 anúncios na passagem medida) e multi-marca fez o mesmo percurso (13 anúncios), sem permanecer no menu.
- **WPA/WPS**: removidos `prontoPixie`, a finalização por WPS M1+M2 e toda promessa de `pixiewps` nesse estado. A tela informa que Pixie exige M3 e AuthKey via Reaver/Bully no PC. WPA M1+M2 e PMKID mantêm a finalização. A decisão de progresso foi separada do espaço na fila: oito pendências não bloqueiam handshake posterior; quadros fora da fila são contados e a tela não afirma que a evidência foi salva. Regressões nativas cobrem progresso WPS e fila cheia seguida de M1+M2 válidos.
- **Monitor**: callback de transição redesenha conectando/conectado/erro/queda/reconexão; durante a espera, a contagem atualiza uma vez por segundo. Na placa, conectou em `192.168.1.153`, saiu de `Conectando…` sem redraw forçado e abriu Operações na primeira tentativa.
- **MITM**: a parada entra no resumo, inclusive com falha USB visível. A tela ativa atualiza a cada 250 ms e a fila de oito pacotes drena com orçamento de 4 ms por passagem, com teste de wrap. Após a primeira medição, o orçamento anterior de 2 ms/redraw de 200 ms foi ajustado. Resultado final na tela ativa: **3.205 envios e 119 descartes (3,7%)**; o resumo final marcou 3.233/139 após a restauração. No relato da 1.22.8 eram 161/65 (40,4%), sob outra carga. DNS `lab.test` respondeu `192.168.1.5`, HTTP da gateway respondeu 200 e 30/30 pings foram recebidos. Após parar, `lab.test` voltou a NXDOMAIN e 3/3 pings responderam. O resumo exibiu `falha ao salvar no pendrive: não respondeu: reespete`; a leitura da sessão persistida não foi comprovada porque a enumeração USB continuou falhando.
- **Screenshots/UI**: `fotos.py` reconhece `FOTO 320 240` e usa `reshape(240, 320)`; imagens reais ficaram legíveis. Home mostra `recon: inativo` sem truncamento, não repete `Rede > conectar` e usa verde em cartões prontos. Latência usa `->`. SSID/IP não sobrepõem o primeiro botão de Operações/Leitura. Detalhe separa estado/valor; rede aberta mostrou captura desabilitada. Captura WPA/WPS abriu/iniciou/parou em SKO e apresentou a orientação correta de M3/AuthKey.
- **Senha salva**: mascarada por padrão, com `mostrar senha`/`ocultar senha` em `B_SENHA_MOSTRA=1221` e reset ao trocar de rede/tela. O cofre não carregou credenciais devido ao erro de enumeração USB; a interação física com uma senha real permanece pendente.
- Mudança feita no worktree/branch `fix/1.22.9-navegacao-captura-mitm`, incluindo toda a base não commitada da 1.22.8, e integrada sem commit nem push.
- Validação local: **158/158 testes nativos** e build `cyberdeck` aprovados, repetidos na árvore principal. Code Review e Pentest white-box aprovados no estado final, sem achados bloqueantes. `git diff --check` limpo.
- RAM estática **108.816 B (33,2%)**; flash **1.842.812 B (28,1%)**. Binário **1.871.248 B**, MD5 `e5b6d24ef761d56f97fee9e727f7460d`. Gravação serial CH340 confirmada: `GRAVADO 1871248 bytes`.
- **QA**: aprovados os percursos BLE, transição do Monitor/Operações, resumo/erro USB do MITM, DNS falso, HTTP, ICMP, restauração ARP, screenshots, Home, Latência, detalhe e início/parada da captura. **BLOCKED** para mostrar/ocultar senha com credencial real e para as pendências anteriores não exercitadas. Reaver/Bully com M3/AuthKey, fila cheia física e persistência MITM no pendrive continuam pendentes.
- O aparelho foi deixado na Home, com o Monitor desligado e a captura parada.


## Eventos globais, toque, calibração e RLE — mesma 1.22.9 (2026-12-30)

- **Eventos**: nova tela na Home e em Operações reutiliza o anel de 24 mensagens de 128 bytes. Mostra três por página, uptime, origem, filtros rede/MITM/Wi-Fi/BLE/NFC/IR/USB/erros e detalhe por sequência. `pausar` congela somente a apresentação na sequência atual; aquisição e ataques continuam. Redraw limitado a 250 ms. BLE, IR, NFC e Wi-Fi passaram a alimentar o anel em eventos operacionais seguros, sem segredos ou registros por pacote.
- **MCP**: novo recurso `cyberdeck://eventos` e tool `events_read(depois, limit)`, limitados a oito eventos por chamada para preservar o buffer de 2 KB. O JSON incremental é o mesmo do `/eventos`; credenciais e handshakes continuam fora do MCP. Na placa, recurso e tool retornaram os mesmos seis eventos com `ultimo=6` e `perdidos=false`.
- **Navegação**: primeiro NEXT apenas revela foco âmbar; próximos navegam e OK executa. Menus Wi-Fi, Ataques Wi-Fi, Ajustes e Operações usam até três ações de 48 px por página, separação de 8–10 px e paginação no cabeçalho. Operações ficou em três páginas, incluindo Eventos. Borda passou a `#48484F`; vermelho continua para ataque/risco.
- **Calibração**: Ajustes → Calibrar toque coleta nove alvos em grade 3×3 e duas confirmações independentes, com os quantis da leitura normal e rejeição de contato insuficiente/instável. `toque_ajuste.h` calcula os seis coeficientes por mínimos quadrados com pivoteamento em double; só permite salvar se o erro RMS de confirmação diminuir. NVS `toque/v=1` e `toque/coef`, validados no boot; restauração do padrão e mira ao vivo disponíveis. Primeiro alvo e mira foram exercitados pela serial. Coleta completa com toques reais e primeiro NEXT físico continuam pendentes.
- **RLE**: oito frames do olho passaram de 57.600 B crus para **19.030 B** com pares quantidade/valor. Economia de **38.570 B**, sem framebuffer adicional. Teste independente decodificou e conferiu todos os 57.600 pixels. O modo reduzido avança o decoder inclusive nos pixels ignorados, preservando `div=2`. Olho confirmado na tela do Pendrive.
- Mudança feita no worktree/branch `fix/1.22.9-eventos-toque-rle` e integrada sem alterar o número da versão, sem commit nem push.
- Validação local: **164/164 testes nativos**, incluindo 6 de eventos, 11 MCP, 1 RLE e 2 de ajuste de toque. Build `cyberdeck` aprovado na árvore principal. `git diff --check` limpo.
- RAM estática **109.184 B (33,3%)**; flash **1.813.124 B (27,7%)**. Binário **1.841.712 B**, MD5 `aa757b05238c9f73835aa18a5ad4f5b7`. Gravação serial confirmada: `GRAVADO 1841712 bytes`.
- **Gates**: Code Review e Pentest white-box aprovados. QA físico aprovou lista/detalhe/filtro/pausa de Eventos, recurso e tool MCP, três páginas de Operações, Home, olho RLE, abertura/primeiro alvo/mira da calibração e layouts. **QA: BLOCKED** para coleta completa com toques reais e primeiro NEXT físico. Pendências anteriores continuam registradas.
- O aparelho foi deixado na Home, com o Monitor desligado.


## Navegação composta, logs nos ataques e retorno com estado — mesma 1.22.9 (2026-12-30)

- **Reconhecimento preservado**: `EVENTOS` e `EVENTO_DET` entraram em `fluxoAlvosRede()`. Na placa, Recon concluiu 3 hosts; abrir Eventos e detalhe e voltar para Operações não gerou nova varredura.
- **Pilha de retorno**: `navegacao.h` mantém seis quadros de tela/página/foco/filtro/seleção, cobrindo Eventos, capturas, serviços, alvos, Wi-Fi, BLE, NFC, IR, Pendrive e credenciais. Detalhe empilha; voltar desempilha. Paginação e anterior/próximo atualizam o quadro sem criar nível. Dois testes nativos cobrem restauração completa e limite sem corrupção.
- **Eventos**: detalhe oferece anterior/próximo no filtro atual. QA explícito: página 4 → abrir evento → voltar restaurou página 4 e foco do item. Outra passagem avançou para um evento mais antigo e voltou sem mudar a página.
- **Ações da Home**: `Rede` abre Conectar quando desconectado e Operações quando conectado. Rede e Eventos são botões reais de 48 px, eliminando o texto com aparência de link sem handler.
- **Log durante ataques**: cabeçalho oferece `log` filtrado por MITM/Wi-Fi/BLE/NFC/IR. As transições de leitura não encerram operações. Fast Pair abriu o log e continuou de 1 para 20 anúncios; a parada explícita ocorreu aos 23. Reconhecimento e topologia também permanecem preservados.
- **Calibração**: mira retorna ao estado anterior e resultado retorna à introdução. Descartar trabalho não salvo exige confirmação. Restaurar padrão abriu `restaurar o padrão?`; cancelar preservou os coeficientes. Substituição por nova calibração continua condicionada a melhor erro de confirmação.
- **Transições**: paginação, logs, detalhes e NEXT/OK atualizam imediatamente. Somente mudanças de módulo mantêm `piscaTroca`, agora com a tela de origem explícita.
- Mudança feita no worktree/branch `fix/1.22.9-navegacao-composta` e integrada sem alterar a versão, sem commit nem push.
- Validação local: **166/166 testes nativos**, incluindo 2 de navegação composta. Build `cyberdeck` aprovado na árvore principal e `git diff --check` limpo. Code Review e Pentest white-box aprovados.
- RAM estática **109.232 B (33,3%)**; flash **1.815.572 B (27,7%)**. Binário **1.844.192 B**, MD5 `d1ebd95de119eb0fa9c04bca34e43019`. Gravação serial confirmada: `GRAVADO 1844192 bytes`.
- **QA**: aprovadas ação Rede, continuidade BLE durante o log, preservação do reconhecimento, anterior/próximo, restauração da página 4 e confirmação/cancelamento da restauração. A coleta completa da calibração e o primeiro NEXT físico continuam pendentes, junto das demais pendências anteriores.
- O aparelho foi deixado na Home, com o Monitor desligado.


## Energia, descanso real e desligamento preparado — 1.23.0 (2026-12-30)

- **Diagnóstico confirmado**: a 1.22.9 só baixava o clock e pintava preto; backlight ficava fixo, Wi-Fi usava `WIFI_PS_NONE` e serviços/NVS/USB continuavam no loop. A nova política só descansa na Home após 60 s, sem rádio exclusivo, operações, filas de gravação, USB ou OTA.
- **Painel e loop**: DISPOFF+SLPIN no descanso; SLPOUT, espera de 150 ms e DISPON ao acordar. Redraws ficam suspensos durante SLPIN. CSV/USB e checkpoints periódicos não executam no descanso, evitando os picos antigos de 240 MHz a cada cinco minutos.
- **Conectado/offline**: STA usa `WIFI_PS_MIN_MODEM`, restaurado para `WIFI_PS_NONE` ao acordar e antes de OTA. MCP/log/OTA autorizados acordam antes de scan, USB ou escrita. Offline usa Light sleep com IO40/41; se NimBLE já foi iniciado, usa polling seguro sem Light sleep. No Light sleep só NEXT/OK acordam; no polling o toque também acorda. O primeiro toque/botão só acorda e é retido até soltar.
- **Desligar preparado**: Ajustes → Energia exige confirmação, bloqueia operações/persistências ativas, salva checkpoint e entra em Deep sleep após teardown. Religar exige reset/ciclo de energia; eventos RAM se perdem e Wi-Fi/BLE desconectam.
- **Bateria NVS v2**: `base`, `ult`, `off`, `pen`, `rtc` e `v=2` preservam tempo acumulado, pendência real e intenção. A retomada consome o marcador, não cria falsa pendência e soma o sono RTC somente sem pendência anterior; `pen` preserva a amostra para validar/descartar. Formato antigo continua compatível. Após corte total, o tempo sem energia não é estimado; descarga durante Deep sleep intencional não gera amostra validável e exige nova carga cheia.
- Mudança feita no worktree/branch `fix/1.23.0-energia`, incluindo toda a base não commitada da 1.22.9, e integrada à árvore principal sem commit nem push.
- Validação local: **172/172 testes nativos**, incluindo 6 de bateria e 3 de energia; build `cyberdeck` aprovado e `git diff --check` limpo.
- RAM estática **109.552 B (33,4%)**; flash **1.830.451 B (27,9%)**. Binário principal **1.859.600 B**, MD5 `41f8f3710ff6cc444096fce3ce39b601`.
- Gravação serial CH340 confirmada: `GRAVADO 1859600 bytes`. Após reset, a serial confirmou `sistema: CyberDeck 1.23.0 iniciado`, `nfc 1` e framebuffer em PSRAM. O aparelho foi deixado na Home para QA do usuário.
- **Gates de código**: Code Review e Pentest white-box independentes aprovados após persistir `pen` e reforçar PS_NONE nas reconexões. QA independente aprovou 8/8 aceites de host/código e mediu os textos com as fontes reais.
- **QA físico: BLOCKED** para corrente nos seis estados, SLPIN/restauração, wake sem ação, Modem-sleep/Monitor/mDNS, Light/Deep sleep, retenção PSRAM/toque e retomadas repetidas da bateria na placa. Backlight/PWM depende de circuito com MOSFET, corrente/topologia e GPIO confirmados. Auto Light-sleep conectado depende de PM/tickless na toolchain. As pendências físicas anteriores continuam válidas; nenhuma gravação ou OTA da 1.23.0 foi feita.


## Categorias, PMKID ativo e verificação por dicionário — 1.24.0 (2026-12-30)

- Continuação do trabalho recuperado em `ferramentas-ofensivas-no-firmware-1-23-0.json`, no worktree/branch `feat/ataques-categorias`, preservando toda a base 1.23.0 e os arquivos alheios da árvore principal.
- Ataques Wi-Fi agora separa Interromper/falsificar, Observar clientes e Capturar/verificar. Captura WPA/WPS, deauth, beacon e probes mantêm seus motores e atalhos; os retornos levam à categoria ou ao detalhe de origem.
- PMKID ativo usa auth open-system + association RSN/CCMP/PSK com PMKID dummy, sem deauth, no BSSID/canal escolhidos e com até três tentativas. Só conclui com M1/PMKID do STA local; reutiliza fila PSRAM, PCAP, JSONL e `pmkid.22000`.
- A captura gera `/cyberdeck/credenciais/verif.txt` por PMKID ou M1/M2 com replay/ANonce/SNonce/MIC/EAPOL correspondentes. O dicionário do usuário fica em `dicionario.txt`, uma senha ASCII de 8–63 bytes por linha. LF/CRLF, última linha sem newline, linhas inválidas e blocos de 4 KB são tratados; PBKDF2 é fatiado e a senha fica mascarada e fora dos logs.
- `wsc.jsonl` guarda somente metadados públicos observados. O parser corrige `0x1005` para Authenticator e associa a chave pública `0x1032` a PKE/PKR conforme M1/M2. Captura passiva não produz AuthKey e não habilita Pixie/PIN brute/NULL/default PIN local.
- Correções do scaffolding: IE RSN de um byte de comprimento e versão v1 preservada, PMKID somente na lista RSN, resposta de associação maior que 36 bytes aceita pelo prefixo necessário, leitura FAT/exFAT por offset e senha de 63 caracteres com três linhas sem reticências.
- Validação local: **182/182 testes nativos**, incluindo 20 de Wi-Fi/WPA/WSC e 9 de exFAT; build `cyberdeck` aprovado e `git diff --check` limpo.
- Code Review independente: **APPROVED**, sem bloqueantes. Pentest independente: **APPROVED**, sem bloqueantes, com 450 mil iterações de fuzz ASAN/UBSAN em parsers/cursor/fluxo sem erro. QA independente: **APPROVED em 7/7 aceites de host/código**, zero regressões no escopo.
- Integração local concluída em `/mnt/dados/CyberDeck`, com nova suíte **182/182** e build principal aprovados. RAM estática **109.840 B (33,5%)**; flash **1.847.307 B (28,2%)**. Binário principal **1.876.688 B**, MD5 `cafcb4b0635661a1337a482c114d95fb`.
- Riscos residuais de código: uma retransmissão M1 com replay diferente ou muitos clientes pode exigir nova captura para gerar o alvo MIC auxiliar; PCAP/JSONL permanecem. Cada bloco de 4 KB abre uma sessão USB, então dicionários grandes dependem de medição de throughput no aparelho.
- **QA físico: BLOCKED** para compatibilidade do PMKID com AP real/PMF, captura e persistência completas, FAT32 no pendrive, throughput PBKDF2/USB, navegação/NEXT/OK/Eventos, mostrar/ocultar senha e `wsc.jsonl` com WSC real. A gravação serial posterior está registrada na seção 1.24.1.


## Correções do QA físico e gravação serial — 1.24.1 (2026-12-30)

- A 1.24.0 foi gravada pelo CH340 `/dev/ttyUSB0`: `Wrote 1876688 bytes`, **Hash of data verified**, boot serial `sistema: CyberDeck 1.24.0 iniciado`. Hub/categorias, Capturar/verificar, retornos e erro de dicionário foram exercitados por comandos seriais e screenshots.
- O QA físico encontrou três falhas de apresentação/navegação: faltava `log` em PMKID/dicionário, `verif.txt` ausente parecia evidência PMKID e o botão `log` cobria o título longo. A 1.24.1 adiciona PMKID/dicionário ao filtro Wi-Fi de Eventos, classifica `Dicionario:` como Wi-Fi, mostra `alvo não carregado` e usa o título `Dicionário WPA` com regressão de largura.
- Build 1.24.1: **182/182 testes nativos**, RAM **109.840 B (33,5%)**, flash **1.847.463 B (28,2%)**, binário **1.876.848 B**. MD5 no worktree `3ebd00c41d9f73ec9c70219f63888839`; MD5 após integração e novo build na principal `9817369a515935edccf72bbe9c95ea7b`. Review, Pentest e QA independentes aprovados para o escopo host/código + físico executado.
- A 1.24.1 foi gravada pela serial: `Wrote 1876848 bytes`, **Hash of data verified**, boot `sistema: CyberDeck 1.24.1 iniciado`. O binário final da principal, MD5 `9817369a515935edccf72bbe9c95ea7b`, também foi gravado com hash verificado e boot confirmado. O aparelho foi deixado na Home.
- PMKID em `SKO` (WPA2, canal 9): auth/assoc avançaram até `aguardando M1 com PMKID`; o AP não enviou PMKID em três tentativas, com zero EAPOL. A tela específica de esgotamento e o reset para tentativa 0/3 ao escolher novamente foram confirmados. Nenhuma outra rede foi atacada.
- `log` abriu Eventos com filtro Wi-Fi durante PMKID; voltar mostrou a captura ainda aguardando M1, sem interromper a operação. O estado sem alvo e o cabeçalho final sem sobreposição foram confirmados por screenshot.
- Autoteste do pendrive exFAT aprovado na placa: **gravação, leitura e remoção OK**.
- **QA físico permanece BLOCKED** para PMKID completo/PCAP/JSONL/22000/verif.txt, jornada real do dicionário e mostrar/ocultar senha, FAT32, throughput PBKDF2/USB e APs com PMF/WPA3 ou auth/assoc recusados. `SKO` não forneceu evidência para concluir PMKID.
