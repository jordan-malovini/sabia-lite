// SABIÁ LITE - a umidade do solo dos João-de-Barro, repassada pelo Ninho (junto com o clima, a cada 5 min).
//
// O Ninho manda {acao:"soloNinho", sensores:[{nome, umidade, idade_s, encharcado, atencao, critico}]}.
// Sensor ouvido pelo rádio (direto ou pelo Ninho) não manda os limites: vem a faixa em "estado".
// Cada setor pode escolher UM desses sensores (Ajustes > Setores > Sensor de solo); a regra está em
// lib/Irrigacao/src/Solo.h e é aplicada pela agenda em balanco.cpp.

#include <Arduino.h>
#include <esp_timer.h>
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
  uint32_t recebidoS = 0;   // quando chegou (segundos desde que a placa ligou)
  LimitesSolo lim;
  FaixaSolo doSensor = FaixaSolo::Sem;  // sem limites: a faixa que o próprio sensor calculou
};
Sensor sensores[MAX_SENSORES];

Sensor* achar(const char* nome) {
  for (auto& s : sensores) if (s.nome[0] && strcmp(s.nome, nome) == 0) return &s;
  return nullptr;
}
// Relógio de 64 bits: com millis(), depois de 49 dias sem notícia a leitura voltaria a parecer nova.
uint32_t segundosLigado() { return static_cast<uint32_t>(esp_timer_get_time() / 1000000); }
uint32_t idadeAgora(const Sensor& s) { return s.idadeS + (segundosLigado() - s.recebidoS); }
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
    s->recebidoS = segundosLigado();
    s->lim.encharcado = v["encharcado"] | 85.0f;
    s->lim.atencao = v["atencao"] | 45.0f;
    s->lim.critico = v["critico"] | 30.0f;
    s->doSensor = v["encharcado"].isNull() ? faixaDoNome(v["estado"] | "") : FaixaSolo::Sem;
  }
  return nullptr;
}

bool soloDoSetor(uint8_t setor, float& umidade, uint32_t& idadeS, LimitesSolo& lim, FaixaSolo& doSensor) {
  if (setor < 1 || setor > NUM_SETORES || !ajustes.soloSensor[setor - 1][0]) return false;
  const Sensor* s = achar(ajustes.soloSensor[setor - 1]);
  if (!s) return false;
  umidade = s->umidade;
  idadeS = idadeAgora(*s);
  lim = s->lim;
  doSensor = s->doSensor;
  return true;
}

// Um João-de-Barro ouvido direto pelo rádio LoRa (radio.cpp): entra como "Sensor <id>"
void soloRadioReceber(uint16_t id, float umidade, uint32_t idadeS, uint8_t estado) {
  JsonDocument d;
  JsonObject s = d.to<JsonArray>().add<JsonObject>();
  char nome[16];
  snprintf(nome, sizeof(nome), "Sensor %u", id);
  s["nome"] = nome;
  if (!isnan(umidade)) s["umidade"] = umidade;
  s["idade_s"] = idadeS;
  if (estado < 4) s["estado"] = nomeDaFaixa(static_cast<FaixaSolo>(estado + 1));  // 0 encharcado ... 3 crítico
  soloNinhoReceber(d.as<JsonArrayConst>());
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
    const FaixaSolo faixa = s.doSensor != FaixaSolo::Sem && !isnan(s.umidade) ? s.doSensor : faixaDoSolo(s.umidade, s.lim);
    o["faixa"] = idade > SOLO_VALIDADE_S ? "velha" : nomeDaFaixa(faixa);
  }
}

}  // namespace sabia

namespace sabia {

// Para o Ninho avisar cada João-de-Barro de quando medir: em quantos minutos começa o próximo setor
// que usa cada sensor (pelo próximo programa da agenda). O Ninho manda o sensor acordar uns minutos antes.
void soloPedidosEstado(JsonArray saida, const DadosTela& d) {
  if (!d.temHora) return;
  uint8_t prog = 0;
  uint16_t minuto = 0;
  uint32_t faltam = 0;
  if (!agenda.proximoInicio(d.agora, prog, minuto, faltam)) return;
  const Programa& p = agenda.programa(prog);
  uint32_t depoisMin = 0;
  for (uint8_t st = 0; st < NUM_SETORES; st++) {
    if (!p.minutosSetor[st]) continue;
    const char* nome = ajustes.soloSensor[st];
    bool ja = false;
    for (JsonVariantConst v : saida) if (strcmp(v["nome"] | "", nome) == 0) ja = true;
    if (nome[0] && !ja) {
      JsonObject o = saida.add<JsonObject>();
      o["nome"] = nome;
      o["setor"] = st + 1;
      o["em_min"] = faltam + depoisMin;
    }
    depoisMin += static_cast<uint32_t>(p.minutosSetor[st]) * p.ajustePct / 100U;
  }
}

}  // namespace sabia
