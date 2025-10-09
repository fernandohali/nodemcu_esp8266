#pragma once

#include <Arduino.h> // garante definição de uint8_t

// Mapeamento de pinos unificado (GPIO lógico)
#if defined(ESP8266)
// Relay original
constexpr uint8_t RELAY_PIN = 15; // D8

// LED indicador WiFi
constexpr uint8_t WIFI_LED_PIN = 10; // S3 - LED que indica conexão WiFi

// LCD 16x2 Display
constexpr uint8_t LCD_RS_PIN = 5;  // D1 - Register Select
constexpr uint8_t LCD_EN_PIN = 4;  // D2 - Enable
constexpr uint8_t LCD_D4_PIN = 0;  // D3 - Data 4
constexpr uint8_t LCD_D5_PIN = 2;  // D4 - Data 5
constexpr uint8_t LCD_D6_PIN = 13; // D7 - Data 6
constexpr uint8_t LCD_D7_PIN = 12; // D6 - Data 7
// LCD R/W pin conectado ao GND (apenas escrita)

#elif defined(ESP32)
// Relay original
constexpr uint8_t RELAY_PIN = 2;

// LED indicador WiFi
constexpr uint8_t WIFI_LED_PIN = 14;

// LCD 16x2 Display
constexpr uint8_t LCD_RS_PIN = 5;  // Register Select
constexpr uint8_t LCD_EN_PIN = 4;  // Enable
constexpr uint8_t LCD_D4_PIN = 0;  // Data 4
constexpr uint8_t LCD_D5_PIN = 2;  // Data 5
constexpr uint8_t LCD_D6_PIN = 13; // Data 6
constexpr uint8_t LCD_D7_PIN = 12; // Data 7

#else
#error "Plataforma não suportada"
#endif
