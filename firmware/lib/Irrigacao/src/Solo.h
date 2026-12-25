// SABIÁ LITE - a umidade do solo (João-de-Barro, pelo Ninho) mexendo na rega automática.
//
// Cada setor pode ter UM sensor de solo (um sensor pode servir a vários setores).
// Na hora de um setor começar, pelo programa da agenda:
//   encharcado          -> pula a rega;
//   ideal ou atenção    -> rega o tempo programado;
//   crítico             -> rega o tempo máximo por rega do setor.
// Leitura com mais de 2 horas não vale: aí segue como se não houvesse sensor
// (o balanço hídrico decide, como antes). Regar na mão não olha o solo.
#pragma once

#include <stdint.h>

namespace sabia {

enum class FaixaSolo : uint8_t { Sem, Encharcado, Ideal, Atencao, Critico };

struct LimitesSolo {
  float encharcado = 85;  // daqui para cima: encharcado
  float atencao = 45;     // abaixo disto: atenção
  float critico = 30;     // abaixo disto: crítico
};

constexpr uint32_t SOLO_VALIDADE_S = 2UL * 3600UL;

FaixaSolo faixaDoSolo(float umidadePct, const LimitesSolo& lim);
const char* nomeDaFaixa(FaixaSolo f);
FaixaSolo faixaDoNome(const char* nome);  // o contrário de nomeDaFaixa; Sem se não reconhecer

// A decisão: quanto o setor rega (0 = pula). `idadeS` é a idade da leitura.
// `valeu` diz se o solo decidiu (false: leitura velha ou sem sensor; a duração volta igual).
// `doSensor`: a faixa que o próprio sensor calculou com os limites dele (sensor ouvido pelo
// rádio, que não manda os limites). Sem ela, a faixa sai de `lim`.
uint32_t regaPeloSolo(float umidadePct, uint32_t idadeS, const LimitesSolo& lim, uint32_t programadaS,
                      uint32_t maximoS, FaixaSolo* faixa = nullptr, bool* valeu = nullptr,
                      FaixaSolo doSensor = FaixaSolo::Sem);

}  // namespace sabia
