#ifndef DEVICE_INFO_H
#define DEVICE_INFO_H

#include <Arduino.h>

/**
 * @brief Manages unique device identification based on ESP32 MAC address
 * 
 * This class generates unique identifiers for the device that are used for:
 * - MQTT client identification
 * - Home Assistant device registration
 * - Friendly device naming
 * 
 * The IDs are generated from the device's MAC address, ensuring uniqueness
 * across multiple IAQ sensors in the same network.
 */
class DeviceInfo {
public:
    DeviceInfo();
    
    /**
     * @brief Initialize device info by reading MAC address and generating IDs
     * Must be called after WiFi.mode() is set
     */
    void init();
    
    /**
     * @brief Get the unique device ID (e.g., "iaq_device_a1b2c3d4")
     * Used in MQTT topics and Home Assistant entity IDs
     */
    String getDeviceId() const { return deviceId; }
    
    /**
     * @brief Get the friendly device name (e.g., "IAQ Sensor A1B2")
     * Used in Home Assistant UI
     */
    String getDeviceName() const { return deviceName; }
    
    /**
     * @brief Get the MQTT client ID (e.g., "esp32_iaq_device_a1b2c3d4")
     * Used for MQTT broker connection
     */
    String getMqttClientId() const { return mqttClientId; }
    
    /**
     * @brief Get the full MAC address (e.g., "AA:BB:CC:DD:EE:FF")
     */
    String getMacAddress() const { return macAddress; }
    
    /**
     * @brief Print all device information to Serial
     */
    void printInfo() const;

private:
    String deviceId;        // Unique device identifier
    String deviceName;      // Friendly device name
    String mqttClientId;    // MQTT client identifier
    String macAddress;      // Full MAC address
    
    /**
     * @brief Generate all IDs from the device's MAC address
     */
    void generateFromMAC();
};

#endif // DEVICE_INFO_H
