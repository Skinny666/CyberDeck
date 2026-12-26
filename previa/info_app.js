// CyberDeck - modelo "Painel" PAISAGEM 320x240, monocromático, por categoria.
// Espelha o firmware v1.24.1. Sem mascote, sem cor. Navegação por toque E por NEXT/OK (foco).
// Motor: motor_h.js. REUSO: rgb/junta/ICONES/REDES/BT_DEV/CREDS.
// Ferramenta (g) abre tela real (lista/scan/form/info); Ataque (a) tem risco e execução própria (m).

const X = 12, W = 296, R = 308, DIV = 152, RX = 160, RW = 148;
const RISCO = ['BAIXO', 'MÉDIO', 'ALTO'];

const CAT = [
  { id: 'wifi', n: 'WI-FI', d: 'redes 2,4 GHz', it: [
    { n: 'Ver redes próximas', d: 'scanner de redes', g: 'scan', ds: 'redes' },
    { n: 'Redes salvas', d: 'conectar com credencial salva', g: 'lista', ds: 'salvas' },
    { n: 'Conectar manualmente', d: 'digitar SSID e senha', g: 'form' },
    { n: 'Criar rede falsa (Evil Twin)', d: 'AP falso que copia a rede e abre um portal p/ capturar a senha', r: 'pen', k: 2, a: 1, evil: 1, m: ['CLIENTES', 'CREDENCIAIS'] },
    { n: 'Senhas capturadas', d: 'credenciais pegas no portal', g: 'lista', ds: 'creds' },
    { n: 'Desconectar aparelhos', d: 'deauth: derruba clientes do AP', r: '', k: 2, a: 1, ex: 'deauth', m: ['PACOTES', 'CLIENTES'] },
    { n: 'Criar várias redes falsas', d: 'beacon flood', r: '', k: 2, a: 1, ex: 'beacon', m: ['SSIDs', 'PACOTES'] },
    { n: 'Ver redes procuradas', d: 'probes dos aparelhos', g: 'scan', ds: 'probes' },
    { n: 'Captura WPA/WPS', d: 'handshake/PMKID + WPS M1/M3 (Pixie exige PC)', r: 'pen', k: 2, a: 1, ex: 'captura', m: ['HANDSHAKE', 'PMKID', 'WPS'] },
    { n: 'PMKID ativo', d: 'solicita PMKID do AP (WPA2)', r: 'pen', k: 2, a: 1, ex: 'pmkid', m: ['EAPOL'] },
    { n: 'Verificar por dicionário', d: 'testa handshake/PMKID com lista do pendrive', r: 'pen', k: 1, a: 1, ex: 'dicio', m: ['TESTADAS'] },
  ] },
  { id: 'rede', n: 'REDE / MITM', d: 'com Wi-Fi conectado', it: [
    { n: 'Reconhecimento (ARP/portas)', d: 'ARP, portas, banners, mDNS', r: 'conn', g: 'scan', ds: 'hosts' },
    { n: 'Serviços expostos', d: 'SSDP, SNMP, MQTT, mDNS', r: 'conn', g: 'servmenu' },
    { n: 'Superfície HTTP', d: 'métodos e caminhos', r: 'conn', http: 1 },
    { n: 'Interceptar tráfego (MITM)', d: 'captura HTTP + DNS spoof no meio', r: 'conn', k: 2, a: 1, mitm: 1, m: ['HTTP', 'DNS'] },
    { n: 'Monitorar dispositivos', d: 'novos aparelhos na rede', r: 'conn', g: 'monitorar' },
    { n: 'Ataques disruptivos', d: 'explicação de risco', r: 'conn', g: 'info' },
    { n: 'Dados capturados', d: 'ler o pendrive', r: 'pen', g: 'lista', ds: 'dados' },
    { n: 'Eventos', d: 'anel de eventos ao vivo', g: 'logs' },
  ] },
  { id: 'ble', n: 'BLUETOOTH', d: 'BLE 2,4 GHz', it: [
    { n: 'Ver aparelhos próximos', d: 'scan BLE', g: 'scan', ds: 'ble' },
    { n: 'Jammer BLE (Fast Pair)', d: 'inunda anúncios Fast Pair', r: '', k: 2, a: 1, ex: 'jamfp', m: ['PACOTES'] },
    { n: 'Jammer BLE (várias marcas)', d: 'anúncios de várias marcas', r: '', k: 2, a: 1, ex: 'jammarca', m: ['PACOTES'] },
  ] },
  { id: 'nfc', n: 'NFC', d: 'cartões 13,56 MHz', it: [
    { n: 'Identificar qualquer cartão', d: 'lê e identifica', g: 'scan', ds: 'nfc' },
    { n: 'Ler MIFARE Classic', d: 'lê um MIFARE', g: 'scan', ds: 'nfc' },
    { n: 'Ler etiqueta NTAG', d: 'lê uma NTAG', g: 'scan', ds: 'nfc' },
    { n: 'Cartões salvos', d: 'dados, exportar, apagar', r: 'pen', g: 'lista', ds: 'cards' },
    { n: 'Gravar etiqueta', d: 'URL, texto ou vCard', g: 'form' },
    { n: 'Emular cartão', d: 'emula um cartão salvo', g: 'nfcemula' },
    { n: 'Descobrir chaves de acesso', d: 'Darkside em MIFARE', r: '', k: 1, a: 1, ex: 'darkside', m: ['CHAVES', 'TENTATIVAS'] },
    { n: 'Copiar um cartão salvo', d: 'clona p/ outro cartão', r: '', k: 1, a: 1, ex: 'clone', m: ['SETORES'] },
    { n: 'Trocar a identificação', d: 'muda o UID (Gen1a)', r: '', k: 1, a: 1, ex: 'uid', m: ['STATUS'] },
  ] },
  { id: 'ir', n: 'INFRAVERMELHO', d: 'requer módulo IR', it: [
    { n: 'Aprender comando', d: 'grava de um controle', r: 'IR', g: 'iraprende' },
    { n: 'Comandos salvos', d: 'repetir, apagar, sinal bruto', r: 'IR', g: 'lista', ds: 'ircmds' },
    { n: 'Descobrir comandos', d: 'força bruta de códigos', r: 'IR', k: 1, a: 1, ex: 'bruteir', m: ['CÓDIGOS'] },
    { n: 'Bloquear controles', d: 'jammer IR', r: 'IR', k: 2, a: 1, ex: 'jamir', m: ['PACOTES'] },
    { n: 'Desligar TVs', d: 'TV-B-Gone', r: 'IR', g: 'tvgone' },
  ] },
];
const SIS = [['logs', 'LOGS'], ['pendrive', 'PENDRIVE'], ['ajustes', 'AJUSTES'], ['jogos', 'JOGOS']];
const AJ = [['OTA', 'Atualizar WiFi'], ['Monitor WiFi', 'rede / chave'], ['Latência', 'tela e botões'], ['Bateria', 'calibração'], ['Calibrar toque', '9 alvos'], ['Energia', 'descanso / desligar']];
const JOGOS = [['Blackjack', 'salvo na NVS'], ['Do Zero ao Milhão', 'requer pendrive']];
const LOG_FLT = ['todos', 'rede', 'MITM', 'Wi-Fi', 'BLE', 'NFC', 'IR', 'USB', 'erros'];
const LOG_EV = [
  ['Wi-Fi', 'scan: 7 redes'], ['Wi-Fi', 'evil ap no ar'], ['MITM', 'DNS falso p/ 192.168.0.14'],
  ['rede', 'Recon: 12 hosts'], ['USB', 'pendrive montado 31 GB'], ['erros', 'Captura: sem resposta WPS'],
  ['BLE', 'ble scan: 5 dispositivos'], ['NFC', 'nfc: MIFARE 1K lido'], ['Wi-Fi', 'deauth iniciado'],
  ['rede', 'Servicos: 3 achados'], ['IR', 'ir: comando aprendido'], ['USB', 'credencial salva'],
  ['Wi-Fi', 'Dicionario: 1.204 testadas'], ['Wi-Fi', 'PMKID CASA_5G capturado'],
];
const NFC_SALVOS = [['04:9F:2B:7A', 'MIFARE 1K'], ['DE:AD:BE:EF', 'MIFARE 1K'], ['A1:B2:C3:D4', 'NTAG215']];
// datasets das telas reais (ferramentas)
const DS = {
  redes: REDES.map(r => [r[0], (r[2] ? 'WPA2' : 'ABERTA') + ' · ' + r[1] + ' dBm']),
  salvas: [['CASA_5G', 'conectada'], ['Oficina', 'salva · -74 dBm'], ['São João', 'fora de alcance'], ['lab_teste', 'salva · -80 dBm']],
  creds: CREDS.map(c => [c[0], 'em ' + c[1]]),
  probes: [['Casa_Ana', 'telefone'], ['FREE_WIFI', ''], ['Starbucks', ''], ['iPhone_Bruno', '']],
  hosts: [['192.168.0.1', 'gateway'], ['192.168.0.14', 'Smart TV · 80,443'], ['192.168.0.22', 'câmera · 554'], ['192.168.0.31', 'PC · 139,445'], ['192.168.0.42', '-']],
  servicos: [['SSDP', '3 dispositivos'], ['mDNS', '_http _mcp'], ['SNMP', 'sem resposta'], ['MQTT', 'anônimo ok']],
  http: [['192.168.0.14:80', '200 · nginx'], ['192.168.0.22:8080', '401 · cam'], ['192.168.0.31:139', 'fechado']],
  monitor: [['novo', '84:0D:.. entrou 00:02'], ['novo', 'AC:3F:.. entrou 00:05'], ['novo', 'E5:5C:.. entrou 00:07']],
  dados: [['Reconhecimento', 'recon/scan.jsonl'], ['Serviços e HTTP', 'recon/servicos.jsonl'], ['Monitor de aparelhos', 'recon/monitor.jsonl'], ['DNS e MITM', 'mitm/dns.jsonl · sessoes.jsonl'], ['Credenciais', 'credenciais/capturas.jsonl'], ['WPS e handshakes', 'handshakes.jsonl']],
  ble: BT_DEV.map(b => [b[0], b[1] + ' dBm']),
  nfc: [['UID 04:9F:2B:7A', 'MIFARE Classic 1K'], ['SAK 0x08 · ATQA 0004', '16 setores'], ['-', 'aproxime outro cartão']],
  cards: NFC_SALVOS.map(c => [c[0], c[1]]),
  ircmds: [['TV Samsung', 'power · vol'], ['Ar LG', 'on/off · temp'], ['Soundbar', 'vol · fonte']],
};
const idxOf = (cid, nome) => { const c = CAT.find(x => x.id === cid); return c ? c.it.findIndex(x => x.n === nome) : 0; };
const PORTAIS = [['Automático', 'pelo MAC/SSID'], ['Padrão', 'genérico'], ['TP-Link', 'roteador'], ['Intelbras', 'roteador'], ['Huawei', 'roteador'], ['ZTE', 'roteador'], ['D-Link', 'roteador'], ['Tenda', 'roteador'], ['Mercusys', 'roteador'], ['Multilaser', 'roteador'], ['Xiaomi', 'roteador'], ['Asus', 'roteador'], ['Fiberhome', 'roteador'], ['Google', 'social'], ['Instagram', 'social'], ['Facebook', 'social'], ['Microsoft', 'social']];
// Evil Twin: nomes fixos p/ AP falso (SSID_ESCOLHA) e painéis sociais (PAINEL_ESCOLHA, inclui "Escolha de conta")
const SSID_NOMES = ['McDonalds Free', 'Vivo Fibra', '#CLARO-WIFI', 'Burger King', 'Shopping WiFi', 'Starbucks', 'GVT-Fiber', 'OI_WIFI_LIVRE', 'TIM Live', 'Aeroporto Free', 'Hotel Guest', 'Rodoviaria WiFi', 'Biblioteca', 'Cafe Gratis'];
const PAINEIS = [['Google', 'conta Google'], ['Instagram', 'login Instagram'], ['Facebook', 'login Facebook'], ['Microsoft', 'conta Microsoft'], ['Escolha de conta', 'splash multi-conta']];
const REDES_SALVAS = ['CASA_5G', 'Oficina', 'São João', 'lab_teste'];
// detalhe de um item de lista: campos + ações. ação 'go:cat:nome' pula p/ um ataque; 'msg:texto' mostra feedback.
const DET = {
  redes: r => { const aberta = /ABERTA/.test(r[1]), wpa3 = r[0] === 'CASA_5G', salva = REDES_SALVAS.includes(r[0]), conn = r[0] === 'São João';
    const campos = [['SEGURANÇA', aberta ? 'aberta' : wpa3 ? 'WPA3' : 'WPA2'], ['ESTADO', conn ? 'conectada · 192.168.0.17' : salva ? 'salva · desconectada' : 'desconectada'], ['SINAL', (r[1].split('· ')[1] || '-')], ['BSSID', 'A4:2B:07:10:8C:14']];
    if (wpa3) campos.push(['PMF', 'pode afetar ataques']);
    if (salva) campos.push(['SENHA SALVA', 'SENHA']);
    const acoes = [[conn ? 'VER CONEXÃO' : salva ? 'CONECTAR' : 'DIGITAR SENHA', conn ? 'msg:Já conectada · 192.168.0.17' : 'msg:Conectando a ' + r[0]]];
    if (salva) acoes.push(['REVELAR', 'revelar']);
    acoes.push(['EVIL TWIN', 'go:wifi:Criar rede falsa (Evil Twin)'], ['DEAUTH', 'go:wifi:Desconectar aparelhos']);
    if (!aberta) acoes.push(['CAPTURA', 'go:wifi:Captura WPA/WPS']);
    return { campos, acoes, senha: salva ? 1 : 0 }; },
  salvas: r => ({ campos: [['ESTADO', r[1]], ['SEGURANÇA', 'WPA2'], ['AUTO-CONECTA', 'sim']], acoes: [['CONECTAR', 'msg:Conectando a ' + r[0]], ['ESQUECER', 'msg:Rede esquecida']] }),
  creds: r => ({ campos: [['SERVIÇO', r[0]], ['REDE', r[1].replace('em ', '')], ['USUÁRIO', 'ana.souza'], ['SENHA', 'SENHA']], acoes: [['REVELAR', 'revelar'], ['CONECTAR', 'msg:Conectando com a senha'], ['SALVAR', 'msg:Credencial salva'], ['APAGAR', 'confirm:Apagar esta credencial?|msg:Credencial apagada']], senha: 1 }),
  hosts: r => ({ campos: [['IP', r[0]], ['DESCRIÇÃO', r[1]], ['MAC', '84:0D:8E:4C:1A:2F'], ['PORTAS', '80, 443, 554']], acoes: [['SUP. HTTP', 'go:rede:Superfície HTTP'], ['MITM', 'go:rede:Interceptar tráfego (MITM)'], ['MONITORAR', 'go:rede:Monitorar dispositivos']] }),
  cards: r => ({ campos: [['UID', r[0]], ['TIPO', r[1]], ['SETORES', '16 / 16'], ['LIDO', 'agora']], acoes: [['EXPORTAR', 'msg:Exportado p/ pendrive'], ['CLONAR', 'go:nfc:Copiar um cartão salvo'], ['APAGAR', 'msg:Cartão apagado']] }),
  ble: r => ({ campos: [['NOME', r[0]], ['ENDEREÇO', 'AC:80:0E:11:22:33'], ['TIPO', 'aleatório'], ['FABRICANTE', 'Apple (0x004C)'], ['ANÚNCIO', 'conectável'], ['SINAL', r[1]]], acoes: [['FAST PAIR', 'go:ble:Jammer BLE (Fast Pair)']] }),
  ircmds: r => { const raw = r[0] === 'Soundbar';
    const campos = raw ? [['CONTROLE', r[0]], ['PROTOCOLO', 'sinal bruto'], ['PULSOS', '67 pulsos'], ['EMISSOR', 'IO38 · 38 kHz'], ['SINAL', r[1]]] : [['CONTROLE', r[0]], ['PROTOCOLO', 'NEC'], ['ENDEREÇO', '0x20DF'], ['COMANDO', '0x10'], ['EMISSOR', 'IO38 · 38 kHz']];
    return { campos, acoes: [['REPETIR', 'msg:Enviando comando…'], ['RENOMEAR', 'msg:renomear (teclado)'], ['APAGAR', 'confirm:Apagar este controle?|msg:Comando apagado']] }; },
  servicos: r => ({ campos: [['SERVIÇO', r[0]], ['RESULTADO', r[1]]], acoes: [['SUP. HTTP', 'go:rede:Superfície HTTP']] }),
  http: r => ({ campos: [['ALVO', r[0]], ['RESPOSTA', r[1]], ['MÉTODOS', 'GET, HEAD']], acoes: [] }),
  monitor: r => ({ campos: [['EVENTO', r[0]], ['QUANDO', r[1]]], acoes: [] }),
  probes: r => ({ campos: [['REDE PROCURADA', r[0]], ['POR', r[1] || 'aparelho desconhecido']], acoes: [['EVIL TWIN', 'go:wifi:Criar rede falsa (Evil Twin)']] }),
  dados: r => ({ campos: [['CATEGORIA', r[0]], ['ARQUIVO', r[1]], ['REGISTROS', '16']], acoes: [['ABRIR', 'msg:Lendo do pendrive']] }),
  nfc: r => ({ campos: [['DADO', r[0]], ['INFO', r[1]]], acoes: [['SALVAR', 'msg:Cartão salvo']] }),
};
const INFO = {
  'Aprender comando': 'Aponte o controle para o receptor IR e aperte a tecla que quer gravar.',
  'Desligar TVs': 'Varre os códigos de power das marcas mais comuns. Aponte o emissor para a TV.',
  'Emular cartão': 'O CyberDeck passa a se comportar como o cartão salvo escolhido. Aproxime da leitora.',
  'Ataques disruptivos': 'DHCP falso ou esgotado, respostas LLMNR/NBNS falsas e inundação ARP. Derrubam a rede inteira. O firmware só explica o risco e NÃO dispara.',
};
const SHORT = {
  'Ver redes próximas': 'Ver redes', 'Conectar manualmente': 'Conectar', 'Criar rede falsa (Evil Twin)': 'Evil Twin', 'Senhas capturadas': 'Credenciais', 'Desconectar aparelhos': 'Desconectar', 'Criar várias redes falsas': 'Redes falsas', 'Ver redes procuradas': 'Probes', 'Captura WPA/WPS': 'Captura', 'PMKID ativo': 'PMKID', 'Verificar por dicionário': 'Dicionário',
  'Reconhecimento (ARP/portas)': 'Reconhecimento', 'Serviços expostos': 'Serviços', 'Interceptar tráfego (MITM)': 'MITM', 'Monitorar dispositivos': 'Monitorar', 'Ataques disruptivos': 'Disruptivos', 'Dados capturados': 'Dados',
  'Ver aparelhos próximos': 'Ver aparelhos', 'Jammer BLE (Fast Pair)': 'Fast Pair', 'Jammer BLE (várias marcas)': 'Multi-marca',
  'Identificar qualquer cartão': 'Identificar', 'Ler MIFARE Classic': 'Ler MIFARE', 'Ler etiqueta NTAG': 'Ler NTAG', 'Descobrir chaves de acesso': 'Darkside', 'Copiar um cartão salvo': 'Clonar', 'Trocar a identificação': 'Trocar UID',
  'Aprender comando': 'Aprender', 'Descobrir comandos': 'Descobrir', 'Bloquear controles': 'Jammer IR',
};
const HINTS = {
  'Ver redes próximas': 'Depois do scan, toque numa rede para Evil Twin, Deauth, Captura ou conectar.',
  'Redes salvas': 'Toque numa rede salva para conectar na hora com a credencial guardada.',
  'Senhas capturadas': 'Credenciais pegas pelo Evil Twin. Toque para revelar a senha ou apagar.',
  'Reconhecimento (ARP/portas)': 'Mapeia a rede. Toque num host para abrir Superfície HTTP ou MITM.',
  'Cartões salvos': 'Toque num cartão para ver os dados, exportar p/ o pendrive, clonar ou apagar.',
  'Comandos salvos': 'Toque num comando para repetir, ver o sinal bruto ou apagar.',
  'Dados capturados': 'Tudo que foi salvo no pendrive, por categoria, para ler offline.',
};
const metric = (label, dt) => ({
  PACOTES: dt / 40, CLIENTES: 1 + (dt / 2500 % 5), CREDENCIAIS: dt / 6000, SSIDs: Math.min(32, dt / 200),
  HANDSHAKE: dt / 6000, PMKID: dt / 9000, WPS: Math.min(2, dt / 3000), HTTP: dt / 900, DNS: dt / 1500,
  TENTATIVAS: dt / 500, CHAVES: Math.min(16, dt / 1400), 'CÓDIGOS': dt / 300, SETORES: Math.min(16, dt / 700), STATUS: 0,
  EAPOL: dt / 1200, TESTADAS: dt / 3, TENTATIVA: Math.min(8, dt / 2000),
}[label] | 0);

function wrap(t, f, s, x, y, maxw, passo, cor) { let l = '', yy = y; for (const w of s.split(' ')) { const tr = l ? l + ' ' + w : w; if (t.largura(f, tr) > maxw && l) { t.escreve(f, l, x, yy, cor); l = w; yy += passo; } else l = tr; } if (l) t.escreve(f, l, x, yy, cor); return yy + passo; }

// painéis de execução específicos por ataque (região y 92..205)
const EXTRA = {
  _(s, d, t, dt) { const p = s.pal; t.escreve('N', 'ESTADO', X, 96, p.mu); t.dir('G', 'rodando' + '.'.repeat(1 + Math.floor(dt / 400) % 3), R, 95, p.tx); t.escreve('N', 'SAÍDA', X, 120, p.mu); t.dir('L', 'pendrive', R, 119, p.mu); t.escreve('N', 'ativo - toque PARAR para encerrar', X, 150, p.mu); },
  deauth(s, d, t, dt) { const p = s.pal; t.escreve('N', 'ALVO', X, 94, p.mu); t.dir('G', (d.wifiAlvo || 'São João') + ' · ch 06', R, 93, p.tx); t.escreve('N', 'CLIENTES', X, 114, p.mu);
    [['84:0D:8E:4C:1A', 'Smart TV'], ['AC:3F:A1:22:9B', 'iPhone'], ['C8:47:8C:55:12', 'notebook']].forEach((c, i) => { const y = 128 + i * 20, caiu = dt > (i + 1) * 1600; t.escreve('L', c[0], X, y, p.tx); t.escreve('N', c[1], X + 150, y + 1, p.mu); t.dir('G', caiu ? 'desconectado' : 'online', R, y, caiu ? p.hi : p.mu); }); },
  beacon(s, d, t, dt) { const p = s.pal, nomes = ['McDonalds Free', 'Vivo Fibra', '#CLARO-WIFI', 'Burger King', 'Shopping WiFi', 'Starbucks'];
    t.escreve('N', 'CANAL ATUAL', X, 96, p.mu); t.dir('G', String(1 + Math.floor(dt / 500) % 11), R, 95, p.tx);
    t.escreve('N', 'BEACONS', X, 118, p.mu); t.dir('D', String(Math.min(9999, Math.floor(dt / 10))), R, 116, p.hi);
    t.escreve('N', 'ÚLTIMO SSID', X, 152, p.mu); t.escreve('G', nomes[Math.floor(dt / 500) % nomes.length], X, 166, p.tx, W);
    t.escreve('L', 'anuncia nomes falsos em todos os canais', X, 190, p.mu); },
  captura(s, d, t, dt) { const p = s.pal, passiva = d.wifiAlvo === 'escuta passiva';
    t.escreve('N', 'ALVO', X, 94, p.mu); t.dir('G', passiva ? 'todos os canais' : (d.wifiAlvo || 'São João') + ' · ch 06', R, 93, p.tx);
    t.escreve('N', 'MODO', X, 112, p.mu); t.dir('G', passiva ? 'escuta passiva' : 'seleção ativa · deauth ' + Math.min(40, Math.floor(dt / 400)) + '/40', R, 111, p.tx);
    const mask = (lab, y, n, tot) => { t.escreve('N', lab, X, y + 2, p.mu); for (let i = 0; i < tot; i++) { const bx = X + 76 + i * 24, on = i < n; if (on) { t.bloco(bx, y, 20, 12, p.hi); t.escreve('N', 'M' + (i + 1), bx + 3, y + 2, p.bg); } else { t.ret(bx, y, 20, 12, p.dim); t.escreve('N', 'M' + (i + 1), bx + 3, y + 2, p.mu); } } };
    mask('HANDSHAKE', 130, Math.min(4, Math.floor(dt / 1500)), 4);
    const nwps = passiva ? 0 : Math.min(3, Math.floor(dt / 2500)); mask('WPS', 150, nwps, 3);
    if (passiva && dt > 10000) t.dir('N', 'sem resposta WPS', R, 150, p.mu);
    t.escreve('N', 'PMKID', X, 172, p.mu); t.dir('G', dt > 9000 ? 'salvo .22000' : '-', R, 171, dt > 9000 ? p.hi : p.mu);
    const est = dt > 11000 ? 'salva no pendrive (.pcap/.22000)' : dt > 9500 ? 'salvando…' : dt > 8000 ? 'WPS -> wsc.jsonl · AuthKey exige PC' : dt > 6000 ? 'handshake completo -> quebrar no PC/dicionário' : 'escutando o canal…';
    t.escreve('L', est, X, 190, p.mu); },
  pmkid(s, d, t, dt) { const p = s.pal, got = dt > 6000;
    t.escreve('N', 'ALVO', X, 94, p.mu); t.dir('G', (d.wifiAlvo || 'CASA_5G') + ' · WPA2', R, 93, p.tx);
    t.escreve('N', 'TENTATIVA', X, 114, p.mu); t.dir('G', (1 + Math.min(3, Math.floor(dt / 2000))) + ' / 3', R, 113, p.tx);
    t.escreve('N', 'ESTADO', X, 134, p.mu); t.dir('G', got ? 'PMKID capturado' : dt > 3000 ? 'aguardando M1' : 'associando…', R, 133, got ? p.hi : p.tx);
    t.escreve('N', 'EAPOL', X, 154, p.mu); t.dir('G', Math.floor(dt / 1200) + ' quadros', R, 153, p.mu);
    t.escreve('L', got ? 'salvo -> /credenciais/pmkid.22000' : dt < 2000 ? 'alvo precisa ser WPA2-PSK/CCMP' : 'auth open + assoc RSN, sem deauth…', X, 176, p.mu); },
  dicio(s, d, t, dt) { const p = s.pal, found = dt > 7000, done = dt > 11000, bytes = Math.min(18432, Math.floor(dt * 1.7));
    t.escreve('N', 'ALVO', X, 94, p.mu); t.dir('G', d.wifiAlvo || 'São João', R, 93, p.tx);
    t.escreve('N', 'EVIDÊNCIA', X, 112, p.mu); t.dir('G', (d.wifiAlvo === 'CASA_5G' ? 'PMKID' : 'handshake M1/M2'), R, 111, p.tx);
    t.escreve('N', 'TESTADAS', X, 130, p.mu); t.dir('G', Math.floor(dt / 3) + ' · ' + bytes + '/18 KB', R, 129, p.tx);
    t.escreve('N', 'RESULTADO', X, 148, p.mu); t.dir('G', found ? 'senha encontrada' : done ? 'esgotado' : 'testando…', R, 147, found ? p.hi : p.tx);
    if (found) { t.escreve('N', 'SENHA', X, 168, p.mu); t.dir('G', d.revela ? 'Fl@mengo10' : '********', R, 167, p.hi); t.escreve('L', 'do /dicionario.txt · PBKDF2-HMAC-SHA1', X, 186, p.mu); }
    else t.escreve('L', 'lendo verif.txt + dicionario.txt (ASCII 8-63)', X, 172, p.mu); },
  darkside(s, d, t, dt) { const p = s.pal, n = metric('CHAVES', dt);
    const fase = dt < 2000 ? 'descobrindo chave A/B' : dt < 4000 ? 'coletando nonces do cartão' : dt < 6000 ? 'calculando candidatas…' : 'testando candidatas';
    t.escreve('N', 'FASE', X, 94, p.mu); t.dir('G', fase, R, 93, p.tx);
    t.escreve('N', 'CHAVES ENCONTRADAS (' + n + '/16)', X, 116, p.mu);
    for (let i = 0; i < Math.min(4, n); i++) { const y = 132 + i * 16; t.escreve('L', 'setor ' + i + '  A0A1A2A3A4A' + i, X, y, p.tx); } },
  jamfp(s, d, t, dt) { EXTRA.jam(s, d, t, dt, '30 s máx · início manual · Fast Pair (fones)'); },
  jammarca(s, d, t, dt) { const p = s.pal, mod = ['AirPods Pro', 'AirPods Max', 'Galaxy Buds', 'Pixel Buds', 'Surface', 'Beats Studio', 'JBL Tune', 'Sony WF', 'Bose QC'];
    t.escreve('T', 'ATIVO', X, 98, p.hi);
    t.escreve('N', 'AGORA', X, 130, p.mu); t.escreve('G', mod[Math.floor(dt / 800) % mod.length] + ' (16 modelos)', X + 56, 130, p.hi);
    t.escreve('N', 'PACOTES', X, 152, p.mu); t.dir('D', String(metric('PACOTES', dt)), R, 150, p.hi);
    t.escreve('L', '30 s máx · anúncios BLE de várias marcas', X, 182, p.mu); },
  jamir(s, d, t, dt) { EXTRA.jam(s, d, t, dt, 'ruído IR sobre os controles'); },
  bruteir(s, d, t, dt) { const p = s.pal, n = Math.min(256, Math.floor(dt / 60));
    t.escreve('N', 'ENDEREÇO', X, 94, p.mu); t.dir('G', '0x20DF (NEC)', R, 93, p.tx);
    t.escreve('N', 'COMANDO', X, 116, p.mu); t.dir('G', '0x' + (n & 255).toString(16).padStart(2, '0').toUpperCase() + ' · ' + n + '/256', R, 115, p.tx);
    t.ret(X, 138, W, 10, p.dim); t.bloco(X + 2, 140, (W - 4) * clamp01(n / 256), 6, p.hi);
    t.escreve('L', n >= 256 ? 'varredura completa' : 'varrendo a base NEC…', X, 162, p.mu); },
  jam(s, d, t, dt, txt) { const p = s.pal; t.escreve('T', 'ATIVO', X, 100, p.hi); t.escreve('N', 'PACOTES', X, 132, p.mu); t.dir('D', String(metric('PACOTES', dt)), R, 130, p.hi); t.escreve('L', txt, X, 170, p.mu); },
};

const SERVS = [['Anúncios (SSDP/UPnP)', 'ssdp', 0], ['Banners de serviços', 'banners', 1], ['SNMP padrão', 'snmp', 1], ['MQTT anônimo', 'mqtt', 1], ['mDNS', 'mdns', 0]];
const SERV_RES = { ssdp: [['Roku Streaming', 'MediaRenderer:1'], ['Gateway', 'InternetGatewayDevice'], ['HP ENVY', 'Printer Basic/1.0']], mdns: [['_http._tcp', 'cyberdeck.local'], ['_airplay._tcp', 'TV da Sala'], ['_ipp._tcp', 'HP-LaserJet']], banners: [['22/tcp', 'OpenSSH 8.9p1'], ['80/tcp', 'nginx 1.24.0'], ['554/tcp', 'RTSP/1.0 server']], snmp: [['sysDescr.0', 'Linux gw 5.15'], ['community', 'public aceitou GET']], mqtt: [['CONNECT', 'anônimo aceito'], ['$SYS/version', 'mosquitto 2.0.18']] };
const HTTP_RES = [['OPTIONS /', '200 · Allow: GET,HEAD'], ['GET /', '200 · nginx · "IP Camera"'], ['GET /admin', '401 Unauthorized'], ['GET /login', '200 · 1.2 KB'], ['HEAD /', '200 · 554 bytes']];
const DADOS_REG = { 0: [['192.168.0.14', 'Smart TV · 80,443'], ['192.168.0.22', 'câmera · 554'], ['192.168.0.31', 'PC · 139,445']], 1: [['SSDP', '3 dispositivos'], ['80/tcp', 'nginx 1.24'], ['SNMP', 'public respondeu']], 2: [['novo AC:3F:A1', 'entrou 00:02'], ['novo E5:5C:7D', 'entrou 00:05'], ['novo 48:E7:DA', 'entrou 00:07']], 3: [['DNS login.exemplo.com', '-> 192.168.0.17'], ['POST /login', 'ana.souza']], 4: [['Google', 'ana.souza'], ['Instagram', 'bruno.rocha']], 5: [['handshake São João', 'M1+M2 completo'], ['PMKID CASA_5G', 'salvo .22000']] };

const TECLADOS = [
  ['abcdefghij', 'klmnopqrst', 'uvwxyz-_.@'],
  ['ABCDEFGHIJ', 'KLMNOPQRST', 'UVWXYZ-_.@'],
  ['1234567890', '!?#$%&*()/', ':;,.+-=@_~'],
];
const CARDS_DET = [
  { uid: '04:9F:2B:7A:11:22:33', tipo: 'MIFARE Classic 1K', sak: '0x08', atqa: '0004', seg: '16 setores', ndef: '', clona: 1 },
  { uid: 'DE:AD:BE:EF', tipo: 'MIFARE Classic 1K', sak: '0x08', atqa: '0004', seg: '16 setores', ndef: '', clona: 1 },
  { uid: '04:A1:B2:C3:D4:E5:F6', tipo: 'NTAG215', sak: '0x00', atqa: '0044', seg: '135 páginas', ndef: 'URL: https://cyberdeck.local', clona: 0 },
];
const FILES = [['credenciais/', 'pasta', ''], ['recon/', 'pasta', ''], ['leia-me.txt', 'texto', '1.2 KB'], ['logo.bmp', 'imagem', '14 KB'], ['portal.html', 'html', '3.1 KB'], ['cartao.nfc', 'nfc', '1 KB']];
// árvore de pastas do pendrive (navegação com pilha)
const PENTREE = {
  '/cyberdeck': [['credenciais/', 'pasta', ''], ['recon/', 'pasta', ''], ['mitm/', 'pasta', ''], ['leia-me.txt', 'texto', '1.2 KB'], ['logo.bmp', 'imagem', '14 KB'], ['portal.html', 'html', '3.1 KB'], ['cartao.nfc', 'nfc', '1 KB']],
  '/cyberdeck/credenciais': [['capturas.jsonl', 'texto', '4 KB'], ['handshakes.jsonl', 'texto', '2 KB'], ['pmkid.22000', 'texto', '1 KB'], ['dicionario.txt', 'texto', '18 KB'], ['verif.txt', 'texto', '512 B']],
  '/cyberdeck/recon': [['scan.jsonl', 'texto', '6 KB'], ['servicos.jsonl', 'texto', '3 KB'], ['monitor.jsonl', 'texto', '2 KB']],
  '/cyberdeck/mitm': [['dns.jsonl', 'texto', '2 KB'], ['sessoes.jsonl', 'texto', '1 KB']],
};
const Painel = {
  nome: 'Painel', tag: 'paisagem · mono', dur: 150, trans: 'fade',
  pal: { bg: '#070809', panel: '#0E1217', line: '#1C222A', dim: '#394049', mu: '#747E88', tx: '#AEB7C0', hi: '#F0F2F4' },
  acc() { return this.pal.hi; },
  cur(d) { const c = CAT[d.catSel] || CAT[0]; return [c, c.it[d.atkSel] || c.it[0]]; },

  cab(d, t, titulo, info) {
    const p = this.pal; d.botao('voltar', 0, 0, 52, 18);
    const bk = d.press === 'voltar' || (d.foco >= 0 && d.b[d.foco] && d.b[d.foco][0] === 'voltar');
    t.escreve('G', '<', X, 1, bk ? p.hi : p.mu); t.escreve('N', 'VOLTAR', X + 12, 3, bk ? p.hi : p.mu);
    const tmax = info ? Math.max(70, R - 70 - t.largura('N', info) - 12) : 232;
    t.escreve('G', titulo, 70, 0, p.hi, tmax);
    if (info) t.dir('N', info, R, 3, p.mu);
    t.bloco(X, 16, W, 1, p.line);
  },
  marcaRisco(t, x, y, k) { const p = this.pal; t.ret(x, y, 6, 6, p.dim); if (k >= 1) t.bloco(x + 1, y + 1, 4, 4, k === 2 ? p.hi : p.mu); },
  barras(t, x, y, n) { const p = this.pal; for (let b = 0; b < 4; b++) t.bloco(x + b * 5, y + 10 - b * 3, 3, 3 + b * 3, b < n ? p.hi : p.dim); },
  anima(t, cx, cy, ms, kind) {                         // animação de leitura por módulo (monocromática)
    const p = this.pal, fade = f => junta(p.bg, p.hi, f < 0 ? 0 : f > 1 ? 1 : f);
    if (kind === 'nfc') {                              // campo RF pulsando ao redor do cartão
      const cw = 42, ch = 30, lx = cx - 21, ly = cy - 15;
      t.ret(lx, ly, cw, ch, p.mu); t.bloco(cx - 7, cy - 6, 14, 12, p.dim); t.bloco(cx - 7, cy - 6, 7, 7, p.hi);
      for (let k = 0; k < 3; k++) { const ph = (ms / 950 + k / 3) % 1, col = fade((1 - ph) * 0.85), w = cw + 12 + ph * 72, h = ch + 12 + ph * 56, ox = cx - w / 2, oy = cy - h / 2;
        for (let i = 0; i < w; i += 6) { t.bloco(ox + i, oy, 2, 2, col); t.bloco(ox + i, oy + h, 2, 2, col); }
        for (let i = 0; i < h; i += 6) { t.bloco(ox, oy + i, 2, 2, col); t.bloco(ox + w, oy + i, 2, 2, col); } }
    } else if (kind === 'ir') {                        // feixe saindo do emissor até o alvo
      const tx = cx + 40, ty = cy - 19;
      t.bloco(tx, ty, 2, 38, p.dim); t.bloco(tx + 20, ty, 2, 38, p.dim); t.bloco(tx, ty, 22, 2, p.dim); t.bloco(tx, ty + 36, 22, 2, p.dim);
      t.bloco(cx - 64, cy - 3, 4, 6, p.mu); t.bloco(cx - 60, cy - 6, 10, 12, p.hi);
      for (let q = 0; q < 4; q++) { const ph = (ms / 680 + q * 0.25) % 1, hh = 3 + ph * 20; t.bloco(Math.round(cx - 46 + ph * 82), Math.round(cy - hh / 2), 2, Math.round(hh), fade(1 - ph * 0.55)); }
    } else if (kind === 'ble') {                       // salto de frequência entre canais
      for (let i = 0; i < 7; i++) t.bloco(cx - 54, cy - 39 + i * 13, 108, 1, p.dim);
      t.bloco(cx - 60, cy - 4, 6, 9, p.mu); t.bloco(cx + 54, cy - 4, 6, 9, p.mu);
      const step = Math.floor(ms / 170);
      for (let j = 0; j < 5; j++) { const s = step - j, lane = (s * 5 + (s * s) % 7) % 7; t.bloco(cx - 52 + (s % 21) * 5 - 2, cy - 39 + lane * 13 - 3, 4, 6, fade(1 - j / 5)); }
    } else {                                           // wifi: ondas abrindo pra cima
      const ox = cx, oy = cy + 28; t.bloco(ox - 2, oy - 2, 4, 4, p.hi);
      for (let k = 0; k < 4; k++) { const ph = (ms / 820 + k / 4) % 1, r = 12 + ph * 58, col = fade((1 - ph) * 0.9);
        for (let a = -2.52; a < -0.62; a += 0.1) t.bloco(Math.round(ox + Math.cos(a) * r), Math.round(oy + Math.sin(a) * r), 2, 2, col); }
    }
  },
  tag(t, x, y, s) { const p = this.pal, w = t.largura('N', s) + 8; t.ret(x, y, w, 13, p.dim); t.escreve('N', s, x + 4, y + 2, p.mu); return w; },
  botao(d, t, id, lab, x, y, w, h, forte) { const p = this.pal, ap = d.botao(id, x, y, w, h); if (ap) { t.bloco(x, y, w, h, p.hi); t.centro('G', lab, x + w / 2, y + ((h - 11) >> 1), p.bg); } else { t.ret(x, y, w, h, forte ? p.hi : p.dim); t.centro('G', lab, x + w / 2, y + ((h - 11) >> 1), forte ? p.hi : p.tx); } },

  render(d, t, n, ms, dd) { const p = this.pal; t.limpa(p.bg); (this[n] || this.inicio).call(this, d, t, ms, dd); },

  // ---------------- HOME ----------------
  inicio(d, t, ms, dd) {
    const p = this.pal;
    t.dir('N', '03:12', R, 4, p.mu); t.bloco(X, 16, W, 1, p.line);

    t.escreve('N', 'CONEXÃO', X, 22, p.mu); t.dir('N', 'STA', DIV - 6, 22, p.mu);
    t.escreve('T', 'São João', X, 33, p.hi, 138);
    t.escreve('L', '192.168.0.17', X, 55, p.tx);
    t.escreve('N', '-66 dBm · ch 06', X, 71, p.mu); this.barras(t, DIV - 26, 69, 3);
    t.bloco(X, 86, DIV - X - 8, 1, p.line);

    const tile = (x, y, k, v, forte) => { t.escreve('N', k, x, y + 2, p.mu); t.escreve('G', v, x + t.largura('N', k) + 6, y, forte !== false ? p.hi : p.tx); };
    t.escreve('N', 'RECURSOS', X, 92, p.mu);
    tile(X, 104, 'BAT', '82%'); tile(X + 74, 104, 'PEN', '31G');
    tile(X, 120, 'IR', 'não', false); tile(X + 74, 120, 'NFC', 'ok');
    t.bloco(X, 136, DIV - X - 8, 1, p.line);

    t.escreve('N', 'OPERAÇÃO', X, 142, p.mu); t.dir('G', 'ocioso', DIV - 6, 141, p.tx);
    t.escreve('N', 'ÚLTIMO LOG', X, 164, p.mu);
    t.escreve('N', '[Wi-Fi]', X, 178, p.mu); t.escreve('L', 'scan: 7 redes', X + 48, 177, p.tx, 90);

    t.bloco(DIV, 22, 1, 182, p.line);
    t.escreve('N', 'CATEGORIAS', RX, 22, p.mu);
    CAT.forEach((c, i) => {
      const y = 34 + i * 27, ap = d.botao('cat' + i, RX, y, RW, 25);
      if (ap) { t.bloco(RX, y, RW, 25, p.panel); t.bloco(RX, y, 2, 25, p.hi); }
      t.escreve('G', c.n, RX + 8, y + 2, p.hi, 108);
      t.dir('N', String(c.it.length), R - 12, y + 4, p.mu);
      t.dir('G', '>', R, y + 2, p.dim);
      t.bloco(RX, y + 25, RW, 1, p.line);
    });
    SIS.forEach((s, i) => { const bw = (W - 18) / 4, bx = X + i * (bw + 6); this.botao(d, t, s[0], s[1], bx, 214, bw, 22, s[0] === 'logs'); });
  },

  // ---------------- CATEGORIA (grid 2 col) ----------------
  categoria(d, t, ms, dd) {
    const p = this.pal, c = CAT[d.catSel] || CAT[0];
    this.cab(d, t, c.n, c.it.length + ' ITENS');
    c.it.forEach((a, i) => {
      const col = i % 2, row = i / 2 | 0, cx = X + col * 152, cy = 26 + row * 33;
      const ap = d.botao('atk' + i, cx, cy, 144, 31);
      if (ap) { t.bloco(cx, cy, 144, 31, p.panel); t.bloco(cx, cy, 2, 31, p.hi); }
      if (a.a) this.marcaRisco(t, cx + 5, cy + 5, a.k); else t.bloco(cx + 6, cy + 6, 4, 4, p.dim);
      let rx = cx + 144; if (a.r) { const w = t.largura('N', a.r) + 7; t.ret(rx - w - 2, cy + 3, w, 12, p.dim); t.escreve('N', a.r, rx - w + 2, cy + 5, p.mu); rx -= w + 6; } else { t.dir('G', '>', rx - 2, cy + 2, p.dim); rx -= 12; }
      if (a.a) { t.dir('N', '!', rx, cy + 4, p.hi); rx -= 10; }
      t.escreve('G', SHORT[a.n] || a.n, cx + 16, cy + 2, p.hi, rx - cx - 18);
      t.escreve('N', a.d, cx + 16, cy + 17, p.mu, 122);
      t.bloco(cx, cy + 31, 144, 1, p.line);
    });
  },

  // ---------------- FICHA ----------------
  ataque(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d);
    this.cab(d, t, a.n, '');
    if (a.a) {
      t.escreve('N', 'O QUE FAZ', X, 24, p.mu); wrap(t, 'L', a.d + '.', X, 40, DIV - X - 6, 16, p.tx);
      t.escreve('N', 'REQUISITOS', X, 110, p.mu); let tx = X, ty = 124; const reqs = [this.baseReq(c.id)]; if (a.r) { const m = this.reqNome(a.r); if (!reqs.includes(m)) reqs.push(m); }
      reqs.forEach(rr => { if (tx + t.largura('N', rr) + 10 > DIV) { tx = X; ty += 18; } tx += this.tag(t, tx, ty, rr) + 6; });
      t.bloco(DIV, 24, 1, 158, p.line);
      t.escreve('N', 'RISCO', RX, 24, p.mu);
      for (let s = 0; s < 3; s++) t.bloco(RX + s * 18, 38, 15, 11, s <= a.k ? p.hi : p.dim);
      t.escreve('T', RISCO[a.k], RX, 55, p.hi);
      t.escreve('N', 'grava no pendrive', RX, 86, p.mu, RW);
      wrap(t, 'L', 'O que você vai ver: ' + (a.m || []).map(x => x.toLowerCase()).join(', ') + '.', RX, 104, RW, 16, p.mu);
      this.botao(d, t, 'iniciar', 'INICIAR ATAQUE', X, 210, W, 26, true);
    } else {
      t.escreve('N', 'O QUE FAZ', X, 26, p.mu); wrap(t, 'L', a.d + '.', X, 44, W, 18, p.tx);
      if (a.r) { t.escreve('N', 'REQUISITOS', X, 120, p.mu); this.tag(t, X, 134, this.reqNome(a.r)); }
      if (HINTS[a.n]) { t.escreve('N', 'DICA', X, 158, p.mu); wrap(t, 'L', HINTS[a.n], X, 172, W, 16, p.mu); }
      const lab = a.g === 'scan' ? 'ESCANEAR' : a.g === 'form' ? 'ABRIR TECLADO' : 'ABRIR';
      this.botao(d, t, 'iniciar', lab, X, 210, W, 26, true);
    }
  },
  baseReq(id) { return { wifi: 'Wi-Fi 2,4 GHz', rede: 'Wi-Fi 2,4 GHz', ble: 'BLE', nfc: 'NFC 13,56 MHz', ir: 'módulo IR' }[id]; },
  reqNome(r) { return { PC: 'quebra no PC', conn: 'rede conectada', pen: 'pendrive', IR: 'módulo IR' }[r] || r; },

  // ---------------- EXECUÇÃO (ataque; contadores próprios) ----------------
  exec(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d), dt = ms - (d.execIni || ms);
    this.cab(d, t, a.n, ''); t.dir('N', 'EM EXECUÇÃO', R, 3, p.hi);
    const seg = Math.floor(dt / 1000), rel = `${String(Math.floor(seg / 60)).padStart(2, '0')}:${String(seg % 60).padStart(2, '0')}`;
    const cols = ['TEMPO'].concat(a.m || []), cw = W / cols.length;
    cols.forEach((k, i) => { t.escreve('N', k, X + i * cw, 30, p.mu); t.escreve('D', k === 'TEMPO' ? rel : String(metric(k, dt)), X + i * cw, 42, p.hi); });
    t.bloco(X, 84, W, 1, p.line);
    (EXTRA[a.ex] || EXTRA._)(this, d, t, dt);
    if (a.ex === 'dicio') { this.botao(d, t, 'parar', 'PARAR', X, 210, 144, 26); this.botao(d, t, 'exsenha', d.revela ? 'OCULTAR SENHA' : 'MOSTRAR SENHA', X + 152, 210, 144, 26); }
    else if (a.ex === 'captura' || a.ex === 'pmkid') { this.botao(d, t, 'parar', 'PARAR', X, 210, 144, 26); this.botao(d, t, 'exlog', 'LOG', X + 152, 210, 144, 26); }
    else this.botao(d, t, 'parar', 'PARAR', X, 210, W, 26);
  },

  // ---------------- DETALHE de um item de lista ----------------
  detalhe(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d), rows = DS[a.ds] || [], r = rows[d.rowSel] || ['', ''];
    const cfg = (DET[a.ds] || (x => ({ campos: [['INFO', x[1]]], acoes: [] })))(r);
    this.cab(d, t, r[0] || a.n, c.n);
    cfg.campos.forEach((kv, i) => { const y = 28 + i * 24; t.escreve('N', kv[0], X, y, p.mu); let v = kv[1]; if (cfg.senha && kv[0].indexOf('SENHA') === 0) v = d.revela ? 'Fl@mengo10' : '********'; t.escreve('G', v, X, y + 10, p.tx, DIV - X - 6); });
    t.bloco(DIV, 24, 1, 158, p.line);
    t.escreve('N', 'AÇÕES', RX, 24, p.mu);
    const na = cfg.acoes.length, h = na > 4 ? 28 : 32, gap = na > 4 ? 35 : 40, y0 = na > 4 ? 32 : 38;
    cfg.acoes.slice(0, 5).forEach((ac, i) => this.botao(d, t, 'act:' + ac[1], ac[0], RX, y0 + i * gap, RW, h, ac[1].startsWith('go')));
    if (!na) t.escreve('L', 'sem ações', RX, 40, p.mu);
  },

  // ---------------- EVIL TWIN: modo -> (clonar: portal) | (falsa: nome + painel) -> execução ----------------
  evilmodo(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Evil Twin', 'modo');
    t.escreve('N', 'REDE REAL', X, 24, p.mu); t.escreve('G', 'São João · ch 06', X, 36, p.tx, W);
    wrap(t, 'L', 'Clonar copia o nome da rede real e usa um portal de roteador. Criar rede falsa usa um nome livre e um painel social.', X, 58, W, 16, p.mu);
    this.botao(d, t, 'evilclone', 'CLONAR ESTA REDE', X, 130, W, 32, true);
    this.botao(d, t, 'evilfake', 'CRIAR REDE FALSA', X, 170, W, 32);
  },
  ssidescolha(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Nome do AP falso', 'escolha');
    SSID_NOMES.forEach((n, i) => { const col = i % 2, row = i / 2 | 0, cx = X + col * 152, cy = 24 + row * 25, ap = d.botao('ssid' + i, cx, cy, 146, 23), on = (d.ssidSel || 0) === i;
      if (ap) { t.bloco(cx, cy, 146, 23, p.hi); t.escreve('G', n, cx + 6, cy + 5, p.bg, 132); }
      else { if (on) { t.bloco(cx, cy, 146, 23, p.panel); t.bloco(cx, cy, 2, 23, p.hi); } t.escreve('G', n, cx + 6, cy + 5, on ? p.hi : p.tx, 132); } });
  },
  painelescolha(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Painel social', SSID_NOMES[d.ssidSel || 0]);
    PAINEIS.forEach(([n, sub], i) => { const y = 26 + i * 34, ap = d.botao('painel' + i, X, y, W, 30), on = (d.painelSel || 0) === i;
      if (ap) { t.bloco(X, y, W, 30, p.panel); t.bloco(X, y, 2, 30, p.hi); } else if (on) t.bloco(X, y, 2, 30, p.hi);
      t.escreve('G', n, X + 10, y + 3, p.hi); t.escreve('N', sub, X + 10, y + 18, p.mu); t.dir('G', '>', R - 4, y + 10, p.dim); });
  },
  portais(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Evil Twin', 'escolher portal cativo');
    const rot = [], soc = [];
    PORTAIS.forEach((e, i) => (e[1] === 'social' ? soc : rot).push([e, i]));
    const cell = (e, i, cx, cy) => { const ap = d.botao('portal' + i, cx, cy, 96, 17), on = d.portal === i;
      if (ap) { t.bloco(cx, cy, 96, 17, p.hi); t.escreve('G', e[0], cx + 6, cy + 2, p.bg, 86); return; }
      if (on) { t.bloco(cx, cy, 96, 17, p.panel); t.bloco(cx, cy, 2, 17, p.hi); }
      t.escreve('G', e[0], cx + 6, cy + 2, on ? p.hi : p.tx, 86); };
    t.escreve('N', 'ROTEADORES', X, 20, p.mu);
    rot.forEach(([e, i], k) => cell(e, i, X + (k % 3) * 100, 32 + (k / 3 | 0) * 19));
    t.escreve('N', 'SOCIAIS', X, 142, p.mu);
    soc.forEach(([e, i], k) => cell(e, i, X + (k % 3) * 100, 154 + (k / 3 | 0) * 19));
  },
  evilexec(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), fake = d.evilModo === 'fake';
    const ssid = fake ? SSID_NOMES[d.ssidSel || 0] : 'São João (cópia)';
    const painel = fake ? PAINEIS[d.painelSel || 0][0] : PORTAIS[d.portal || 0][0];
    this.cab(d, t, 'Evil Twin', ''); t.dir('N', 'NO AR', R, 3, p.hi);
    t.escreve('N', 'AP FALSO', X, 22, p.mu); t.escreve('G', ssid, X, 34, p.tx, 148);
    t.escreve('N', fake ? 'PAINEL' : 'PORTAL', DIV + 8, 22, p.mu); t.escreve('G', painel, DIV + 8, 34, p.hi, RW - 8);
    t.escreve('N', 'no ar  ·  IP 192.168.4.1  ·  canal 06' + (d.evilDeauth ? '  ·  deauth' : ''), X, 52, p.mu);
    t.bloco(X, 66, W, 1, p.line);
    const seg = Math.floor(dt / 1000), rel = `${String(Math.floor(seg / 60)).padStart(2, '0')}:${String(seg % 60).padStart(2, '0')}`;
    const ncred = Math.min(2, Math.floor(dt / 5000)), ncli = 1 + Math.floor(dt / 2500) % 5;
    const stat = (x, k, v) => { t.escreve('N', k, x, 72, p.mu); t.escreve('D', v, x, 84, p.hi); };
    stat(X, 'TEMPO', rel); stat(X + 110, 'CLIENTES', String(ncli)); stat(X + 220, 'CREDS', String(ncred));
    t.bloco(X, 116, W, 1, p.line);
    const evs = [ncli ? '+ cliente AC:3F:A1:22:9B' : 'aguardando clientes', ncred ? 'senha capturada (' + ['ana.souza', 'bruno.rocha'][ncred - 1] + ')' : '- cliente saiu C8:47:8C', d.evilDeauth ? 'deauth: ok' : 'portal servido'];
    t.escreve('N', 'ÚLTIMO EVENTO', X, 122, p.mu); t.dir('L', evs[Math.floor(dt / 1800) % evs.length], R, 122, p.tx);
    this.botao(d, t, 'evildeauth', d.evilDeauth ? 'DEAUTH: ON' : 'DEAUTH: OFF', X, 142, 144, 26, d.evilDeauth);
    this.botao(d, t, 'trocarportal', fake ? 'TROCAR PAINEL' : 'TROCAR PORTAL', X + 152, 142, 144, 26);
    this.botao(d, t, 'evilcreds', 'VER CREDENCIAIS (' + ncred + ')', X, 174, W, 26);
    this.botao(d, t, 'parar', 'DERRUBAR AP', X, 210, W, 26);
  },
  // --- MITM multi-etapa: configurar -> confirmar -> ativo -> resumo ---
  mitmcfg(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'MITM', 'configurar');
    t.escreve('N', 'IP LOCAL', X, 24, p.mu); t.dir('L', '192.168.0.17', R, 24, p.tx);
    t.escreve('N', 'GATEWAY', X, 42, p.mu); t.dir('L', '192.168.0.1', R, 42, p.tx);
    t.bloco(X, 60, W, 1, p.line);
    const campo = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.ret(X, y + 12, W, 22, p.dim); t.escreve('L', v, X + 8, y + 18, p.tx); };
    campo(68, 'APARELHO ALVO', '192.168.0.14  (Smart TV)');
    campo(110, 'SITE A REDIRECIONAR', 'login.exemplo.com');
    campo(152, 'ENDEREÇO FALSO (IP)', '192.168.0.17');
    this.botao(d, t, 'mitmrevisar', 'REVISAR', X, 210, W, 26, true);
  },
  mitmconf(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'MITM', 'confirmar ataque');
    const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.dir('G', v, R, y - 1, p.tx); t.bloco(X, y + 18, W, 1, p.line); };
    kv(28, 'ALVO', '192.168.0.14'); kv(52, 'REDE', 'São João'); kv(76, 'DOMÍNIO', 'login.exemplo.com'); kv(100, 'IP FALSO', '192.168.0.17');
    t.escreve('N', 'RISCO', X, 128, p.mu); for (let s = 0; s < 3; s++) t.bloco(X + 60 + s * 16, 126, 13, 10, p.hi); t.dir('G', 'ALTO', R, 127, p.hi);
    t.escreve('L', 'intercepta e pode redirecionar o tráfego do alvo', X, 152, p.mu);
    this.botao(d, t, 'parar', 'CANCELAR', X, 210, 144, 26); this.botao(d, t, 'mitmconfirma', 'CONFIRMAR', X + 152, 210, 144, 26, true);
  },
  mitmintro(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'MITM', 'reconhecimento');
    t.escreve('N', 'IP LOCAL', X, 26, p.mu); t.dir('L', '192.168.0.17', R, 26, p.tx);
    t.escreve('N', 'GATEWAY', X, 46, p.mu); t.dir('L', '192.168.0.1', R, 46, p.tx);
    t.escreve('N', 'ALVO SUGERIDO', X, 66, p.mu); t.dir('G', '192.168.0.14 (Smart TV)', R, 65, p.hi);
    t.bloco(X, 86, W, 1, p.line);
    wrap(t, 'L', 'Fica entre o alvo e o gateway (ARP spoof), captura HTTP e DNS e pode redirecionar. Restaura o ARP ao parar.', X, 96, W, 16, p.mu);
    this.botao(d, t, 'mitmcfgir', 'CONFIGURAR', X, 174, 144, 26, true); this.botao(d, t, 'mitmdados2', 'VER DADOS', X + 152, 174, 144, 26);
  },
  mitmativo(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), resolvendo = dt < 1500;
    this.cab(d, t, 'MITM', ''); t.dir('N', resolvendo ? 'RESOLVENDO' : 'ATIVO', R, 3, p.hi);
    t.escreve('N', 'ALVO', X, 22, p.mu); t.dir('L', (d.mitmAlvo || '192.168.0.14') + (resolvendo ? ' · resolvendo ARP…' : ' · MAC ok · gw ok'), R, 22, resolvendo ? p.mu : p.tx);
    t.bloco(X, 40, W, 1, p.line);
    const nd = metric('DNS', dt), nh = metric('HTTP', dt);
    const stat = (x, k, v) => { t.escreve('N', k, x, 48, p.mu); t.escreve('D', v, x, 60, p.hi); };
    stat(X, 'TX', String(nh * 3 + nd)); stat(X + 110, 'DESCARTES', String(Math.floor(dt / 4000))); stat(X + 220, 'LOGINS', String(Math.min(3, Math.floor(dt / 5000))));
    t.bloco(X, 98, W, 1, p.line);
    t.escreve('N', 'DNS', X, 104, p.mu); t.dir('G', nd + ' · falsos ' + (nd >> 1), R, 103, p.tx);
    t.escreve('N', 'HTTP', X, 122, p.mu); t.dir('G', nh + ' requisições', R, 121, p.tx);
    t.escreve('N', 'ÚLTIMO DNS', X, 142, p.mu); t.dir('L', 'login.exemplo.com -> 192.168.0.17', R, 142, p.mu);
    t.escreve('N', 'ÚLTIMO HTTP', X, 160, p.mu); t.dir('L', 'POST /login (ana.souza)', R, 160, p.mu);
    t.escreve('L', 'restaura ARP ao parar · dados -> /cyberdeck/mitm/', X, 184, p.mu);
    this.botao(d, t, 'parar', 'PARAR', X, 210, 144, 26); this.botao(d, t, 'mitmdados', 'PARAR E VER DADOS', X + 152, 210, 144, 26, true);
  },
  mitmresumo(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.resumoIni || ms); this.cab(d, t, 'MITM', 'resumo da sessão');
    t.escreve('N', 'ALVO', X, 24, p.mu); t.dir('L', (d.mitmAlvo || '192.168.0.14') + ' · São João', R, 24, p.tx); t.bloco(X, 42, W, 1, p.line);
    const kv = (x, y, k, v) => { t.escreve('N', k, x, y, p.mu); t.escreve('G', v, x + 92, y - 1, p.hi); };
    kv(X, 52, 'TX', '1.284'); kv(X, 74, 'DNS', '37'); kv(X, 96, 'FALSOS', '12');
    kv(RX, 52, 'HTTP', '58'); kv(RX, 74, 'LOGINS', '2'); kv(RX, 96, 'DESCARTES', '3');
    t.bloco(X, 118, W, 1, p.line);
    const est = dt < 2000 ? 'salvando evidências…' : 'evidências salvas no pendrive';
    t.escreve('N', 'GRAVAÇÃO', X, 126, p.mu); t.dir('G', est, R, 125, dt < 2000 ? p.tx : p.hi);
    t.escreve('L', '/cyberdeck/mitm/sessoes.jsonl · dns.jsonl', X, 146, p.mu);
    this.botao(d, t, 'mitmdados2', 'VER DADOS', X, 210, 144, 26); this.botao(d, t, 'mitmcfg2', 'NOVA SESSÃO', X + 152, 210, 144, 26);
  },
  confirma(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'CONFIRMAR', '');
    t.centro('G', d.confirmTxt || 'Tem certeza?', 160, 96, p.hi, W - 10);
    this.botao(d, t, 'parar', 'CANCELAR', X, 210, 144, 26); this.botao(d, t, 'confirmaok', 'CONFIRMAR', X + 152, 210, 144, 26, true);
  },
  msg(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'FEITO', '');
    t.centro('T', d.msg || 'ok', 160, 108, p.hi, W - 8);
    this.botao(d, t, 'parar', 'OK', X, 210, W, 26, true);
  },

  // ---------------- FERRAMENTAS: lista / scan / form / info ----------------
  lista(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d), rows = DS[a.ds] || [];
    this.cab(d, t, a.n, rows.length + ' itens');
    (rows.length ? rows : [['-', 'vazio']]).slice(0, 7).forEach((e, i) => {
      const y = 24 + i * 26, ap = d.botao('row' + i, X, y, W, 24);
      if (ap) { t.bloco(X, y, W, 24, p.panel); t.bloco(X, y, 2, 24, p.hi); }
      t.escreve('G', e[0], X + 8, y + 2, p.hi, 150);
      t.dir('L', e[1], R - 4, y + 3, p.mu);
      t.bloco(X, y + 24, W, 1, p.line);
    });
  },
  scan(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d), rows = DS[a.ds] || [], dt = ms - (d.scanIni || ms);
    if (dt < 1500) {
      this.cab(d, t, a.n, 'lendo');
      this.anima(t, 160, 104, ms, a.ds === 'nfc' ? 'nfc' : a.ds === 'ble' ? 'ble' : 'wifi');
      const msg = a.ds === 'nfc' ? 'aproxime o cartão' : a.ds === 'ble' ? (dt < 500 ? 'iniciando Bluetooth' : 'procurando dispositivos') : 'escaneando';
      t.centro('L', msg + '.'.repeat(1 + Math.floor(dt / 350) % 3), 160, 164, p.mu);
      return;
    }
    if (a.ds === 'nfc') {
      const cc = CARDS_DET[0]; this.cab(d, t, a.n, 'cartão lido');
      const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.escreve('L', v, X, y + 11, p.tx, W); };
      kv(30, 'UID', cc.uid); kv(58, 'TIPO', cc.tipo); kv(86, 'SAK / ATQA', cc.sak + ' / ' + cc.atqa); kv(114, cc.seg.indexOf('set') >= 0 ? 'SETORES' : 'PÁGINAS', cc.seg);
      this.botao(d, t, 'vercartao', 'VER CARTÃO', X, 210, W, 26, true); return;
    }
    if (a.ds === 'ble') {
      this.cab(d, t, a.n, rows.length + ' dispositivos');
      rows.slice(0, 5).forEach((e, i) => { const y = 28 + i * 30, ap = d.botao('row' + i, X, y, W, 28);
        if (ap) { t.bloco(X, y, W, 28, p.panel); t.bloco(X, y, 2, 28, p.hi); }
        const nome = e[0] || 'Apple · sem nome';
        t.escreve('G', nome, X + 8, y + 2, p.hi, 150); t.escreve('N', i % 2 ? 'só anúncio' : 'conectável', X + 8, y + 16, p.mu);
        const dbm = parseInt((e[1].match(/-?\d+/) || ['-70'])[0]); t.dir('L', dbm + ' dBm', R - 26, y + 9, p.mu); this.barras(t, R - 20, y + 8, nivel(dbm));
        t.bloco(X, y + 28, W, 1, p.line); });
      this.botao(d, t, 'blerescan', 'RE-ESCANEAR', X, 210, W, 26);
      return;
    }
    if (a.ds === 'redes') {
      const FILT = ['todas', 'abertas', 'WPS', 'WPA3'], fsel = d.wfiltro || 0;
      this.cab(d, t, a.n, rows.length + ' redes');
      let fx = X; FILT.forEach((f, i) => { const on = fsel === i, w = t.largura('N', f) + 8; d.botao('wf' + i, fx, 20, w, 14); if (on) { t.bloco(fx, 20, w, 14, p.hi); t.escreve('N', f, fx + 4, 22, p.bg); } else { t.ret(fx, 20, w, 14, p.dim); t.escreve('N', f, fx + 4, 22, p.mu); } fx += w + 4; });
      let lst = rows.map((e, i) => ({ e, i }));
      if (fsel === 1) lst = lst.filter(o => /ABERTA/.test(o.e[1]));
      else if (fsel === 2) lst = lst.filter(o => o.i % 3 === 0);
      else if (fsel === 3) lst = lst.filter(o => o.e[0] === 'CASA_5G');
      if (!lst.length) { t.centro('L', 'nenhuma rede neste filtro', 160, 120, p.mu); return; }
      lst.slice(0, 5).forEach((o, k) => { const e = o.e, i = o.i, y = 40 + k * 32, ap = d.botao('row' + i, X, y, W, 30);
        if (ap) { t.bloco(X, y, W, 30, p.panel); t.bloco(X, y, 2, 30, p.hi); }
        const salva = REDES_SALVAS.includes(e[0]), conn = e[0] === 'São João', aberta = /ABERTA/.test(e[1]), wps = i % 3 === 0;
        if (salva) t.escreve('G', '*', X + 8, y + 4, p.hi); const tx0 = X + (salva ? 20 : 8);
        t.escreve('G', e[0], tx0, y + 3, conn ? p.hi : p.tx, 150);
        let sub = conn ? 'conectada · 192.168.0.17' : (aberta ? 'aberta' : e[0] === 'CASA_5G' ? 'WPA3' : 'WPA2') + (wps ? ' · WPS' : '');
        t.escreve('N', sub, tx0, y + 17, conn ? p.hi : p.mu, 190);
        const dbm = parseInt((e[1].match(/-\d+/) || ['-70'])[0]); t.dir('L', dbm + ' dBm', R - 26, y + 10, p.mu); this.barras(t, R - 20, y + 9, nivel(dbm));
        t.bloco(X, y + 30, W, 1, p.line); });
      return;
    }
    this.cab(d, t, a.n, rows.length + ' encontrados');
    rows.slice(0, 7).forEach((e, i) => {
      const y = 24 + i * 26, ap = d.botao('row' + i, X, y, W, 24);
      if (ap) { t.bloco(X, y, W, 24, p.panel); t.bloco(X, y, 2, 24, p.hi); }
      t.escreve('G', e[0], X + 8, y + 2, p.hi, 170);
      t.dir('L', e[1], R - 4, y + 3, p.mu);
      t.bloco(X, y + 24, W, 1, p.line);
    });
  },
  // --- NFC: ficha do cartão, hex dump, emulação, gravação ---
  cartao(d, t, ms, dd) {
    const p = this.pal, c = CARDS_DET[d.cardSel || 0];
    this.cab(d, t, c.tipo.indexOf('NTAG') >= 0 ? 'Etiqueta NTAG' : 'Cartão', c.uid.length > 12 ? '7 bytes' : '4 bytes');
    const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.escreve('L', v, X, y + 11, p.tx, DIV - X - 6); };
    kv(26, 'UID', c.uid); kv(52, 'TIPO', c.tipo); kv(78, 'SAK / ATQA', c.sak + ' / ' + c.atqa); kv(104, c.seg.indexOf('set') >= 0 ? 'SETORES' : 'PÁGINAS', c.seg); kv(130, 'NDEF', c.ndef || '(sem NDEF)');
    t.bloco(DIV, 24, 1, 158, p.line);
    const acts = [['DADOS', 'scr:nfcdados'], ['SALVAR', 'msg:Cartão salvo no pendrive'], ['RENOMEAR', 'msg:renomear (teclado)'], c.clona ? ['CLONAR', 'go:nfc:Copiar um cartão salvo'] : ['SÓ UID', 'nada'], ['APAGAR', 'confirm:Apagar este cartão?|msg:Cartão apagado']];
    acts.forEach((a, i) => this.botao(d, t, 'act:' + a[1], a[0], RX, 26 + i * 34, RW, 30, a[1].startsWith('go')));
  },
  nfcdados(d, t, ms, dd) {
    const p = this.pal, cs = d.cardSel || 0, pag = d.pag || 0, base = pag * 7 * 8;
    this.cab(d, t, 'Dados do cartão', 'pág ' + (pag + 1) + '/8');
    for (let r = 0; r < 7; r++) { const off = base + r * 8, y = 26 + r * 22;
      let hex = '', asc = ''; for (let b = 0; b < 8; b++) { const v = (off + b + cs * 17) * 37 & 255; hex += v.toString(16).padStart(2, '0') + ' '; asc += (v >= 32 && v < 127) ? String.fromCharCode(v) : '.'; }
      t.escreve('N', off.toString(16).padStart(4, '0'), X, y + 2, p.mu); t.escreve('L', hex, X + 42, y, p.tx); t.escreve('L', asc, R - 60, y, p.mu); t.bloco(X, y + 19, W, 1, p.line); }
    this.botao(d, t, 'nfcprev', 'ANTERIOR', X, 210, 144, 26); this.botao(d, t, 'nfcnext', 'PRÓXIMO', X + 152, 210, 144, 26);
  },
  nfcemula(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), c = CARDS_DET[d.cardSel || 0];
    this.cab(d, t, 'Emular cartão', 'ativo');
    t.escreve('N', 'UID EMULADO', X, 26, p.mu); t.escreve('G', c.uid, X, 38, p.hi, 150);
    t.escreve('N', 'CARTÃO', X, 62, p.mu); t.escreve('L', (d.cardSel || 0) + 1 + ' de ' + CARDS_DET.length, X, 74, p.tx);
    t.escreve('N', 'NDEF', X, 92, p.mu); t.escreve('L', c.ndef || 'cartão bruto', X, 104, p.tx, 150);
    t.escreve('N', 'APDUs', X, 124, p.mu); t.escreve('T', String(Math.floor(dt / 400)), X, 136, p.hi);
    this.anima(t, 242, 96, ms, 'nfc');
    this.botao(d, t, 'emulatroca', 'TROCAR CARTÃO', X, 210, 144, 26); this.botao(d, t, 'parar', 'PARAR', X + 152, 210, 144, 26);
  },
  nfcgrava(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), done = dt > 2500;
    this.cab(d, t, 'Gravar etiqueta', done ? 'concluído' : 'gravando');
    t.escreve('N', 'TLV', X, 32, p.mu); t.dir('L', '48 bytes (2 páginas)', R, 32, p.tx);
    t.escreve('N', done ? 'CONFERIDO' : 'PÁGINAS', X, 60, p.mu); t.dir('G', done ? 'ok' : Math.min(8, Math.floor(dt / 300)) + ' de 8', R, 59, done ? p.hi : p.tx);
    t.ret(X, 86, W, 12, p.dim); t.bloco(X + 2, 88, (W - 4) * clamp01(dt / 2500), 8, p.hi);
    t.escreve('L', done ? 'etiqueta gravada e conferida' : 'não tire o cartão…', X, 112, p.mu);
    this.botao(d, t, 'parar', done ? 'OK' : 'CANCELAR', X, 210, W, 26, done);
  },
  // --- NFC: clonar p/ destino e trocar UID (telas dedicadas) ---
  nfcclone(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), done = dt > 6000;
    this.cab(d, t, 'Copiar cartão', dt < 1500 ? 'encoste o destino' : done ? 'concluído' : 'gravando');
    if (dt < 1500) { this.anima(t, 242, 100, ms, 'nfc'); t.escreve('L', 'encoste o cartão de destino', X, 44, p.tx, 200); t.escreve('N', 'depois tire o original', X, 68, p.mu); this.botao(d, t, 'parar', 'CANCELAR', X, 210, W, 26); return; }
    t.escreve('N', 'ORIGEM', X, 30, p.mu); t.dir('L', '04:9F:2B:7A', R, 30, p.tx);
    t.escreve('N', 'MODO', X, 52, p.mu); t.dir('G', 'Gen1a: UID + dados', R, 51, p.tx);
    const n = Math.min(16, Math.floor((dt - 1500) / 280));
    t.escreve('N', 'BLOCOS', X, 76, p.mu); t.dir('G', done ? 'ok' : n + ' de 16', R, 75, done ? p.hi : p.tx);
    t.ret(X, 98, W, 12, p.dim); t.bloco(X + 2, 100, (W - 4) * clamp01(n / 16), 8, p.hi);
    t.escreve('L', done ? 'clonado com sucesso' : dt < 2500 ? 'testando desbloqueio Gen1a…' : 'gravando blocos…', X, 124, p.mu);
    this.botao(d, t, 'parar', done ? 'OK' : 'CANCELAR', X, 210, W, 26, done);
  },
  nfcuid(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), done = dt > 3000;
    if (!d.uidGrav) {
      this.cab(d, t, 'Trocar UID', 'novo UID');
      t.escreve('N', 'NOVO UID (8 hex)', X, 28, p.mu); t.ret(X, 42, W, 24, p.dim); t.escreve('G', d.tecBuf || 'DE:AD:BE:EF', X + 8, 48, p.tx, W - 16);
      wrap(t, 'L', 'Só MIFARE Classic Gen1a, UID de 4 bytes. Grava e confere o bloco 0 (UID+BCC). Use apenas em cartões seus.', X, 78, W, 16, p.mu);
      this.botao(d, t, 'uidtec', 'DIGITAR', X, 150, 144, 26); this.botao(d, t, 'uidgrava', 'GRAVAR', X + 152, 150, 144, 26, true);
      this.botao(d, t, 'parar', 'VOLTAR', X, 210, W, 26); return;
    }
    this.cab(d, t, 'Trocar UID', done ? 'concluído' : 'gravando');
    t.escreve('N', 'UID ALVO', X, 32, p.mu); t.dir('L', d.tecBuf || 'DE:AD:BE:EF', R, 32, p.tx);
    t.escreve('N', done ? 'CONFERIDO' : 'BLOCO 0', X, 58, p.mu); t.dir('G', done ? 'ok' : 'gravando…', R, 57, done ? p.hi : p.tx);
    t.ret(X, 82, W, 12, p.dim); t.bloco(X + 2, 84, (W - 4) * clamp01(dt / 3000), 8, p.hi);
    t.escreve('L', 'encoste o Gen1a · ' + (done ? 'gravado no bloco 0' : dt < 1200 ? 'testando desbloqueio…' : dt < 2200 ? 'gravando bloco 0…' : 'conferindo UID…'), X, 110, p.mu);
    this.botao(d, t, 'parar', done ? 'OK' : 'CANCELAR', X, 210, W, 26, done);
  },
  // --- IR: aprender e TV-B-Gone ---
  iraprende(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), got = dt > 2600;
    this.cab(d, t, 'Aprender comando', got ? 'capturado' : 'aprendendo');
    this.anima(t, 242, 92, ms, 'ir');
    t.escreve('L', got ? 'comando capturado!' : 'aponte o controle e aperte um botão', X, 40, got ? p.hi : p.tx, 200);
    t.escreve('N', 'TRANSIÇÕES', X, 92, p.mu); t.escreve('T', String(Math.min(67, Math.floor(dt / 40))), X, 104, p.hi);
    t.escreve('N', 'RECEPTOR (S)', X, 140, p.mu); t.dir('L', 'IO39 · VS1838B', R, 140, p.tx);
    if (got) { t.escreve('N', 'PROTOCOLO', X, 162, p.mu); t.dir('L', 'NEC · 0x20DF / 0x10', R, 162, p.tx); }
    this.botao(d, t, 'parar', got ? 'SALVAR' : 'CANCELAR', X, 210, W, 26, got);
  },
  tvgone(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms), mar = ['Samsung', 'LG', 'Sony', 'Philips', 'Panasonic'];
    this.cab(d, t, 'Desligar TVs', 'enviando');
    this.anima(t, 242, 92, ms, 'ir');
    t.escreve('N', 'MARCA ATUAL', X, 40, p.mu); t.escreve('T', mar[Math.floor(dt / 700) % mar.length], X, 54, p.hi);
    t.escreve('N', 'ENVIOS', X, 92, p.mu); t.escreve('T', String(Math.floor(dt / 120)), X, 104, p.hi);
    t.escreve('N', 'BASE', X, 140, p.mu); t.dir('L', mar.length + ' códigos de power', R, 140, p.tx);
    t.escreve('L', 'aponte o emissor (IO38) para a TV', X, 164, p.mu);
    this.botao(d, t, 'parar', 'PARAR', X, 210, W, 26);
  },
  form(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d), conectar = a.n.indexOf('Conectar') === 0;
    this.cab(d, t, a.n, 'teclado');
    if (conectar) {
      [['SSID', ''], ['SENHA', '']].forEach(([k], i) => { const y = 30 + i * 44; t.escreve('N', k, X, y, p.mu); t.ret(X, y + 14, W, 24, p.dim); t.escreve('L', i === 0 ? (d.tecBuf || '_') : (d.tecBuf ? '********' : '_'), X + 8, y + 20, p.tx, W - 16); });
    } else {
      t.escreve('N', 'TIPO', X, 26, p.mu);
      ['URL', 'Texto', 'vCard'].forEach((tp, i) => { const bx = X + i * 96, on = (d.rowSel % 3) === i; d.botao('tipo' + i, bx, 38, 88, 22); if (on) { t.bloco(bx, 38, 88, 22, p.hi); t.centro('G', tp, bx + 44, 44, p.bg); } else { t.ret(bx, 38, 88, 22, p.dim); t.centro('G', tp, bx + 44, 44, p.tx); } });
      if ((d.rowSel % 3) === 2) { [['NOME', ''], ['TELEFONE', ''], ['E-MAIL', '']].forEach(([k], i) => { const y = 70 + i * 34; t.escreve('N', k, X, y, p.mu); t.ret(X, y + 12, W, 20, p.dim); t.escreve('L', '_', X + 8, y + 17, p.tx); }); }
      else { t.escreve('N', 'CONTEÚDO', X, 74, p.mu); t.ret(X, 88, W, 24, p.dim); t.escreve('L', d.tecBuf || '_', X + 8, 94, p.tx, W - 16); }
    }
    d.botao('abrirtec', X, 28, W, 120);
    t.escreve('N', 'toque no campo para abrir o teclado', X, 180, p.mu);
    this.botao(d, t, conectar ? 'wificonectar' : 'nfcgravar', 'CONFIRMAR', X, 210, W, 26, true);
  },
  info(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d), lendo = ['Emular cartão', 'Aprender comando', 'Desligar TVs'].includes(a.n);
    this.cab(d, t, a.n, '');
    wrap(t, 'L', INFO[a.n] || (a.d + '.'), X, 40, lendo ? 198 : W, 18, p.tx);
    if (lendo) this.anima(t, 246, 92, ms, a.n === 'Emular cartão' ? 'nfc' : 'ir');
    if (a.r) { t.escreve('N', 'REQUISITOS', X, 150, p.mu); this.tag(t, X, 164, this.reqNome(a.r)); }
    this.botao(d, t, 'parar', a.n === 'Aprender comando' || a.n === 'Desligar TVs' ? 'INICIAR' : 'OK', X, 210, W, 26, true);
  },

  // --- Conectar: conectando / erro / conectado ---
  wifiresult(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.execIni || ms);
    const known = ['São João', 'CASA_5G', 'Oficina', 'lab_teste', 'SKO'], ssid = d.tecBuf || '';
    const erro = !ssid ? 'informe o SSID' : (!known.includes(ssid) ? 'rede não encontrada' : '');
    if (erro) { this.cab(d, t, 'Conectar', 'erro'); t.centro('T', erro, 160, 92, p.hi, W - 8); t.centro('L', 'verifique o nome e a senha e tente de novo', 160, 128, p.mu, W - 8); this.botao(d, t, 'parar', 'TENTAR DE NOVO', X, 210, W, 26, true); return; }
    if (dt < 2200) { this.cab(d, t, 'Conectar', 'conectando'); this.anima(t, 160, 96, ms, 'wifi'); t.centro('L', 'conectando a ' + ssid + '…', 160, 170, p.mu); this.botao(d, t, 'parar', 'CANCELAR', X, 210, W, 26); return; }
    this.cab(d, t, 'Conectado', ssid);
    t.escreve('N', 'IP', X, 34, p.mu); t.dir('G', '192.168.0.17', R, 33, p.tx);
    t.escreve('N', 'MAC', X, 58, p.mu); t.dir('L', '82:1A:7C:4D:0E:55 (aleatório)', R, 58, p.mu);
    t.escreve('N', 'SINAL', X, 80, p.mu); t.dir('G', '-66 dBm · ch 06', R, 79, p.tx);
    t.bloco(X, 102, W, 1, p.line);
    this.botao(d, t, 'operacoes', 'OPERAÇÕES NA REDE', X, 146, W, 26);
    this.botao(d, t, 'mitmir', 'INTERCEPTAR TRÁFEGO (MITM)', X, 176, W, 26);
    this.botao(d, t, 'parar', 'DESCONECTAR', X, 210, W, 26);
  },
  // --- seletor de alvo p/ deauth / captura / pmkid ---
  wifialvo(d, t, ms, dd) {
    const p = this.pal, [c, a] = this.cur(d), cap = a.ex === 'captura', wpaOnly = a.ex !== 'deauth';
    this.cab(d, t, a.n, 'escolher alvo');
    t.escreve('N', cap ? 'SELECIONE A REDE (ou escuta passiva)' : 'SELECIONE A REDE', X, 22, p.mu);
    const redes = DS.redes.map((e, i) => ({ e, i })).filter(o => !wpaOnly || !/ABERTA/.test(o.e[1]));
    redes.slice(0, cap ? 5 : 6).forEach((o, k) => this.linha(d, t, 'wa' + o.i, 38 + k * 28, o.e[0], o.e[1], 28));
    if (cap) this.botao(d, t, 'wapassiva', 'ESCUTA PASSIVA (todos os canais)', X, 210, W, 26);
  },

  // ---------------- SERVIÇOS / HTTP / DADOS (drill-down) ----------------
  linha(d, t, id, y, main, sub, h) { const p = this.pal, ap = d.botao(id, X, y, W, h - 2);
    if (ap) { t.bloco(X, y, W, h - 2, p.panel); t.bloco(X, y, 2, h - 2, p.hi); }
    t.escreve('G', main, X + 10, y + 2, p.hi, 184); t.escreve('N', sub, X + 10, y + 16, p.mu, R - X - 20); t.bloco(X, y + h - 2, W, 1, p.line); return ap; },
  servmenu(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Serviços expostos', '5 serviços');
    SERVS.forEach(([n, k, alvo], i) => { const y = 26 + i * 36, ap = d.botao('serv' + i, X, y, W, 32);
      if (ap) { t.bloco(X, y, W, 32, p.panel); t.bloco(X, y, 2, 32, p.hi); }
      t.escreve('G', n, X + 10, y + 3, p.hi); t.escreve('N', alvo ? 'precisa escolher alvo' : 'varredura direta', X + 10, y + 19, p.mu);
      t.dir('G', '>', R - 4, y + 11, p.dim); });
  },
  alvo(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Escolher aparelho', d.alvoPara === 'http' ? 'HTTP' : (SERVS[d.servSel] || ['', ''])[1].toUpperCase());
    if (!DS.hosts.length) { t.escreve('L', 'abra o Reconhecimento primeiro', X, 44, p.mu); return; }
    DS.hosts.slice(0, 7).forEach((e, i) => this.linha(d, t, 'alvorow' + i, 26 + i * 26, e[0], e[1], 26));
  },
  servlista(d, t, ms, dd) {
    const p = this.pal, s = SERVS[d.servSel] || SERVS[0], rows = SERV_RES[s[1]] || [], dt = ms - (d.servIni || ms), buscando = dt < 2500;
    this.cab(d, t, s[0], buscando ? 'buscando' : rows.length + ' achados');
    let y0 = 26; if (s[2]) { t.escreve('N', 'ALVO ' + DS.hosts[d.alvoSel || 0][0], X, 22, p.mu); y0 = 40; }
    if (buscando) { const prog = s[1] === 'banners' ? 'porta ' + Math.min(9, 1 + Math.floor(dt / 280)) + ' de 9' : s[1] === 'snmp' ? 'consulta ' + Math.min(6, 1 + Math.floor(dt / 420)) + ' de 6' : 'procurando respostas…'; t.centro('L', prog, 160, 112, p.mu); this.botao(d, t, 'parar', 'PARAR', X, 210, W, 26); return; }
    if (!rows.length) { t.centro('T', 'VAZIO', 160, 100, p.mu); t.centro('L', 'nenhuma resposta do alvo', 160, 128, p.mu); this.botao(d, t, 'servnova', 'NOVA BUSCA', X, 210, W, 26); return; }
    rows.slice(0, 5).forEach((e, i) => this.linha(d, t, 'servrow' + i, y0 + i * 28, e[0], e[1], 28));
    this.botao(d, t, 'servnova', 'NOVA BUSCA', X, 210, W, 26);
  },
  servdet(d, t, ms, dd) {
    const p = this.pal, s = SERVS[d.servSel] || SERVS[0], e = (SERV_RES[s[1]] || [])[d.servRow] || ['', ''], pg = d.servPg || 0;
    const pags = [['TIPO', s[0]], ['NOME', e[0]], ['ENDEREÇO', '192.168.0.14 · porta ' + (e[0].split('/')[0] || '80')], ['DETALHE', e[1]], ['COLETA', 'via ' + s[1].toUpperCase() + ' · recon/servicos.jsonl']];
    this.cab(d, t, e[0] || 'Serviço', (pg + 1) + '/5');
    t.escreve('N', pags[pg][0], X, 42, p.mu); wrap(t, 'G', pags[pg][1], X, 62, W, 22, p.hi);
    this.botao(d, t, 'servdetprev', 'ANTERIOR', X, 210, 144, 26); this.botao(d, t, 'servdetnext', 'PRÓXIMO', X + 152, 210, 144, 26);
  },
  httplista(d, t, ms, dd) {
    const p = this.pal, alvo = DS.hosts[d.alvoSel || 0][0], dt = ms - (d.httpIni || ms), testando = dt < 2500;
    this.cab(d, t, 'Superfície HTTP', testando ? 'testando' : 'concluído');
    t.escreve('N', 'ALVO ' + alvo + ':80 · 443 aberta', X, 22, p.mu);
    if (testando) { const paths = ['OPTIONS /', 'HEAD /', 'GET /', 'GET /admin', 'GET /login', 'GET /status', 'GET /config', 'GET /api', 'GET /setup', 'GET /debug'], n = Math.min(10, 1 + Math.floor(dt / 240));
      t.escreve('L', paths[n - 1] + ' · ' + n + ' de 10', X, 48, p.tx); t.ret(X, 66, W, 10, p.dim); t.bloco(X + 2, 68, (W - 4) * clamp01(n / 10), 6, p.hi);
      this.botao(d, t, 'parar', 'PARAR', X, 210, W, 26); return; }
    HTTP_RES.forEach((e, i) => this.linha(d, t, 'httprow' + i, 42 + i * 28, e[0], e[1], 28));
  },
  monitorar(d, t, ms, dd) {
    const p = this.pal, dt = ms - (d.monIni || ms);
    if (!d.monOn) { this.cab(d, t, 'Monitorar', 'aparelhos novos');
      wrap(t, 'L', 'Faz uma varredura de referência e depois avisa quando um aparelho novo entra na rede. Horários em HH:MM desde o boot.', X, 36, W, 16, p.mu);
      this.botao(d, t, 'moniniciar', 'INICIAR MONITOR', X, 210, W, 26, true); return; }
    const base = dt < 2500;
    this.cab(d, t, 'Monitorar', base ? 'mapeando' : 'monitorando');
    t.escreve('N', base ? 'MAPEANDO A REDE' : 'MONITORANDO', X, 24, p.mu);
    t.dir('N', (base ? 6 : 6 + Math.min(3, Math.floor(dt / 3000))) + ' conhecidos · ' + (base ? 0 : Math.min(3, Math.floor(dt / 3000))) + ' novos', R, 24, p.mu);
    t.bloco(X, 40, W, 1, p.line);
    if (base) t.centro('L', 'registrando aparelhos atuais…', 160, 112, p.mu);
    else [['AC:3F:A1:22:9B', '00:02'], ['E5:5C:7D:0A:14', '00:05'], ['48:E7:DA:3B:71', '00:07']].slice(0, 1 + Math.min(2, Math.floor(dt / 3000))).forEach((e, i) => { const y = 48 + i * 34; t.escreve('G', e[0], X + 8, y + 2, p.hi); t.escreve('N', 'entrou ' + e[1] + ' · 192.168.0.' + (20 + i), X + 8, y + 17, p.mu); t.dir('N', 'novo', R - 6, y + 9, p.hi); t.bloco(X, y + 32, W, 1, p.line); });
    this.botao(d, t, 'parar', 'PARAR', X, 210, 144, 26); this.botao(d, t, 'monnovo', 'NOVO MONITOR', X + 152, 210, 144, 26);
  },
  dadoslista(d, t, ms, dd) {
    const p = this.pal, cat = DS.dados[d.dadoCat || 0], rows = DADOS_REG[d.dadoCat || 0] || [];
    this.cab(d, t, cat[0], rows.length + ' registros');
    t.escreve('N', cat[1], X, 22, p.mu);
    rows.slice(0, 6).forEach((e, i) => this.linha(d, t, 'dadorow' + i, 38 + i * 28, e[0], e[1], 28));
  },
  dadosdet(d, t, ms, dd) {
    const p = this.pal, cat = DS.dados[d.dadoCat || 0], e = (DADOS_REG[d.dadoCat || 0] || [])[d.dadoRow] || ['', ''];
    this.cab(d, t, e[0] || 'Registro', cat[0]);
    const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.escreve('L', v, X, y + 12, p.tx, W); };
    kv(28, 'CATEGORIA', cat[0]); kv(62, 'REGISTRO', e[0]); kv(96, 'DADO', e[1]); kv(130, 'ARQUIVO', '/cyberdeck/' + cat[1]); kv(164, 'LEITURA', 'offline, do pendrive');
  },

  // ---------------- LOGS ----------------
  logs(d, t, ms, dd) {
    const p = this.pal;
    this.cab(d, t, 'LOGS', 'anel · ' + (d.pausado ? 'pausado' : 'ao vivo'));
    let fx = X; LOG_FLT.forEach((f, i) => { const on = d.filtro === i, w = t.largura('N', f) + 6; d.botao('flt' + i, fx, 22, w, 15); if (on) { t.bloco(fx, 22, w, 15, p.hi); t.escreve('N', f, fx + 3, 24, p.bg); } else { t.ret(fx, 22, w, 15, p.dim); t.escreve('N', f, fx + 3, 24, p.mu); } fx += w + 3; });
    t.bloco(X, 41, W, 1, p.line);
    const sel = LOG_FLT[d.filtro];
    const lst = LOG_EV.filter(e => d.filtro === 0 || e[0] === sel);
    (lst.length ? lst : [['-', 'sem eventos neste filtro']]).slice(0, 7).forEach((e, i) => {
      const y = 48 + i * 22, err = e[0] === 'erros', ap = lst.length && d.botao('evrow' + i, X, y - 2, W, 21);
      if (ap) { t.bloco(X, y - 2, W, 21, p.panel); t.bloco(X, y - 2, 2, 21, p.hi); }
      t.escreve('N', '[' + e[0] + ']', X + 3, y + 1, err ? p.hi : p.mu);
      t.escreve('L', e[1], X + 62, y, err ? p.hi : p.tx, 188);
      t.dir('N', '00:' + String(12 - i * 2).padStart(2, '0'), R - 2, y + 1, p.dim);
      t.bloco(X, y + 19, W, 1, p.line);
    });
    this.botao(d, t, 'pausar', d.pausado ? 'RETOMAR' : 'PAUSAR', X, 210, W, 26);
  },
  eventodet(d, t, ms, dd) {
    const p = this.pal, sel = LOG_FLT[d.filtro], lst = LOG_EV.filter(e => d.filtro === 0 || e[0] === sel), i = d.evSel || 0, e = lst[i] || ['-', ''];
    this.cab(d, t, 'Evento', (i + 1) + '/' + lst.length);
    const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.escreve('L', v, X, y + 11, p.tx, W); };
    kv(28, 'ORIGEM', e[0]); kv(56, 'QUANDO', '00:' + String(Math.max(0, 12 - i * 2)).padStart(2, '0') + ':31 de uptime · seq ' + (420 - i));
    t.escreve('N', 'TEXTO', X, 92, p.mu); wrap(t, 'L', e[1], X, 106, W, 18, p.tx);
    this.botao(d, t, 'evprev', 'ANTERIOR', X, 210, 144, 26); this.botao(d, t, 'evnext', 'PRÓXIMO', X + 152, 210, 144, 26);
  },
  teclado(d, t, ms, dd) {
    const p = this.pal, modo = d.tecModo || 0, buf = d.tecBuf || '';
    this.cab(d, t, d.tecTitulo || 'Teclado', ['abc', 'ABC', '123'][modo]);
    t.ret(X, 24, W, 24, p.hi); t.escreve('G', buf, X + 6, 30, p.hi, W - 20); if (Math.floor(ms / 530) % 2) t.bloco(X + 8 + Math.min(W - 24, t.largura('G', buf)), 28, 6, 14, p.hi);
    TECLADOS[modo].forEach((row, r) => { for (let i = 0; i < row.length; i++) { const ch = row[i], x = X + i * 30, y = 62 + r * 30, ap = d.botao('tk:' + ch, x, y, 27, 27); if (ap) t.bloco(x, y, 27, 27, p.hi); else t.ret(x, y, 27, 27, p.dim); t.centro('G', ch, x + 13, y + 7, ap ? p.bg : p.tx); } });
    this.botao(d, t, 'tkmodo', ['abc', 'ABC', '123'][modo], X, 158, 60, 26); this.botao(d, t, 'tkesp', 'espaço', X + 66, 158, 108, 26); this.botao(d, t, 'tkdel', 'apagar', X + 180, 158, 56, 26); this.botao(d, t, 'tkok', 'OK', X + 242, 158, W - 242, 26, true);
  },

  ajustes(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'AJUSTES', 'sistema');
    AJ.forEach(([n, sub], i) => {
      const col = i % 2, row = i / 2 | 0, cx = X + col * 152, cy = 26 + row * 40;
      const ap = d.botao('aj' + i, cx, cy, 144, 36);
      if (ap) { t.bloco(cx, cy, 144, 36, p.panel); t.bloco(cx, cy, 2, 36, p.hi); }
      t.escreve('G', n, cx + 10, cy + 4, p.hi); t.escreve('N', sub, cx + 10, cy + 20, p.mu);
      t.dir('G', '>', cx + 138, cy + 12, p.dim);
    });
  },
  pendrive(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'PENDRIVE', 'mídia externa');
    const kv = (x, y, k, v) => { t.escreve('N', k, x, y, p.mu); t.escreve('G', v, x + 86, y - 1, p.hi); };
    kv(X, 30, 'RÓTULO', 'Ventoy'); kv(X, 52, 'CAPACIDADE', '31 GB'); kv(X, 74, 'FORMATO', 'exFAT');
    kv(RX, 30, 'CREDENCIAIS', '2 arq.'); kv(RX, 52, 'RECON', '3 arq.'); kv(RX, 74, 'CAPTURAS', 'pcap/22000');
    t.bloco(X, 96, W, 1, p.line);
    t.escreve('N', 'ARQUIVOS RECENTES', X, 104, p.mu);
    ['recon/scan.jsonl', 'mitm/dns.jsonl', 'credenciais/capturas.jsonl'].forEach((f, i) => { const y = 120 + i * 20; t.escreve('L', f, X, y, p.tx); t.bloco(X, y + 18, W, 1, p.line); });
    this.botao(d, t, 'navegar', 'NAVEGAR', X, 210, 144, 26); this.botao(d, t, 'testar', 'TESTAR GRAVAÇÃO', X + 152, 210, 144, 26);
  },
  jogos(d, t, ms, dd) {
    const p = this.pal, pen = true; this.cab(d, t, 'JOGOS', pen ? 'pendrive ok' : 'sem pendrive');
    const card = (i, n, sub, cx) => { const ap = d.botao('jg' + i, cx, 40, 144, 124); if (ap) { t.bloco(cx, 40, 144, 124, p.panel); t.bloco(cx, 40, 2, 124, p.hi); } else t.ret(cx, 40, 144, 124, p.dim);
      wrap(t, 'T', n, cx + 12, 56, 120, 22, p.hi); t.escreve('N', sub, cx + 12, 138, p.mu, 128); };
    card(0, 'Blackjack', 'cartas · salvo na NVS', X);
    if (pen) card(1, 'Do Zero ao Milhão', 'comércio · pendrive', X + 152);
    else { t.ret(X + 152, 40, 144, 124, p.dim); t.centro('N', 'espete o pendrive', X + 152 + 72, 92, p.mu, 130); t.centro('N', 'para o Milhão', X + 152 + 72, 110, p.mu, 130); }
  },

  // ---------------- AJUSTES internos ----------------
  ota(d, t, ms, dd) {
    const p = this.pal, sim = d.otaIni != null, dt = ms - (d.otaIni || ms);
    this.cab(d, t, 'Atualizar (OTA)', 'AP aberto');
    t.escreve('N', 'REDE AP', X, 28, p.mu); t.dir('G', 'CyberDeck_OTA', R, 27, p.tx);
    t.escreve('N', 'ENDEREÇO', X, 48, p.mu); t.dir('G', 'http://192.168.4.1/', R, 47, p.tx);
    t.bloco(X, 66, W, 1, p.line);
    if (!sim) {
      wrap(t, 'L', 'Conecte o PC/celular ao AP e envie o firmware.bin. Não desligue durante a gravação.', X, 76, W, 16, p.mu);
      t.escreve('N', 'ESTADO', X, 136, p.mu); t.dir('G', 'no ar · aguardando upload', R, 135, p.tx);
      this.botao(d, t, 'otasim', 'SIMULAR UPLOAD', X, 178, W, 24);
    } else if (dt < 3000) {
      t.escreve('N', 'ESTADO', X, 80, p.mu); t.dir('G', 'recebendo firmware…', R, 79, p.hi);
      t.ret(X, 100, W, 12, p.dim); t.bloco(X + 2, 102, (W - 4) * clamp01(dt / 3000), 8, p.hi);
      t.escreve('L', Math.floor(dt / 3000 * 1835) + ' KB recebidos · não desligue', X, 122, p.mu);
    } else {
      t.escreve('N', 'ESTADO', X, 80, p.mu); t.dir('G', 'firmware gravado!', R, 79, p.hi);
      t.escreve('L', '1.876.848 bytes gravados', X, 104, p.tx);
      t.escreve('N', 'MD5', X, 126, p.mu); t.escreve('L', '9817369a515935edccf72bbe9c95ea7b', X, 140, p.tx, W);
      t.escreve('L', 'reiniciando…', X, 166, p.mu);
    }
    this.botao(d, t, 'parar', 'ABRIR SCANNER', X, 210, 144, 26); this.botao(d, t, 'otapara', sim ? 'FECHAR' : 'PARAR OTA', X + 152, 210, 144, 26);
  },
  monitorwifi(d, t, ms, dd) {
    const p = this.pal, st = d.monwState || 0, tits = ['conectado', 'conectando', 'Wi-Fi caiu', 'nao conectou'];
    this.cab(d, t, 'Monitor WiFi', tits[st]);
    if (st === 0) {
      const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.dir('G', v, R, y - 1, p.tx); t.bloco(X, y + 18, W, 1, p.line); };
      kv(28, 'URL', 'http://192.168.0.17/'); kv(52, 'mDNS', 'cyberdeck.local'); kv(76, 'CHAVE', '7F3A9C2E'); kv(100, 'STATUS', 'eventos ao vivo');
      this.botao(d, t, 'operacoes', 'OPERAÇÕES NA REDE', X, 150, W, 26);
    } else if (st === 1) { t.escreve('L', 'conectando a São João…', X, 44, p.tx, W); t.escreve('N', 'nova tentativa em 6 s · verificando a rede', X, 72, p.mu, W); this.anima(t, 160, 130, ms, 'wifi'); }
    else if (st === 2) { t.escreve('T', 'Wi-Fi caiu', X, 50, p.hi); t.escreve('L', 'reconectando sozinho…', X, 88, p.tx); t.escreve('N', 'a chave e o servidor voltam ao reconectar', X, 116, p.mu, W); }
    else { t.escreve('T', 'Nao conectou', X, 50, p.hi); t.escreve('L', 'senha recusada / 15 s esgotados', X, 88, p.tx, W); t.escreve('N', 'configure de novo pelo AP CyberDeck_OTA', X, 116, p.mu, W); }
    this.botao(d, t, 'monwciclo', 'VER ESTADOS', X, 210, 144, 26); this.botao(d, t, 'parar', 'DESLIGAR MONITOR', X + 152, 210, 144, 26);
  },
  latencia(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Latência', 'tela e botões');
    [['toque->realce', '9 ms'], ['realce (2 áreas)', '6 ms'], ['soltar->ação', '90 ms'], ['troca de tela', '31 ms'], ['montar quadro', '12 ms'], ['envio total à tela', '38 ms'], ['botão físico', '8 ms']].forEach(([k, v], i) => { const x = X + (i % 2) * 150, y = 28 + (i / 2 | 0) * 32; t.escreve('N', k, x, y, p.mu); t.escreve('G', v, x, y + 12, p.hi); });
    this.botao(d, t, 'latmede', 'MEDIR TELA', X, 210, W, 26);
  },
  bateria(d, t, ms, dd) {
    const p = this.pal;
    if (d.batPend) {
      this.cab(d, t, 'Bateria', 'descarga pendente');
      t.escreve('L', 'Houve um reboot ou descarga.', X, 34, p.tx, W);
      t.escreve('N', 'TEMPO ANTERIOR', X, 64, p.mu); t.dir('G', '5 h 18 min', R, 63, p.tx);
      wrap(t, 'L', 'Valide só se a bateria descarregou de verdade; descarte em reboot/OTA sem descarga.', X, 90, W, 16, p.mu);
      this.botao(d, t, 'batdescarta', 'DESCARTAR', X, 210, 144, 26); this.botao(d, t, 'batvalida', 'VALIDAR', X + 152, 210, 144, 26, true); return;
    }
    this.cab(d, t, 'Bateria', 'por tempo');
    t.escreve('N', 'ESTIMATIVA', X, 28, p.mu); t.escreve('D', '~82%', X, 42, p.hi);
    t.escreve('N', 'CICLO', X, 80, p.mu); t.dir('G', 'medindo carga cheia', R, 79, p.tx); t.bloco(X, 98, W, 1, p.line);
    t.escreve('N', 'MÉDIA (4)', X, 104, p.mu); t.dir('G', '5 h 12 min', R, 103, p.tx);
    t.escreve('N', 'DESCARGAS', X, 126, p.mu); t.dir('L', '5:10 · 5:20 · 5:05 · 5:12', R, 126, p.mu);
    t.escreve('L', 'valide só após descarga completa', X, 152, p.mu);
    this.botao(d, t, 'batinicia', 'REINICIAR CARGA CHEIA', X, 210, 144, 26, true); this.botao(d, t, 'batpend', 'VER PENDÊNCIA', X + 152, 210, 144, 26);
  },
  calibrar(d, t, ms, dd) {
    const p = this.pal, f = d.calFase || 0;
    if (f === 0) {
      this.cab(d, t, 'Calibrar toque', '9 alvos + 2');
      t.escreve('L', 'toque nos 9 alvos e 2 confirmações com firmeza', X, 30, p.tx, W);
      for (const yy of [78, 118, 158]) for (const xx of [70, 160, 250]) { t.bloco(xx - 5, yy, 11, 1, p.dim); t.bloco(xx, yy - 5, 1, 11, p.dim); }
      this.botao(d, t, 'calinicia', 'INICIAR', X, 210, 96, 26, true); this.botao(d, t, 'calrestaura', 'RESTAURAR', X + 104, 210, 96, 26); this.botao(d, t, 'calmira', 'MIRA', X + 208, 210, 88, 26); return;
    }
    if (f === 1 || f === 2) {
      const pt = d.calPt || 0;
      this.cab(d, t, 'Calibrar toque', f === 1 ? 'ponto ' + (pt + 1) + '/9' : 'confirmação ' + (pt + 1) + '/2');
      const ax = f === 1 ? [70, 160, 250][pt % 3] : 160, ay = f === 1 ? [70, 120, 170][pt / 3 | 0] : 110;
      t.bloco(ax - 9, ay, 19, 1, p.hi); t.bloco(ax, ay - 9, 1, 19, p.hi); t.ret(ax - 4, ay - 4, 9, 9, p.mu);
      t.centro('L', f === 1 ? 'toque a cruz com firmeza' : 'confirme tocando a cruz', 160, 202, p.mu, W);
      d.botao('caltoque', X, 24, W, 170); return;
    }
    this.cab(d, t, 'Calibrar toque', 'resultado');
    t.escreve('N', 'ERRO ANTES', X, 38, p.mu); t.dir('G', '7,4 px', R, 37, p.tx);
    t.escreve('N', 'ERRO DEPOIS', X, 60, p.mu); t.dir('G', '2,1 px', R, 59, p.hi);
    t.bloco(X, 82, W, 1, p.line);
    t.escreve('L', 'melhorou - a calibração pode ser salva', X, 94, p.tx, W);
    this.botao(d, t, 'calsalva', 'SALVAR CALIBRAÇÃO', X, 150, W, 26, true);
    this.botao(d, t, 'calmira', 'MIRA', X, 180, 144, 26); this.botao(d, t, 'calrefaz', 'REFAZER', X + 152, 180, 144, 26);
  },
  energia(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Energia', 'descanso / desligar');
    t.escreve('N', 'DESCANSO', X, 28, p.mu); t.dir('G', 'após 60 s na Home', R, 27, p.tx);
    t.escreve('N', 'CONECTADO', X, 50, p.mu); t.dir('L', 'Modem-sleep', R, 50, p.mu);
    t.escreve('N', 'OFFLINE', X, 70, p.mu); t.dir('L', 'Light sleep (NEXT/OK)', R, 70, p.mu);
    t.bloco(X, 90, W, 1, p.line);
    wrap(t, 'L', 'Desligar preparado salva o checkpoint e entra em Deep sleep. Religa por reset ou power bank. Pare as operações antes.', X, 100, W, 16, p.mu);
    this.botao(d, t, 'energiadesliga', 'DESLIGAR PREPARADO', X, 210, W, 26, true);
  },
  // ---------------- PENDRIVE: navegador e visualizadores ----------------
  pennav(d, t, ms, dd) {
    const p = this.pal, path = d.penPath || '/cyberdeck', lst = PENTREE[path] || [];
    this.cab(d, t, path === '/cyberdeck' ? 'Pendrive' : path.split('/').pop() + '/', lst.length + ' itens');
    if (!lst.length) { t.centro('L', 'pasta vazia', 160, 110, p.mu); return; }
    lst.slice(0, 6).forEach((f, i) => this.linha(d, t, 'penrow' + i, 26 + i * 28, (f[1] === 'pasta' ? '[ ' + f[0] + ' ]' : f[0]), f[1] + (f[2] ? ' · ' + f[2] : ''), 28));
  },
  pendet(d, t, ms, dd) {
    const p = this.pal, f = d.penArq || FILES[0]; this.cab(d, t, f[0], f[1]);
    const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.escreve('L', v, X, y + 11, p.tx, W); };
    kv(28, 'NOME', f[0]); kv(56, 'TIPO', f[1] === 'texto' ? (f[0].indexOf('.') < 0 ? 'sem extensão' : f[0].split('.').pop()) : f[1]); kv(84, 'TAMANHO', f[2] || '-');
    const map = { texto: 'scr:pentexto', imagem: 'scr:penimg', html: 'scr:penhtml', nfc: 'msg:Importado para a ficha NFC' }[f[1]] || 'nada';
    const lab = { texto: 'ABRIR TEXTO', imagem: 'VER IMAGEM', html: 'VER PÁGINA', nfc: 'IMPORTAR P/ NFC' }[f[1]] || 'sem visualizador';
    if (f[1] === 'html') { this.botao(d, t, 'act:scr:penhtml', 'VER PÁGINA', X, 210, 144, 26, true); this.botao(d, t, 'penver', 'VER CÓDIGO', X + 152, 210, 144, 26); }
    else this.botao(d, t, 'act:' + map, lab, X, 210, W, 26, map !== 'nada');
  },
  pentexto(d, t, ms, dd) {
    const p = this.pal, f = d.penArq || FILES[2]; this.cab(d, t, f[0], 'pág 1/3 · limitado');
    ['CyberDeck - leia-me', '', 'Dispositivo de bolso ESP32-S3 com', 'Wi-Fi, BLE, NFC e IR. Use só em', 'redes e equipamentos seus ou de', 'laboratório autorizado.'].forEach((l, i) => t.escreve('L', l, X, 30 + i * 22, p.tx, W));
    this.botao(d, t, 'parar', 'ANTERIOR', X, 210, 144, 26); this.botao(d, t, 'parar', 'PRÓXIMA', X + 152, 210, 144, 26);
  },
  penhtml(d, t, ms, dd) {
    const p = this.pal, f = d.penArq || FILES[4], cod = d.htmlCode;
    this.cab(d, t, f[0], cod ? 'código' : 'página');
    if (cod) ['<!doctype html>', '<form method=post>', '  <input name=user>', '  <input name=pass>', '  <button>Entrar</button>', '</form>'].forEach((l, i) => t.escreve('L', l, X, 32 + i * 24, p.tx, W));
    else ['Faça login', 'Usuário: ______', 'Senha: ______', '[ Entrar ]'].forEach((l, i) => t.escreve('L', l, X, 34 + i * 26, p.tx, W));
    this.botao(d, t, 'penver', cod ? 'VER PÁGINA' : 'VER CÓDIGO', X, 210, 144, 26); this.botao(d, t, 'parar', 'VOLTAR', X + 152, 210, 144, 26);
  },
  penimg(d, t, ms, dd) {
    const p = this.pal, f = d.penArq || FILES[3]; this.cab(d, t, f[0], 'imagem');
    t.ret(80, 38, 160, 118, p.dim); t.centro('L', '[ ' + f[0] + ' ]', 160, 92, p.mu); t.centro('L', 'BMP 24 bits / PNG escalado p/ caber', 160, 172, p.mu);
    this.botao(d, t, 'parar', 'VOLTAR', X, 210, W, 26);
  },
  pentesteok(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Testar gravação', 'concluído');
    t.centro('T', 'teste concluído', 160, 80, p.hi, W);
    t.centro('L', 'gravação, leitura e remoção OK', 160, 120, p.tx, W);
    t.centro('N', '/cyberdeck/.teste criado e removido', 160, 148, p.mu, W);
    this.botao(d, t, 'parar', 'OK', X, 210, W, 26, true);
  },
  // ---------------- JOGOS: BLACKJACK ----------------
  bjVal(cards) { let s = 0, a = 0; for (const c of cards) { const r = c.replace(/[shdc]/g, ''); if (r === 'A') { a++; s += 11; } else if (r === 'J' || r === 'Q' || r === 'K' || r === '10') s += 10; else s += +r; } while (s > 21 && a) { s -= 10; a--; } return s; },
  bjDraw() { return ['A', '2', '3', '4', '5', '6', '7', '8', '9', '10', 'J', 'Q', 'K'][Math.floor(Math.random() * 13)] + 'shdc'[Math.floor(Math.random() * 4)]; },
  bjResolve(d) {
    let banca = d.bjBanca; while (this.bjVal(banca) < 17) banca.push(this.bjDraw());
    const pv = this.bjVal(d.bjVoce), bv = this.bjVal(banca), bj = pv === 21 && d.bjVoce.length === 2;
    let delta, msg;
    if (pv > 21) { delta = -d.bjAposta; msg = 'estourou'; }
    else if (bj && !(bv === 21 && banca.length === 2)) { delta = Math.round(d.bjAposta * 1.5); msg = 'blackjack!'; }
    else if (bv > 21) { delta = d.bjAposta; msg = 'a banca estourou'; }
    else if (pv > bv) { delta = d.bjAposta; msg = 'você venceu'; }
    else if (pv === bv) { delta = 0; msg = 'empate'; }
    else { delta = -d.bjAposta; msg = 'a banca venceu'; }
    d.bjFichas += delta; d.bjDelta = delta; d.bjMsg = msg;
    if (d.bjFichas > d.bjRecorde) d.bjRecorde = d.bjFichas;
    d.bjFase = 2;
  },
  blackjack(d, t, ms, dd) {
    const p = this.pal; if (d.bjFichas == null) { d.bjFichas = 1000; d.bjAposta = 50; d.bjRecorde = 2300; }
    const f = d.bjFase || 0, val = c => this.bjVal(c);
    this.cab(d, t, 'Blackjack', f === 0 ? 'aposta' : f === 2 ? 'resultado' : '21');
    if (f === 0) {
      t.escreve('N', 'FICHAS', X, 34, p.mu); t.escreve('D', String(d.bjFichas), X, 48, p.hi);
      t.escreve('N', 'APOSTA', RX, 34, p.mu); t.escreve('D', String(d.bjAposta), RX, 48, p.hi);
      t.bloco(X, 88, W, 1, p.line);
      t.escreve('L', 'a banca para no 17 · blackjack paga 3:2', X, 98, p.mu, W);
      t.escreve('N', 'RECORDE', X, 120, p.mu); t.dir('G', String(d.bjRecorde) + ' fichas', R, 119, p.tx);
      this.botao(d, t, 'bjmenos', '- 10', X, 158, 70, 26); this.botao(d, t, 'bjmais', '+ 10', X + 78, 158, 70, 26);
      this.botao(d, t, 'bjdar', 'DAR CARTAS', X, 210, W, 26, true); return;
    }
    const mao = (lab, cards, y, hide) => { const bust = !hide && val(cards) > 21; t.escreve('N', lab + (hide ? '' : '  (' + val(cards) + ')'), X, y, p.mu); t.escreve('T', cards.map((c, i) => (hide && i === 1) ? '??' : c).join('  '), X, y + 13, bust ? p.mu : p.hi); };
    mao('BANCA', d.bjBanca || [], 26, f === 1);
    mao('VOCÊ', d.bjVoce || [], 72, false);
    t.bloco(X, 118, W, 1, p.line);
    if (f === 1) {
      const st = (x, k, v) => { t.escreve('N', k, x, 126, p.mu); t.escreve('G', v, x, 138, p.hi); };
      st(X, 'FICHAS', String(d.bjFichas)); st(X + 110, 'APOSTA', String(d.bjAposta)); st(X + 220, 'MESA', 'sua vez');
      this.botao(d, t, 'bjpedir', 'PEDIR', X, 210, 92, 26, true); this.botao(d, t, 'bjparar', 'PARAR', X + 104, 210, 92, 26); this.botao(d, t, 'bjdobrar', 'DOBRAR', X + 208, 210, 88, 26);
    } else {
      t.escreve('T', d.bjMsg || '', X, 128, p.hi, W);
      t.escreve('N', 'SALDO', X, 160, p.mu); t.dir('G', (d.bjDelta >= 0 ? '+' : '') + d.bjDelta + ' · ' + d.bjFichas + ' fichas', R, 159, p.hi);
      if (d.bjFichas <= 0) { d.bjFichas = 1000; t.escreve('L', 'zerou! a casa deu 1000 fichas', X, 182, p.mu); }
      this.botao(d, t, 'bjnova', 'NOVA MÃO', X, 210, W, 26, true);
    }
  },
  // ---------------- JOGOS: DO ZERO AO MILHÃO ----------------
  mlInit(d) { d.mlDin = 100; d.mlDia = 1; d.mlEmp = null; d.mlEst = 0; d.mlCusto = 8; d.mlPreco = 12; d.mlMissao = 0; },
  milhao(d, t, ms, dd) {
    const p = this.pal; if (d.mlDin == null) this.mlInit(d);
    this.cab(d, t, 'Do Zero ao Milhão', 'início');
    t.escreve('T', 'Do Zero ao Milhão', X, 30, p.hi, W);
    t.escreve('L', 'Compre barato, venda caro e chegue a R$ 1 milhão.', X, 58, p.tx, W);
    t.bloco(X, 84, W, 1, p.line);
    if (d.mlEmp) { t.escreve('N', 'JOGO SALVO', X, 92, p.mu); t.dir('G', d.mlEmp + ' · dia ' + d.mlDia + ' · R$ ' + d.mlDin, R, 91, p.tx); t.escreve('N', 'salvo no pendrive', X, 110, p.mu); }
    else t.escreve('L', 'nenhum jogo salvo ainda', X, 96, p.mu);
    if (d.mlEmp) this.botao(d, t, 'mlcont', 'CONTINUAR', X, 150, 144, 26, true);
    this.botao(d, t, 'mlnovo', 'NOVO JOGO', d.mlEmp ? X + 152 : X, 150, 144, 26, !d.mlEmp);
    this.botao(d, t, 'parar', 'SAIR', X, 210, W, 26);
  },
  mlescolha(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Escolha o negócio', 'ramo');
    [['Barraca de rua', 'baixo aluguel · renda baixa'], ['Food Trailer', 'médio aluguel · renda média'], ['Predinho comercial', 'alto aluguel · renda alta']].forEach(([n, sub], i) => { const y = 26 + i * 40, ap = d.botao('mlram' + i, X, y, W, 36); if (ap) { t.bloco(X, y, W, 36, p.panel); t.bloco(X, y, 2, 36, p.hi); } t.escreve('G', n, X + 10, y + 4, p.hi); t.escreve('N', sub, X + 10, y + 20, p.mu); t.dir('G', '>', R - 6, y + 12, p.dim); });
    this.botao(d, t, 'parar', 'VOLTAR', X, 210, W, 26);
  },
  mldia(d, t, ms, dd) {
    const p = this.pal; const noticias = ['Previsão de calor: mais sede na rua.', 'Feira na praça atrai movimento.', 'Chuva pode esvaziar as ruas.', 'Fim de mês: freguês mais cauteloso.'];
    this.cab(d, t, d.mlEmp || 'Empresa', 'dia ' + d.mlDia);
    t.escreve('N', 'DINHEIRO', X, 24, p.mu); t.escreve('D', 'R$ ' + d.mlDin, X, 36, p.hi);
    t.escreve('N', 'ESTOQUE', RX, 24, p.mu); t.escreve('D', String(d.mlEst), RX, 36, p.hi);
    t.bloco(X, 70, W, 1, p.line);
    t.escreve('N', 'NOTÍCIA DO DIA', X, 78, p.mu); wrap(t, 'L', noticias[d.mlDia % noticias.length], X, 92, W, 16, p.tx);
    this.botao(d, t, 'mlmerc', 'MERCADO', X, 140, 92, 26); this.botao(d, t, 'mlprodir', 'PRODUÇÃO', X + 104, 140, 92, 26); this.botao(d, t, 'mlmiss', 'MISSÃO', X + 208, 140, 88, 26);
    this.botao(d, t, 'mlfecha', 'FECHAR O DIA', X, 210, W, 26, true);
  },
  mlmercado(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Mercado', 'preços de hoje');
    [['Água', d.mlCusto, +1], ['Refrigerante', d.mlCusto + 4, -1], ['Salgado', d.mlCusto + 2, +1], ['Doce', d.mlCusto - 2, 0]].forEach(([n, pr, v], i) => { const y = 28 + i * 34; t.escreve('G', n, X + 8, y, p.hi); t.dir('G', 'R$ ' + pr, R - 60, y, p.tx); t.dir('N', v > 0 ? 'subiu' : v < 0 ? 'caiu' : 'estável', R, y + 1, p.mu); t.bloco(X, y + 26, W, 1, p.line); });
    this.botao(d, t, 'mlprodir', 'COMPRAR / VENDER', X, 210, W, 26, true);
  },
  mlprod(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Produção', 'Água · estoque ' + d.mlEst);
    t.escreve('N', 'CUSTO (compra)', X, 30, p.mu); t.dir('G', 'R$ ' + d.mlCusto, R, 29, p.tx);
    t.escreve('N', 'PREÇO (venda)', X, 52, p.mu); t.dir('G', 'R$ ' + d.mlPreco, R, 51, p.tx);
    t.escreve('N', 'MARGEM', X, 74, p.mu); t.dir('G', 'R$ ' + (d.mlPreco - d.mlCusto) + ' / un', R, 73, (d.mlPreco - d.mlCusto) >= 0 ? p.hi : p.mu);
    t.bloco(X, 96, W, 1, p.line);
    t.escreve('N', 'CAIXA', X, 104, p.mu); t.dir('G', 'R$ ' + d.mlDin + ' · estoque ' + d.mlEst, R, 103, p.tx);
    this.botao(d, t, 'mlcompra', 'COMPRAR 10', X, 150, 144, 26, true); this.botao(d, t, 'mlvende', 'VENDER 10', X + 152, 150, 144, 26);
    this.botao(d, t, 'parar', 'VOLTAR', X, 210, W, 26);
  },
  mlmissao(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Missão', d.mlMissao ? 'em andamento' : 'oferta');
    if (!d.mlMissao) { wrap(t, 'L', 'Entregue 20 unidades em 3 dias e ganhe R$ 150 de bônus.', X, 34, W, 16, p.tx);
      this.botao(d, t, 'mlaceita', 'ACEITAR', X, 150, 144, 26, true); this.botao(d, t, 'parar', 'RECUSAR', X + 152, 150, 144, 26); }
    else { t.escreve('L', 'Entregar 20 un em 3 dias.', X, 34, p.tx, W); t.escreve('N', 'PROGRESSO', X, 64, p.mu); t.dir('G', Math.min(20, d.mlEst) + ' / 20', R, 63, p.hi);
      this.botao(d, t, 'mlentrega', 'ENTREGAR', X, 150, 144, 26, true); this.botao(d, t, 'mldesiste', 'DESISTIR', X + 152, 150, 144, 26); }
    this.botao(d, t, 'parar', 'VOLTAR', X, 210, W, 26);
  },
  mlrelatorio(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Fim do dia ' + (d.mlDia - 1), 'relatório');
    const kv = (y, k, v) => { t.escreve('N', k, X, y, p.mu); t.dir('G', v, R, y - 1, p.tx); };
    kv(30, 'CLIMA', d.mlRelClima || 'bom'); kv(52, 'FREGUESES', String(d.mlRelFreg || 0)); kv(74, 'RENDA', 'R$ ' + (d.mlRelRenda || 0)); kv(96, 'ALUGUEL', '- R$ ' + (d.mlRelAlu || 0));
    t.bloco(X, 116, W, 1, p.line);
    t.escreve('N', 'LIÇÃO', X, 124, p.mu); wrap(t, 'L', d.mlRelLicao || 'compre quando o preço cai.', X, 138, W, 16, p.mu);
    this.botao(d, t, 'mlseguir', 'SEGUIR PARA O DIA ' + d.mlDia, X, 210, W, 26, true);
  },
  mlimprevisto(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Imprevisto', 'escolha');
    wrap(t, 'L', 'Um fornecedor oferece estoque com desconto, mas pede pagamento à vista.', X, 32, W, 16, p.tx);
    this.botao(d, t, 'mlimpa', 'ACEITAR (-R$ 40, +15 un)', X, 120, W, 26, true);
    this.botao(d, t, 'mlimpb', 'RECUSAR', X, 152, W, 26);
  },
  mlfim(d, t, ms, dd) {
    const p = this.pal; this.cab(d, t, 'Você chegou lá!', 'fim');
    t.centro('T', 'R$ 1 milhão!', 160, 70, p.hi, W);
    t.centro('L', 'Sua empresa ' + (d.mlEmp || '') + ' valeu o jogo.', 160, 110, p.tx, W);
    this.botao(d, t, 'mlnovo', 'NOVO JOGO', X, 210, 144, 26, true); this.botao(d, t, 'parar', 'INÍCIO', X + 152, 210, 144, 26);
  },

  // ---------------- navegação ----------------
  acao(d, id) {
    if (id === 'voltar' && d.tela === 'pennav') { const path = d.penPath || '/cyberdeck'; if (path !== '/cyberdeck') { d.penPath = path.replace(/\/[^/]+$/, ''); return true; } }
    if (['voltar', 'parar'].includes(id)) { d.voltar(); return true; }
    if (id.startsWith('cat')) { d.catSel = +id.slice(3); d.vai('categoria'); return true; }
    if (id.startsWith('atk')) { d.atkSel = +id.slice(3); d.vai('ataque'); return true; }
    if (id.startsWith('row')) { d.rowSel = +id.slice(3); d.revela = false; const cr = this.cur(d)[1]; if (cr.ds === 'dados') { d.dadoCat = d.rowSel; d.vai('dadoslista'); } else if (cr.ds === 'cards') { d.cardSel = d.rowSel; d.vai('cartao'); } else d.vai('detalhe'); return true; }
    if (id.startsWith('portal')) { d.portal = +id.slice(6); d.execIni = d.ms; d.vai('evilexec'); return true; }
    if (id.startsWith('act:')) {
      const a = id.slice(4);
      if (a === 'revelar') { d.revela = !d.revela; return true; }
      if (a.startsWith('go:')) { const [, cid, nome] = a.split(':'); d.catSel = CAT.findIndex(x => x.id === cid); d.atkSel = idxOf(cid, nome); d.vai('ataque'); return true; }
      if (a.startsWith('msg:')) { d.msg = a.slice(4); d.vai('msg'); return true; }
      if (a.startsWith('confirm:')) { const [txt, ac] = a.slice(8).split('|'); d.confirmTxt = txt; d.confirmAcao = ac; d.vai('confirma'); return true; }
      if (a.startsWith('scr:')) { if (a === 'scr:penhtml') d.htmlCode = false; d.vai(a.slice(4)); return true; }
      return true;
    }
    if (id === 'vercartao') { d.cardSel = 0; d.vai('cartao'); return true; }
    if (id === 'emulatroca') { d.cardSel = ((d.cardSel || 0) + 1) % CARDS_DET.length; return true; }
    if (id === 'nfcprev') { d.pag = Math.max(0, (d.pag || 0) - 1); return true; }
    if (id === 'nfcnext') { d.pag = Math.min(7, (d.pag || 0) + 1); return true; }
    if (id === 'nfcgravar') { d.execIni = d.ms; d.vai('nfcgrava'); return true; }
    if (id === 'confirmaok') { d.voltar(); const a = d.confirmAcao; if (a && a.startsWith('msg:')) { d.msg = a.slice(4); d.vai('msg'); } return true; }
    if (id === 'evilcreds') { d.catSel = 0; d.atkSel = idxOf('wifi', 'Senhas capturadas'); d.vai('lista'); return true; }
    if (id === 'trocarportal') { d.vai(d.evilModo === 'fake' ? 'painelescolha' : 'portais'); return true; }
    if (id === 'mitmcfgir') { d.vai('mitmcfg'); return true; }
    if (id === 'mitmrevisar') { d.mitmAlvo = '192.168.0.14'; d.vai('mitmconf'); return true; }
    if (id === 'mitmconfirma') { d.execIni = d.ms; d.vai('mitmativo'); return true; }
    if (id === 'mitmdados') { d.resumoIni = d.ms; d.vai('mitmresumo'); return true; }
    if (id === 'mitmdados2') { d.catSel = 1; d.atkSel = idxOf('rede', 'Dados capturados'); d.vai('lista'); return true; }
    if (id === 'mitmcfg2') { d.vai('mitmcfg'); return true; }
    if (id.startsWith('servrow')) { d.servRow = +id.slice(7); d.servPg = 0; d.vai('servdet'); return true; }
    if (id === 'servnova') { d.servIni = d.ms; return true; }
    if (id === 'servdetprev') { d.servPg = Math.max(0, (d.servPg || 0) - 1); return true; }
    if (id === 'servdetnext') { d.servPg = Math.min(4, (d.servPg || 0) + 1); return true; }
    if (id.startsWith('serv')) { d.servSel = +id.slice(4); if (SERVS[d.servSel][2]) { d.alvoPara = 'serv'; d.vai('alvo'); } else { d.servIni = d.ms; d.vai('servlista'); } return true; }
    if (id.startsWith('alvorow')) { d.alvoSel = +id.slice(7); if (d.alvoPara === 'http') { d.httpIni = d.ms; d.vai('httplista'); } else { d.servIni = d.ms; d.vai('servlista'); } return true; }
    if (id === 'moniniciar') { d.monOn = true; d.monIni = d.ms; return true; }
    if (id === 'monnovo') { d.monIni = d.ms; return true; }
    if (id.startsWith('dadorow')) { d.dadoRow = +id.slice(7); d.vai('dadosdet'); return true; }
    if (id.startsWith('httprow')) return true;
    if (id.startsWith('tipo')) { d.rowSel = +id.slice(4); return true; }
    if (id === 'iniciar') { const [, a] = this.cur(d); if (a.evil) { d.evilModo = null; d.vai('evilmodo'); } else if (a.mitm) { d.vai('mitmintro'); } else if (a.http) { d.alvoPara = 'http'; d.vai('alvo'); } else if (a.a) { if (['deauth', 'captura', 'pmkid'].includes(a.ex)) { d.wifiAlvo = null; d.vai('wifialvo'); } else if (a.ex === 'clone') { d.execIni = d.ms; d.vai('nfcclone'); } else if (a.ex === 'uid') { d.uidGrav = false; d.vai('nfcuid'); } else { d.execIni = d.ms; d.vai('exec'); } } else { if (a.g === 'scan') d.scanIni = d.ms; if (a.g === 'monitorar') d.monOn = false; if (a.g === 'nfcemula' || a.g === 'iraprende' || a.g === 'tvgone') d.execIni = d.ms; d.vai(a.g || 'info'); } return true; }
    if (id === 'evilclone') { d.evilModo = 'clone'; d.vai('portais'); return true; }
    if (id === 'evilfake') { d.evilModo = 'fake'; d.vai('ssidescolha'); return true; }
    if (id.startsWith('ssid')) { d.ssidSel = +id.slice(4); d.vai('painelescolha'); return true; }
    if (id.startsWith('painel')) { d.painelSel = +id.slice(6); d.execIni = d.ms; d.vai('evilexec'); return true; }
    if (id === 'evildeauth') { d.evilDeauth = !d.evilDeauth; return true; }
    if (id.startsWith('wa') && /^wa\d/.test(id)) { d.wifiAlvo = DS.redes[+id.slice(2)][0]; d.execIni = d.ms; d.vai('exec'); return true; }
    if (id === 'wapassiva') { d.wifiAlvo = 'escuta passiva'; d.execIni = d.ms; d.vai('exec'); return true; }
    if (id.startsWith('wf')) { d.wfiltro = +id.slice(2); return true; }
    if (id === 'exlog') { d.filtro = 3; d.vai('logs'); return true; }
    if (id === 'exsenha') { d.revela = !d.revela; return true; }
    if (id === 'wificonectar') { d.execIni = d.ms; d.vai('wifiresult'); return true; }
    if (id === 'mitmir') { d.catSel = CAT.findIndex(x => x.id === 'rede'); d.atkSel = idxOf('rede', 'Interceptar tráfego (MITM)'); d.vai('mitmcfg'); return true; }
    if (id === 'uidtec') { d.tecTitulo = 'UID (8 hex)'; d.vai('teclado'); return true; }
    if (id === 'uidgrava') { d.uidGrav = true; d.execIni = d.ms; return true; }
    if (['logs', 'pendrive', 'ajustes', 'jogos'].includes(id)) { d.vai(id); return true; }
    if (id === 'nada') return true;
    if (id.startsWith('aj')) { const alvo = ['ota', 'monitorwifi', 'latencia', 'bateria', 'calibrar', 'energia'][+id.slice(2)] || 'ajustes'; d.otaIni = null; d.monwState = 0; d.calFase = 0; d.calPt = 0; d.batPend = false; d.vai(alvo); return true; }
    if (id === 'otasim') { d.otaIni = d.ms; return true; }
    if (id === 'otapara') { if (d.otaIni != null) { d.otaIni = null; } else d.voltar(); return true; }
    if (id === 'monwciclo') { d.monwState = ((d.monwState || 0) + 1) % 4; return true; }
    if (id === 'caltoque') { if ((d.calFase || 0) === 1) { d.calPt = (d.calPt || 0) + 1; if (d.calPt >= 9) { d.calFase = 2; d.calPt = 0; } } else if (d.calFase === 2) { d.calPt = (d.calPt || 0) + 1; if (d.calPt >= 2) { d.calFase = 3; } } return true; }
    if (id === 'calsalva') { d.calFase = 0; d.calPt = 0; d.msg = 'Calibração salva na NVS'; d.vai('msg'); return true; }
    if (id === 'calrefaz') { d.calFase = 1; d.calPt = 0; return true; }
    if (id === 'calmira') { d.msg = 'Mira ao vivo: toque mostra o ponto lido'; d.vai('msg'); return true; }
    if (id === 'calrestaura') { d.confirmTxt = 'Restaurar a calibração padrão?'; d.confirmAcao = 'msg:Padrão restaurado'; d.vai('confirma'); return true; }
    if (id === 'batpend') { d.batPend = true; return true; }
    if (id === 'batvalida') { d.batPend = false; d.msg = 'Descarga validada - entra na média'; d.vai('msg'); return true; }
    if (id === 'batdescarta') { d.batPend = false; d.msg = 'Pendência descartada'; d.vai('msg'); return true; }
    if (id === 'navegar') { d.penPath = '/cyberdeck'; d.vai('pennav'); return true; }
    if (id === 'testar') { d.vai('pentesteok'); return true; }
    if (id === 'penver') { d.htmlCode = d.tela === 'penhtml' ? !d.htmlCode : true; if (d.tela !== 'penhtml') d.vai('penhtml'); return true; }
    if (id.startsWith('penrow')) { const f = (PENTREE[d.penPath || '/cyberdeck'] || [])[+id.slice(6)]; if (!f) return true; if (f[1] === 'pasta') { d.penPath = (d.penPath || '/cyberdeck') + '/' + f[0].replace('/', ''); } else { d.penArq = f; d.htmlCode = false; d.vai('pendet'); } return true; }
    if (id === 'blerescan') { d.scanIni = d.ms; return true; }
    if (id.startsWith('jg')) { if (+id.slice(2) === 0) { d.bjFase = 0; d.vai('blackjack'); } else d.vai('milhao'); return true; }
    if (id === 'bjmenos') { d.bjAposta = Math.max(10, (d.bjAposta || 50) - 10); return true; }
    if (id === 'bjmais') { d.bjAposta = Math.min(d.bjFichas, (d.bjAposta || 50) + 10); return true; }
    if (id === 'bjdar') { d.bjAposta = Math.min(d.bjAposta, d.bjFichas); d.bjVoce = [this.bjDraw(), this.bjDraw()]; d.bjBanca = [this.bjDraw(), this.bjDraw()]; d.bjFase = 1; return true; }
    if (id === 'bjpedir') { d.bjVoce.push(this.bjDraw()); if (this.bjVal(d.bjVoce) > 21) this.bjResolve(d); return true; }
    if (id === 'bjparar') { this.bjResolve(d); return true; }
    if (id === 'bjdobrar') { if (d.bjAposta * 2 <= d.bjFichas) d.bjAposta *= 2; d.bjVoce.push(this.bjDraw()); this.bjResolve(d); return true; }
    if (id === 'bjnova') { d.bjFase = 0; return true; }
    if (id === 'mlcont') { d.vai('mldia'); return true; }
    if (id === 'mlnovo') { this.mlInit(d); d.vai('mlescolha'); return true; }
    if (id.startsWith('mlram')) { const i = +id.slice(5), r = [['Barraca de rua', 8, 8, 12], ['Food Trailer', 20, 10, 16], ['Predinho comercial', 40, 14, 24]][i]; d.mlEmp = r[0]; d.mlAlu = r[1]; d.mlCusto = r[2]; d.mlPreco = r[3]; d.mlDia = 1; d.mlEst = 0; d.vai('mldia'); return true; }
    if (id === 'mlmerc') { d.vai('mlmercado'); return true; }
    if (id === 'mlprodir') { d.vai('mlprod'); return true; }
    if (id === 'mlmiss') { d.vai('mlmissao'); return true; }
    if (id === 'mlcompra') { const c = 10 * d.mlCusto; if (d.mlDin >= c) { d.mlDin -= c; d.mlEst += 10; } return true; }
    if (id === 'mlvende') { if (d.mlEst >= 10) { d.mlEst -= 10; d.mlDin += 10 * d.mlPreco; } return true; }
    if (id === 'mlaceita') { d.mlMissao = 1; return true; }
    if (id === 'mlentrega') { if (d.mlEst >= 20) { d.mlEst -= 20; d.mlDin += 150; d.mlMissao = 0; } return true; }
    if (id === 'mldesiste') { d.mlMissao = 0; return true; }
    if (id === 'mlfecha') { const freg = 8 + Math.floor(Math.random() * 12), vend = Math.min(d.mlEst, freg), renda = vend * d.mlPreco, alu = d.mlAlu || 10;
      d.mlEst -= vend; d.mlDin += renda - alu; d.mlRelFreg = freg; d.mlRelRenda = renda; d.mlRelAlu = alu; d.mlRelClima = ['sol', 'nublado', 'chuva'][Math.floor(Math.random() * 3)];
      d.mlRelLicao = vend < freg ? 'faltou estoque; compre mais.' : 'estoque sobrando; não exagere.';
      d.mlCusto = Math.max(4, d.mlCusto + (Math.random() < 0.5 ? -2 : 2)); d.mlPreco = d.mlCusto + 4; d.mlDia += 1;
      if (d.mlDin >= 1000000) d.vai('mlfim'); else if (d.mlDia % 4 === 0) d.vai('mlimprevisto'); else d.vai('mlrelatorio'); return true; }
    if (id === 'mlseguir') { d.vai('mldia'); return true; }
    if (id === 'mlimpa') { d.mlDin -= 40; d.mlEst += 15; d.vai('mldia'); return true; }
    if (id === 'mlimpb') { d.vai('mldia'); return true; }
    if (id === 'latmede') { d.msg = 'Medindo a tela…'; d.vai('msg'); return true; }
    if (id === 'batinicia') { d.msg = 'Ciclo de carga cheia iniciado'; d.vai('msg'); return true; }
    if (id === 'calinicia') { d.calFase = 1; d.calPt = 0; return true; }
    if (id === 'energiadesliga') { d.confirmTxt = 'Wi-Fi e BLE desconectam. Eventos em RAM serão perdidos; o ciclo da bateria continua.'; d.confirmAcao = 'msg:Desligando…'; d.vai('confirma'); return true; }
    if (id === 'operacoes') { d.catSel = 1; d.vai('categoria'); return true; }
    if (id.startsWith('evrow')) { d.evSel = +id.slice(5); d.vai('eventodet'); return true; }
    if (id === 'evprev') { d.evSel = Math.max(0, (d.evSel || 0) - 1); return true; }
    if (id === 'evnext') { const n = LOG_EV.filter(e => d.filtro === 0 || e[0] === LOG_FLT[d.filtro]).length; d.evSel = Math.min(n - 1, (d.evSel || 0) + 1); return true; }
    if (id === 'abrirtec') { const [, a] = this.cur(d); d.tecTitulo = a.n.indexOf('Conectar') === 0 ? 'SSID e senha' : (['URL do NTAG', 'Texto do NTAG', 'Contato (vCard)'][d.rowSel % 3] || 'Conteúdo'); d.vai('teclado'); return true; }
    if (id.startsWith('tk:')) { d.tecBuf = (d.tecBuf || '') + id.slice(3); return true; }
    if (id === 'tkmodo') { d.tecModo = ((d.tecModo || 0) + 1) % 3; return true; }
    if (id === 'tkesp') { d.tecBuf = (d.tecBuf || '') + ' '; return true; }
    if (id === 'tkdel') { d.tecBuf = (d.tecBuf || '').slice(0, -1); return true; }
    if (id === 'tkok') { d.voltar(); return true; }
    if (id.startsWith('flt')) { d.filtro = +id.slice(3); return true; }
    if (id === 'pausar') { d.pausado = !d.pausado; return true; }
    return true;
  },
};

window.MODELOS = [Painel];
window.Deck = Deck;
