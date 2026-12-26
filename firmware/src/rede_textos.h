#pragma once

namespace redetexto {
enum Titulo { T_ATAQUES, T_RECON, T_SERVICOS, T_SSDP, T_MDNS, T_BANNERS, T_SNMP, T_MQTT,
              T_HTTP, T_MITM, T_MONITOR, T_DISRUPTIVOS, T_CONFIRMA, T_ALVO, T_DETALHE, TITULOS_N };
static const char *T[TITULOS_N] = {
  "Operações na rede", "Reconhecimento", "Serviços expostos", "Anúncios SSDP/UPnP", "mDNS",
  "Banners de serviços", "SNMP padrão", "MQTT anônimo", "Superfície HTTP",
  "Interceptar tráfego", "Monitorar dispositivos", "Ataques disruptivos",
  "Confirmar ataque", "Escolher aparelho", "Detalhe do serviço"
};

enum Instrucao {
  I_RECON, I_RECON_PRECISA, I_SERVICOS, I_WIFI_PRECISA, I_SSDP, I_SSDP_TEMPO,
  I_MDNS, I_BANNERS, I_BANNERS_TEMPO, I_SNMP, I_SNMP_ALVO, I_MQTT, I_MQTT_RISCO,
  I_HTTP, I_HTTP_RISCO, I_MITM, I_MITM_RISCO, I_MONITOR, I_MONITOR_TEMPO,
  I_DISRUPTIVOS, I_DISRUPTIVOS_RISCO, I_SEM_WIFI, I_SEM_WIFI_ACAO, I_VAZIO,
  I_VAZIO_DICA, I_TIMEOUT, I_SEM_PENDRIVE, I_WIFI_CAIU, I_RESTAURANDO,
  I_RISCO_ATAQUE, I_FALHA_BUSCA, I_MONITOR_BOOT, INSTRUCOES_N
};
static const char *I[INSTRUCOES_N] = {
  "Encontra aparelhos da rede local e portas abertas.",
  "Precisa: Wi-Fi conectado.",
  "Descobre serviços anunciados por TVs, câmeras e roteadores.",
  "Precisa: Wi-Fi conectado.",
  "SSDP mostra aparelhos que se anunciam na rede local.",
  "A busca dura 3 segundos.",
  "mDNS mostra nome, endereço, porta e serviço dos aparelhos.",
  "Lê a identificação de serviços sem enviar login.",
  "Escolha um aparelho. Cada porta espera até 800 ms.",
  "Consulta a descrição do aparelho, sem alterar configurações.",
  "Testa public, private e admin só no alvo escolhido.",
  "Confere se o corretor aceita conexão anônima.",
  "Não assina tópicos nem publica mensagens.",
  "Confere páginas e métodos HTTP no aparelho escolhido.",
  "Alguns acessos podem aparecer no log do aparelho.",
  "MITM intercepta tráfego de um aparelho para ver DNS e HTTP.",
  "Use somente na sua rede de testes.",
  "Avisa quando um aparelho novo aparece na rede local.",
  "Funciona enquanto o aparelho estiver ligado.",
  "Testes de DHCP, LLMNR/NBNS e ARP podem interromper conexões.",
  "Use somente em laboratório autorizado e com confirmação.",
  "Conecte o Wi-Fi para usar esta ferramenta.",
  "Os ataques precisam de conexão com a rede local.",
  "Nenhum serviço respondeu.",
  "Confira se o aparelho está ligado e na mesma rede.",
  "O aparelho não respondeu em 3 s.",
  "Pendrive ausente: resultado só na tela.",
  "A conexão Wi-Fi caiu.",
  "restaurando rede…",
  "Isso pode alterar a rede. Use somente com autorização.",
  "Não foi possível iniciar a busca. Verifique a conexão e tente de novo.",
  "Os horários mostram horas e minutos desde o boot."
};
}
