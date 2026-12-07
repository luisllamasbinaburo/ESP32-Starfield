// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#include "StarfieldNetwork.h"

#if STARFIELD_NETWORK
#if !__has_include("secrets.h")
#error "Copy secrets.example.h to secrets.h and configure Wi-Fi / MQTT first."
#endif
#include "secrets.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <atomic>
#include <stdio.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

namespace network {
namespace {
struct Command { uint32_t id; uint8_t values[config::SystemCount]; };
QueueHandle_t commands = nullptr;
QueueHandle_t replies = nullptr;
std::atomic<bool> connected{false};
WiFiClient transport;
PubSubClient mqtt(transport);

void reply(uint32_t id, const char* state) {
    Reply value{};
    value.id = id;
    snprintf(value.state, sizeof value.state, "%s", state);
    xQueueOverwrite(replies, &value);
}

void received(char*, uint8_t* data, unsigned length) {
    if (length == 0 || length >= 64) return;
    char payload[64]{};
    memcpy(payload, data, length);
    unsigned long id;
    char state[20], extra;
    if (sscanf(payload, "%lu %19s %c", &id, state, &extra) != 2 || id > UINT32_MAX) return;
    if (!strcmp(state, "working") || !strcmp(state, "sent") || !strcmp(state, "preview") ||
        !strcmp(state, "error") || !strcmp(state, "busy")) reply(static_cast<uint32_t>(id), state);
}

void worker(void*) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(STARFIELD_WIFI_SSID, STARFIELD_WIFI_PASSWORD);
    transport.setTimeout(1000);
    mqtt.setServer(STARFIELD_MQTT_HOST, STARFIELD_MQTT_PORT);
    mqtt.setSocketTimeout(1);
    mqtt.setKeepAlive(15);
    mqtt.setCallback(received);
    char clientId[40];
    snprintf(clientId, sizeof clientId, "starfield-%llx", static_cast<unsigned long long>(ESP.getEfuseMac()));
    uint32_t lastAttempt = millis() - config::RetryMs;
    for (;;) {
        const uint32_t now = millis();
        if (WiFi.status() != WL_CONNECTED) {
            connected = false;
            if (mqtt.connected()) mqtt.disconnect();
            if (now - lastAttempt >= config::RetryMs) { lastAttempt = now; WiFi.reconnect(); }
        } else {
            if (!mqtt.connected() && now - lastAttempt >= config::RetryMs) {
                lastAttempt = now;
                const bool authenticated = strlen(STARFIELD_MQTT_USER) != 0;
                const bool established = authenticated
                    ? mqtt.connect(clientId, STARFIELD_MQTT_USER, STARFIELD_MQTT_PASSWORD)
                    : mqtt.connect(clientId);
                if (established) {
                    // Subscription is only meaningful after CONNECT succeeds.
                    connected = mqtt.subscribe(config::StatusTopic);
                    if (!connected) mqtt.disconnect();
                }
            }
            if (mqtt.connected()) mqtt.loop();
            connected = mqtt.connected();
        }
        Command command;
        if (xQueueReceive(commands, &command, 0) == pdTRUE) {
            char payload[96];
            snprintf(payload, sizeof payload, "%lu %u %u %u %u %u %u",
                static_cast<unsigned long>(command.id), command.values[0], command.values[1],
                command.values[2], command.values[3], command.values[4], command.values[5]);
            // Commands are never retained, queued across reconnects, or retried.
            if (!connected || !mqtt.publish(config::CommandTopic, payload, false)) reply(command.id, "error");
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
}

bool begin() {
    commands = xQueueCreate(1, sizeof(Command));
    replies = xQueueCreate(1, sizeof(Reply));
    if (!commands || !replies) return false;
    return xTaskCreate(worker, "starfield-mqtt", 6144, nullptr, 1, nullptr) == pdPASS;
}
bool online() { return connected; }
bool submit(uint32_t id, const uint8_t* values) {
    if (!commands || !online()) return false;
    Command command{};
    command.id = id;
    memcpy(command.values, values, sizeof command.values);
    return xQueueSend(commands, &command, 0) == pdTRUE;
}
bool poll(Reply& reply) { return replies && xQueueReceive(replies, &reply, 0) == pdTRUE; }
}
#else
namespace network {
bool begin() { return true; }
bool online() { return false; }
bool submit(uint32_t, const uint8_t*) { return false; }
bool poll(Reply&) { return false; }
}
#endif
