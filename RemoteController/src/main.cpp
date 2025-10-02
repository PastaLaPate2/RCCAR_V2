#include <esp_now.h>
#include <WiFi.h>
#include <vector>

// === CONFIG ===
#define ROLE_REMOTE_CONTROL "REMOTE_CONTROL"
#define ROLE_CAR "CAR"

#define CURRENT_ROLE ROLE_CAR      // Change to ROLE_REMOTE_CONTROL for remote
#define NODE_NAME "NODE_01"
#define DISCOVERY_INTERVAL 2000    // ms

void setup() {
  Serial.begin(115200);
  delay(1000);

  strncpy(msg.type, "PING", sizeof(msg.type));
  strncpy(msg.name, NODE_NAME, sizeof(msg.name));
  strncpy(msg.role, CURRENT_ROLE, sizeof(msg.role));
}

void loop() {
  if (String(CURRENT_ROLE) == ROLE_CAR && !isPaired) {
    if (millis() - lastDiscoveryTime > DISCOVERY_INTERVAL) {
      const uint8_t broadcastAddr[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
      esp_err_t result = esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
      if (result == ESP_OK) {
        Serial.println("[TX] Discovery broadcast sent (CAR)");
      } else {
        Serial.printf("[ERROR] Failed to send: %d\n", result);
      }
      lastDiscoveryTime = millis();
    }
  }

  // Remote control does not broadcast, only receives
}
