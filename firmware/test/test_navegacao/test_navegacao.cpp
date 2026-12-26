#include <unity.h>
#include "navegacao.h"

void setUp(void) {}
void tearDown(void) {}

static void test_pilha_restaura_estado(void) {
  nav::Pilha<2> p;
  TEST_ASSERT_TRUE(p.empilha({10, 3, 4, 2, 7}));
  TEST_ASSERT_TRUE(p.empilha({11, 1, 0, 5, 2}));
  nav::Quadro q = {};
  TEST_ASSERT_TRUE(p.desempilha(q));
  TEST_ASSERT_EQUAL_UINT8(11, q.tela); TEST_ASSERT_EQUAL_UINT8(1, q.pagina);
  TEST_ASSERT_EQUAL_UINT8(0, q.foco); TEST_ASSERT_EQUAL_UINT8(5, q.filtro); TEST_ASSERT_EQUAL_UINT8(2, q.selecionado);
  TEST_ASSERT_TRUE(p.desempilha(q));
  TEST_ASSERT_EQUAL_UINT8(10, q.tela); TEST_ASSERT_EQUAL_UINT8(3, q.pagina);
  TEST_ASSERT_EQUAL_UINT8(4, q.foco); TEST_ASSERT_EQUAL_UINT8(2, q.filtro); TEST_ASSERT_EQUAL_UINT8(7, q.selecionado);
  TEST_ASSERT_FALSE(p.desempilha(q));
}

static void test_limite_nao_corrompe(void) {
  nav::Pilha<1> p;
  TEST_ASSERT_TRUE(p.empilha({1, 2, 3, 4, 5}));
  TEST_ASSERT_FALSE(p.empilha({9, 9, 9, 9, 9}));
  nav::Quadro q = {}; TEST_ASSERT_TRUE(p.desempilha(q));
  TEST_ASSERT_EQUAL_UINT8(1, q.tela); TEST_ASSERT_EQUAL_UINT8(2, q.pagina);
}

int main(int, char **) {
  UNITY_BEGIN(); RUN_TEST(test_pilha_restaura_estado); RUN_TEST(test_limite_nao_corrompe); return UNITY_END();
}
