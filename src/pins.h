#pragma once

#include <Arduino.h> // garante definição de uint8_t

// Mapeamento de pinos unificado (GPIO lógico)
#if defined(ESP8266)
// Relay original
constexpr uint8_t RELAY_PIN = 15; // D8

// LED indicador WiFi (D5 = GPIO14 no NodeMCU)
constexpr uint8_t WIFI_LED_PIN = 14; // D5 - LED que indica conexão WiFi

// LCD 16x2 Display (pinos atualizados)
// Mapeamento pedido:
// PINO LCD 4 = D1 (RS)
// PINO LCD 6 = D2 (EN)
// PINO LCD 11 = D3 (D4)
// PINO LCD 12 = D4 (D5)
// PINO LCD 13 = D6 (D6)
// PINO LCD 14 = D7 (D7)
constexpr uint8_t LCD_RS_PIN = 5;  // D1 - Register Select
constexpr uint8_t LCD_EN_PIN = 4;  // D2 - Enable
constexpr uint8_t LCD_D4_PIN = 0;  // D3 - Data 4
constexpr uint8_t LCD_D5_PIN = 2;  // D4 - Data 5
constexpr uint8_t LCD_D6_PIN = 12; // D6 - Data 6 (ajustado)
constexpr uint8_t LCD_D7_PIN = 13; // D7 - Data 7 (ajustado)
// LCD R/W pin conectado ao GND (apenas escrita)

// Definição dos pinos usados pelo 74HC595 (shift register)
// HC595: DATA -> SER (D2/GPIO4), LATCH -> RCLK (D3/GPIO0), CLOCK -> SRCLK (D4/GPIO2)
constexpr uint8_t HC595_DATA_PIN = 4;  // D2 (GPIO4)
constexpr uint8_t HC595_LATCH_PIN = 0; // D3 (GPIO0)
constexpr uint8_t HC595_CLOCK_PIN = 2; // D4 (GPIO2)

#elif defined(ESP32)
// Mapeamento recomendado para o adaptador ESP32-WROOM-32U
// Observações:
// - Evitamos pinos de strap/boot (IO0, IO2, IO5, IO12) e pinos input-only (IO34/IO35).
// - Mantemos o 74HC595 no conjunto VSPI para facilidade (MOSI/SS/SCK)

// Relay: escolha um GPIO seguro e não-strap
constexpr uint8_t RELAY_PIN = 16; // IO16 - saída para controle do relé

// LED indicador WiFi (pino frequentemente livre para leds)
constexpr uint8_t WIFI_LED_PIN = 4; // IO4

// LCD 16x2 Display (4-bit mode) - use GPIOs não-strap
constexpr uint8_t LCD_RS_PIN = 21; // IO21 (SDA on many boards)
constexpr uint8_t LCD_EN_PIN = 17; // IO17
constexpr uint8_t LCD_D4_PIN = 32; // IO32
constexpr uint8_t LCD_D5_PIN = 33; // IO33
constexpr uint8_t LCD_D6_PIN = 27; // IO27
constexpr uint8_t LCD_D7_PIN = 26; // IO26

// Definição dos pinos usados pelo 74HC595 (shift register)
// HC595: DATA -> SER (MOSI), LATCH -> RCLK (SS), CLOCK -> SRCLK (SCK)
constexpr uint8_t HC595_DATA_PIN = 23;  // IO23 (VSPI MOSI)
constexpr uint8_t HC595_LATCH_PIN = 22; // IO22 (VSPI SS)
constexpr uint8_t HC595_CLOCK_PIN = 18; // IO18 (VSPI SCK)

#else
#error "Plataforma não suportada"
#endif

// Para ESP8266, definimos os pinos do HC595 abaixo do bloco ESP8266 no topo do arquivo.
