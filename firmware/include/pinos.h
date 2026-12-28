// Mapa de pinos do SABIÁ (ESP32-S3). Ver docs/mapa-de-pinos.md.
#pragma once

#include <stdint.h>

// Relés: a placa costuma ser ativa em nível baixo (LOW liga).
// Se a sua for ativa em nível alto, troque os dois valores.
constexpr uint8_t RELE_LIGADO = 0;     // LOW
constexpr uint8_t RELE_DESLIGADO = 1;  // HIGH

constexpr uint8_t PINOS_SETORES[8] = {4, 5, 6, 7, 15, 16, 17, 18};
constexpr uint8_t PINO_BOMBA = 47;

// Display ST7920 (modo serial)
constexpr uint8_t PINO_LCD_CS = 10;
constexpr uint8_t PINO_LCD_MOSI = 11;
constexpr uint8_t PINO_LCD_SCK = 12;

// LED RGB endereçável da própria placa ESP32-S3
constexpr uint8_t PINO_LED_RGB = 48;

// I2C: RTC (e, para mais de 8 setores, o expansor MCP23017). Sem sensores de clima no Sabiá Lite.
constexpr uint8_t PINO_SDA = 21;  // o GPIO 8 da placa Rev A não lê (teste de pinos, 28/11)
constexpr uint8_t PINO_SCL = 9;

// Entradas
// Sem pluviômetro (14) e sem anemômetro (13): o clima vem do Ninho. Pinos livres para o LoRa.
constexpr uint8_t PINO_ENCODER_A = 1;
constexpr uint8_t PINO_ENCODER_B = 2;
constexpr uint8_t PINO_ENCODER_BOTAO = 42;

// Cartão SD (SPI separado)
constexpr uint8_t PINO_SD_CS = 38;
constexpr uint8_t PINO_SD_SCK = 39;
constexpr uint8_t PINO_SD_MISO = 40;
constexpr uint8_t PINO_SD_MOSI = 41;

#define SABIA_VERSAO "0.4-dev"

// Rádio LoRa SX1262 (OPCIONAL, docs/hardware.md). Padrão do firmware; dá para trocar em Ajustes > Rádio LoRa.
// Divide o barramento do display (SCK 12, MOSI 11), com CS próprio. O 43 serve de CS porque o serial
// vai pelo USB nativo (platformio.ini). O 13 e o 14 eram da estação, que no Lite não existe.
// O 44 não serve para o DIO1: na placa ele está preso ao chip da porta USB "UART". O 3 é pino de boot,
// mas de fábrica o ESP ignora o nível dele, e o DIO1 é uma saída do rádio.
constexpr int8_t PINO_LORA_SCK = 12;
constexpr int8_t PINO_LORA_MOSI = 11;
constexpr int8_t PINO_LORA_MISO = 13;
constexpr int8_t PINO_LORA_CS = 43;
constexpr int8_t PINO_LORA_DIO1 = 3;
constexpr int8_t PINO_LORA_BUSY = 14;
constexpr int8_t PINO_LORA_RESET = -1;  // sem pino livre: fica solto (funciona sem ele)
