# Plano — Nome do IR no pendrive + Redes Wi-Fi no pendrive

> Rascunho de planejamento. **Nada implementado.** Base: firmware 1.24.1 (HEAD `cf23243`).
> Regra do projeto: nenhuma senha/chave real entra no repositório. Credenciais reais só no pendrive do dono.
> Uso restrito a redes/equipamentos do próprio dono (ver `AGENTS.md`).

## Objetivo

Duas entregas pedidas pelo usuário:

1. **IR — nome do controle gravado no pendrive** (conserto "grande"): a captura crua (BRUTO) passa a carregar um nome legível na própria linha de `/cyberdeck/ir/capturas.txt`, portável e editável do PC. Primeiro caso de uso: nomear o sinal capturado como **"controle do ar condicionado"**.
2. **Wi-Fi — redes salvas no pendrive**: as redes conhecidas (SSID + senha) passam a viver no pendrive, de modo que, ao conectar, a rede fique salva lá. Inclui levar para o pendrive as redes já salvas no PC do usuário.

Escopo: **adicionar** comportamento. Não remover nada do firmware atual.

---

## Feature 1 — Nome do IR embutido na linha (decidido: opção "grande")

### Estado atual (achado pelos subagentes)
- Formato da linha BRUTO (`firmware/src/ir_store.h`, `codifica`): `BRUTO quando=<q> n=<n> d=<a0>/<b0>,...\n`. Sem campo de nome.
- `analisaBruto` (ir_store.h:95) é estrito: exige `p == fim` após o último par → qualquer sufixo hoje é **rejeitado** (a captura some da lista).
- Nome de controle hoje vive **só na NVS** (`nomeGet`/`nomeSet`, namespace `"nomes"`, `sistema.cpp:528-529`), com chave `irHash()` (`sistema.cpp:527`).
- **Bug**: para BRUTO, `irHash` usa `{tipo, endereco=0, comando=0, n}` → depende só de `n`. Dois sinais crus com o mesmo nº de pulsos colidem → renomear um renomeia o outro.
- A tela de detalhe do IR (`desenhaIrDetalhe`, `sistema.cpp:2463`) **já tem** botão renomear (`B_RENOMEAR`) e exibe nome; o replay por RMT (`enviaIr`, `sistema.cpp:4718`) independe do nome. Gravação do arquivo é reescrita atômica total (`irPersiste`, `sistema.cpp:2295`), não append.

### Mudança proposta (mínima, aditiva)
- `ir_store.h` struct `Captura`: adicionar `char nome[33];` (32 chars + NUL, igual ao teclado `renomearBuf[33]`). Custo ~+528 B de RAM estática em `irSalvos[16]` (→ ~33,7%, abaixo de 50%).
- `codifica()`: ao final, antes do `\n`, se `nome[0]`, escrever ` nome="<texto filtrado>"` (descartar bytes de controle, `"`, `\`, `,`, `\n`).
- `analisaBruto()`: aceitar sufixo opcional ` nome="..."` **antes** do `p == fim` final; linha antiga sem sufixo continua válida (`nome` fica vazio).
- `sistema.cpp` exibição (`~2434`/`~2464`) e renomear (`~6336`/`~6343`): ler/gravar `c.nome` e chamar `irPersiste()` para o nome cair no pendrive. **Fonte do nome = a linha do pendrive** (decisão Q9); NVS não é usada para o nome do BRUTO.
- Nome: **somente ASCII (sem acento)**; capacidade de 32 chars (atende o "mínimo 24" pedido, Q10) → `char nome[33]`. `controle do ar condicionado` = 27 chars, cabe. *(A interpretar: "mínimo 24" tratado como capacidade ≥24, não como rejeitar nomes curtos — ver pontos em aberto.)*
- `irHash` para BRUTO: correção opcional (hashear os pulsos) só para consistência interna; não é necessária para o nome, que passa a viver na linha.

### Ordem segura de entrega (importante)
O 1.24.1 no aparelho **rejeita** linha com o sufixo novo. Sequência: **gravar o firmware novo primeiro**, só depois escrever a linha nomeada no pendrive. Caso contrário a captura some da lista no aparelho antigo.

---

## Feature 2 — Redes Wi-Fi salvas no pendrive (decisões aplicadas)

### Decisões do usuário
- **Q1 — origem:** os dois. Importar as redes salvas **deste PC** (NetworkManager) para o pendrive **e** o CyberDeck gravar no pendrive as redes que ele conectar.
- **Q2 — autoconnect:** não. O aparelho **só guarda/mantém**; a conexão continua manual (menu "redes salvas" já existente).
- **Q3 — append ao conectar:** sim. Ao conectar numa rede nova (SSID+senha digitados no aparelho), **acrescenta** ao arquivo do pendrive (dedup por SSID).
- **Q4 — armazenamento:** **só no pendrive** (não persistir a lista de redes salvas na NVS).
- **Q5 — segurança:** **arquivo cifrado**, desde que o custo na placa seja baixo (viável: AES por hardware no ESP32-S3).
- **Q6 — formato:** **JSON**.
- **Q7 — sem pendrive:** a lista fica **só em RAM**; some ao desligar/ligar (volátil, sem persistência).
- **Q8 — limite:** **50 redes**.

### Desenho resultante
- Arquivo: `/cyberdeck/wifi/redes.json` (cifrado). Em claro seria um array `[{ "ssid": "...", "senha": "...", "aberta": false }, ...]`, até 50 itens.
- **Cifra:** AES-128 (mbedTLS/HW do ESP32-S3, custo baixo). Precisa de uma **chave**. Decisão pendente de onde a chave vive (ver pontos em aberto) — isso afeta diretamente o import do PC.
- **Boot/insert:** descriptografa e carrega para uma lista em RAM (máx. 50).
- **Conectar manual + nova rede:** grava no pendrive (reescrita atômica, dedup por SSID), igual ao padrão do IR.
- **Sem pendrive:** entradas vivem só em RAM, perdidas no reboot (Q7). Nada vai para a NVS.
- **Não remover nada:** a provisão de **Monitor/OTA** (SSID/chave na NVS, `atualiza_wifi.h`) é um mecanismo separado e **permanece intacto**. Esta feature cobre a *lista de redes salvas* do usuário, não a provisão do Monitor.
- **Import do PC (ação separada, sensível, fora deste plano):** script auxiliar que lê as conexões salvas do NetworkManager deste PC (exige root) e escreve no `redes.json` cifrado com a mesma chave. Só planejamento; não executar sem autorização.

### Riscos / segurança
- Senhas de Wi-Fi num removível: mitigadas pela cifra. Se o pendrive for perdido, o conteúdo não é legível sem a chave.
- Tensão de design: **cifra + import do PC + portabilidade** dependem de onde a chave fica (ver pontos em aberto).
- Nada de credencial real entra no repositório nem em logs/eventos do firmware. O `redes.json` cifrado nunca é exposto por MCP.

---

## Pontos em aberto (precisam de "sim" antes de implementar)
1. **Chave da cifra do Wi-Fi:** proposta = chave de 32 bytes gerada uma vez e guardada na **NVS** do aparelho, exibida/exportável numa tela para o script do PC usar no import. Assim o pendrive só é legível pelo aparelho (ou por quem tiver a chave). Confirmar essa abordagem — ou prefere chave derivada de uma senha sua (digitada), ou a mesma "chave local" do Monitor?
2. **Nome do IR "mínimo 24":** vou tratar como "o campo deve caber pelo menos 24 chars" (capacidade 32, ASCII). Confirmar que **não** é pra rejeitar nomes com menos de 24 caracteres.

## Gates (ambas as features, por AGENTS.md)
- Worktree/branch próprio derivado do 1.24.1.
- `cd firmware && pio test -e native` (verde, com testes novos: roundtrip com/sem nome, nome no limite, rejeição de nome inválido, hash BRUTO distinto para raws diferentes; + testes de parse das redes).
- `pio run -e cyberdeck` aprovado; medir RAM/flash (< 50%).
- Bump de versão **1.24.1 → 1.24.2**; atualizar `NOTAS.md` (contagem de testes, RAM/flash/MD5) e `AGENTS.md`.
- Integrar na pasta principal preservando arquivos alheios; regenerar `firmware/.pio/build/cyberdeck/firmware.bin`.
- Commit/push/OTA só com autorização explícita. QA físico na placa segue pendente.

---

