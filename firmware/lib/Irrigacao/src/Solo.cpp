#include "Solo.h"

#include <math.h>
#include <string.h>

#include <initializer_list>

namespace sabia {

FaixaSolo faixaDoSolo(float u, const LimitesSolo& lim) {
  if (isnan(u)) return FaixaSolo::Sem;
  if (u >= lim.encharcado) return FaixaSolo::Encharcado;
  if (u >= lim.atencao) return FaixaSolo::Ideal;
  if (u >= lim.critico) return FaixaSolo::Atencao;
  return FaixaSolo::Critico;
}

const char* nomeDaFaixa(FaixaSolo f) {
  switch (f) {
    case FaixaSolo::Encharcado: return "encharcado";
    case FaixaSolo::Ideal: return "ideal";
    case FaixaSolo::Atencao: return "atencao";
    case FaixaSolo::Critico: return "critico";
    default: return "";
  }
}

FaixaSolo faixaDoNome(const char* nome) {
  for (FaixaSolo f : {FaixaSolo::Encharcado, FaixaSolo::Ideal, FaixaSolo::Atencao, FaixaSolo::Critico})
    if (nome != nullptr && strcmp(nome, nomeDaFaixa(f)) == 0) return f;
  return FaixaSolo::Sem;
}

uint32_t regaPeloSolo(float u, uint32_t idadeS, const LimitesSolo& lim, uint32_t programadaS, uint32_t maximoS,
                      FaixaSolo* faixa, bool* valeu, FaixaSolo doSensor) {
  FaixaSolo f = idadeS > SOLO_VALIDADE_S || isnan(u) ? FaixaSolo::Sem
                : doSensor != FaixaSolo::Sem        ? doSensor
                                                    : faixaDoSolo(u, lim);
  if (faixa) *faixa = f;
  if (valeu) *valeu = f != FaixaSolo::Sem;
  switch (f) {
    case FaixaSolo::Encharcado: return 0;
    case FaixaSolo::Critico: return maximoS > programadaS ? maximoS : programadaS;
    default: return programadaS;
  }
}

}  // namespace sabia
