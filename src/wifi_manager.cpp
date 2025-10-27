#include "wifi_manager.h"

WiFiManager::WiFiManager() 
    : state(DISCONNECTED), 
      connectionAttempts(0),
      lastConnectionAttempt(0) {
}

void WiFiManager::init(const char* ssid, const char* password) {
    this->ssid = String(ssid);
    this->password = String(password);
    
    // Set WiFi mode to station (client)
    WiFi.mode(WIFI_STA);
    
    // Enable auto-reconnect
    WiFi.setAutoReconnect(true);
    
    // Disable power saving for better reliability
    WiFi.setSleep(false);
    
    Serial.println("╔════════════════════════════════╗");
    Serial.println("║   WiFi Manager Initialized     ║");
    Serial.println("╠════════════════════════════════╣");
    Serial.printf("║ SSID: %-24s ║\n", this->ssid.c_str());
    Serial.println("╚════════════════════════════════╝");
}

bool WiFiManager::connect() {
    // If already connected, return success
    if (WiFi.status() == WL_CONNECTED) {
        state = CONNECTED;
        return true;
    }
    
    state = CONNECTING;
    connectionAttempts = 0;
    
    Serial.println("╔════════════════════════════════╗");
    Serial.println("║   Connecting to WiFi...        ║");
    Serial.println("╠════════════════════════════════╣");
    Serial.printf("║ SSID: %-24s ║\n", ssid.c_str());
    Serial.println("╚════════════════════════════════╝");
    
    // Begin WiFi connection
    WiFi.begin(ssid.c_str(), password.c_str());
    
    // Wait for connection with timeout
    while (WiFi.status() != WL_CONNECTED && connectionAttempts < MAX_CONNECTION_ATTEMPTS) {
        delay(CONNECTION_CHECK_DELAY);
        Serial.print(".");
        connectionAttempts++;
        lastConnectionAttempt = millis();
    }
    Serial.println();
    
    if (WiFi.status() == WL_CONNECTED) {
        state = CONNECTED;
        Serial.println("╔════════════════════════════════╗");
        Serial.println("║   WiFi Connected!              ║");
        Serial.println("╠════════════════════════════════╣");
        Serial.printf("║ IP Address: %-18s ║\n", WiFi.localIP().toString().c_str());
        Serial.printf("║ Signal: %3d dBm (%-3d%%)         ║\n", getRSSI(), getSignalQuality());
        Serial.printf("║ Attempts: %-20d ║\n", connectionAttempts);
        Serial.println("╚════════════════════════════════╝");
        return true;
    } else {
        state = FAILED;
        Serial.println("╔════════════════════════════════╗");
        Serial.println("║   WiFi Connection Failed!      ║");
        Serial.println("╠════════════════════════════════╣");
        Serial.printf("║ Status Code: %-17d ║\n", WiFi.status());
        Serial.printf("║ Attempts: %-20d ║\n", connectionAttempts);
        Serial.println("╚════════════════════════════════╝");
        return false;
    }
}

bool WiFiManager::isConnected() const {
    return (WiFi.status() == WL_CONNECTED);
}

String WiFiManager::getLocalIP() const {
    if (isConnected()) {
        return WiFi.localIP().toString();
    }
    return "0.0.0.0";
}

int WiFiManager::getRSSI() const {
    if (isConnected()) {
        return WiFi.RSSI();
    }
    return -100; // Return worst case if not connected
}

int WiFiManager::getSignalQuality() const {
    return rssiToQuality(getRSSI());
}

int WiFiManager::rssiToQuality(int rssi) const {
    // Convert RSSI to quality percentage
    // RSSI typically ranges from -100 (worst) to -50 (best)
    int quality = 0;
    
    if (rssi <= -100) {
        quality = 0;
    } else if (rssi >= -50) {
        quality = 100;
    } else {
        // Linear mapping: -100 dBm = 0%, -50 dBm = 100%
        quality = 2 * (rssi + 100);
    }
    
    return quality;
}

void WiFiManager::disconnect() {
    if (isConnected()) {
        WiFi.disconnect();
        state = DISCONNECTED;
        Serial.println("WiFi disconnected");
    }
}

void WiFiManager::printStatus() const {
    Serial.println("╔════════════════════════════════╗");
    Serial.println("║   WiFi Status                  ║");
    Serial.println("╠════════════════════════════════╣");
    Serial.printf("║ SSID: %-24s ║\n", ssid.c_str());
    
    switch (state) {
        case DISCONNECTED:
            Serial.println("║ State: Disconnected            ║");
            break;
        case CONNECTING:
            Serial.println("║ State: Connecting...           ║");
            break;
        case CONNECTED:
            Serial.println("║ State: Connected               ║");
            Serial.printf("║ IP Address: %-18s ║\n", getLocalIP().c_str());
            Serial.printf("║ Signal: %3d dBm (%-3d%%)         ║\n", getRSSI(), getSignalQuality());
            break;
        case FAILED:
            Serial.println("║ State: Connection Failed       ║");
            break;
    }
    
    Serial.printf("║ Attempts: %-20d ║\n", connectionAttempts);
    Serial.println("╚════════════════════════════════╝");
}
