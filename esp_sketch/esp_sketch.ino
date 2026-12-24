/*
 * Copyright 2026 uOwner. All rights reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

WiFiClient wifiClient;

void sendStatus() {
    Serial.println("200 OK");

    Serial.print("{\"status\":\"online\",\"chip\":\"ESP8266\",\"wifi\":");
    Serial.print(WiFi.status() == WL_CONNECTED ? "true" : "false");
    Serial.println("}");
}

void sendInfo() {
    Serial.println("200 OK");

    Serial.println("{");

    Serial.print("\"chip\":\"ESP8266\",");
    Serial.printf("\"chip_id\":\"%06X\",", ESP.getChipId());
    Serial.printf("\"flash_id\":\"%08X\",", ESP.getFlashChipId());
    Serial.printf("\"flash_size\":%u,", ESP.getFlashChipSize());
    Serial.printf("\"free_heap\":%u,", ESP.getFreeHeap());
    Serial.printf("\"cpu_mhz\":%u,", ESP.getCpuFreqMHz());

    Serial.print("\"sdk\":\"");
    Serial.print(ESP.getSdkVersion());
    Serial.println("\",");

    Serial.print("\"mac\":\"");
    Serial.print(WiFi.macAddress());
    Serial.println("\",");

    Serial.print("\"wifi_connected\":");
    Serial.println(WiFi.status() == WL_CONNECTED ? "true" : "false");

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print(",\"ip\":\"");
        Serial.print(WiFi.localIP());
        Serial.println("\"");
    }

    Serial.println("}");
}

void connectWiFi(String params) {
    int separator = params.indexOf('|');

    if (separator < 0) {
        Serial.println("400 BAD REQUEST");
        Serial.println("Usage: WIFI CONNECT SSID|PASSWORD");
        return;
    }

    String ssid = params.substring(0, separator);
    String password = params.substring(separator + 1);

    ssid.trim();

    if (ssid.length() == 0) {
        Serial.println("400 BAD REQUEST");
        Serial.println("SSID is empty");
        return;
    }

    Serial.println("CONNECTING");

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startTime < 20000) {
        delay(250);
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("200 OK");
        Serial.print("{\"wifi\":\"connected\",\"ip\":\"");
        Serial.print(WiFi.localIP());
        Serial.println("\"}");
    } else {
        Serial.println("504 GATEWAY TIMEOUT");
        Serial.println("{\"wifi\":\"disconnected\"}");
    }
}

void wifiStatus() {
    Serial.println("200 OK");

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("{\"wifi\":\"connected\",\"ssid\":\"");
        Serial.print(WiFi.SSID());
        Serial.print("\",\"ip\":\"");
        Serial.print(WiFi.localIP());
        Serial.print("\",\"rssi\":");
        Serial.print(WiFi.RSSI());
        Serial.println("}");
    } else {
        Serial.println("{\"wifi\":\"disconnected\"}");
    }
}

void httpGet(String url) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("503 SERVICE UNAVAILABLE");
        Serial.println("WiFi is not connected");
        return;
    }

    url.trim();

    if (!url.startsWith("http://")) {
        Serial.println("400 BAD REQUEST");
        Serial.println("Only HTTP URLs are supported currently");
        return;
    }

    HTTPClient http;

    if (!http.begin(wifiClient, url)) {
        Serial.println("500 INTERNAL SERVER ERROR");
        return;
    }

    Serial.println("REQUEST START");

    int httpCode = http.GET();

    if (httpCode > 0) {
        Serial.printf("HTTP STATUS: %d\n", httpCode);
        Serial.println("BODY BEGIN");

        http.writeToStream(&Serial);

        Serial.println();
        Serial.println("BODY END");
    } else {
        Serial.println("HTTP ERROR");
        Serial.println(http.errorToString(httpCode));
    }

    http.end();

    Serial.println("REQUEST END");
}

void showHelp() {
    Serial.println("200 OK");
    Serial.println("HELP");
    Serial.println("WIFI CONNECT SSID|PASSWORD");
    Serial.println("WIFI STATUS");
    Serial.println("HTTP GET http://example.com/");
    Serial.println("ESP INFO");
    Serial.println("GET /status");
    Serial.println("GET /info");
}

void processCommand(String command) {
    command.trim();

    if (command == "HELP") {
        showHelp();
    }
    else if (command == "GET /status") {
        sendStatus();
    }
    else if (command == "GET /info" ||
             command == "ESP INFO") {
        sendInfo();
    }
    else if (command == "WIFI STATUS") {
        wifiStatus();
    }
    else if (command.startsWith("WIFI CONNECT ")) {
        connectWiFi(command.substring(13));
    }
    else if (command.startsWith("HTTP GET ")) {
        httpGet(command.substring(9));
    }
    else {
        Serial.println("404 NOT FOUND");
    }
}

void setup() {
    Serial.begin(9600);
    Serial.setTimeout(1000);

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    delay(500);

    Serial.println("ESP_BOOT_OK");
}

void loop() {
    if (Serial.available()) {
        String command = Serial.readStringUntil('\n');
        processCommand(command);
    }
}
