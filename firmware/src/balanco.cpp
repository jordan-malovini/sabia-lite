// SABIÁ - balanço hídrico e adiamento por chuva, ligados ao resto do firmware.
//
// A conta em si está em lib/Irrigacao/src/Balanco.h. Aqui ela recebe as regas
// e a chuva, fecha o dia junto com o registro, guarda o saldo na memória do
// ESP e responde à agenda quanto cada setor deve regar.
//
// Roda com a trava fechada (loop principal ou pedidos da página).

#include <Arduino.h>

#include "sistema.h"

namespace sabia {

static BalancoHidrico balanco;
static Chuva24h chuva24h;
static uint32_t horaAbsoluta = 0;
static uint16_t minutoDoDia = 0;
static bool temHora = false;
static Et0Internet et0Net;  // gravada na memória ("et0net")

static uint32_t decidirPeloBalanco(uint8_t setor, uint32_t programadaS) {
  if (!ajustes.balancoHidrico) return programadaS;
  char texto[TAMANHO_EVENTO];
  uint32_t ajustada = balanco.ajustar(setor, programadaS);
  if (ajustada == 0) {
    snprintf(texto, sizeof(texto), "Setor %u com agua no solo: nao regou", setor);
    registrarEvento(texto);
  } else if (ajustada < programadaS) {
    snprintf(texto, sizeof(texto), "Setor %u: balanco reduziu para %lu min", setor, static_cast<unsigned long>((ajustada + 30) / 60));
    registrarEvento(texto);
  }
  return ajustada;
}

// Regra do solo (lib/Irrigacao/src/Solo.h) com a leitura de agora. false: sem leitura boa e recente.
static bool decidirPeloSolo(uint8_t setor, uint32_t programadaS, uint32_t& duracaoS) {
  char texto[TAMANHO_EVENTO];
  float umidade;
  uint32_t idade;
  LimitesSolo lim;
  FaixaSolo doSensor;
  if (!soloDoSetor(setor, umidade, idade, lim, doSensor)) {
    snprintf(texto, sizeof(texto), "Setor %u: sensor %s sem noticia", setor, ajustes.soloSensor[setor - 1]);
    registrarEvento(texto);
    return false;
  }
  FaixaSolo faixa;
  bool valeu;
  const uint32_t maximo = ajustes.controlador.tempoMaximoSetorS[setor - 1];
  const uint32_t pelo = regaPeloSolo(umidade, idade, lim, programadaS, maximo, &faixa, &valeu, doSensor);
  if (!valeu) {
    snprintf(texto, sizeof(texto), "Setor %u: solo sem leitura boa, seguiu sem ela", setor);
    registrarEvento(texto);
    return false;
  }
  if (pelo == 0) snprintf(texto, sizeof(texto), "Setor %u: solo encharcado (%.0f%%), nao regou", setor, static_cast<double>(umidade));
  else if (pelo > programadaS) snprintf(texto, sizeof(texto), "Setor %u: solo critico (%.0f%%), regou %lu min", setor, static_cast<double>(umidade), static_cast<unsigned long>((pelo + 30) / 60));
  else snprintf(texto, sizeof(texto), "Setor %u: solo %s (%.0f%%), tempo programado", setor, faixa == FaixaSolo::Ideal ? "ideal" : "em atencao", static_cast<double>(umidade));
  registrarEvento(texto);
  duracaoS = pelo;
  return true;
}

// Na hora de um setor da agenda começar: se ele tem sensor de solo, o solo decide
// com a leitura mais nova; sem leitura, o balanço. Sem sensor, já foi decidido na fila.
static uint32_t conferirNaHora(uint8_t setor, uint32_t programadaS) {
  if (setor < 1 || setor > NUM_SETORES || !ajustes.soloSensor[setor - 1][0]) return programadaS;
  uint32_t duracaoS = 0;
  return decidirPeloSolo(setor, programadaS, duracaoS) ? duracaoS : decidirPeloBalanco(setor, programadaS);
}

// Decide, nas regas automáticas, se e por quanto tempo cada setor rega:
// primeiro a janela de horário (RF13), depois o balanço hídrico.
class DecisorClima : public Decisor {
 public:
  bool adiarInicio() override {
    if (ajustes.chuvaPrevistaAtiva) {
      float prevista = previsaoChuvaMm(ajustes.chuvaPrevistaHoras, ajustes.chuvaPrevistaProbPct);
      if (!isnan(prevista) && prevista >= ajustes.chuvaPrevistaMm) {
        char texto[TAMANHO_EVENTO];
        snprintf(texto, sizeof(texto), "Rega pulada: previsao de %.1f mm em %u h", static_cast<double>(prevista), ajustes.chuvaPrevistaHoras);
        registrarEvento(texto);
        return true;
      }
    }
    if (!balancoAdiando()) return false;
    char texto[TAMANHO_EVENTO];
    snprintf(texto, sizeof(texto), "Rega adiada: choveu %.1f mm em 24 h", static_cast<double>(balancoChuva24hMm()));
    registrarEvento(texto);
    return true;
  }

  uint32_t duracao(uint8_t setor, uint32_t programadaS, uint32_t depoisS) override {
    char texto[TAMANHO_EVENTO];
    if (temHora) {
      // A hora em que o setor deve começar, contando os setores antes dele.
      uint16_t comeca = static_cast<uint16_t>((minutoDoDia + depoisS / 60UL) % 1440UL);
      if (!dentroDaJanela(comeca, ajustes.janelaInicio[setor - 1], ajustes.janelaFim[setor - 1])) {
        snprintf(texto, sizeof(texto), "Setor %u fora da janela de horario: nao regou", setor);
        registrarEvento(texto);
        driveAlerta(texto);
        return 0;
      }
    }
    // Com sensor de solo, a decisão é na hora de o setor começar (conferirNaHora).
    if (ajustes.soloSensor[setor - 1][0]) return programadaS;
    return decidirPeloBalanco(setor, programadaS);
  }
};
static DecisorClima decisor;

static void gravarSaldo() {
  BalancoHidrico::Salvo salvo = balanco.salvar();
  memoria.putBytes("saldo", &salvo, sizeof(salvo));
}

void balancoAplicarAjustes() { balanco.definir(ajustes.setores, ajustes.solo); }

void balancoIniciar() {
  balancoAplicarAjustes();
  BalancoHidrico::Salvo salvo;
  if (memoria.getBytesLength("saldo") == sizeof(salvo)) {
    memoria.getBytes("saldo", &salvo, sizeof(salvo));
    balanco.recuperar(salvo);
  }
  if (memoria.getBytesLength("et0net") == sizeof(et0Net)) memoria.getBytes("et0net", &et0Net, sizeof(et0Net));
  agenda.definirDecisor(&decisor);
  controlador.definirRevisor(conferirNaHora);
}

void balancoTick(const DadosTela& d) {
  temHora = d.temHora;
  if (!d.temHora) return;
  horaAbsoluta = minutoAbsoluto(d.agora) / 60UL;
  minutoDoDia = static_cast<uint16_t>(d.hora * 60 + d.minuto);
}

void balancoChuva(float mm) { chuva24h.somar(horaAbsoluta, mm); }
void balancoChuvaNaHora(uint32_t hora, float mm) { chuva24h.somar(hora, mm); }

void balancoRega(uint8_t setor, uint32_t segundos) {
  balanco.rega(setor, segundos);
  gravarSaldo();
}

void balancoEt0Internet(const Et0Internet& novas) {
  Et0Internet antes = et0Net;
  for (uint8_t i = 0; i < Et0Internet::DIAS; i++) et0Net.guardar(novas.dia[i], novas.mm[i]);
  if (memcmp(&antes, &et0Net, sizeof(et0Net)) != 0) memoria.putBytes("et0net", &et0Net, sizeof(et0Net));
}

// A ET0 do dia: da internet, se escolhida e disponível; senão, pela temperatura do sensor.
static float et0Do(const RegistroDia& dia) {
  if (ajustes.et0Internet) {
    float daInternet = et0Net.obter(dia.dia());
    if (!isnan(daInternet)) return daInternet;
  }
  float ra = radiacaoExtraterrestreMm(ajustes.latitude, diaDoAno(dia.dia()));
  return et0Hargreaves(dia.tempMaxC(), dia.tempMinC(), ra);
}

float balancoFecharDia(const RegistroDia& dia) {
  float et0 = et0Do(dia);
  balanco.fecharDia(dia.chuvaMm(), et0);
  gravarSaldo();
  return et0;
}

void balancoEncher() {
  balanco.encher();
  gravarSaldo();
  registrarEvento("Balanco reiniciado: solo cheio em todos os setores");
}

// Dias em que o controlador ficou desligado: não se sabe quanto evaporou.
void balancoDiasPerdidos() {
  balanco.fecharDia(0, NAN);
  gravarSaldo();
}

float balancoEt0Hoje() { return et0Do(registroHoje()); }
const char* balancoEt0Fonte() {
  if (ajustes.et0Internet && !isnan(et0Net.obter(registroHoje().dia()))) return "internet";
  return isnan(balancoEt0Hoje()) ? nullptr : "sensor";
}
bool balancoConfiavel() { return balanco.confiavel(); }
uint8_t balancoSaldoPct(uint8_t setor) { return balanco.saldoPct(setor); }
float balancoChuva24hMm() { return chuva24h.total(horaAbsoluta); }

bool balancoAdiando() {
  return ajustes.adiarPorChuva && ajustes.chuvaAdiarMm > 0 && chuva24h.total(horaAbsoluta) >= ajustes.chuvaAdiarMm;
}

}  // namespace sabia
