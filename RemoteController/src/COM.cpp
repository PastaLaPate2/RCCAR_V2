#include <COM.h>

std::vector<String> knownPeers;

ESPNOW_COMMUNICATION::ESPNOW_COMMUNICATION(const char* ROLE, const char* NODE_NAME) {
    this->ROLE = ROLE;
    this->NODE_NAME = NODE_NAME;
    Serial.println("\n[BOOT] Starting ESP-NOW Node...");
    Serial.printf("[ROLE] %s\n", this->ROLE);

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    if (esp_now_init() != ESP_OK) {
        Serial.println("[ERROR] ESP-NOW init failed");
        while (true) delay(1000);
    }

    esp_now_register_recv_cb(ESPBOOnDataRecv);
}

bool ESPNOW_COMMUNICATION::isKnownPeer(const uint8_t *mac) {
  char macStr[18];
  snprintf(macStr, sizeof(macStr),
           "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2],
           mac[3], mac[4], mac[5]);
  return std::find(knownPeers.begin(), knownPeers.end(), String(macStr)) != knownPeers.end();
}

void ESPNOW_COMMUNICATION::addPeer(const uint8_t *mac) {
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

void ESPNOW_COMMUNICATION::OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  if (len != sizeof(DiscoveryMessage)) return;

  DiscoveryMessage incoming;
  memcpy(&incoming, incomingData, sizeof(incoming));

  String incomingRole = incoming.role;
  String macStr = String(mac[0], HEX) + ":" + String(mac[1], HEX) + ":" + String(mac[2], HEX) + ":" +
                  String(mac[3], HEX) + ":" + String(mac[4], HEX) + ":" + String(mac[5], HEX);

  // Only handle messages from opposite role
  if (incomingRole == this->ROLE) return;

  Serial.printf("[RECV] From %s | name: %s | role: %s\n", macStr.c_str(), incoming.name, incoming.role);

  // === ROLE-SPECIFIC LOGIC ===
  if (String(this->ROLE) == ROLE_REMOTE_CONTROL) {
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