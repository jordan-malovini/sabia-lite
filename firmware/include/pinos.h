// SABIÁ LITE - pinos (ESP32-S3), os mesmos do Sabiá para os relés.
// Ainda não testado na placa.
#pragma once

#include <stdint.h>

constexpr uint8_t RELE_LIGADO = 0;     // a placa de relés liga com LOW
constexpr uint8_t RELE_DESLIGADO = 1;
constexpr uint8_t PINOS_SETORES[8] = {4, 5, 6, 7, 15, 16, 17, 18};
constexpr uint8_t PINO_BOMBA = 47;

// Tela ST7920 (modo serial) e encoder, iguais ao Sabiá. Ainda sem uso no firmware.
constexpr uint8_t PINO_LCD_CS = 10;
constexpr uint8_t PINO_LCD_MOSI = 11;
constexpr uint8_t PINO_LCD_SCK = 12;
constexpr uint8_t PINO_ENCODER_A = 1;
constexpr uint8_t PINO_ENCODER_B = 2;
constexpr uint8_t PINO_ENCODER_BOTAO = 42;

// I2C: RTC DS3231 e, para mais de 8 setores, expansor MCP23017 (0x20).
constexpr uint8_t PINO_SDA = 21;
constexpr uint8_t PINO_SCL = 9;

// LoRa 915 MHz (SPI separado da tela). Ainda sem uso no firmware.
constexpr int8_t PINO_LORA_SCK = 39;
constexpr int8_t PINO_LORA_MISO = 40;
constexpr int8_t PINO_LORA_MOSI = 41;
constexpr int8_t PINO_LORA_CS = 38;
constexpr int8_t PINO_LORA_RESET = 14;
constexpr int8_t PINO_LORA_DIO1 = 13;
constexpr int8_t PINO_LORA_BUSY = 3;
