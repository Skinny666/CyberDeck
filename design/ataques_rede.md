# Plano de UX/UI — Ataques na rede (Wi-Fi conectado)

Base: v1.18.0, tela 320×240 paisagem, toque resistivo, botões NEXT/OK, paleta
carmim atual. Este plano cobre o módulo **Rede → Ataques na rede** e as
ferramentas que entram nele depois de conectar o Wi-Fi.

Regra de segurança: tudo continua restrito a redes e aparelhos do próprio dono
ou laboratório autorizado. Nada de ataque silencioso, nada de credencial/segredo
no repositório, resultados no pendrive e restauração da rede ao parar.

---

## 1. Princípios de UX

1. **Uma tela responde três perguntas:** o que é, o que preciso, o que vai
   acontecer. O texto didático vem antes do botão de ação.
2. **Uma ação principal por tela.** O botão principal fica sempre no rodapé
   (38–40 px de altura) e muda de rótulo conforme o estado:
   `iniciar busca` → `parando…` → `parar` → `nova busca`.
3. **Sem becos sem saída.** Toda tela tem voltar; vazio e erro sempre oferecem
   a próxima ação (`tentar de novo`, `conectar`, `trocar alvo`).
4. **Nada destrutivo sem confirmação.** Ataques que podem derrubar ou alterar a
   rede mostram alvo + risco em texto claro e dois botões grandes:
   `cancelar` / `confirmar`.
5. **Status nunca só por cor.** Usar cor + palavra (`pronto`, `buscando`,
   `3 achados`, `falhou`). Vermelho (`OLHO`) só para ataque ativo/alerta.
6. **Nada de jargão solto.** Na primeira menção, explicar em português:
   “MITM (interceptar tráfego)”, “SSDP (aparelhos que se anunciam na rede)”.
7. **Toque responsivo.** Nenhuma ação bloqueia o loop; operações longas são
   estado + timeout, com progresso visível e botão `parar` sempre acessível.

---

## 2. Arquitetura de informação

### 2.1 Menu Rede

```
┌────────────────────────────────────┐
│ ‹  Rede                            │  cabeçalho 0..46
├────────────────────────────────────┤
│  Wi-Fi                          ›  │  y=54  h=40
│  Ataques na rede (conectado)    ›  │  y=99  h=40
│  Bluetooth                      ›  │  y=144 h=40
│                                    │
│  Wi-Fi conectado: MinhaRede        │  y=202 (verde) ou
│  Wi-Fi desconectado                │  "Wi-Fi desconectado" (cinza)
└────────────────────────────────────┘
```

- O item **Ataques na rede** fica entre Wi-Fi e Bluetooth, como pedido.
- Sem Wi-Fi conectado ele continua abrindo, mas a tela interna explica e
  oferece `conectar a uma rede`; não é um botão morto.

### 2.2 Tela inicial “Ataques na rede”

Com Wi-Fi conectado:

```
┌────────────────────────────────────┐
│ ‹  Ataques na rede                 │
├────────────────────────────────────┤
│  Wi-Fi: MinhaRede        IP .20    │  y=54..68
│                                    │
│  Reconhecimento (ARP/portas)    ›  │  y=78  h=38
│  Serviços expostos              ›  │  y=120 h=38
│  Superfície HTTP                ›  │  y=162 h=38
│  Interceptar tráfego (MITM)     ›  │  y=204 h=30? ajustar
│  ...paginação: mais 1/2            │
└────────────────────────────────────┘
```

Ajuste de layout para caber sem apertar:

- 4 linhas de 38 px com 4 px de intervalo: y = 76, 118, 160, 202 (fim 240 é
  apertado); usar y = 72, 112, 152, 192 com h = 36 e rodapé `mais 1/2` em
  y=230 apenas quando houver mais itens. Texto de linha: título em `F_G`,
  nenhuma descrição longa dentro do botão (a explicação fica na tela da
  ferramenta). Se precisar de descrição curta, usar duas linhas de 22 px por
  item, no máximo 4 itens por página.
- Ordem por intenção: **Descobrir → Testar → Interceptar → Monitorar →
  Disruptivos**.
- Página 2: `Monitorar dispositivos`, `Ataques disruptivos` (com aviso),
  `Histórico no pendrive` (atalho opcional), e `voltar`.

Sem conexão:

```
┌────────────────────────────────────┐
│ ‹  Ataques na rede                 │
├────────────────────────────────────┤
│  conecte-se a uma rede Wi-Fi       │  F_G, y=74
│  os ataques precisam de conexão    │  F_P, y=100
│                                    │
│  [ conectar a uma rede ]           │  y=132 h=40
│                                    │
│  [ voltar ]                        │  y=198 h=36
└────────────────────────────────────┘
```

### 2.3 Modelo padrão de tela de ferramenta

```
┌────────────────────────────────────┐
│ ‹  Serviços expostos               │  0..46
├────────────────────────────────────┤
│  O que faz: descobre aparelhos     │  y=52, F_P, largura 296
│  que anunciam serviços na rede.    │  y=67, F_P
│  O que precisa: Wi-Fi conectado.   │  y=84, F_P, MUDO
│                                    │
│  [ conteúdo: alvo/status/lista ]   │  y=106..188
│                                    │
│  [ iniciar busca ]                 │  y=198 h=38
└────────────────────────────────────┘
```

- Explicação: no máximo **2–3 linhas** de `F_P` (15 px de passo), largura
  máxima 296 px. Se a frase não couber, encurtar o texto; nunca encolher fonte
  nem cortar instrução com reticências.
- Área dinâmica entre y=106 e y=188; botão principal em y=196–236.
- Se a ferramenta precisa de alvo/campo, o campo vem primeiro (toque abre o
  teclado), depois a explicação do efeito, depois a ação.
- Enquanto roda: linha de progresso (`3 de 24 endereços`) + botão `parar`.
- Ao concluir: resumo (`3 aparelhos encontrados`) + lista paginada (4 por
  página) + `mais` / `nova busca`; log salvo no pendrive é informado em uma
  linha curta.

### 2.4 Confirmação de ação de risco

```
┌────────────────────────────────────┐
│ ‹  Confirmar ataque                │
├────────────────────────────────────┤
│  alvo: 192.168.1.50                │
│  rede: MinhaRede                   │
│                                    │
│  Isso pode derrubar ou alterar a   │  texto didático, 2–3 linhas
│  rede. Use somente na sua rede     │
│  de testes ou com autorização.     │
│                                    │
│  [ cancelar ]   [ confirmar ]      │  y=194 h=40, 148 px cada
└────────────────────────────────────┘
```

- `confirmar` só habilita com alvo válido.
- Cor do `confirmar`: `OLHO`; `cancelar`: `MUDO`.
- Ao sair ou apertar parar, mostrar `restaurando rede…` até terminar.

---

## 3. Texto, quebra de linha e limites

### 3.1 Problema atual

`textoQuebrado()` em `sistema.cpp` quebra por **caractere**:
`"aparelhos que anunciam"` pode virar `"aparelhos que anun"` / `"ciam"`.
Para textos didáticos isso piora a leitura e parece defeito de UI.

### 3.2 Novo helper obrigatório

Criar `textoQuebradoPalavras(const Fonte &f, const char *s, int x, int y,
int maxw, int maxLinhas, int passo, uint16_t cor)`:

- mede cada candidato com `largura(f, trecho)` antes de aceitar a linha;
- quebra preferencialmente em **espaço**;
- se uma palavra isolada não cabe, tenta quebrar em `-`, `/` ou `_`; se ainda
  não cabe, aí sim quebra por caractere (caso raro: SSID/URL sem espaço);
- nunca inicia linha com `, . ; : ! ? )` nem termina com `(`;
- retorna o número de linhas desenhadas e um booleano `coube` (ou expõe
  contador) para teste;
- quando `maxLinhas` estoura, a última linha recebe `…` e o texto deve ser
  revisto; para instruções fixas, teste garante que nunca estoura;
- `textoLongo`/`escreve` com reticências fica reservado para **nomes
  dinâmicos** (SSID, domínio, hostname, título de página), nunca para frases
  de explicação ou erro.

### 3.3 Regras de composição

- Margem útil: x=8..312 (304 px); texto didático em x=12..308 (296 px).
- `F_T`: título e nunca mais que uma linha; título máximo 28–30 caracteres.
- `F_G`: rótulos, SSID, IP, valores; 1 linha, truncar com `…` só se dinâmico.
- `F_P`: explicação, dica, erro, item secundário; 15 px de passo; máximo 3
  linhas; evitar fonte menor que `F_P`.
- SSID: até 32 bytes; na lista, uma linha com `…`; na tela de detalhe, quebrar
  em até 2 linhas com `textoQuebradoPalavras`.
- Domínio: até 63 caracteres; quebrar em `.`/`-` em até 2 linhas; não mostrar
  domínio inteiro em botão estreito.
- IP/MAC nunca quebram; se não couberem, abreviar rótulo ao lado, não o valor.
- Evitar texto órfão: se a última linha tiver só uma palavra curta, reescrever
  a frase (ex.: “na rede local” em vez de “na rede”).
- Acentuação UTF-8 obrigatória; revisar “não”, “conexão”, “você”, “endereço”.
- Nada de caixa alta em frase inteira; usar verbos no infinitivo/imperativo
  curto: “iniciar busca”, “parar”, “ver detalhes”, “voltar”.

### 3.4 Kit de componentes de UI

Reaproveitar o que existe (`cabeca`, `chapa`, `acao`, `centro`, `direita`,
`textoQuebrado`) e padronizar:

- `telaCabecalho(titulo, cor)` — igual `cabeca`.
- `blocoExplicacao(linha1, linha2, aviso)` — y fixo, largura 296, quebra por
  palavra.
- `linhaAchado(titulo, sub, status, cor)` — lista de 4 por página.
- `telaVazia(mensagem, acaoTexto, acaoId)` — estado sem resultado.
- `telaErro(mensagem, acaoTexto, acaoId)` — causa + próxima ação.
- `confirmarAcao(titulo, resumo, risco, idConfirmar)` — padrão da seção 2.4.
- `rodapePagina(pagina, total, idMais)` — “mais 1/2”.

---

## 4. Padrão de texto didático

Cada ferramenta deve ter 3 blocos curtos e reutilizáveis:

1. **O que faz** (1–2 linhas): efeito em linguagem comum.
2. **O que precisa / risco** (1 linha curta): conexão, alvo, aviso.
3. **Resultado** (dinâmico): resumo + lista + onde salvou.

Exemplos de redação (revisar largura real antes de codar):

| Ferramenta | O que faz | O que precisa / risco | Ação |
|---|---|---|---|
| Reconhecimento | Encontra aparelhos da rede e portas abertas. | Wi-Fi conectado. | `iniciar busca` |
| Serviços expostos | Mostra aparelhos que anunciam serviços (TV, câmera, roteador). | Wi-Fi conectado. | `procurar serviços` |
| Superfície HTTP | Confere páginas e métodos HTTP em aparelhos da rede. | Wi-Fi conectado; alguns acessos podem aparecer no log do alvo. | `testar HTTP` |
| Interceptar tráfego (MITM) | Desvia o tráfego de um aparelho para ver DNS e HTTP. | Wi-Fi conectado; use só na sua rede de testes. | `revisar` |
| Monitorar dispositivos | Avisa quando aparece um aparelho novo na rede. | Wi-Fi conectado. | `iniciar monitor` |
| Ataques disruptivos | Testes que podem derrubar conexões da rede. | Só na sua rede de testes. | `ver opções` |

Estados vazios e erros:

- Vazio: `Nenhum serviço respondeu.` + `Confira se o aparelho está ligado e na mesma rede.`
- Sem Wi-Fi: `Conecte o Wi-Fi para usar esta ferramenta.` + botão `conectar`.
- Timeout: `O aparelho não respondeu em 3 s.` + `tentar de novo`.
- Sem pendrive: `Pendrive ausente: resultado só na tela.` (não bloquear a busca).
- Falha de rede: `A conexão Wi-Fi caiu.` + `ver conexão`.

Evitar: `erro 3`, `errno -1`, `WL_CONNECT_FAILED`, `timeout expirado` sem
explicação; mensagem técnica vai para o `eventoLog`, não para o corpo da tela.

---

## 5. Ferramentas por fase

### Fase 0 — Base de UI e texto (fazer primeiro)

- `textoQuebradoPalavras` + testes nativos com métricas simuladas (string
  curta, longa, com acento, SSID 32 bytes, domínio 63 chars, palavra sem
  espaço).
- Componentes de tela e confirmação.
- Refatorar telas atuais de Reconhecimento e MITM para o padrão didático,
  mantendo os dados e o comportamento atuais.
- Ajustar o menu Rede e a tela Ataques na rede para o layout acima.
- Checklist de texto: nenhuma instrução com `…`; títulos sem corte; 4 itens
  por página; botão principal 38–40 px.

### Fase 1 — Descobrir serviços (baixo risco)

Menu `Serviços expostos`:

1. **Anúncios (SSDP/UPnP)**: M-SEARCH UDP para 239.255.255.250:1900, espera 3 s;
   lista `tipo`, `servidor`, `endereço` e `descrição`; máx. 16 itens em PSRAM.
2. **Banners de serviços**: conecta nas portas comuns (21, 22, 23, 25, 110,
   143, 1883, 554, 8080), lê no máx. 120 bytes por 800 ms e mostra protocolo +
   versão; nunca envia login.
3. **SNMP padrão (v1/v2c)**: consulta `sysDescr.0` (UDP 161) com comunidades
   `public`/`private`/`admin`; só GET, nunca SET; mostra resposta ou “sem
   resposta”.
4. **MQTT anônimo (1883)**: testa CONNECT sem usuário/senha e mostra se o
   corretor aceitou; não assina nem publica.
5. **mDNS**: lista nome, IP, porta e serviço dos aparelhos que respondem.

Todas gravam uma linha JSON por achado em
`/cyberdeck/recon/servicos.jsonl`, com o resumo no fim. A lista é paginada
(4 por página) e o toque no item abre detalhe com todas as linhas sem corte.

### Fase 2 — Superfície HTTP

Menu `Superfície HTTP`:

- **Métodos e cabeçalhos**: `OPTIONS` e `HEAD` na raiz dos alvos HTTP
  encontrados; mostra status, `Server`, título e métodos permitidos.
- **Caminhos comuns**: lista curta e explícita de caminhos de painel/config
  (`/`, `/admin`, `/login`, `/status`, `/config`, `/api`, `/setup`, `/debug`);
  GET só para verificar código HTTP/tamanho, com pausa de 150 ms e timeout de
  2 s por requisição; interrompe pelo botão `parar`.
- Aviso na tela: “Alguns acessos podem aparecer no log do aparelho.”
- HTTPS: apenas indicar porta 443 aberta/redirecionamento; não carregar TLS
  pesado no ESP32.

### Fase 3 — MITM mais intuitivo

- Renomear campos na tela: `aparelho alvo`, `site a redirecionar`, `endereço
  falso`, com exemplo em cinza e explicação de 2 linhas no topo.
- Mostrar gateway e IP local detectados para orientar o preenchimento; validar
  e dizer o motivo em português (`informe um IPv4 válido`, `alvo fora da
  rede local`).
- Confirmação já existente vira o padrão da seção 2.4, com alvo/rede/risco.
- Pedidos extras (P2): página falsa servida pelo ESP32 apenas sem Monitor
  ativo (evitar conflito de porta 80), captura de cookies HTTP e lista de
  domínios vistos com filtro.

### Fase 4 — Monitorar a rede

- **Novos dispositivos**: ARP contínuo de baixo custo; lista “entrou às HH:MM”
  com IP/MAC/fabricante quando conhecido; `parar` encerra e libera sockets.
- Resumo em `/cyberdeck/recon/monitor.jsonl`.
- Aviso de que o monitor só vê a rede local enquanto o aparelho está ligado.

### Fase 5 — Disruptivos (opcional, alto risco)

- DHCP rogue/starvation, LLMNR/NBNS spoof, inundação ARP.
- Sempre atrás de `Ataques disruptivos` + confirmação da seção 2.4 + aviso
  “pode derrubar a rede”; botão `parar` restaura o estado.
- Não entram no fluxo padrão nem são iniciados automaticamente; só após
  confirmação explícita.
- Se o risco não justificar o esforço agora, deixar a tela apenas com
  explicação e botão `voltar`, sem botão falso.

---

## 6. Navegação e retornos

```
INÍCIO → Rede
  ├─ Wi-Fi → ...
  ├─ Ataques na rede (conectado)
  │    ├─ Reconhecimento        → volta para Ataques na rede
  │    ├─ Serviços expostos     → ferramenta → lista → detalhe
  │    ├─ Superfície HTTP       → ferramenta → resultado
  │    ├─ Interceptar (MITM)    → configuração → confirmar → ativo
  │    ├─ Monitorar dispositivos
  │    └─ Disruptivos           → confirmação
  └─ Bluetooth → ...
```

- Voltar de qualquer sub-tela retorna à origem real (`redeLeituraVolta` já
  usado por recon/MITM; estender para `REDE_ATAQUES`).
- Se o Wi-Fi cair no meio de uma ferramenta: parar a ferramenta, mostrar
  “Conexão Wi-Fi caiu” e oferecer `ver conexão`; não deixar tela travada.
- Sair de uma ferramenta em execução chama o `parar` correspondente (e
  restaura ARP, se for o caso).

---

## 7. Cores e estados

- Fundo `FUNDO`, painel `PAINEL`, borda `BORDA`, texto `TEXTO`, apoio `MUDO`.
- `OK` (âmbar) para conectado/pronto; `OLHO` (vermelho) para ataque ativo,
  falha crítica ou item disruptivo; `APAGADO` para indisponível.
- Botão pressionado: fundo `TEXTO` e texto `FUNDO` (padrão `acao` atual).
- Não usar apenas ícone para ação destrutiva; sempre texto explícito.

---

## 8. Testes e critérios de aceite

1. **Quebra de texto**: testes nativos com string com acentos, SSID de 32
   bytes, domínio de 63 caracteres e frase didática; nenhuma quebra no meio de
   palavra comum; nenhuma instrução fixa com `…`.
2. **Layout**: nenhuma tela com texto invadindo botões; 4 itens de lista por
   página; botão principal 38–40 px; cabeçalho 46 px; margem 8 px.
3. **Estados**: testar em cada ferramenta os estados parado, rodando, vazio,
   sucesso, erro, sem Wi-Fi, sem pendrive e queda de Wi-Fi.
4. **Navegação**: voltar sempre funciona; nenhum beco; `Ataques na rede` abre
   sem Wi-Fi e leva para conectar; após conectar o retorno é previsível.
5. **Recursos**: cada ferramenta libera sockets/buffers ao parar/sair; dados
   temporários em PSRAM; nenhum buffer permanente novo sem necessidade; medir
   RAM/flash e atualizar `NOTAS.md`/`AGENTS.md` a cada entrega.
6. **Segurança**: confirmação para disruptivos; sem envio de credenciais
   padrão em massa sem autorização explícita; logs no pendrive; nenhum segredo
   no repositório.
7. **Teste físico pendente** (hardware): toque em cada botão, legibilidade de
   cada texto na tela real, tempo real de cada busca e resposta do `parar`.

---

## 9. Ordem de execução sugerida

1. Fase 0: helper de quebra por palavra + componentes + refatorar textos de
   Reconhecimento/MITM e menu Rede/Ataques na rede.
2. Fase 1: SSDP + banners + mDNS (mais leves e úteis).
3. Fase 2: SNMP/MQTT + superfície HTTP.
4. Fase 3: polir MITM (campos, explicação, confirmação).
5. Fase 4: monitoramento.
6. Fase 5: disruptivos, se aprovado.

Cada fase entra com testes nativos, build `cyberdeck`, revisão de textos no
layout 320×240 e atualização de `NOTAS.md`/`AGENTS.md`.

---

## 10. Ajustes implementados na 1.19.0

- O menu usa quatro linhas de 34 px em y=68, 106, 144 e 182; `mais 1/2` fica em y=220, h=20. Nas listas, a ação principal e `mais` dividem o rodapé de 38 px, sem sobreposição.
- O didático aparece no estado inicial; progresso e resultados usam o espaço para quatro achados por página. Detalhes de serviços têm cinco páginas de campos completos.
- Banners, SNMP e MQTT exigem um alvo explícito do Reconhecimento. SNMP tenta v2c e depois v1 por comunidade, somente no alvo; não há varredura de credenciais na subrede.
- A Superfície HTTP usa alvo/porta encontrados, com OPTIONS, HEAD e os oito caminhos definidos. Não há TLS.
- O monitor informa `HH:MM` de uptime, identificado como tempo desde o boot; não há relógio civil nem base OUI externa.
- Resultados concluídos do Reconhecimento ficam em PSRAM somente dentro do fluxo Ataques/Leitura para permitir a escolha de alvos e são liberados ao sair desse fluxo ou desconectar.
- MITM tem introdução, campos, validação, confirmação e restauração ARP assíncrona. A fase 5 ficou somente explicativa; página falsa, cookies e filtros P2 ficam para pedido posterior.

---

## 11. Ajustes da 1.20.0

- `B_REDE` foi movido de 200 para 206, acima dos IDs nomeados até 205; `static_assert` impede reincidência da colisão com NFC/IR/HTML.
- Ataques/Leitura iniciam Reconhecimento automaticamente ao abrir o fluxo e quando o IP muda. O MITM sugere o primeiro host unicast válido da subrede, excluindo gateway e CyberDeck, sem iniciar ataque nem sobrescrever um campo preenchido.
- A conexão inicial tenta até três vezes. Depois de conectada, a reconexão manual e o Monitor STA continuam por tempo indeterminado com espera progressiva de 1–30 s; não há mais desistência após 15 s nem desligamento do rádio na queda.
- A captura WPA/WPS mostra início, contadores, WPS M1/M2 e eventos. M1+M2 de WPS é somente progresso; Pixie exige M3 e AuthKey produzidos por Reaver/Bully no PC.

---

## 12. Ajustes da 1.21.0

- Leitura e a segunda página de Ataques ganham `Dados capturados`: seis categorias JSONL, 16 registros recentes em PSRAM, quatro por página e detalhe completo. A leitura é offline e não expõe credenciais por MCP.
- A home abandona o gráfico de canais e mostra SSID, IP, RSSI, estado de conexão, pendrive, Reconhecimento e bateria, com atualização por segundo.
- O Monitor usa a conexão manual quando a NVS não tem SSID e gera uma chave local de 12 caracteres quando necessário. A tela mostra a chave, Leitura e desligar; o atalho de scanner foi removido.
- Pendrive ganha autoteste de gravação/leitura/remoção e recuperação de trava por reespete. O teste toca somente `/cyberdeck/.teste`.
- Ataques Bluetooth aparecem como `Jammer BLE`, pois usam anúncios BLE. O ESP32-S3 não oferece Bluetooth clássico.

---

## 13. Ajustes da 1.22.0

- Scan BLE usa descoberta estendida `ble_gap_ext_disc` e cancelamento `ble_gap_disc_cancel`, com unidades testadas. Ataques BLE continuam por anúncios e param aos 30 s.
- Wi-Fi ganha `Redes salvas`: sinal atual, `ativa`, `fora de alcance` ou `conectada`, com conexão em um toque usando as credenciais guardadas.
- Tentativas iniciais de conexão continuam com backoff, sem desligar o rádio ou exigir redigitação; o Monitor mostra a próxima tentativa em segundos.
- Pixie mostra sinal, deauth executados e aviso de ausência de resposta WPS após 10 s. Probes mostra aparelhos únicos e total de pedidos.
- MITM tem `dados` na introdução e na tela ativa, abrindo DNS diretamente e as demais categorias de capturas.


---

## 14. Ajustes da 1.22.9

- Ataques Bluetooth abre os dois jammers diretamente de seu menu; iniciar, parar e voltar foram exercitados pela serial.
- WPS M1+M2 não finaliza mais a captura nem promete `pixiewps`. O texto orienta Reaver/Bully no PC para M3/AuthKey. Oito registros pendentes não impedem o progresso WPA/WPS; quadros fora da fila são contados como evidência perdida.
- Monitor redesenha nas transições de conexão e mostra Operações sem redraw forçado.
- A parada MITM entra no resumo e expõe erro USB. A fila de oito pacotes drena por até 4 ms por passagem e a tela ativa atualiza a cada 250 ms; a medição no laboratório caiu para 119 descartes em 3.205 envios, com DNS falso, HTTP, ICMP e restauração ARP preservados.
- SSID/IP não sobrepõem os botões de Operações/Leitura; Latência usa `->`; Home diferencia reconhecimento inativo/parado/concluído e usa verde para pronto. Detalhe da rede separa estado/valor e mascara senha até ação local explícita.
- `fotos.py` reconhece `FOTO 320 240` e interpreta o framebuffer como 240 linhas de 320 colunas.


---

## 15. Observabilidade e navegação — mesma 1.22.9

- Operações passa a três páginas com até três ações de 48 px: Reconhecimento/Serviços/HTTP; MITM/Monitor/Disruptivos; Dados/Eventos. A paginação fica no cabeçalho e os botões têm 8–10 px de separação.
- A tela global Eventos reutiliza o anel de 24 itens, com três resultados por página, filtros, uptime, detalhe e pausa por sequência. A pausa não interrompe MITM, capturas ou aquisição; redraw local de 250 ms.
- MCP oferece `cyberdeck://eventos` e `events_read(depois, limit)`, com até oito eventos por chamada e sem credenciais/handshakes.
- O primeiro NEXT apenas revela foco âmbar. Menus Wi-Fi, Ataques Wi-Fi e Ajustes também seguem o máximo de três ações por página.


---

## 16. Retorno composto e log nos ataques

- Eventos entra em `fluxoAlvosRede()`: abrir log/detalhe preserva o reconhecimento concluído e evita nova varredura no retorno.
- O cabeçalho dos ataques oferece `log` filtrado pela origem. As transições de leitura não encerram BLE, IR, NFC, Wi-Fi ou MITM; parar permanece na mesma posição.
- Abrir detalhe empilha até seis quadros de página/foco/filtro/seleção. Voltar restaura a origem; anterior/próximo atualiza o quadro sem criar outro nível.
- `Rede` na Home abre Operações quando conectado e Conectar quando desconectado; Rede e Eventos têm 48 px.
- Mira retorna ao estado da calibração; descarte de trabalho não salvo e restauração do padrão exigem confirmação.
- Paginação, log, detalhes e NEXT/OK atualizam sem animação; somente mudanças de módulo usam transição curta.

---

## 17. Categorias, PMKID ativo e dicionário — 1.24.0

```text
Ataques Wi-Fi
├─ Interromper e falsificar
│  ├─ Desconectar aparelhos
│  └─ Criar várias redes falsas
├─ Observar clientes
│  └─ Ver redes procuradas
└─ Capturar e verificar
   ├─ Captura WPA/WPS
   ├─ PMKID ativo (WPA2)
   └─ Verificar por dicionário
```

- Cada categoria mantém até três ações de 48 px. Voltar retorna ao hub; atalhos do detalhe da rede preservam o retorno ao detalhe. Eventos pode ser aberto sem interromper PMKID ou dicionário.
- PMKID ativo tem estados autenticação→associação→espera M1, timeout e três tentativas. O seletor omite redes incompatíveis. Não usa deauth e reaproveita a fila/arquivos da captura WPA.
- A captura gera `verif.txt` para PMKID ou M1/M2 correspondente. O dicionário informa alvo/tipo, candidatos, bytes, erro, fim e sucesso. A senha só aparece por ação local e o processamento é cancelável.
- Resultado de até 63 caracteres tem três linhas reservadas, teste sem reticências e botão mostrar/ocultar fora da área do texto.
- `wsc.jsonl` é exportação auxiliar de campos públicos. A UI diferencia `Authenticator` de AuthKey e não apresenta Pixie/PIN brute como concluído.
- QA físico pendente: navegação/toque, AP real, dicionário em FAT32/exFAT, tempo de resposta e arquivos gerados na placa.
