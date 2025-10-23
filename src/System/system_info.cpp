#include "system_info.h"
#include "../Wifi/wifi.h"
#include "../Config/config.h"
#include "../pins.h"
#include <WiFi.h>

namespace SystemInfo
{

    uint32_t getFreeHeap()
    {
#if defined(ESP8266) || defined(ESP32)
        return ESP.getFreeHeap();
#else
        return 0;
#endif
    }

    void printNetworkInfo()
    {
        Serial.println(F("--- WIFI ---"));
        Serial.print(F("IP: "));
        Serial.println(Net::ip());
        Serial.print(F("RSSI: "));
        Serial.print(Net::rssi());
        Serial.println(F(" dBm"));
        Serial.print(F("MAC: "));
        Serial.println(WiFi.macAddress());
        Serial.print(F("Gateway: "));
        Serial.println(WiFi.gatewayIP());
        Serial.print(F("Subnet: "));
        Serial.println(WiFi.subnetMask());
        Serial.print(F("DNS1: "));
        Serial.println(WiFi.dnsIP(0));
        Serial.print(F("DNS2: "));
        Serial.println(WiFi.dnsIP(1));
    }

    void printHardwareInfo()
    {
        Serial.println(F("--- HARDWARE ---"));
        Serial.print(F("Chip ID: "));
#if defined(ESP8266)
        Serial.println(ESP.getChipId(), HEX);
#elif defined(ESP32)
        // No ESP32, usamos o MAC EFUSE como identificador único
        uint64_t mac = ESP.getEfuseMac();
        uint32_t chipId = (uint32_t)(mac & 0xFFFFFFFF);
        Serial.printf("%08X\n", chipId);
#else
        Serial.println(F("N/A"));
#endif
        Serial.print(F("Free Heap: "));
        Serial.print(getFreeHeap());
        Serial.println(F(" bytes"));
        Serial.print(F("Flash Size: "));
        Serial.print(ESP.getFlashChipSize());
        Serial.println(F(" bytes"));
        Serial.print(F("CPU Freq: "));
        Serial.print(ESP.getCpuFreqMHz());
        Serial.println(F(" MHz"));
    }

    void printProjectInfo()
    {
        Serial.println(F("--- PROJETO ---"));
        Serial.print(F("Car ID: "));
        Serial.println(CAR_ID_STR);
        Serial.print(F("WS Host: "));
        Serial.println(WS_HOST_STR);
        Serial.print(F("WS Port: "));
        Serial.println(WS_PORT);
        Serial.print(F("Connect Once: "));
        Serial.println(WS_CONNECT_ONCE ? F("SIM") : F("NÃO"));
    }

    void printPeripheralsInfo()
    {
        Serial.println(F("--- PERIFÉRICOS ---"));
        Serial.print(F("Relay Pin: "));
        Serial.println(RELAY_PIN);

        Serial.println(F("--- LCD 16x2 DISPLAY ---"));
        Serial.print(F("RS Pin (D1): "));
        Serial.println(LCD_RS_PIN);
        Serial.print(F("EN Pin (D2): "));
        Serial.println(LCD_EN_PIN);
        Serial.print(F("D4 Pin (D3): "));
        Serial.println(LCD_D4_PIN);
        Serial.print(F("D5 Pin (D4): "));
        Serial.println(LCD_D5_PIN);
        Serial.print(F("D6 Pin (D7): "));
        Serial.println(LCD_D6_PIN);
        Serial.print(F("D7 Pin (D6): "));
        Serial.println(LCD_D7_PIN);
    }

    void printMemoryInfo()
    {
        Serial.print(F("Free Heap: "));
        Serial.print(getFreeHeap());
        Serial.println(F(" bytes"));
    }

    void showSystemInfo()
    {
        Serial.println(F("\n======= INFORMAÇÕES DO SISTEMA ======="));

        printNetworkInfo();
        printHardwareInfo();
        printProjectInfo();
        printPeripheralsInfo();

        Serial.println(F("======================================\n"));
    }

} // namespace SystemInfo