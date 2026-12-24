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

#include <SoftwareSerial.h>

SoftwareSerial esp(2, 3); // RX, TX

void setup() {
    Serial.begin(115200);
    esp.begin(9600);
    esp.listen();

    Serial.println("Arduino Terminal Ready");
}

void loop() {
    if (Serial.available()) {
        String command = Serial.readStringUntil('\n');
        command.trim();

        if (command.length() > 0) {
            Serial.print("[UNO -> ESP] ");
            Serial.println(command);

            esp.println(command);
        }
    }

    while (esp.available()) {
        char c = esp.read();
        Serial.write(c);
    }
}
