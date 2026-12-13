#include "Solo.h"

#include <math.h>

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

uint32_t regaPeloSolo(float u, uint32_t idadeS, const LimitesSolo& lim, uint32_t programadaS, uint32_t maximoS,
                      FaixaSolo* faixa, bool* valeu) {
  FaixaSolo f = idadeS > SOLO_VALIDADE_S ? FaixaSolo::Sem : faixaDoSolo(u, lim);
  if (faixa) *faixa = f;
  if (valeu) *valeu = f != FaixaSolo::Sem;
  switch (f) {
    case FaixaSolo::Encharcado: return 0;
    case FaixaSolo::Critico: return maximoS > programadaS ? maximoS : programadaS;
    default: return programadaS;
  }
}

}  // namespace sabia
