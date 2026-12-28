// Testes da regra do solo na rega automática. Rodar no PC: pio test -e native
#include <math.h>
#include <unity.h>

#include "Solo.h"

using namespace sabia;

void setUp() {}
void tearDown() {}

static const LimitesSolo L;  // 85 / 45 / 30

static void faixas() {
  TEST_ASSERT_TRUE(FaixaSolo::Encharcado == faixaDoSolo(90, L));
  TEST_ASSERT_TRUE(FaixaSolo::Encharcado == faixaDoSolo(85, L));
  TEST_ASSERT_TRUE(FaixaSolo::Ideal == faixaDoSolo(60, L));
  TEST_ASSERT_TRUE(FaixaSolo::Atencao == faixaDoSolo(40, L));
  TEST_ASSERT_TRUE(FaixaSolo::Critico == faixaDoSolo(20, L));
  TEST_ASSERT_TRUE(FaixaSolo::Sem == faixaDoSolo(NAN, L));
}

static void encharcadoPula() {
  bool valeu = false;
  TEST_ASSERT_EQUAL_UINT32(0, regaPeloSolo(90, 600, L, 1800, 3600, nullptr, &valeu));
  TEST_ASSERT_TRUE(valeu);
}

static void idealEAtencaoRegamOProgramado() {
  TEST_ASSERT_EQUAL_UINT32(1800, regaPeloSolo(60, 600, L, 1800, 3600));
  TEST_ASSERT_EQUAL_UINT32(1800, regaPeloSolo(40, 600, L, 1800, 3600));
}

static void criticoVaiAoMaximo() {
  FaixaSolo f;
  TEST_ASSERT_EQUAL_UINT32(3600, regaPeloSolo(20, 600, L, 1800, 3600, &f));
  TEST_ASSERT_TRUE(FaixaSolo::Critico == f);
  TEST_ASSERT_EQUAL_UINT32(1800, regaPeloSolo(20, 600, L, 1800, 1800));  // máximo igual: não passa
}

static void leituraVelhaNaoVale() {
  bool valeu = true;
  TEST_ASSERT_EQUAL_UINT32(1800, regaPeloSolo(90, 2 * 3600 + 1, L, 1800, 3600, nullptr, &valeu));
  TEST_ASSERT_FALSE(valeu);
  TEST_ASSERT_EQUAL_UINT32(0, regaPeloSolo(90, 2 * 3600, L, 1800, 3600));  // 2 h em ponto ainda vale
}

static void semLeitura() {
  bool valeu = true;
  TEST_ASSERT_EQUAL_UINT32(1500, regaPeloSolo(NAN, 0, L, 1500, 3600, nullptr, &valeu));
  TEST_ASSERT_FALSE(valeu);
}

static void faixaDoSensorValeSemLimites() {
  FaixaSolo f;
  // O sensor diz encharcado (pelos limites dele), mesmo com 60 % sendo "ideal" nos daqui
  TEST_ASSERT_EQUAL_UINT32(0, regaPeloSolo(60, 600, L, 1800, 3600, &f, nullptr, FaixaSolo::Encharcado));
  bool valeu = true;  // sem leitura, a faixa do sensor não vale
  regaPeloSolo(NAN, 0, L, 1800, 3600, nullptr, &valeu, FaixaSolo::Encharcado);
  TEST_ASSERT_FALSE(valeu);
  TEST_ASSERT_TRUE(FaixaSolo::Atencao == faixaDoNome("atencao"));
  TEST_ASSERT_TRUE(FaixaSolo::Sem == faixaDoNome(""));
  TEST_ASSERT_TRUE(FaixaSolo::Sem == faixaDoNome(nullptr));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(faixaDoSensorValeSemLimites);
  RUN_TEST(faixas);
  RUN_TEST(encharcadoPula);
  RUN_TEST(idealEAtencaoRegamOProgramado);
  RUN_TEST(criticoVaiAoMaximo);
  RUN_TEST(leituraVelhaNaoVale);
  RUN_TEST(semLeitura);
  return UNITY_END();
}
