#include <esp_now.h>
#include <WiFi.h>
#include <vector>

// === STRUCT ===
typedef struct DiscoveryMessage {
  char type[4];      // e.g., "HELLO"
  char name[16];     // Optional: Friendly name
  char role[16];     // "CAR" or "REMOTE_CONTROL"
} DiscoveryMessage;

// === GLOBALS ===
DiscoveryMessage msg;

class ESPNOW_COMMUNICATION {

    public:
        ESPNOW_COMMUNICATION(const char* ROLE, const char* NODE_NAME);
        
        static void OnDataRecv(ESPNOW_COMMUNICATION* instance, const uint8_t *mac_addr, const uint8_t *data, int data_len);

        bool isKnownPeer(const uint8_t *mac);
        void addPeer(const uint8_t *mac);
        void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len);

        void loop();

    private:
        const char* ROLE;
        const char* NODE_NAME;
        unsigned long lastDiscoveryTime = 0;
        bool isPaired = false;
};