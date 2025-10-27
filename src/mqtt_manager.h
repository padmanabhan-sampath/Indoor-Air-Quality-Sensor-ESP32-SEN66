#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include "config.h"
#include "device_info.h"
#include "sensor_manager.h"  // For SensorData struct

// Forward declaration
class DisplayManager;

/**
 * @brief Manages MQTT connection and publishing to Home Assistant
 * 
 * This class handles:
 * - MQTT broker connection with auto-reconnect
 * - Home Assistant auto-discovery configuration publishing
 * - Sensor data publishing
 * - Connection state management
 * - Message callbacks
 */
class MQTTManager {
public:
    MQTTManager(WiFiClient& wifiClient, DeviceInfo& deviceInfo);
    
    /**
     * @brief Initialize MQTT client with broker settings
     */
    void init();
    
    /**
     * @brief Attempt to connect to MQTT broker
     * @return true if connected successfully, false otherwise
     */
    bool connect();
    
    /**
     * @brief Check if MQTT client is connected
     */
    bool isConnected();
    
    /**
     * @brief Maintain MQTT connection (must be called regularly in loop)
     */
    void loop();
    
    /**
     * @brief Publish Home Assistant auto-discovery configuration
     * Should be called once after successful MQTT connection
     */
    void publishAutoDiscoveryConfig();
    
    /**
     * @brief Publish sensor data to MQTT topics
     * @param data Sensor data structure containing all measurements
     */
    void publishSensorData(const SensorData& data);
    
    /**
     * @brief Publish a test message to verify MQTT functionality
     */
    void publishTestMessage();
    
    /**
     * @brief Set display manager for status updates
     * @param display Pointer to display manager (optional)
     */
    void setDisplayManager(DisplayManager* display);
    
    /**
     * @brief Get MQTT client state
     * @return Current MQTT client state code
     */
    int getState();

private:
    PubSubClient mqttClient;
    DeviceInfo& deviceInfo;
    DisplayManager* displayManager;
    
    /**
     * @brief MQTT message callback
     */
    static void messageCallback(char* topic, byte* payload, unsigned int length);
    
    /**
     * @brief Build and publish a single sensor configuration
     */
    bool publishSensorConfig(const char* metric, const char* name, 
                            const char* unit, const char* deviceClass);
};

#endif // MQTT_MANAGER_H
