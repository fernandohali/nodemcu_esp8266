#include "http_api.h"
#include "../Config/config.h"
#include "../Operation/operation_manager.h"
#include "../Display/Display.h"
#include <ESP8266HTTPClient.h>
#if USE_TLS
#include <WiFiClientSecureBearSSL.h>
#else
#include <WiFiClient.h>
#endif

namespace HttpApi
{

    static String makeBaseUrl()
    {
#if USE_TLS
        return String("https://") + WS_HOST_STR + ":" + WS_PORT + String(WS_URL_PREFIX);
#else
        return String("http://") + WS_HOST_STR + ":" + WS_PORT + String(WS_URL_PREFIX);
#endif
    }

    static String makeBaseUrlNoPrefix()
    {
#if USE_TLS
        return String("https://") + WS_HOST_STR + ":" + WS_PORT;
#else
        return String("http://") + WS_HOST_STR + ":" + WS_PORT;
#endif
    }

    // Helper: realiza GET com tentativas e pequenos timeouts, chamando Disp::loop()
    // entre as tentativas para manter o display responsivo durante esperas de rede.
    // maxRetries increased, per-attempt timeout decreased to permit more
    // frequent cooperative updates (Disp::loop()) while doing network I/O.
    static int doGetWithRetries(HTTPClient &http, int maxRetries = 8, unsigned long perTimeoutMs = 200)
    {
        int lastCode = -1;
        for (int attempt = 0; attempt < maxRetries; ++attempt)
        {
            http.setTimeout(perTimeoutMs);
            lastCode = http.GET();
            if (lastCode > 0)
                return lastCode;

            // Permite que o display e outras tarefas cooperativas rodem entre tentativas
            // Atualiza display e estado da operação enquanto aguardamos a resposta
            Disp::loop();
            Operation::update();
            // yield para permitir background do SDK e reduzir latência
            yield();
        }
        return lastCode;
    }

    bool getHealth()
    {
        HTTPClient http;
        String url = makeBaseUrl() + "/ws/health";
#if USE_TLS
        BearSSL::WiFiClientSecure client;
        client.setInsecure();
#else
        WiFiClient client;
#endif
        if (!http.begin(client, url))
            return false;
        http.setTimeout(5000);
        int code = doGetWithRetries(http);
        String body;
        if (code > 0)
            body = http.getString();
        http.end();

        if (code == 404)
        {
            // Tenta fallback sem prefixo /api
            HTTPClient http2;
#if USE_TLS
            BearSSL::WiFiClientSecure client2;
            client2.setInsecure();
#else
            WiFiClient client2;
#endif
            String url2 = makeBaseUrlNoPrefix() + "/ws/health";
            if (http2.begin(client2, url2))
            {
                int code2 = doGetWithRetries(http2);
                String body2;
                if (code2 > 0)
                    body2 = http2.getString();
                http2.end();
                Serial.printf("[HTTP][GET] %s -> code=%d body=%s\n", url2.c_str(), code2, body2.c_str());
                return code2 == 200;
            }
            return false;
        }

        Serial.printf("[HTTP][GET] %s -> code=%d body=%s\n", url.c_str(), code, body.c_str());
        return code == 200;
    }

    void postOnline()
    {
        HTTPClient http;
        String url = makeBaseUrl() + "/device/online";
#if USE_TLS
        BearSSL::WiFiClientSecure client;
        client.setInsecure();
#else
        WiFiClient client;
#endif
        if (!http.begin(client, url))
        {
            Serial.println(F("[HTTP][POST] begin falhou"));
            return;
        }
        http.addHeader("Content-Type", "application/json");
        String payload = String("{\"carId\":\"") + CAR_ID_STR + "\"}";
        int code = http.POST(payload);
        String resp;
        if (code > 0)
            resp = http.getString();
        http.end();
        Serial.printf("[HTTP][POST] %s -> code=%d body=%s\n", url.c_str(), code, resp.c_str());
    }

    static bool beginHttp(HTTPClient &http, const String &url
#if USE_TLS
                          ,
                          BearSSL::WiFiClientSecure &client
#else
                          ,
                          WiFiClient &client
#endif
    )
    {
        if (!http.begin(client, url))
        {
            Serial.printf("[HTTP] begin falhou: %s\n", url.c_str());
            return false;
        }
        // Timeout menor para evitar bloqueios longos (em ms)
        http.setTimeout(1200);
        return true;
    }

    static void processAction(const String &action)
    {
        if (action.length() == 0)
            return;
        Operation::handleAction(action);
        // Após start/updates, tente sincronizar sessão atual
        if (action == "start" || action == "session_update" || action == "session_data")
        {
            fetchSessionAndApply();
        }
    }

    bool pollPendingCommands(bool consume)
    {
        HTTPClient http;
        String url = makeBaseUrl() + "/ws/cars/" + CAR_ID_STR + "/commands/pending?consume=" + (consume ? "1" : "0");
#if USE_TLS
        BearSSL::WiFiClientSecure client;
        client.setInsecure();
#else
        WiFiClient client;
#endif
        if (!beginHttp(http, url, client))
            return false;

        int code = doGetWithRetries(http);
        String body;
        if (code > 0)
            body = http.getString();
        http.end();

        if (code == 404)
        {
            // Fallback sem prefixo /api
            HTTPClient http2;
#if USE_TLS
            BearSSL::WiFiClientSecure client2;
            client2.setInsecure();
#else
            WiFiClient client2;
#endif
            String url2 = makeBaseUrlNoPrefix() + "/ws/cars/" + CAR_ID_STR + "/commands/pending?consume=" + (consume ? "1" : "0");
            if (beginHttp(http2, url2, client2))
            {
                code = doGetWithRetries(http2);
                if (code > 0)
                    body = http2.getString();
                http2.end();
            }
        }

        if (code == 200)
        {
            Serial.printf("[HTTP][GET][pending] code=%d len=%u\n", code, (unsigned)body.length());
        }
        else if (code != 404)
        {
            Serial.printf("[HTTP][GET][pending] code=%d\n", code);
        }
        if (code != 200 || body.length() == 0)
            return (code == 200 || code == 404);

        // Parsing leve: procura por "action":"..." repetidamente
        int idx = 0;
        int processed = 0;
        while (true)
        {
            int a = body.indexOf("\"action\"", idx);
            if (a < 0)
                break;
            int colon = body.indexOf(':', a);
            int q1 = body.indexOf('"', colon + 1);
            int q2 = body.indexOf('"', q1 + 1);
            if (q1 > 0 && q2 > q1)
            {
                String action = body.substring(q1 + 1, q2);
                processAction(action);
                processed++;
            }
            idx = (q2 > 0 ? q2 + 1 : a + 1);
        }

        if (processed > 0)
        {
            Serial.printf("[PULL] Comandos processados: %d\n", processed);
        }
        return true;
    }

    bool fetchSessionAndApply()
    {
        HTTPClient http;
        unsigned long t0 = millis();
        String url = makeBaseUrl() + "/ws/cars/" + CAR_ID_STR + "/session";
#if USE_TLS
        BearSSL::WiFiClientSecure client;
        client.setInsecure();
#else
        WiFiClient client;
#endif
        if (!beginHttp(http, url, client))
            return false;

        int code = doGetWithRetries(http);
        String body;
        if (code > 0)
            body = http.getString();
        http.end();

        if (code == 404)
        {
            // Fallback sem prefixo /api
            HTTPClient http2;
#if USE_TLS
            BearSSL::WiFiClientSecure client2;
            client2.setInsecure();
#else
            WiFiClient client2;
#endif
            String url2 = makeBaseUrlNoPrefix() + "/ws/cars/" + CAR_ID_STR + "/session";
            if (beginHttp(http2, url2, client2))
            {
                code = doGetWithRetries(http2);
                if (code > 0)
                    body = http2.getString();
                http2.end();
            }
        }

        unsigned long rtt = millis() - t0;
        Operation::setLastSessionFetchRttMs(rtt);
        if (code == 200)
        {
            Serial.printf("[HTTP][GET][session] code=%d len=%u\n", code, (unsigned)body.length());
            Serial.printf("[HTTP][GET][session] RTT ~ %lums\n", rtt);
        }
        else if (code != 404)
        {
            Serial.printf("[HTTP][GET][session] code=%d\n", code);
        }
        if (code != 200 || body.length() == 0)
            return (code == 200 || code == 404);

        // Reaproveita parser existente de sessão:
        Operation::handleSessionData(body);
        return true;
    }

} // namespace HttpApi
