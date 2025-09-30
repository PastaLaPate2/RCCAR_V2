#include <esp_now.h>
#include <WiFi.h>
#include <vector>

// === CONFIG ===
#define ROLE_REMOTE_CONTROL "REMOTE_CONTROL"
#define ROLE_CAR "CAR"

#define CURRENT_ROLE ROLE_CAR      // Change to ROLE_REMOTE_CONTROL for remote
#define NODE_NAME "NODE_01"
#define DISCOVERY_INTERVAL 2000    // ms

// === STRUCT ===
typedef struct DiscoveryMessage {
  char type[4];      // e.g., "HELLO"
  char name[16];     // Optional: Friendly name
  char role[16];     // "CAR" or "REMOTE_CONTROL"
} DiscoveryMessage;

// === GLOBALS ===
DiscoveryMessage msg;
unsigned long lastDiscoveryTime = 0;
bool isPaired = false;

std::vector<String> knownPeers;

bool isKnownPeer(const uint8_t *mac) {
  char macStr[18];
  snprintf(macStr, sizeof(macStr),
           "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2],
           mac[3], mac[4], mac[5]);
  return std::find(knownPeers.begin(), knownPeers.end(), String(macStr)) != knownPeers.end();
}

void addPeer(const uint8_t *mac) {
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, mac, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) == ESP_OK) {
    char macStr[18];
    snprintf(macStr, sizeof(macStr),
             "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2],
             mac[3], mac[4], mac[5]);
    knownPeers.push_back(String(macStr));
    Serial.printf("[INFO] Paired with peer: %s\n", macStr);
    isPaired = true;
  } else {
    Serial.println("[WARN] Failed to add peer");
  }
}

void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  if (len != sizeof(DiscoveryMessage)) return;

  DiscoveryMessage incoming;
  memcpy(&incoming, incomingData, sizeof(incoming));

  String incomingRole = incoming.role;
  String macStr = String(mac[0], HEX) + ":" + String(mac[1], HEX) + ":" + String(mac[2], HEX) + ":" +
                  String(mac[3], HEX) + ":" + String(mac[4], HEX) + ":" + String(mac[5], HEX);

  // Only handle messages from opposite role
  if (incomingRole == CURRENT_ROLE) return;

  Serial.printf("[RECV] From %s | name: %s | role: %s\n", macStr.c_str(), incoming.name, incoming.role);

  // === ROLE-SPECIFIC LOGIC ===
  if (String(CURRENT_ROLE) == ROLE_REMOTE_CONTROL) {
    if (!isPaired) {
      Serial.println("[INFO] First CAR discovered. Pairing...");
      addPeer(mac);
    } else {
      Serial.println("[INFO] Already paired. Ignoring new CAR.");
    }
  } else if (String(CURRENT_ROLE) == ROLE_CAR) {
    if (!isPaired) {
      Serial.println("[INFO] REMOTE_CONTROL found. Pairing...");
      addPeer(mac);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n[BOOT] Starting ESP-NOW Node...");
  Serial.printf("[ROLE] %s\n", CURRENT_ROLE);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("[ERROR] ESP-NOW init failed");
    while (true) delay(1000);
  }

  esp_now_register_recv_cb(OnDataRecv);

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
