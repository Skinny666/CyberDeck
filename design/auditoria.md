# Auditoria: réplica × firmware real (v1.8.1, histórico)

> Documento histórico da base v1.8.1. A navegação atual (v1.18.0, incluindo Captura WPA/WPS, MITM e Reconhecimento) está em `design/navegacao.md`.

Comparação de cada tela do firmware (funções `desenha*` em `sistema.cpp`) com a réplica.
Divido em: (A) o que falta de conteúdo, (B) telas erradas/placeholder, (C) telas que faltam,
(D) diferenças que são do redesenho (intencionais).

## A. Menus — faltam os rodapés de dica (texto cinza embaixo)
Cada menu real tem uma linha de dica que a réplica não mostra:
- Rede: "escolha o tipo de conexão"
- Wi-Fi: "somente redes de 2,4 GHz"
- Ataques Wi-Fi: "use apenas na sua rede de testes"
- Bluetooth: "aparelhos Bluetooth de baixo consumo (BLE)"
- Ataques Bluetooth: "envia anúncios falsos para aparelhos próximos"
- NFC: "encoste o cartão somente quando pedir"
- Ler cartões: "mostra o conteúdo e guarda o que conseguir ler"
- Criar e emular: "crie um link, texto ou contato; ou imite um cartão"
- Ataques NFC: "trocar a identificação exige cartão Gen1a"
- IR: "aponte o controle ou o emissor para o aparelho"
- Ataques IR: "teste somente nos seus aparelhos"

## B. Telas com conteúdo errado/placeholder (precisam reproduzir o real)
- **Evil Twin (Rede falsa)**: no real é tela de INFO (estado/SSID/canal/IP/portal·clientes) + [tema do portal | Credenciais] + iniciar/parar. Na réplica virou olho+mensagem — errado.
- **Conectar Wi-Fi**: real mostra 2 campos (SSID e senha, "toque para digitar") → aí abre teclado. Réplica abre teclado direto.
- **Cartões salvos (lista)**: real lista UID + tipo + "N pág."/"x/y set."/"só UID"; tem estado vazio ("nenhum cartão guardado / toque em escanear") e estado sem-leitor (pinagem VCC/GND/SDA/SCL). Réplica tem linhas genéricas.
- **Trocar identificação (UID)**: real = campo "UID (8 díg. hex) / toque para digitar" + limpar/gravar/voltar + avisos. Réplica = mensagem simples.
- **Credenciais (detalhe)**: real = site/SSID/usuário/senha + apagar/conectar/salvar. Réplica = rede/senha + conectar/apagar (faltam usuário, site, salvar).
- **Aparelhos BLE (lista)**: falta "conectável / só anúncio" por item.
- **Fast Pair / várias marcas**: faltam os textos reais ("Anúncios falsos de fones", "4 marcas, 16 modelos", "30 s máx.").
- **IR: Descobrir / Jammer / Desligar TVs**: faltam os textos descritivos reais.
- **IR: Comandos salvos / detalhe**: real mostra endereço/comando (NEC) ou "sinal bruto / N pulsos"; réplica usa protocolo/código genérico.
- **Monitor WiFi**: real = "Conectado na rede" + URL http://IP/ + "ou http://cyberdeck.local/". Réplica = 1 linha.
- **Atualizar (OTA)**: real tem estados (recebendo KB / gravado / falha / info do AP). Réplica = 1 linha.
- **Ajustes**: real tem linha "recorde" (tempo/ciclos) além de versão/memória.

## C. Telas que faltam na réplica
- Evil Twin → **Tela da rede falsa** (temas do portal), **Criar rede falsa** (SSID fixo + painel), **Nome da rede falsa** (lista SSID), **Painel** (escolha).
- NFC → **Contato vCard** (NOME/TEL/EMAIL + gravar), **Resultado** (nfcFim), **Clonar** (encoste destino + progresso).
- Estados **vazio** e **sem leitor/receptor** de várias listas (NFC, IR).

## D. Diferenças intencionais (do redesenho, não são erro)
- Menus viraram linhas com chevron (em vez dos botões grandes do device).
- Cabeçalho sem o tracinho de acento.
- **Renomear etiqueta**: recurso NOVO que você pediu — não existe no firmware hoje.

## Conclusão
As telas de **menu** e as **folhas de NFC que você apontou** estão ok (menus = conteúdo + rodapé a adicionar). O grosso do trabalho é reproduzir fiel: **Evil Twin e seus submenus, Conectar Wi-Fi, listas (cartões/IR/BLE) com estados reais, UID, Credenciais, Monitor, OTA, vCard, Resultado**.
