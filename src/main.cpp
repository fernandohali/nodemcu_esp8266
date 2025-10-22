/**
 * @file main.cpp
 * @brief Sistema de controle para ESP8266 NodeMCU
 * @author Fernando Hali
 * @version 2.0
 *
 * Sistema refatorado para controle de operações com WebSocket,
 * display TM1637, relay e módulo 74HC595.
 */

// ===== INCLUDES PRINCIPAIS =====
#include "pins.h"
#include "Config/config.h"
#include "System/system_info.h"
#include "Operation/operation_manager.h"
#include "WebSocket/websocket_manager.h"
#include "HTTP/http_api.h"
#include "Commands/serial_commands.h"
#include "Wifi/wifi.h"
#include "Display/Display.h"
#include "Reley/reley.h"
#include "Status/status_led.h"

// ===== VALIDAÇÃO DE CONFIGURAÇÃO =====
#ifdef STATIC_IP_ADDR
#ifndef STATIC_IP_GW
#error "Defina também STATIC_IP_GW quando usar STATIC_IP_ADDR"
#endif
#ifndef STATIC_IP_MASK
#error "Defina também STATIC_IP_MASK quando usar STATIC_IP_ADDR"
#endif
#endif

// ===== Modo de compatibilidade do HELLO =====
#define WS_HELLO_SIMPLE
#undef WS_HELLO_COMPAT

// Função de teste do HC595 removida (migrado para LCD)
// void performHC595Test() {...}

/**
 * @brief Configura IP estático se definido
 */
void configureStaticIP()
{
#ifdef STATIC_IP_ADDR
  Net::configureStaticIp(
      STATIC_IP_ADDR,
      STATIC_IP_GW,
      STATIC_IP_MASK,
#ifdef STATIC_IP_DNS1
      STATIC_IP_DNS1,
#else
      nullptr,
#endif
#ifdef STATIC_IP_DNS2
      STATIC_IP_DNS2
#else
      nullptr
#endif
  );
#endif
}

// ===== FUNÇÃO SETUP =====

/**
 * @brief Inicialização do sistema
 */
void setup()
{
  Serial.begin(115200);

#ifdef ESP8266
  Serial.setDebugOutput(false); // Evita logs extras do WiFi/SDK
#endif

  Serial.println(F("\n===== INICIANDO SISTEMA ESP8266 ====="));

  // ===== INICIALIZAÇÃO DOS MÓDULOS =====
  StatusLED::begin();
  Relay::begin();
  Disp::begin();
  // HC595::begin(); // Removido - migrado para LCD

  // Teste inicial do HC595 removido (migrado para LCD)
  // performHC595Test();

  // Inicializar gerenciadores
  Operation::initialize();
  WebSocketManager::initialize();

  // ===== CONFIGURAÇÃO DE REDE =====
  Net::begin(WIFI_SSID, WIFI_PASSWORD);
  configureStaticIP();

  Serial.println(F("Conectando ao WiFi..."));
  if (!Net::waitConnected(15000))
  {
    Serial.println(F("Falha ao conectar no WiFi dentro do timeout."));
  }
  else
  {
    SystemInfo::showSystemInfo();
  }

  Net::setupTime();

  // ===== VERIFICAR SAÚDE E SINALIZAR ONLINE POR HTTP =====
  // GET de health para verificar API
  HttpApi::getHealth();
  // POST único informando que o dispositivo está online
  HttpApi::postOnline();

  // Status inicial
  Disp::showStatus("STOPPED");

  Serial.println(F("===== SISTEMA INICIALIZADO ====="));
  Serial.printf("Tempo de inicialização: %lu ms\n", millis());
  Serial.println();
}

/**
 * @brief Loop principal do sistema
 */
void loop()
{
  // ===== STATUS PERIÓDICO DO SISTEMA =====
  static unsigned long lastSystemStatus = 0;
  if (millis() - lastSystemStatus > 60000) // A cada 1 minuto
  {
    lastSystemStatus = millis();
    Serial.println(F("+===========================================+"));
    Serial.println(F("| STATUS DO SISTEMA                     |"));
    Serial.println(F("+-------------------------------------------+"));
    Serial.printf("| Uptime     : %lu ms (%.1f min)       |\n", millis(), millis() / 60000.0);
    Serial.printf("| WiFi       : %s                 |\n", WiFi.isConnected() ? "Conectado  " : "Desconectado");
    Serial.printf("| RAM livre  : %d bytes            |\n", ESP.getFreeHeap());
    Serial.printf("| Operacao   : %s                     |\n", Operation::getStatusString());
    Serial.println(F("+===========================================+"));
    Serial.println();
  }

  // ===== ATUALIZAÇÃO DOS MÓDULOS =====
  Net::loop();
  StatusLED::update(); // Atualiza LED WiFi baseado no status da conexão
  // WebSocket desativado por requisito atual
  Operation::update();
  Disp::loop();

  // ===== POLLING HTTP DE COMANDOS (modelo pull) =====
  static unsigned long lastPoll = 0;
  if (millis() - lastPoll >= (unsigned long)PULL_POLL_INTERVAL_MS)
  {
    lastPoll = millis();
    // Se não há WS ativo, buscamos comandos pendentes via HTTP
    if (!WebSocketManager::isConnected())
    {
      HttpApi::pollPendingCommands(true);
    }
  }

  // ===== RE-SYNC PERIÓDICO DA SESSÃO =====
#if SESSION_RESYNC_MS > 0
  static unsigned long lastSessionSync = 0;
  if (WiFi.isConnected() && millis() - lastSessionSync >= (unsigned long)SESSION_RESYNC_MS)
  {
    lastSessionSync = millis();
    HttpApi::fetchSessionAndApply();
  }
#endif

  // ===== HEARTBEAT HTTP OPCIONAL =====
#if DEVICE_HEARTBEAT_MS > 0
  static unsigned long lastHeartbeat = 0;
  if (WiFi.isConnected() && millis() - lastHeartbeat >= (unsigned long)DEVICE_HEARTBEAT_MS)
  {
    lastHeartbeat = millis();
    HttpApi::postOnline();
  }
#endif

  // ===== PROCESSAMENTO DE COMANDOS SERIAL =====
  SerialCommands::processCommands();

  // ===== DELAY DO LOOP =====
  delay(LOOP_DELAY_MS);
}
