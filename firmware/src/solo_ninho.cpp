// SABIÁ LITE - a umidade do solo dos João-de-Barro, repassada pelo Ninho (junto com o clima, a cada 5 min).
//
// O Ninho manda {acao:"soloNinho", sensores:[{nome, umidade, idade_s, encharcado, atencao, critico}]}.
// Cada setor pode escolher UM desses sensores (Ajustes > Setores > Sensor de solo); a regra está em
// lib/Irrigacao/src/Solo.h e é aplicada pela agenda em balanco.cpp.

#include <Arduino.h>
#include <math.h>
#include <string.h>

#include "sistema.h"

namespace sabia {

namespace {
constexpr uint8_t MAX_SENSORES = 8;
struct Sensor {
  char nome[32] = "";
  float umidade = NAN;
  uint32_t idadeS = 0;      // idade da leitura quando chegou
  uint32_t recebidoMs = 0;  // quando chegou
  LimitesSolo lim;
};
Sensor sensores[MAX_SENSORES];

Sensor* achar(const char* nome) {
  for (auto& s : sensores) if (s.nome[0] && strcmp(s.nome, nome) == 0) return &s;
  return nullptr;
}
uint32_t idadeAgora(const Sensor& s) { return s.idadeS + (millis() - s.recebidoMs) / 1000UL; }
}  // namespace

const char* soloNinhoReceber(JsonArrayConst lista) {
  if (lista.isNull()) return "Lista de sensores vazia";
  for (JsonVariantConst v : lista) {
    const char* nome = v["nome"] | "";
    if (!nome[0] || strlen(nome) >= sizeof(Sensor::nome)) continue;
    Sensor* s = achar(nome);
    if (!s) {  // lugar novo: um vazio ou o mais velho
      s = &sensores[0];
      for (auto& x : sensores) {
        if (!x.nome[0]) { s = &x; break; }
        if (idadeAgora(x) > idadeAgora(*s)) s = &x;
      }
      strncpy(s->nome, nome, sizeof(s->nome) - 1);
    }
    s->umidade = v["umidade"].is<float>() || v["umidade"].is<int>() ? v["umidade"].as<float>() : NAN;
    s->idadeS = v["idade_s"] | 0UL;
    s->recebidoMs = millis();
    s->lim.encharcado = v["encharcado"] | 85.0f;
    s->lim.atencao = v["atencao"] | 45.0f;
    s->lim.critico = v["critico"] | 30.0f;
  }
  return nullptr;
}

bool soloDoSetor(uint8_t setor, float& umidade, uint32_t& idadeS, LimitesSolo& lim) {
  if (setor < 1 || setor > NUM_SETORES || !ajustes.soloSensor[setor - 1][0]) return false;
  const Sensor* s = achar(ajustes.soloSensor[setor - 1]);
  if (!s) return false;
  umidade = s->umidade;
  idadeS = idadeAgora(*s);
  lim = s->lim;
  return true;
}

// Para a página: os sensores que o Ninho mandou (para escolher no setor) e a faixa de cada um
void soloNinhoEstado(JsonArray saida) {
  for (const auto& s : sensores) {
    if (!s.nome[0]) continue;
    JsonObject o = saida.add<JsonObject>();
    o["nome"] = s.nome;
    if (!isnan(s.umidade)) o["umidade"] = s.umidade;
    o["idade_min"] = idadeAgora(s) / 60UL;
    const uint32_t idade = idadeAgora(s);
    o["faixa"] = idade > SOLO_VALIDADE_S ? "velha" : nomeDaFaixa(faixaDoSolo(s.umidade, s.lim));
  }
}

}  // namespace sabia
