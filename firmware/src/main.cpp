// SABIÁ LITE - controlador de irrigação só com relés (e, depois, tela).
//
// Hoje: base comum (rede, página, ajustes) + o controlador de setores e bomba
// do Sabiá (lib/Irrigacao, um setor por vez, bomba sincronizada), comandado
// pela página. A cada 30 s manda o estado da rega por ESP-NOW para o Ninho.
// Próximos passos: agenda A/B/C (já está em lib/Irrigacao), tela e encoder,
// receber clima e solo do Ninho, mais setores pelo MCP23017.
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

#include "Base.h"
#include "Controlador.h"
#include "Mensagem.h"
#include "pinos.h"

class Reles : public sabia::Saidas {
 public:
  void valvula(uint8_t setor, bool aberta) override {
    if (setor >= 1 && setor <= 8) digitalWrite(PINOS_SETORES[setor - 1], aberta ? RELE_LIGADO : RELE_DESLIGADO);
  }
  void bomba(bool ligada) override { digitalWrite(PINO_BOMBA, ligada ? RELE_LIGADO : RELE_DESLIGADO); }
};

static Reles reles;
static sabia::Controlador controlador(reles);
static bool bombaLigada() { return digitalRead(PINO_BOMBA) == RELE_LIGADO; }

static bool naFila(uint8_t setor) {
  for (size_t i = 0; i < controlador.tamanhoFila(); i++)
    if (controlador.itemFila(i).setor == setor) return true;
  return false;
}

static void preencherEstado(JsonObject e) {
  JsonObject r = e["rega"].to<JsonObject>();
  r["bomba"] = bombaLigada();
  r["estado"] = sabia::nomeEstado(controlador.estado());
  JsonArray setores = r["setores"].to<JsonArray>();
  JsonArray fila = r["fila"].to<JsonArray>();
  for (uint8_t n = 1; n <= sabia::NUM_SETORES; n++) {
    JsonObject s = setores.add<JsonObject>();
    s["n"] = n;
    char nome[12];
    snprintf(nome, sizeof(nome), "Setor %u", n);
    s["nome"] = nome;
    const bool ligado = controlador.setorAtivo() == n;
    s["ligado"] = ligado;
    s["restante_s"] = ligado ? controlador.restanteS() : 0;
    if (naFila(n)) fila.add(n);
  }
}

// POST /api/rega {setor, minutos} ou {parar: true}
static void tratarRega() {
  if (!comum::autorizado()) return;
  JsonDocument doc;
  if (!comum::lerCorpo(doc)) return;
  if (doc["parar"] | false) {
    controlador.pararTudo();
    return comum::responderOk();
  }
  const uint8_t setor = doc["setor"] | 0;
  const uint32_t minutos = doc["minutos"] | 0;
  switch (controlador.pedir(setor, minutos * 60u)) {
    case sabia::Resultado::Aceito: return comum::responderOk();
    case sabia::Resultado::SetorInvalido: return comum::erro(400, "setor invalido");
    case sabia::Resultado::DuracaoInvalida: return comum::erro(400, "tempo invalido");
    case sabia::Resultado::JaNaFila: return comum::erro(400, "o setor ja esta regando ou na fila");
    case sabia::Resultado::FilaCheia: return comum::erro(400, "fila cheia");
    case sabia::Resultado::SetorDesativado: return comum::erro(400, "setor desativado");
  }
}

static void rotas(WebServer& s) { s.on("/api/rega", HTTP_POST, tratarRega); }

// Estado da rega para o Ninho (ESP-NOW, para todos que estiverem ouvindo).
static const uint8_t TODOS[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static bool radioPronto = false;
static uint16_t numeroMensagem = 0;

static void iniciarRadio() {
  if (esp_now_init() != ESP_OK) return;
  esp_now_peer_info_t p = {};
  memcpy(p.peer_addr, TODOS, 6);
  p.channel = 0;  // o canal atual do Wi-Fi
  p.ifidx = WIFI_IF_AP;
  radioPronto = esp_now_add_peer(&p) == ESP_OK;
}

static void avisarNinho() {
  if (!radioPronto) return;
  comum::DadosRega d{};
  d.setor = controlador.setorAtivo();
  d.bomba = bombaLigada();
  d.restante_s = static_cast<uint16_t>(min<uint32_t>(controlador.restanteS(), 0xFFFF));
  for (uint8_t n = 1; n <= sabia::NUM_SETORES; n++) if (naFila(n)) d.fila |= 1u << (n - 1);
  uint8_t m[comum::TAMANHO_MENSAGEM];
  comum::montarRega(m, comum::Cabecalho{comum::TipoMensagem::Rega, 1, ++numeroMensagem, 0}, d);
  esp_now_send(TODOS, m, sizeof(m));
}

void setup() {
  // Na dúvida, desligado: relés desligados antes de virarem saída (igual ao Sabiá)
  for (uint8_t p : PINOS_SETORES) { digitalWrite(p, RELE_DESLIGADO); pinMode(p, OUTPUT); }
  digitalWrite(PINO_BOMBA, RELE_DESLIGADO);
  pinMode(PINO_BOMBA, OUTPUT);
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[sabia-lite] iniciando");
  controlador.iniciar();
  comum::Ganchos g;
  g.versao = "0.1";
  g.estado = preencherEstado;
  g.rotas = rotas;
  comum::iniciar(g);
  iniciarRadio();
}

void loop() {
  comum::atender();
  controlador.tick(millis());
  static uint32_t ultimoAviso = 0;
  if (millis() - ultimoAviso > 30000u) {
    ultimoAviso = millis();
    avisarNinho();
  }
  delay(2);
}
