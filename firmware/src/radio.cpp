// SABIÁ LITE - rádio LoRa (opcional; o código do rádio é o da base comum, comum/firmware/ComumRadio).
//
// Pelo rádio, sem depender do Wi-Fi nem do Ninho:
//   - ouve o Bem-te-vi (clima e vento): o mesmo caminho do clima repassado pelo Ninho;
//   - ouve os João-de-Barro (solo): cada um aparece como "Sensor <id>" na escolha do setor;
//   - recebe as ordens do Ninho (ligar, parar, programa, pausa por chuva, hora certa);
//   - avisa o estado da rega (setor regando, bomba, fila) quando muda e a cada 2 min.
// Os pinos ficam em Ajustes > Rádio LoRa (desligado até a placa ter o rádio).
//
// Tudo roda no loop principal, com a trava fechada.

#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <time.h>

#include "Mensagem.h"
#include "RadioLora.h"
#include "pinos.h"
#include "sistema.h"

namespace sabia {

namespace {
constexpr uint16_t MEU_ID = 1;  // o Ninho manda as ordens do Sabiá Lite para o id 1 (um por rede, por enquanto)
uint16_t numeroMensagem = 0;
uint16_t ordensVistas[8] = {};  // o Ninho repete cada ordem 3 vezes com o mesmo número
uint8_t proximaVista = 0;
float ventoMs = NAN, rajadaMs = NAN;  // da última mensagem de vento do Bem-te-vi

bool ordemNova(uint16_t numero) {
  for (uint16_t n : ordensVistas) if (n == numero && n != 0) return false;
  ordensVistas[proximaVista] = numero;
  proximaVista = (proximaVista + 1) % 8;
  return true;
}

void executarOrdem(const comum::DadosOrdem& o) {
  char texto[TAMANHO_EVENTO];
  switch (o.pedido) {
    case comum::Pedido::Ligar:
      if (o.valor1 >= 1 && o.valor1 <= NUM_SETORES && o.valor2 >= 1 && o.valor2 <= 240) {
        controlador.pedir(o.valor1, static_cast<uint32_t>(o.valor2) * 60UL);
        snprintf(texto, sizeof(texto), "Radio: ligar setor %u por %u min", o.valor1, o.valor2);
        registrarEvento(texto);
      }
      break;
    case comum::Pedido::Parar:
      if (o.valor1 >= 1 && o.valor1 <= NUM_SETORES) controlador.parar(o.valor1);
      break;
    case comum::Pedido::PararTudo:
      controlador.pararTudo();
      agenda.cancelarPendentes();
      registrarEvento("Radio: parar tudo");
      break;
    case comum::Pedido::Programa:
      if (o.valor1 < NUM_PROGRAMAS) agenda.iniciarPrograma(o.valor1);
      break;
    case comum::Pedido::Chuva: {
      const DadosTela d = lerDados();
      if (d.temHora && o.valor1 <= SUSPENSAO_MAX_DIAS) {
        agenda.suspender(o.valor1, d.agora);
        salvarAgenda();
        snprintf(texto, sizeof(texto), "Radio: pausa por chuva de %u dia(s)", o.valor1);
        registrarEvento(texto);
      }
      break;
    }
    case comum::Pedido::Hora: {
      // Só acerta se o relógio daqui estiver sem hora ou mais de 2 min fora
      const time_t agora = time(nullptr);
      const long dif = static_cast<long>(o.hora) - static_cast<long>(agora);
      if (agora > 1700000000 && dif > -120 && dif < 120) break;
      const time_t local = static_cast<time_t>(o.hora) + ajustes.fusoMin * 60;
      struct tm t;
      gmtime_r(&local, &t);
      if (acertarRelogio(static_cast<uint16_t>(t.tm_year + 1900), static_cast<uint8_t>(t.tm_mon + 1), static_cast<uint8_t>(t.tm_mday),
                         static_cast<uint8_t>(t.tm_hour), static_cast<uint8_t>(t.tm_min), static_cast<uint8_t>(t.tm_sec)))
        registrarEvento("Hora acertada pelo Ninho (radio)");
      break;
    }
    default:
      break;
  }
}

void aoReceber(const uint8_t* m, size_t n) {
  comum::Cabecalho c;
  if (n != comum::TAMANHO_MENSAGEM || !comum::lerCabecalho(m, n, c)) return;  // pedaços de ajustes: ainda não
  switch (c.tipo) {
    case comum::TipoMensagem::Clima: {
      const comum::DadosClima k = comum::lerClima(m);
      Leitura l;
      l.tempC = k.temperatura_x10 == comum::SEM_TEMPERATURA ? NAN : k.temperatura_x10 / 10.0f;
      l.umidadePct = k.umidade_x10 == comum::SEM_VALOR ? NAN : k.umidade_x10 / 10.0f;
      l.pressaoHpa = k.pressao_x10 == comum::SEM_VALOR ? NAN : k.pressao_x10 / 10.0f;
      l.ventoMs = ventoMs;
      l.rajadaMs = rajadaMs;
      climaNinhoReceber(l, k.chuva_x10 == comum::SEM_VALOR ? NAN : k.chuva_x10 / 10.0f);
      break;
    }
    case comum::TipoMensagem::Vento: {
      const comum::DadosVento v = comum::lerVento(m);
      ventoMs = v.vento_x10 == comum::SEM_VALOR ? NAN : v.vento_x10 / 10.0f;
      rajadaMs = v.rajada_x10 == comum::SEM_VALOR ? NAN : v.rajada_x10 / 10.0f;
      break;
    }
    case comum::TipoMensagem::Solo: {
      const comum::DadosSolo s = comum::lerSolo(m);
      const bool defeito = s.umidade1_x10 == comum::SEM_VALOR || (s.avisos & 4);  // fio solto: não vale
      soloRadioReceber(c.id, defeito ? NAN : s.umidade1_x10 / 10.0f, c.idade_s, s.estado);
      break;
    }
    case comum::TipoMensagem::Ordem: {
      const comum::DadosOrdem o = comum::lerOrdem(m);
      if (comum::ordemValeParaMim(c, o, MEU_ID) && ordemNova(c.numero)) executarOrdem(o);
      break;
    }
    default:
      break;
  }
}

void avisarRega() {
  comum::DadosRega r{};
  r.setor = controlador.setorAtivo();
  const Estado e = controlador.estado();
  r.bomba = e == Estado::Regando || e == Estado::Trocando;
  const uint32_t resta = controlador.restanteS();
  r.restante_s = resta > 0xFFFF ? 0xFFFF : static_cast<uint16_t>(resta);
  for (size_t i = 0; i < controlador.tamanhoFila(); i++) {
    const uint8_t s = controlador.itemFila(i).setor;
    if (s >= 1 && s <= 16) r.fila |= static_cast<uint16_t>(1u << (s - 1));
  }
  const DadosTela d = lerDados();
  if (!d.temHora) r.avisos |= 1;
  else if (agenda.diasSuspensos(d.agora) > 0) r.avisos |= 2;
  uint8_t m[comum::TAMANHO_MENSAGEM];
  comum::montarRega(m, comum::Cabecalho{comum::TipoMensagem::Rega, MEU_ID, ++numeroMensagem, 0}, r);
  comum::loraEnviar(m, sizeof(m));
}
}  // namespace

void radioIniciar() {
  // Pinos de include/pinos.h (docs/hardware.md): o rádio divide o barramento do display
  // (SCK 12, MOSI 11) com CS próprio. Desligado até a placa ter o rádio (Ajustes > Rádio LoRa).
  comum::PinosLora p;
  p.ligado = false;
  p.sck = PINO_LORA_SCK;
  p.mosi = PINO_LORA_MOSI;
  p.miso = PINO_LORA_MISO;
  p.cs = PINO_LORA_CS;
  p.dio1 = PINO_LORA_DIO1;
  p.busy = PINO_LORA_BUSY;
  p.reset = PINO_LORA_RESET;
  comum::loraIniciar(p);
}

void radioTick(uint32_t agoraMs) {
  comum::loraAtender(aoReceber);
  if (!comum::loraLigado()) return;
  static uint8_t setorAntes = 0xFF;
  static size_t filaAntes = 0;
  static uint32_t ultimo = 0;
  const uint8_t setor = controlador.setorAtivo();
  const size_t fila = controlador.tamanhoFila();
  if (setor != setorAntes || fila != filaAntes || agoraMs - ultimo > 2UL * 60UL * 1000UL) {
    setorAntes = setor;
    filaAntes = fila;
    ultimo = agoraMs;
    avisarRega();
  }
}

}  // namespace sabia
