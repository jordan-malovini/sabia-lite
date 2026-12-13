// SABIÁ - o que o programa principal compartilha com o servidor web.
//
// O servidor web roda numa tarefa própria, para que um cliente lento na rede
// nunca atrase a sequência de válvulas e bomba. Por isso, tudo o que está
// aqui só pode ser usado com a trava fechada (classe Trava): o loop principal
// fecha a trava a cada volta e a tarefa web fecha enquanto lê ou altera algo.
#pragma once

#include <ArduinoJson.h>
#include <Preferences.h>

#include "Agenda.h"
#include "ApiJson.h"
#include "Controlador.h"
#include "Registro.h"
#include "Retomada.h"
#include "Solo.h"
#include "interface.h"

namespace sabia {

extern Controlador controlador;
extern Agenda agenda;
extern Retomada retomada;
extern Preferences memoria;
extern Ajustes ajustes;  // a configuração em uso

void travar();
void destravar();
class Trava {
 public:
  Trava() { travar(); }
  ~Trava() { destravar(); }
  Trava(const Trava&) = delete;
  Trava& operator=(const Trava&) = delete;
};

DadosTela lerDados();
bool temRelogio();
bool relogioPerdeuHora();
bool horaDaInternet();     // sem RTC, a hora vem da internet (plano B)  // o RTC parou numa queda de energia (bateria fraca ou faltando)
bool acertarRelogio(uint16_t ano, uint8_t mes, uint8_t dia, uint8_t hora, uint8_t minuto, uint8_t segundo);
void salvarAgenda();
void pedirReinicio();  // reinicia o ESP daqui a instantes, depois de responder

// Configuração (config.cpp). O documento é o mesmo de GET/PUT /api/config,
// sem os programas e sem as senhas.
void configCarregar(JsonDocument& doc);   // padrão de fábrica + o que está gravado
bool configGravar(JsonDocument& doc);     // tira o que não fica no documento e grava
void configAplicar(JsonVariantConst cfg); // passa a valer para o controlador

// Clima (clima_ninho.cpp): no Sabiá Lite vem do Ninho, não de sensores na caixa.
// As funções têm os mesmos nomes da estação do Sabiá para o resto do código não mudar.
void climaNinhoReceber(const Leitura& leitura, float chuvaHojeMm);  // gancho da comunicação com o Ninho
uint32_t climaNinhoPulsosChuva();        // chuva do Ninho convertida em basculadas
bool climaNinhoRecente();                // chegou clima do Ninho nos últimos 15 min
bool climaNinhoTemEstacao();             // chegou clima nas últimas 24 h: há Bem-te-vi (a página mostra o clima)
// Solo dos João-de-Barro, pelo Ninho (solo_ninho.cpp)
const char* soloNinhoReceber(JsonArrayConst lista);  // nullptr = aceitou
bool soloDoSetor(uint8_t setor, float& umidade, uint32_t& idadeS, LimitesSolo& lim);  // false = setor sem sensor ou sem notícia
void soloNinhoEstado(JsonArray saida);
void soloRadioReceber(uint16_t id, float umidade, uint32_t idadeS);  // João-de-Barro ouvido pelo LoRa
// Rádio LoRa (radio.cpp, base comum ComumRadio)
void radioIniciar();             // antes do display: os dois dividem o barramento SPI
void radioTick(uint32_t agoraMs);
void soloPedidosEstado(JsonArray saida, const DadosTela& d);  // quando cada sensor deve medir (para o Ninho)
void sensoresIniciar();
void sensoresVarrerI2c();               // lista no serial quem responde no I2C
bool sensoresTick(uint32_t agoraMs);     // true quando fez uma leitura nova
const Leitura& sensoresLeitura();        // última leitura; NAN no que não há
const char* sensoresNomeClima();         // "Ninho" com dado recente, ou nullptr
bool sensoresTemLuz();                   // sempre false: o Sabiá Lite não mede luz

// Registro e histórico (registro.cpp).
void registroIniciar();
void registroTick(const DadosTela& dados, uint32_t pulsosChuva);
void registroLeitura(const Leitura& leitura);
void registrarRega(uint8_t setor, uint32_t segundos);
void registrarEvento(const char* texto);
const RegistroDia& registroHoje();
float registroChuvaHojeMm();
float registroChuvaMesMm();
bool registroTemArmazenamento();
bool registroNoCartao();
int registroUsoPct();                    // -1 se não deu para medir
bool registroHistorico(const char* periodo, JsonObject saida, const char* const nomes[NUM_SETORES]);
bool registroLerDia(uint32_t dia, String& conteudo, size_t limite);  // arquivo de um dia, para o Drive

// Balanço hídrico e adiamento por chuva (balanco.cpp).
void balancoIniciar();
void balancoAplicarAjustes();
void balancoEncher();  // botão "Solo cheio": saldo de todos os setores na capacidade
void balancoTick(const DadosTela& dados);
void balancoChuva(float mm);                       // chuva de agora
void balancoChuvaNaHora(uint32_t horaAbsoluta, float mm);  // chuva antiga, ao reler o registro
void balancoRega(uint8_t setor, uint32_t segundos);
float balancoFecharDia(const RegistroDia& dia);    // devolve a ET0 do dia (NAN sem dados)
void balancoDiasPerdidos();
float balancoEt0Hoje();                            // estimativa com a máxima e a mínima até agora
bool balancoConfiavel();
uint8_t balancoSaldoPct(uint8_t setor);
float balancoChuva24hMm();
bool balancoAdiando();                             // choveu o bastante para adiar as regas automáticas

// Envio ao Google Drive (drive.cpp). driveTick roda na tarefa web.
void driveTick();
const char* drivePedirEnvio();  // "Enviar agora": nullptr se o pedido foi aceito
uint32_t driveUltimoDiaEnviado();
const char* driveUltimoErro();
bool driveEnvioRecente(uint32_t agoraMs);  // um envio começou há menos de 1 min e não falhou
bool driveFalhou();                        // o último envio não deu certo

// Previsão do tempo pelo Open-Meteo (previsao.cpp). previsaoTick roda na tarefa web.
void previsaoTick();
void previsaoAtualizarJa();                    // depois de mudar os ajustes
float previsaoVentoMs(bool rajada);            // vento de agora pela previsão; NAN sem dado recente
void previsaoVentoHoras(PrevisaoVento& saida, bool rajada);  // próximas horas (0 = agora)
float previsaoChuvaMm(uint8_t horas, uint8_t probMinPct);    // chuva prevista; NAN sem dado recente
bool previsaoAtiva();                          // precisa da previsão (vento ou chuva ligados)
int previsaoIdadeMin();                        // -1 se nunca chegou
const char* previsaoErro();                    // "" se a última consulta deu certo

// Vento do Ninho (clima_ninho.cpp), no lugar do anemômetro do Sabiá.
void anemometroTick(uint32_t agoraMs);
float anemometroMediaMs();                     // vento médio do Ninho; NAN sem dado recente
float anemometroRajadaMs();                    // rajada do Ninho; NAN sem dado recente

// Espera pelo vento na aspersão (main.cpp).
FaseVento ventoFase();
float ventoAgoraMs(bool rajada);               // do anemômetro, se ligado; senão da previsão
const char* ventoFonte();                      // "ninho", "previsao" ou nullptr sem leitura
uint32_t ventoRestanteMin();

// LED RGB da placa (led.cpp).
void ledTick(uint32_t agoraMs, bool regando);

// Servidor web e Wi-Fi (web.cpp).
void webIniciar();
void webReconfigurarRede();              // depois de trocar o Wi-Fi
void webMostrarRede(Print& saida);       // estado da rede, para o serial
void webRestaurarSenhaPadrao();

}  // namespace sabia
