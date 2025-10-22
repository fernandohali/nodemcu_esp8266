#include "operation_manager.h"
#include "../Display/Display.h"
#include "../Reley/reley.h"
#include "../Config/config.h"

// Estado global da operação
OperationState g_operationState;
static unsigned long g_lastSessionFetchRttMs = 0;

namespace Operation
{

    void initialize()
    {
        g_operationState = OperationState();
        g_operationState.lastCountUpdate = millis();
    }

    OperationState &getState()
    {
        return g_operationState;
    }

    const char *getStatusString()
    {
        return statusToString(g_operationState.status);
    }

    void setLastSessionFetchRttMs(unsigned long rttMs)
    {
        g_lastSessionFetchRttMs = rttMs;
    }

    void updateTimeCounter()
    {
        unsigned long now = millis();

        // Atualiza a cada 1 segundo
        if (now - g_operationState.lastCountUpdate >= 1000)
        {
            g_operationState.lastCountUpdate = now;

            // Só conta se estiver em modo ativo ou liberado com tempo
            if (g_operationState.status == OP_ACTIVE ||
                g_operationState.status == OP_LIBERATED_TIME)
            {

                if (g_operationState.isCountingDown)
                {
                    // Contagem regressiva
                    if (g_operationState.remainingSeconds > 0)
                    {
                        g_operationState.remainingSeconds--;

                        // Log apenas a cada minuto ou nos últimos 10 segundos
                        if ((g_operationState.remainingSeconds % 60 == 0) ||
                            (g_operationState.remainingSeconds <= 10 && g_operationState.remainingSeconds > 0))
                        {
                            int mins = g_operationState.remainingSeconds / 60;
                            int secs = g_operationState.remainingSeconds % 60;
                            Serial.printf("⏳ Restam: %02d:%02d\n", mins, secs);
                        }
                    }
                    else
                    {
                        // Chegou em 0:00, muda para contagem progressiva
                        g_operationState.isCountingDown = false;
                        g_operationState.extraSeconds = 0;
                        Serial.println(F("\n⏰ TEMPO ESGOTADO!"));
                        Serial.println(F("🔄 Iniciando contagem progressiva..."));
                        Serial.println(F("⚠️  Sistema em tempo extra!\n"));
                    }
                }
                else
                {
                    // Contagem progressiva (tempo extra)
                    g_operationState.extraSeconds++;

                    // Log de tempo extra a cada minuto
                    if (g_operationState.extraSeconds % 60 == 0)
                    {
                        int mins = g_operationState.extraSeconds / 60;
                        int secs = g_operationState.extraSeconds % 60;
                        Serial.printf("⚠️  Tempo extra: +%02d:%02d\n", mins, secs);
                    }
                }

                updateDisplay();
            }
        }
    }

    void updateDisplay()
    {
        // DEBUG: Log completo do estado atual
        static unsigned long lastDebugLog = 0;
        if (millis() - lastDebugLog > 5000) // A cada 5 segundos
        {
            lastDebugLog = millis();
            Serial.println(F("\n╔════════════════════════════════════════╗"));
            Serial.println(F("║       DEBUG - ESTADO DO DISPLAY        ║"));
            Serial.println(F("╠════════════════════════════════════════╣"));
            Serial.printf("║ Status         : %s\n", statusToString(g_operationState.status));
            Serial.printf("║ Contando Down  : %s\n", g_operationState.isCountingDown ? "SIM" : "NAO");
            Serial.printf("║ Segundos Rest. : %d s (%02d:%02d)\n",
                          g_operationState.remainingSeconds,
                          g_operationState.remainingSeconds / 60,
                          g_operationState.remainingSeconds % 60);
            Serial.printf("║ Segundos Extra : %d s (%02d:%02d)\n",
                          g_operationState.extraSeconds,
                          g_operationState.extraSeconds / 60,
                          g_operationState.extraSeconds % 60);
            Serial.println(F("╚════════════════════════════════════════╝\n"));
        }

        // Log apenas mudanças significativas (a cada minuto)
        static unsigned long lastMinuteLog = 0;
        static int lastLoggedMinute = -1;
        int currentMinute = g_operationState.isCountingDown ? g_operationState.remainingSeconds / 60 : g_operationState.extraSeconds / 60;

        if (currentMinute != lastLoggedMinute && millis() - lastMinuteLog > 30000)
        {
            lastMinuteLog = millis();
            lastLoggedMinute = currentMinute;
            int secs = g_operationState.isCountingDown ? g_operationState.remainingSeconds % 60 : g_operationState.extraSeconds % 60;
            Serial.printf("⏱️  %s: %02d:%02d\n",
                          g_operationState.isCountingDown ? "Restam" : "Extra",
                          currentMinute, secs);
        }

        if (g_operationState.status == OP_STOPPED)
        {
            // Limpa info e deixa relógio assumir depois
            Disp::showTwoLines("--:--", "Parado");
            return;
        }

        if (g_operationState.status == OP_LIBERATED_FREE)
        {
            Disp::showTwoLines("LIBERADO", "SEM TEMPO");
            return;
        }

        if (g_operationState.status == OP_PAUSED)
        {
            // Para pausado, pisca o tempo atual
            static bool blinkState = false;
            static unsigned long lastBlink = 0;

            if (millis() - lastBlink >= 500)
            { // Pisca a cada 500ms
                lastBlink = millis();
                blinkState = !blinkState;

                if (blinkState)
                {
                    int displayMinutes, displaySeconds;
                    if (g_operationState.isCountingDown)
                    {
                        displayMinutes = g_operationState.remainingSeconds / 60;
                        displaySeconds = g_operationState.remainingSeconds % 60;
                    }
                    else
                    {
                        displayMinutes = g_operationState.extraSeconds / 60;
                        displaySeconds = g_operationState.extraSeconds % 60;
                    }

                    // Formato MM:SS para display pausado - dois primeiros dígitos são minutos, últimos são segundos
                    char timeStr[8];
                    snprintf(timeStr, sizeof(timeStr), "%02d:%02d", displayMinutes, displaySeconds);
                    // Linha 1 mostra status pausado
                    Disp::showTwoLines(timeStr, "PAUSADO");
                }
                else
                {
                    Disp::showTwoLines("                ", "                ");
                }
            }
            return;
        }

        // Para os outros estados (ACTIVE, LIBERATED_TIME), mostra o tempo
        // Se não há tempo definido ainda (aguardando servidor), mostra "----"
        if (g_operationState.isCountingDown && g_operationState.remainingSeconds == 0 &&
            g_operationState.extraSeconds == 0)
        {
            Disp::showText("----");
            return;
        }

        // Cálculo de restante/decorrido
        int remMin, remSec;
        int decMin, decSec;
        int totalSec = g_operationState.initialSeconds > 0
                           ? g_operationState.initialSeconds
                           : g_operationState.initialMinutes * 60;
        int totalMin = totalSec / 60;
        int totalMinSec = totalSec % 60;

        if (g_operationState.isCountingDown)
        {
            remMin = g_operationState.remainingSeconds / 60;
            remSec = g_operationState.remainingSeconds % 60;
            // decorrido = total - restante (não negativo)
            int elapsed = totalSec > 0 ? max(0, totalSec - g_operationState.remainingSeconds) : 0;
            decMin = elapsed / 60;
            decSec = elapsed % 60;
        }
        else
        {
            // Tempo extra:
            remMin = 0;
            remSec = 0;
            decMin = totalSec / 60;
            decSec = totalSec % 60;
        }

        char line0[17];
        if (g_operationState.isCountingDown)
        {
            snprintf(line0, sizeof(line0), "%02d:%02d", remMin, remSec); // Restante
        }
        else
        {
            // Extra
            int extraMin = g_operationState.extraSeconds / 60;
            int extraSec = g_operationState.extraSeconds % 60;
            snprintf(line0, sizeof(line0), "+%02d:%02d", extraMin, extraSec);
        }

        // Linha 1: decorrido/total (E.g., 03:12/10:00)
        char line1[17];
        snprintf(line1, sizeof(line1), "%02d:%02d/%02d:%02d", decMin, decSec, totalMin, totalMinSec);
        Disp::showTwoLines(line0, line1);
    }

    void start(int minutes)
    {
        startFromSeconds(minutes * 60);
    }

    void startFromSeconds(int totalSeconds)
    {
        if (totalSeconds <= 0)
        {
            Serial.println(F("⚠️  Tempo invalido recebido - mantendo operacao parada"));
            g_operationState.initialMinutes = 0;
            g_operationState.initialSeconds = 0;
            g_operationState.remainingSeconds = 0;
            g_operationState.extraSeconds = 0;
            g_operationState.isCountingDown = true;
            updateDisplay();
            return;
        }

        // Garante status ativo quando iniciamos por sessão
        g_operationState.status = OP_ACTIVE;
        g_operationState.initialSeconds = totalSeconds;
        g_operationState.initialMinutes = totalSeconds / 60;
        g_operationState.remainingSeconds = totalSeconds;
        g_operationState.extraSeconds = 0;
        g_operationState.isCountingDown = true;
        g_operationState.lastCountUpdate = millis();

        // Liga relay
        if (!g_operationState.relayState)
        {
            Relay::start();
            g_operationState.relayState = true;
        }

        int displayMinutes = totalSeconds / 60;
        int displaySeconds = totalSeconds % 60;

        Serial.println(F("\n🚀 === OPERACAO INICIADA ==="));
        Serial.printf("⏰ Duracao: %d min %02d seg (%d seg)\n", displayMinutes, displaySeconds, totalSeconds);
        Serial.printf("📊 Status: %s\n", getStatusString());
        Serial.printf("🔄 Modo: %s\n", g_operationState.isCountingDown ? "Regressiva" : "Progressiva");
        Serial.println(F("=============================\n"));

        updateDisplay();
    }

    void stop()
    {
        g_operationState.status = OP_STOPPED;
        g_operationState.remainingSeconds = 0;
        g_operationState.extraSeconds = 0;
        g_operationState.lastCountUpdate = 0;

        // Desliga relay
        if (g_operationState.relayState)
        {
            Relay::stop();
            g_operationState.relayState = false;
        }

        Serial.println(F("\n🛑 === OPERACAO PARADA ==="));
        Serial.printf("⏱️  Tempo total: %lu seg\n",
                      (millis() - (g_operationState.lastCountUpdate > 0 ? g_operationState.lastCountUpdate : millis())) / 1000);
        Serial.printf("📊 Status final: %s\n", getStatusString());
        Serial.println(F("==========================\n"));
        updateDisplay();
    }

    void pause()
    {
        if (g_operationState.status == OP_ACTIVE ||
            g_operationState.status == OP_LIBERATED_TIME)
        {
            g_operationState.status = OP_PAUSED;
            int remainingMins = g_operationState.remainingSeconds / 60;
            int remainingSecs = g_operationState.remainingSeconds % 60;
            Serial.printf("⏸️  PAUSADO - Restam: %02d:%02d\n", remainingMins, remainingSecs);
        }
    }

    void resume()
    {
        if (g_operationState.status == OP_PAUSED)
        {
            g_operationState.status = OP_ACTIVE;
            g_operationState.lastCountUpdate = millis();
            int remainingMins = g_operationState.remainingSeconds / 60;
            int remainingSecs = g_operationState.remainingSeconds % 60;
            Serial.printf("▶️  RESUMIDO - Continuando: %02d:%02d\n", remainingMins, remainingSecs);
        }
    }

    void liberateWithoutTime()
    {
        g_operationState.status = OP_LIBERATED_FREE;
        g_operationState.remainingSeconds = 0;
        g_operationState.extraSeconds = 0;

        // Liga relay
        if (!g_operationState.relayState)
        {
            Relay::start();
            g_operationState.relayState = true;
        }

        Serial.println(F("[OPERATION] Liberada sem tempo"));
        updateDisplay();
    }

    void update()
    {
        updateTimeCounter();
    }

    // ===== PROCESSAMENTO DE MENSAGENS =====

    void handleAction(const String &action)
    {
        // Comandos simples
        if (action == "start")
        {
            Serial.println(F("📥 COMANDO START RECEBIDO"));
            Serial.println(F("🚀 Ativando operacao - aguardando tempo do servidor..."));
            g_operationState.status = OP_ACTIVE; // Ativa para ligar relay
            g_operationState.lastCountUpdate = millis();

            // Configura valores temporários até receber dados do servidor
            g_operationState.remainingSeconds = 0; // Será sobrescrito pelo servidor
            g_operationState.extraSeconds = 0;
            g_operationState.isCountingDown = true;

            // Liga relay imediatamente
            if (!g_operationState.relayState)
            {
                Relay::start();
                g_operationState.relayState = true;
                Serial.println(F("⚡ Relay ligado (aguardando tempo do servidor)"));
            }

            // Mostra "aguardando" no display
            Disp::showText("----");
            Serial.println(F("📺 Display: Aguardando dados do servidor..."));
        }
        else if (action == "stop")
        {
            stop();
        }
        else if (action == "pause")
        {
            pause();
        }
        else if (action == "resume")
        {
            resume();
        }
        else if (action == "liberate_free")
        {
            liberateWithoutTime();
        }
        else if (action == "emergency")
        {
            stop();
        }
        /* Comandos HC595 removidos (migrado para LCD)
        else if (action.startsWith("hc595_pin_"))
        {
            int pinIndex = action.substring(10, 11).toInt();
            bool state = action.endsWith("_on");

            if (pinIndex >= 0 && pinIndex <= 7)
            {
                HC595::setPin(pinIndex, state);
                HC595::update();
                Serial.print(F("[HC595] Pin "));
                Serial.print(pinIndex);
                Serial.println(state ? F(" ligado") : F(" desligado"));
            }
        }
        else if (action == "hc595_all_on")
        {
            HC595::allOn();
            Serial.println(F("[HC595] Todas as saídas ligadas"));
        }
        else if (action == "hc595_all_off")
        {
            HC595::allOff();
            Serial.println(F("[HC595] Todas as saídas desligadas"));
        }
        else if (action == "hc595_running_light")
        {
            HC595::runningLight(200);
            Serial.println(F("[HC595] Efeito running light executado"));
        }
        else if (action.startsWith("hc595_byte_"))
        {
            uint8_t value = action.substring(11).toInt();
            HC595::setByte(value);
            HC595::update();
            Serial.print(F("[HC595] Byte definido: 0b"));
            Serial.println(value, BIN);
        }
        */
    }

    void handleOperationMessage(const String &message)
    {
        // Implementação simplificada - usar apenas para comandos básicos
        Serial.print(F("[OPERATION] Processando mensagem de operação: "));
        Serial.println(message.substring(0, 50) + "...");

        // TODO: Implementar parser JSON completo
    }

    void handleSessionData(const String &message)
    {
        Serial.println(F("\n+==========================================+"));
        Serial.println(F("|   📦 SESSÃO RECEBIDA DO SERVIDOR        |"));
        Serial.println(F("+==========================================+"));

        auto readNumberAfter = [&](const String &source, int anchorIndex) -> int
        {
            if (anchorIndex < 0)
                return -1;
            int colonIdx = source.indexOf(':', anchorIndex);
            if (colonIdx < 0)
                return -1;

            String numStr = "";
            int i = colonIdx + 1;
            while ((unsigned int)i < source.length() && (source.charAt(i) == ' ' || source.charAt(i) == '\t'))
                i++;
            while ((unsigned int)i < source.length() && isDigit(source.charAt(i)))
            {
                numStr += source.charAt(i);
                i++;
            }
            return (numStr.length() > 0) ? numStr.toInt() : -1;
        };

        // Procura por "data" ou "session_data"
        int dataIndex = message.indexOf("\"data\":");
        int sessionDataIndex = message.indexOf("\"session_data\":");
        int targetIndex = (dataIndex >= 0) ? dataIndex : sessionDataIndex;

        if (targetIndex >= 0)
        {
            int startBrace = message.indexOf("{", targetIndex);
            if (startBrace >= 0)
            {
                String sessionDataStr = message.substring(startBrace);
                int parsedSeconds = -1;        // pode ser restante ou duração, ver campos
                int parsedMinutes = -1;        // geralmente tempo inicial em minutos
                int remainingSeconds = -1;     // restante explícito
                int totalDurationSeconds = -1; // total da sessão em segundos

                // 1. Tenta extrair remainingTime.total_seconds
                int remainingTimeIdx = sessionDataStr.indexOf("\"remainingTime\":");
                if (remainingTimeIdx >= 0)
                {
                    int objStart = sessionDataStr.indexOf("{", remainingTimeIdx);
                    if (objStart >= 0)
                    {
                        String remainingTimeStr = sessionDataStr.substring(objStart);
                        int totalSecondsIdx = remainingTimeStr.indexOf("\"total_seconds\":");
                        int seconds = readNumberAfter(remainingTimeStr, totalSecondsIdx);
                        if (seconds >= 0)
                        {
                            remainingSeconds = seconds; // este campo é claramente RESTANTE
                            Serial.printf("| ⏰ Tempo restante: %02d:%02d (%d s)    |\n",
                                          seconds / 60, seconds % 60, seconds);
                        }
                    }
                }

                // 1b. Alternativa: remainingSeconds plano
                if (remainingSeconds < 0)
                {
                    int remainingSecIdx = sessionDataStr.indexOf("\"remainingSeconds\":");
                    int seconds = readNumberAfter(sessionDataStr, remainingSecIdx);
                    if (seconds >= 0)
                    {
                        remainingSeconds = seconds;
                        Serial.printf("| ⏰ Restante (alt): %02d:%02d (%d s)     |\n",
                                      seconds / 60, seconds % 60, seconds);
                    }
                }

                // 2. Se não encontrou, tenta duration
                if (totalDurationSeconds < 0)
                {
                    int durationIdx = sessionDataStr.indexOf("\"duration\":");
                    int seconds = readNumberAfter(sessionDataStr, durationIdx);
                    if (seconds >= 0)
                    {
                        totalDurationSeconds = seconds;
                        Serial.printf("| ⏰ Duração: %02d:%02d (%d s)           |\n",
                                      seconds / 60, seconds % 60, seconds);
                    }
                }

                // 3. Extrai outras informações para exibir
                int initialMinIdx = sessionDataStr.indexOf("\"initialMinutes\":");
                if (initialMinIdx >= 0)
                {
                    int mins = readNumberAfter(sessionDataStr, initialMinIdx);
                    if (mins >= 0)
                    {
                        Serial.printf("| 📊 Tempo inicial: %02d:00              |\n", mins);
                        // Se não recebemos duration em segundos, define total a partir de minutos
                        if (totalDurationSeconds < 0)
                            totalDurationSeconds = mins * 60;
                    }
                }

                int statusIdx = sessionDataStr.indexOf("\"status\":");
                if (statusIdx >= 0)
                {
                    int q1 = sessionDataStr.indexOf("\"", statusIdx + 9);
                    int q2 = sessionDataStr.indexOf("\"", q1 + 1);
                    if (q1 >= 0 && q2 > q1)
                    {
                        String status = sessionDataStr.substring(q1 + 1, q2);
                        Serial.print(F("| 📌 Status: "));
                        Serial.print(status);
                        Serial.println(F("                       |"));
                    }
                }

                Serial.println(F("+==========================================+\n"));

                // Aplica tempos à operação priorizando (total + restante)
                if (totalDurationSeconds > 0 && remainingSeconds >= 0)
                {
                    g_operationState.status = OP_ACTIVE;
                    g_operationState.initialSeconds = totalDurationSeconds;
                    g_operationState.initialMinutes = totalDurationSeconds / 60;
                    // Ajuste simples de latência: se há RTT relevante, desconta ~metade do RTT (ida e volta)
                    if (g_lastSessionFetchRttMs > 0)
                    {
                        int adjust = (int)(g_lastSessionFetchRttMs / 2000); // metade do RTT em segundos
                        remainingSeconds = max(0, remainingSeconds - adjust);
                    }
                    g_operationState.remainingSeconds = remainingSeconds;
                    g_operationState.extraSeconds = 0;
                    g_operationState.isCountingDown = (remainingSeconds > 0);
                    g_operationState.lastCountUpdate = millis();

                    if (!g_operationState.relayState)
                    {
                        Relay::start();
                        g_operationState.relayState = true;
                    }

                    updateDisplay();
                    return;
                }

                // Fallbacks: apenas total ou apenas restante
                if (totalDurationSeconds > 0 && remainingSeconds < 0)
                {
                    startFromSeconds(totalDurationSeconds);
                    return;
                }
                if (remainingSeconds >= 0 && totalDurationSeconds <= 0)
                {
                    // Não sabemos o total; começa com restante (decorrido ficará 0 até a próxima sessão)
                    g_operationState.status = OP_ACTIVE;
                    g_operationState.initialSeconds = remainingSeconds;
                    g_operationState.initialMinutes = remainingSeconds / 60;
                    g_operationState.remainingSeconds = remainingSeconds;
                    g_operationState.extraSeconds = 0;
                    g_operationState.isCountingDown = true;
                    g_operationState.lastCountUpdate = millis();
                    if (!g_operationState.relayState)
                    {
                        Relay::start();
                        g_operationState.relayState = true;
                    }
                    updateDisplay();
                    return;
                }
            }
        }

        Serial.println(F("| ❌ Dados de tempo não encontrados       |"));
        Serial.println(F("+==========================================+\n"));
    }

} // namespace Operation
