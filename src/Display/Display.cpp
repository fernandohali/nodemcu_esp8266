#include "Display.h"
#include <time.h>

namespace Disp
{
    static constexpr unsigned long STATUS_FLASH_TIME = 3000;
    static unsigned long statusShownAt = 0;
    static bool showingStatus = false;
    static String lastStatus = "STOPPED";

    // Inicializa o LCD: RS, EN, D4, D5, D6, D7
    static LiquidCrystal lcd(LCD_RS_PIN, LCD_EN_PIN, LCD_D4_PIN, LCD_D5_PIN, LCD_D6_PIN, LCD_D7_PIN);

    void clear()
    {
        lcd.clear();
    }

    void centerText(const String &text, int row)
    {
        lcd.setCursor(0, row);
        lcd.print("                "); // Limpa a linha

        int spaces = (16 - text.length()) / 2;
        if (spaces < 0)
            spaces = 0;

        lcd.setCursor(spaces, row);
        lcd.print(text.substring(0, 16)); // Limita a 16 caracteres
    }

    void showClock()
    {
        time_t now = time(nullptr);
        if (now < 1000)
        {
            centerText("--:--", 0);
            return;
        }

        struct tm info;
        localtime_r(&now, &info);
        int hh = info.tm_hour;
        int mm = info.tm_min;
        int ss = info.tm_sec;

        char timeStr[9];
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", hh, mm, ss);

        lcd.setCursor(0, 0);
        lcd.print("    ");
        lcd.print(timeStr);
        lcd.print("    ");
    }

    void begin()
    {
        Serial.println(F("[DISPLAY] Inicializando LCD 16x2"));
        Serial.printf("RS:%d EN:%d D4:%d D5:%d D6:%d D7:%d\n",
                      LCD_RS_PIN, LCD_EN_PIN, LCD_D4_PIN, LCD_D5_PIN, LCD_D6_PIN, LCD_D7_PIN);

        delay(100); // Aguarda estabilização
        lcd.begin(16, 2);
        delay(50);

        // Liga o backlight (se conectado)
        lcd.clear();
        delay(50);

        // Teste 1: Preenche toda a tela
        Serial.println(F("[DISPLAY] Teste 1: Preenchendo tela"));
        lcd.setCursor(0, 0);
        lcd.print("################");
        lcd.setCursor(0, 1);
        lcd.print("################");
        delay(1000);

        // Teste 2: Texto simples
        Serial.println(F("[DISPLAY] Teste 2: Texto simples"));
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("LCD 16x2 TEST");
        lcd.setCursor(0, 1);
        lcd.print("NodeMCU ESP8266");
        delay(2000);

        // Teste 3: Contagem
        Serial.println(F("[DISPLAY] Teste 3: Contagem"));
        for (int i = 0; i < 10; i++)
        {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Contagem: ");
            lcd.print(i);
            delay(300);
        }

        // Mensagem final
        lcd.clear();
        centerText("NodeMCU ESP8266", 0);
        centerText("LCD 16x2 Ready!", 1);
        delay(2000);

        lcd.clear();
        Serial.println(F("[DISPLAY] Inicializado com sucesso!"));
    }

    void showStatus(const char *status)
    {
        if (strcmp(status, "RUNNING") == 0)
            lastStatus = "RUNNING";
        else if (strcmp(status, "STOPPED") == 0)
            lastStatus = "STOPPED";
        else if (strcmp(status, "MAINTENANCE") == 0)
            lastStatus = "MAINTENANCE";
        else
            lastStatus = status;

        lcd.clear();
        centerText("Status:", 0);
        centerText(lastStatus, 1);

        showingStatus = true;
        statusShownAt = millis();
    }

    void showText(const char *text)
    {
        String str = String(text);

        lcd.clear();

        // Se for formato de tempo (MM:SS ou HH:MM:SS), mostra na primeira linha
        if (str.length() == 5 && str[2] == ':')
        {
            centerText(str, 0);
        }
        else if (str.length() == 8 && str[2] == ':' && str[5] == ':')
        {
            centerText(str, 0);
        }
        else
        {
            // Texto geral - centraliza
            if (str.length() <= 16)
            {
                centerText(str, 0);
            }
            else
            {
                // Divide em duas linhas se for maior que 16 caracteres
                centerText(str.substring(0, 16), 0);
                centerText(str.substring(16, 32), 1);
            }
        }

        showingStatus = false;
    }

    void showTime(const String &timeStr)
    {
        lcd.clear();
        centerText(timeStr, 0);
        showingStatus = false;
    }

    void loop()
    {
        // Atualiza o relógio a cada 1 segundo
        static unsigned long lastUpdate = 0;
        static bool displayInitialized = false;

        if (millis() - lastUpdate >= 1000)
        {
            lastUpdate = millis();

            if (!showingStatus)
            {
                showClock();
                displayInitialized = true;
            }
        }

        // Mostra algo na primeira vez (caso o relógio não esteja configurado)
        if (!displayInitialized && millis() > 5000 && !showingStatus)
        {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("  NodeMCU Ready ");
            lcd.setCursor(0, 1);
            lcd.print(" Waiting sync...");
            displayInitialized = true;
        }

        // Remove status após tempo definido e volta ao relógio
        if (showingStatus && millis() - statusShownAt >= STATUS_FLASH_TIME)
        {
            showingStatus = false;
            lcd.clear();
            showClock();
        }
    }
}
