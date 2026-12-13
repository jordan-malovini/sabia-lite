// SABIÁ LITE - clima que vem de fora (do Ninho), no lugar da estação do Sabiá.
//
// O Sabiá Completo mede o clima na própria caixa (BME280, VEML7700,
// pluviômetro e anemômetro). O Sabiá Lite não tem esses sensores: o clima vem
// do Ninho, que recebe do Bem-te-vi. Este arquivo mantém as mesmas funções
// que o resto do firmware do Sabiá usa (sensores..., anemometro...), então
// agenda, balanço hídrico, espera pelo vento, registro e página continuam
// iguais, só mudando de onde vem o dado.
//
// Enquanto a comunicação com o Ninho não existe, o clima pode ser injetado
// pelo monitor serial para testar:  ninho 27.5 60 1012 3.2 2.5 6.0
//   (temperatura °C, umidade %, pressão hPa, chuva de hoje mm, vento m/s, rajada m/s)
// Sem dado do Ninho, tudo fica vazio (NAN) e o Sabiá Lite rega pela agenda,
// como o Sabiá sem sensores: o balanço hídrico fica "sem dados" e não mexe nas regas.

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#include "sistema.h"

namespace sabia {

constexpr uint32_t VALIDADE_MS = 15UL * 60UL * 1000UL;  // sem notícia há 15 min: dado velho

static Leitura ultima;
static bool novidade = false;
static uint32_t recebidoMs = 0;
static float ventoMs = NAN, rajadaMs = NAN;

// Chuva: o Ninho manda a chuva acumulada do dia. O registro e o balanço do
// Sabiá contam basculadas do pluviômetro, então a chuva nova vira basculadas.
static float chuvaDiaAnterior = NAN;
static float restoMm = 0;
static uint32_t pulsos = 0;

static bool recente() { return recebidoMs != 0 && millis() - recebidoMs < VALIDADE_MS; }

void climaNinhoReceber(const Leitura& l, float chuvaHojeMm) {
  ultima = l;
  ventoMs = l.ventoMs;
  rajadaMs = l.rajadaMs;
  novidade = true;
  recebidoMs = millis() == 0 ? 1 : millis();
  if (!isnan(chuvaHojeMm)) {
    // Primeira notícia ou virada do dia (o acumulado voltou): só marca o ponto de partida.
    if (!isnan(chuvaDiaAnterior) && chuvaHojeMm >= chuvaDiaAnterior) {
      restoMm += chuvaHojeMm - chuvaDiaAnterior;
      const float mm = ajustes.mmPorBasculada > 0 ? ajustes.mmPorBasculada : 0.2f;
      while (restoMm + 1e-4f >= mm) {
        restoMm -= mm;
        pulsos++;
      }
    }
    chuvaDiaAnterior = chuvaHojeMm;
  }
}

uint32_t climaNinhoPulsosChuva() { return pulsos; }

bool climaNinhoRecente() { return recente(); }

// Para a página: há estação (Bem-te-vi) se chegou clima nas últimas 24 h. A folga
// evita que os cartões sumam e voltem quando o Ninho fica alguns minutos sem falar.
// Depois de religar, só aparece com a primeira notícia.
bool climaNinhoTemEstacao() { return recebidoMs != 0 && millis() - recebidoMs < 24UL * 3600UL * 1000UL; }

// ---- mesmas funções da estação do Sabiá ----

void sensoresVarrerI2c() {
  Serial.print("I2C:");
  int achados = 0;
  for (uint8_t endereco = 1; endereco < 127; endereco++) {
    Wire.beginTransmission(endereco);
    if (Wire.endTransmission() == 0) {
      Serial.printf(" 0x%02X", endereco);
      achados++;
    }
  }
  Serial.print(achados ? "  (0x68 = relogio DS3231)\r\n" : " nenhum modulo respondeu\r\n");
}

void sensoresIniciar() {
  sensoresVarrerI2c();
  Serial.print("Clima: vem do Ninho (sem estacao propria)\r\n");
}

bool sensoresTick(uint32_t) {
  if (!novidade) return false;
  novidade = false;
  return true;
}

const Leitura& sensoresLeitura() {
  static Leitura vazia;
  return recente() ? ultima : vazia;
}

bool sensoresTemLuz() { return false; }

const char* sensoresNomeClima() { return recente() ? "Ninho" : nullptr; }

void anemometroTick(uint32_t) {}
float anemometroMediaMs() { return recente() ? ventoMs : NAN; }
float anemometroRajadaMs() { return recente() ? rajadaMs : NAN; }

}  // namespace sabia
