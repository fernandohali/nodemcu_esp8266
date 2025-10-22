#include "Display.h"
#include <time.h>

namespace Disp
{
    // NOVO: Define por quanto tempo o conteúdo externo (JSON/showTwoLines) permanece na tela
    // Tempo que um conteúdo externo bloqueia APENAS a linha 0 (relógio)
    // Valores menores tornam o relógio mais responsivo após mostrar texto externo
    static constexpr unsigned long EXTERNAL_DISPLAY_TIME = 500; // 0.5 segundo
    static constexpr unsigned long STATUS_FLASH_TIME = 3000;

    static unsigned long statusShownAt = 0;
    static bool showingStatus = false;
    static String lastStatus = "STOPPED";

    // Marca quando algum conteúdo externo foi escrito pela última vez por linha
    // Assim permitimos atualizar a linha 0 (relógio) mesmo que a linha 1 esteja exibindo conteúdo externo
    static unsigned long lastExternalUpdateLine0 = 0;
    static unsigned long lastExternalUpdateLine1 = 0;

    // Cache das linhas para evitar flicker e writes desnecessários
    static String cachedLine0 = "";
    static String cachedLine1 = "";

    // Helper: escreve uma linha com atualização parcial por diferença (declaração)
    static void writeLinePartial(uint8_t row, const String &text);

    // Inicializa o LCD: RS, EN, D4, D5, D6, D7
    // A instância de LiquidCrystal DEVE ser definida aqui.
    static LiquidCrystal lcd(LCD_RS_PIN, LCD_EN_PIN, LCD_D4_PIN, LCD_D5_PIN, LCD_D6_PIN, LCD_D7_PIN);

    // Implementação do helper após a declaração de 'lcd'
    static void writeLinePartial(uint8_t row, const String &text)
    {
        String target = text.substring(0, 16);
        String &cached = (row == 0) ? cachedLine0 : cachedLine1;

        // CORREÇÃO: Garante que a linha seja limpa corretamente se o texto for menor
        String newL = target;
        while ((int)newL.length() < 16)
            newL += ' ';

        if (cached == target)
            return;

        String oldL = cached;
        while ((int)oldL.length() < 16)
            oldL += ' ';

        int firstDiff = -1;
        for (int i = 0; i < 16; i++)
        {
            if (oldL[i] != newL[i])
            {
                firstDiff = i;
                break;
            }
        }

        if (firstDiff < 0)
            firstDiff = 0; // Se nada mudou, começa do 0 (não deve ocorrer devido à checagem)

        if (firstDiff < 16)
        {
            lcd.setCursor(firstDiff, row);
            lcd.print(newL.substring(firstDiff)); // Imprime a partir do primeiro caractere diferente
        }
        cached = target;
    }

    void clear()
    {
        lcd.clear();
        cachedLine0 = "";
        cachedLine1 = "";
        lastExternalUpdateLine0 = 0; // Reseta bloqueios por linha
        lastExternalUpdateLine1 = 0;
    }

    void centerText(const String &text, int row)
    {
        String out = text.substring(0, 16);

        int spaces = (16 - out.length()) / 2;
        if (spaces < 0)
            spaces = 0;

        String centeredOut = "";
        for (int i = 0; i < spaces; i++)
            centeredOut += ' ';
        centeredOut += out;

        writeLinePartial(row, centeredOut); // Usa a função otimizada
    }

    void showClock()
    {
        time_t now = time(nullptr);

        if (now < 1000)
        {
            writeLinePartial(0, "    --:--    "); // Usa a função otimizada
            return;
        }

        struct tm info;
        localtime_r(&now, &info);
        int hh = info.tm_hour;
        int mm = info.tm_min;
        int ss = info.tm_sec;

        char timeStr[9];
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", hh, mm, ss); // Inclui segundos

        String out = String("    ") + timeStr + String("    ");
        out = out.substring(0, 16);

        writeLinePartial(0, out); // Usa a função otimizada
    }

    void begin()
    {
        Serial.println(F("[DISPLAY] Inicializando LCD 16x2"));
        Serial.printf("RS:%d EN:%d D4:%d D5:%d D6:%d D7:%d\n",
                      LCD_RS_PIN, LCD_EN_PIN, LCD_D4_PIN, LCD_D5_PIN, LCD_D6_PIN, LCD_D7_PIN);

        delay(100);
        lcd.begin(16, 2);
        delay(50);

        lcd.clear();
        delay(50);

        // Autotestes encurtados
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("LCD Pronto");
        lcd.setCursor(0, 1);
        lcd.print("Inicializando...");
        delay(500);
        lcd.clear();
        Serial.println(F("[DISPLAY] Inicializado com sucesso! (boot rápido)"));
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

        // Centraliza o texto do status
        int spaces = (16 - lastStatus.length()) / 2;
        if (spaces < 0)
            spaces = 0;
        String out = "";
        for (int i = 0; i < spaces; i++)
            out += ' ';
        out += lastStatus;
        out = out.substring(0, 16);

        writeLinePartial(1, out); // Atualiza apenas a linha 1

        showingStatus = false;
        statusShownAt = millis();
        // Não atualiza lastExternalUpdate aqui, pois o status é um componente persistente.
    }

    void showText(const char *text)
    {
        String str = String(text);

        clear(); // Limpa TUDO para garantir que o texto seja exibido corretamente

        // Lógica de exibição e centralização...
        if (str.length() <= 16)
        {
            centerText(str, 0);
            centerText(lastStatus, 1); // Mantém o status na linha 1, abaixo do texto curto
        }
        else
        {
            // Divide em duas linhas
            centerText(str.substring(0, 16), 0);
            centerText(str.substring(16, 32), 1);
        }

        showingStatus = false;
        // MARCA: Conteúdo externo exibido. Bloqueia a linha(s) afetada(s).
        // Se o texto coube em uma linha, consideramos que ambas foram tocadas (linha1 mostra status)
        lastExternalUpdateLine0 = millis();
        lastExternalUpdateLine1 = millis();
    }

    void showTime(const String &timeStr)
    {
        // Escreve apenas a linha 0 (ex: formato MM:SS ou HH:MM:SS de um timer)
        writeLinePartial(0, timeStr);
        // Garante que a linha 1 continue exibindo o status atual (se não for o caso, limpe-a)

        showingStatus = false;
        // MARCA: Conteúdo externo exibido na linha 0. Bloqueia somente a linha 0.
        lastExternalUpdateLine0 = millis();
    }

    void showTwoLines(const String &line0, const String &line1)
    {
        // Esta é a função que você usa para os dados do JSON
        writeLinePartial(0, line0);
        writeLinePartial(1, line1);

        showingStatus = false;
        // MARCA: Conteúdo externo (JSON) exibido. Bloqueia ambas as linhas por curto período.
        lastExternalUpdateLine0 = millis();
        lastExternalUpdateLine1 = millis();
    }

    void loop()
    {
        static unsigned long lastUpdate = 0;
        static bool displayInitialized = false;

        // Atualização mais rápida (100ms) — atualiza somente as linhas que não
        // estão bloqueadas por conteúdo externo recente.
        if (millis() - lastUpdate >= 100)
        {
            lastUpdate = millis();

            // Atualiza relógio na linha 0, a menos que conteúdo externo recente tenha escrito nessa linha
            if (millis() - lastExternalUpdateLine0 >= EXTERNAL_DISPLAY_TIME)
            {
                showClock();
            }
            displayInitialized = true;

            // Mantém status sempre na linha 1 (sem flicker)
            if (lastStatus.length() > 0)
            {
                int spaces = (16 - lastStatus.length()) / 2;
                if (spaces < 0)
                    spaces = 0;
                String out = "";
                for (int i = 0; i < spaces; i++)
                    out += ' ';
                out += lastStatus;
                out = out.substring(0, 16);

                // Atualiza a linha 1 somente se não houver bloqueio específico (opcional)
                if (millis() - lastExternalUpdateLine1 >= EXTERNAL_DISPLAY_TIME)
                {
                    writeLinePartial(1, out); // Atualiza com a otimização
                }
            }
        }

        // Mostra a tela de espera se o relógio não estiver configurado
        if (!displayInitialized && millis() > 5000 && !showingStatus)
        {
            // Usando writeLinePartial para inicializar as linhas sem clear
            writeLinePartial(0, "  NodeMCU Ready ");
            writeLinePartial(1, " Waiting sync...");
            displayInitialized = true;
        }
    }
}