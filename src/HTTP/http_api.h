#pragma once

#include <Arduino.h>

namespace HttpApi
{
    // Envia um POST informando que o dispositivo está online
    void postOnline();

    // Opcional: faz um GET de health do servidor
    bool getHealth();

    // Busca comandos pendentes e processa (modelo pull)
    // Retorna true se requisição HTTP foi bem-sucedida (mesmo que não haja itens)
    bool pollPendingCommands(bool consume = true);

    // Obtém sessão atual e aplica via Operation::handleSessionData
    bool fetchSessionAndApply();
}
