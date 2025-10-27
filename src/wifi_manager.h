#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>

/**
 * @brief Manages WiFi connection state and operations
 * 
 * This class handles:
 * - WiFi connection establishment
 * - Connection monitoring and auto-reconnection
 * - Signal strength monitoring
 * - Connection status reporting
 */
class WiFiManager {
public:
    /**
     * @brief WiFi connection states
     */
    enum ConnectionState {
        DISCONNECTED,
        CONNECTING,
        CONNECTED,
        FAILED
    };

    WiFiManager();
    
    /**
     * @brief Initialize WiFi in station mode
     * @param ssid WiFi network SSID
     * @param password WiFi network password
     */
    void init(const char* ssid, const char* password);
    
    /**
     * @brief Attempt to connect to WiFi network
     * @return true if connected successfully, false otherwise
     */
    bool connect();
    
    /**
     * @brief Check if WiFi is currently connected
     * @return true if connected, false otherwise
     */
    bool isConnected() const;
    
    /**
     * @brief Get current connection state
     * @return Current ConnectionState
     */
    ConnectionState getState() const { return state; }
    
    /**
     * @brief Get local IP address (only valid when connected)
     * @return IP address as String
     */
    String getLocalIP() const;
    
    /**
     * @brief Get WiFi signal strength (RSSI)
     * @return Signal strength in dBm
     */
    int getRSSI() const;
    
    /**
     * @brief Get WiFi signal quality as percentage (0-100%)
     * @return Signal quality percentage
     */
    int getSignalQuality() const;
    
    /**
     * @brief Disconnect from WiFi network
     */
    void disconnect();
    
    /**
     * @brief Get the SSID being connected to
     * @return SSID string
     */
    String getSSID() const { return ssid; }
    
    /**
     * @brief Get connection attempt count
     * @return Number of connection attempts
     */
    int getConnectionAttempts() const { return connectionAttempts; }
    
    /**
     * @brief Print WiFi status information to Serial
     */
    void printStatus() const;

private:
    String ssid;
    String password;
    ConnectionState state;
    int connectionAttempts;
    unsigned long lastConnectionAttempt;
    
    /**
     * @brief Maximum connection attempts before giving up
     */
    static const int MAX_CONNECTION_ATTEMPTS = 20;
    
    /**
     * @brief Delay between connection checks (ms)
     */
    static const int CONNECTION_CHECK_DELAY = 500;
    
    /**
     * @brief Convert RSSI to quality percentage
     * @param rssi Signal strength in dBm
     * @return Quality percentage (0-100)
     */
    int rssiToQuality(int rssi) const;
};

#endif // WIFI_MANAGER_H
