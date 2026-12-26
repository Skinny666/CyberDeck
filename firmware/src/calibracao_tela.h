#pragma once

enum CalFase : uint8_t { CAL_INICIO, CAL_COLETA, CAL_CONFIRMA, CAL_RESULTADO, CAL_VIVO };
static CalFase calFase = CAL_INICIO;
static uint8_t calPasso = 0;
static toquefit::Ponto calPontos[9], calConfirm[2];
static float calNovo[6], calAntes = 0, calDepois = 0;
static bool calValido = false, calSalvo = false, calConfirmaDescarte = false, calConfirmaPadrao = false;
static CalFase calFaseAnterior = CAL_INICIO;
static int calVivoX = 160, calVivoY = 120;
static char calMsg[96] = "";

static void calCruz(int x, int y, uint16_t c) {
  bloco(x - 12, y - 1, 25, 3, c); bloco(x - 1, y - 12, 3, 25, c);
  bloco(x - 3, y - 3, 7, 7, FUNDO); bloco(x - 1, y - 1, 3, 3, c);
}
static void calAlvo(uint8_t passo, int &x, int &y) {
  static const int X[3] = {40, 160, 280}, Y[3] = {70, 135, 200};
  if (passo < 9) { x = X[passo % 3]; y = Y[passo / 3]; }
  else { x = passo == 9 ? 80 : 240; y = passo == 9 ? 80 : 160; }
}
static void calEntra() {
  calFase = CAL_INICIO; calFaseAnterior = CAL_INICIO; calPasso = 0; calValido = calSalvo = false;
  calConfirmaDescarte = calConfirmaPadrao = false; calMsg[0] = 0;
}
static void calInicia() {
  calPasso = 0; calValido = calSalvo = false; calAntes = calDepois = 0;
  calConfirmaDescarte = calConfirmaPadrao = false; calMsg[0] = 0; calFase = CAL_COLETA;
}
static bool calVolta() {
  if (calConfirmaDescarte || calConfirmaPadrao) { calConfirmaDescarte = calConfirmaPadrao = false; redesenha(TUDO); return true; }
  if (calFase == CAL_VIVO) { calFase = calFaseAnterior; redesenha(TUDO); return true; }
  if (calFase == CAL_RESULTADO) { calFase = CAL_INICIO; redesenha(TUDO); return true; }
  if ((calFase == CAL_COLETA || calFase == CAL_CONFIRMA) && calPasso) { calConfirmaDescarte = true; redesenha(TUDO); return true; }
  if (calFase == CAL_INICIO && calValido && !calSalvo) { calConfirmaDescarte = true; redesenha(TUDO); return true; }
  return false;
}
static void calCarrega() {
  float c[6]; Preferences pf; pf.begin("toque", true);
  if (pf.getUChar("v", 0) == 1 && pf.getBytes("coef", c, sizeof c) == sizeof c && toquefit::coeficientesValidos(c)) toqueCoeficientes(c);
  else toquePadrao(); pf.end();
}
static void calRestaura() {
  Preferences pf; pf.begin("toque", false); pf.remove("coef"); pf.remove("v"); pf.end(); toquePadrao();
  snprintf(calMsg, sizeof calMsg, "modelo padrão restaurado"); eventoLog("toque: modelo padrão restaurado"); calSalvo = false;
}
static void calSalva() {
  if (!calValido || calDepois >= calAntes) return;
  Preferences pf; pf.begin("toque", false); bool ok = pf.putUChar("v", 1) && pf.putBytes("coef", calNovo, sizeof calNovo) == sizeof calNovo; pf.end();
  if (!ok) { snprintf(calMsg, sizeof calMsg, "falha ao salvar na NVS"); return; }
  toqueCoeficientes(calNovo); calSalvo = true; snprintf(calMsg, sizeof calMsg, "calibração salva nesta tela");
  eventoLog("toque: calibração salva, erro %.1f -> %.1f px", calAntes, calDepois);
}
static void calColeta() {
  if (!toque::dedo()) { toque::prepara(); return; }
  toque::Med m; int ampA = 0, ampB = 0;
  if (!toque::aperto(m, &ampA, &ampB)) { snprintf(calMsg, sizeof calMsg, "pouca pressão; toque firme"); redesenha(TUDO); return; }
  toque::solta();
  if (ampA > 1000 || ampB > 700) { snprintf(calMsg, sizeof calMsg, "leitura instável; repita o ponto"); redesenha(TUDO); return; }
  int x, y; calAlvo(calPasso, x, y); toquefit::Ponto p = toquefit::medida(m.a, m.b, x, y);
  if (calFase == CAL_COLETA) calPontos[calPasso] = p; else calConfirm[calPasso - 9] = p;
  calPasso++; calMsg[0] = 0;
  if (calPasso == 9) {
    calValido = toquefit::ajusta(calPontos, 9, calNovo);
    if (!calValido) { calFase = CAL_RESULTADO; snprintf(calMsg, sizeof calMsg, "pontos sem variação suficiente"); }
    else calFase = CAL_CONFIRMA;
  } else if (calPasso == 11) {
    float atual[6] = {CX[0], CX[1], CX[2], CX[3], CY[0], CY[1]};
    calAntes = toquefit::erro(atual, calConfirm, 2); calDepois = toquefit::erro(calNovo, calConfirm, 2); calFase = CAL_RESULTADO;
  }
  redesenha(TUDO);
}
static void calCuida() {
  if (calConfirmaDescarte || calConfirmaPadrao) { toque::prepara(); return; }
  if (calFase == CAL_COLETA || calFase == CAL_CONFIRMA) { calColeta(); return; }
  if (calFase != CAL_VIVO) return;
  toque::Med m; int ampA, ampB;
  if (toque::aperto(m, &ampA, &ampB)) { toque::ponto(m, calVivoX, calVivoY); redesenha(TUDO); }
}
static void desenhaCalibrar() {
  cabeca("Calibrar toque", C_AJUSTES); char t[96];
  if (calConfirmaDescarte || calConfirmaPadrao) {
    centro(F_G, calConfirmaPadrao ? "restaurar o padrão?" : "descartar nova calibração?", 160, 44, OLHO);
    centro(F_P, calConfirmaPadrao ? "o modelo salvo será substituído" : "os pontos não salvos serão perdidos", 160, 74, MUDO);
    acao({8, 198, 148, 38}, "cancelar", B_CAL_CANCELA, MUDO);
    acao({164, 198, 148, 38}, "confirmar", calConfirmaPadrao ? B_CAL_RESTAURA_OK : B_CAL_DESCARTA, OLHO);
    return;
  }
  if (calFase == CAL_INICIO) {
    textoQuebradoPalavras(F_P, "Nove pontos e duas confirmações. Só salva se melhorar o modelo atual.", 12, 24, 296, 2, 15, MUDO);
    acao({8, 62, 304, 48}, "iniciar calibração", B_CALIBRAR, C_AJUSTES);
    acao({8, 114, 304, 48}, "restaurar padrão", B_CAL_PADRAO, MUDO);
    acao({8, 166, 304, 48}, "mira ao vivo", B_CAL_VIVO, C_AJUSTES);
  } else if (calFase == CAL_COLETA || calFase == CAL_CONFIRMA) {
    int x, y; calAlvo(calPasso, x, y); calCruz(x, y, OK);
    snprintf(t, sizeof t, "%s %u/%u", calFase == CAL_COLETA ? "ponto" : "confirmação", calFase == CAL_COLETA ? calPasso + 1 : calPasso - 8, calFase == CAL_COLETA ? 9 : 2);
    centro(F_G, t, 160, 24, TEXTO); centro(F_P, "toque a cruz com firmeza", 160, 48, MUDO);
    if (calMsg[0]) centro(F_P, calMsg, 160, 218, OLHO);
  } else if (calFase == CAL_RESULTADO) {
    if (calValido) {
      snprintf(t, sizeof t, "erro antes: %.1f px", calAntes); centro(F_G, t, 160, 30, TEXTO);
      snprintf(t, sizeof t, "erro depois: %.1f px", calDepois); centro(F_G, t, 160, 54, calDepois < calAntes ? OK : OLHO);
      if (!calSalvo && calDepois < calAntes) acao({8, 82, 304, 38}, "salvar calibração", B_CAL_SALVA, C_AJUSTES);
      else if (!calSalvo) centro(F_P, "sem melhora; modelo não salvo", 160, 92, OLHO);
    } else centro(F_G, "não foi possível ajustar", 160, 44, OLHO);
    if (calMsg[0]) centro(F_P, calMsg, 160, 124, calSalvo ? OK : MUDO);
    acao({8, 150, 148, 34}, "refazer", B_CAL_REPETIR, C_AJUSTES);
    acao({164, 150, 148, 34}, "mira ao vivo", B_CAL_VIVO, C_AJUSTES);
    if (!calSalvo && calDepois < calAntes) centro(F_P, "confirme antes de salvar", 160, 200, MUDO);
  } else {
    centro(F_G, "mira ao vivo", 160, 24, TEXTO);
    centro(F_P, "o ponto acompanha o dedo", 160, 48, MUDO);
    calCruz(calVivoX, calVivoY, OK);
  }
}
