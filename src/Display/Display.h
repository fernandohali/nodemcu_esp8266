#pragma once
#include <Arduino.h>
#include <LiquidCrystal.h>
#include "../pins.h"

namespace Disp
{
    void begin();
    void showStatus(const char *status);  // RUNNING / STOPPED / MAINTENANCE
    void showText(const char *text);      // Mostra texto customizado (ex: tempo MM:SS)
    void showTime(const String &timeStr); // Mostra tempo no formato MM:SS
    void loop();                          // atualiza relógio
    void clear();                         // Limpa o display
}
