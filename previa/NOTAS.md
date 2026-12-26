
## Modelo 01 — fidelidade: IR, Evil Twin, re-escanear
- IR agora fiel ao dispositivo: olho 'falta' + "Falta conectar a peça" + pinos receptor(S) IO39 / emissor(S) IO38 + aviso do resistor. Removidos os botões capturar/reenviar (que não existem no device e não reagiam).
- Evil Twin: adicionada linha "portal/clientes (ativo/parado / N)", animação "iniciando" (pontinhos 1,2s ao ligar o AP via apAnim) e linha "último: {evento}". Layout recomposto (54..306), sem sobreposição.
- Scanner e Bluetooth: botão de re-escanear (ícone atualiza, topo-direito) -> acao 'rescan' reseta scanIni e refaz o radar.
- Verificado no browser (telas IR/evilap/scan) e rescan funcional. redesign4.html reconstruído.

## Modelo 01 — cabeçalho sem olho + vignette assado
- Removido o olho pequeno do cabeçalho (header): animava em TODA sub-tela; sumiu custo por frame e visual mais limpo. Título alargado (w 104 -> 136).
- Vignette (pos) agora "assado": mantém mask d._v, mais d._baked/d._raw; cada pixel só é re-vignetado (float mul) quando o RGB de origem muda; pixel parado reusa o valor assado. Visual idêntico.
- Bench isolado (V8/desktop): pos antigo 0,878ms (float mul em tudo) / pos novo estático 0,746ms / animado(1500px) 0,816ms. Ganho pequeno no browser porque o protótipo redesenha a tela toda todo frame (a escrita de volta ainda é passe completo); no ESP32-S3 o que importa é ter tirado o multiply em float por pixel (FPU lento) -> ganho maior.
- PORT P/ FIRMWARE: o ganho pleno vem de NÃO redesenhar pixel parado. Manter um framebuffer de fundo já vignetado (camada estática) e só re-vignetar os retângulos dos widgets animados (olho/radar/botão apertado). O vignette é estático (mask fixa), então assa 1x por tela.
