/**
 * Mayhem Bridge — ESP32-S2 WiFi Dev Board Firmware
 *
 * Bridges HTTP requests from the iPhone web remote to the Flipper Zero
 * via serial UART, triggering IR commands.
 *
 * Designed for the official Flipper Zero WiFi Dev Board (ESP32-S2).
 *
 * API Endpoints:
 *   GET  /               — Serve the web remote UI
 *   GET  /api/status     — Connection health check
 *   POST /api/ir/press   — Send a single IR button press
 *   POST /api/ir/hold    — Start holding a button
 *   POST /api/ir/release — Release held button
 *   POST /api/macro/run  — Execute a macro sequence
 *   GET  /api/profiles   — List available TV profiles
 *   POST /api/profile/switch — Switch active TV profile
 *
 * Serial Protocol (ESP32 -> Flipper):
 *   JSON commands over UART at 115200 baud
 *   {"cmd":"press","profile":"LivingRoom_Sony","button":"Power"}
 *   {"cmd":"macro","name":"Paw_Patrol_Time"}
 *   {"cmd":"profile","name":"LivingRoom_Sony"}
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>

// ---- Configuration ----

// WiFi mode: set to true for AP (Access Point) mode,
// false for STA (Station / join existing network) mode
#define WIFI_AP_MODE true

// AP mode settings
const char* AP_SSID = "Mayhem";
const char* AP_PASS = "hauntedtv";  // min 8 chars

// Station mode settings (join your home WiFi)
const char* STA_SSID = "YOUR_WIFI_SSID";
const char* STA_PASS = "YOUR_WIFI_PASSWORD";

// mDNS hostname — access at http://mayhem.local
const char* MDNS_HOSTNAME = "mayhem";

// Serial to Flipper Zero
#define FLIPPER_SERIAL Serial1
#define FLIPPER_BAUD   115200
#define FLIPPER_RX_PIN 39  // ESP32-S2 RX from Flipper TX
#define FLIPPER_TX_PIN 40  // ESP32-S2 TX to Flipper RX

// ---- Globals ----

WebServer server(80);
String currentProfile = "LivingRoom_Sony";

// ---- Web UI (embedded) ----
// In production, the index.html would be stored in SPIFFS or LittleFS
// For now, we serve a redirect or embed it

extern const char INDEX_HTML[] PROGMEM;  // Will be generated from web/index.html

// ---- Serial commands to Flipper ----

void sendToFlipper(const String& json) {
    FLIPPER_SERIAL.println(json);
    FLIPPER_SERIAL.flush();
}

void sendButtonPress(const String& profile, const String& button) {
    StaticJsonDocument<256> doc;
    doc["cmd"] = "press";
    doc["profile"] = profile;
    doc["button"] = button;
    String json;
    serializeJson(doc, json);
    sendToFlipper(json);
}

void sendMacroRun(const String& macroName) {
    StaticJsonDocument<256> doc;
    doc["cmd"] = "macro";
    doc["name"] = macroName;
    String json;
    serializeJson(doc, json);
    sendToFlipper(json);
}

void sendProfileSwitch(const String& profile) {
    StaticJsonDocument<256> doc;
    doc["cmd"] = "profile";
    doc["name"] = profile;
    String json;
    serializeJson(doc, json);
    sendToFlipper(json);
}

// ---- HTTP Handlers ----

void handleRoot() {
    // TODO: Serve index.html from SPIFFS/LittleFS
    server.send(200, "text/html",
        "<html><body><h1>Mayhem Remote</h1>"
        "<p>Upload web/index.html to SPIFFS to enable the full remote UI.</p>"
        "</body></html>");
}

void handleStatus() {
    StaticJsonDocument<128> doc;
    doc["status"] = "ok";
    doc["profile"] = currentProfile;
    doc["uptime"] = millis() / 1000;
    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
}

void handleIrPress() {
    if(!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"no body\"}");
        return;
    }

    StaticJsonDocument<256> doc;
    deserializeJson(doc, server.arg("plain"));

    String profile = doc["profile"] | currentProfile;
    String button = doc["button"] | "";

    if(button.isEmpty()) {
        server.send(400, "application/json", "{\"error\":\"missing button\"}");
        return;
    }

    sendButtonPress(profile, button);
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleMacroRun() {
    if(!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"no body\"}");
        return;
    }

    StaticJsonDocument<256> doc;
    deserializeJson(doc, server.arg("plain"));

    String macroName = doc["macro"] | "";
    if(macroName.isEmpty()) {
        server.send(400, "application/json", "{\"error\":\"missing macro\"}");
        return;
    }

    sendMacroRun(macroName);
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleProfileSwitch() {
    if(!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"no body\"}");
        return;
    }

    StaticJsonDocument<256> doc;
    deserializeJson(doc, server.arg("plain"));

    String profile = doc["profile"] | "";
    if(profile.isEmpty()) {
        server.send(400, "application/json", "{\"error\":\"missing profile\"}");
        return;
    }

    currentProfile = profile;
    sendProfileSwitch(profile);
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleProfiles() {
    // TODO: Query Flipper for actual profile list
    StaticJsonDocument<512> doc;
    JsonArray profiles = doc.createNestedArray("profiles");
    profiles.add("LivingRoom_Sony");
    profiles.add("Bedroom_Samsung");
    profiles.add("InLaws_LG");
    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
}

void handleNotFound() {
    server.send(404, "application/json", "{\"error\":\"not found\"}");
}

// ---- CORS headers (for development) ----

void addCorsHeaders() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

// ---- Setup ----

void setup() {
    Serial.begin(115200);
    Serial.println("\n[Mayhem Bridge] Starting...");

    // Serial to Flipper
    FLIPPER_SERIAL.begin(FLIPPER_BAUD, SERIAL_8N1, FLIPPER_RX_PIN, FLIPPER_TX_PIN);

    // WiFi setup
    if(WIFI_AP_MODE) {
        WiFi.softAP(AP_SSID, AP_PASS);
        Serial.print("[WiFi] AP mode: ");
        Serial.println(WiFi.softAPIP());
    } else {
        WiFi.begin(STA_SSID, STA_PASS);
        Serial.print("[WiFi] Connecting to ");
        Serial.print(STA_SSID);
        while(WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.print("\n[WiFi] Connected: ");
        Serial.println(WiFi.localIP());
    }

    // mDNS
    if(MDNS.begin(MDNS_HOSTNAME)) {
        Serial.printf("[mDNS] http://%s.local\n", MDNS_HOSTNAME);
    }

    // HTTP routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/status", HTTP_GET, handleStatus);
    server.on("/api/ir/press", HTTP_POST, handleIrPress);
    server.on("/api/ir/hold", HTTP_POST, handleIrPress);  // same handler for now
    server.on("/api/ir/release", HTTP_POST, []() {
        sendToFlipper("{\"cmd\":\"release\"}");
        server.send(200, "application/json", "{\"ok\":true}");
    });
    server.on("/api/macro/run", HTTP_POST, handleMacroRun);
    server.on("/api/profiles", HTTP_GET, handleProfiles);
    server.on("/api/profile/switch", HTTP_POST, handleProfileSwitch);
    server.onNotFound(handleNotFound);

    // CORS preflight
    server.on("/api/ir/press", HTTP_OPTIONS, []() {
        addCorsHeaders();
        server.send(204);
    });

    server.begin();
    Serial.println("[Mayhem Bridge] Ready!");
}

// ---- Loop ----

void loop() {
    server.handleClient();

    // Forward any Flipper serial responses to debug console
    while(FLIPPER_SERIAL.available()) {
        char c = FLIPPER_SERIAL.read();
        Serial.write(c);
    }
}
