#include "device_info.h"
#include <WiFi.h>

DeviceInfo::DeviceInfo() {
    // Constructor - variables will be initialized in init()
}

void DeviceInfo::init() {
    generateFromMAC();
}

void DeviceInfo::generateFromMAC() {
    // Get the MAC address from WiFi interface
    uint8_t mac[6];
    WiFi.macAddress(mac);
    
    // Store full MAC address as string (format: AA:BB:CC:DD:EE:FF)
    macAddress = WiFi.macAddress();
    
    // Create unique device ID from last 4 bytes of MAC address
    // Format: iaq_device_a1b2c3d4 (using last 4 bytes in hex)
    deviceId = "iaq_device_";
    deviceId += String(mac[2], HEX);
    deviceId += String(mac[3], HEX);
    deviceId += String(mac[4], HEX);
    deviceId += String(mac[5], HEX);
    deviceId.toLowerCase();
    
    // Create friendly device name for Home Assistant UI
    // Format: IAQ Sensor A1B2 (using last 2 bytes in hex, uppercase)
    deviceName = "IAQ Sensor ";
    String lastBytes = String(mac[4], HEX) + String(mac[5], HEX);
    lastBytes.toUpperCase();
    deviceName += lastBytes;
    
    // Create MQTT client ID (must be unique for MQTT broker)
    // Format: esp32_iaq_device_a1b2c3d4
    mqttClientId = "esp32_" + deviceId;
    
    // Print to serial for debugging
    printInfo();
}

void DeviceInfo::printInfo() const {
    Serial.println("╔════════════════════════════════╗");
    Serial.println("║   Device Information           ║");
    Serial.println("╠════════════════════════════════╣");
    Serial.printf("║ MAC Address:  %-16s ║\n", macAddress.c_str());
    Serial.printf("║ Device ID:    %-16s ║\n", deviceId.c_str());
    Serial.printf("║ Device Name:  %-16s ║\n", deviceName.c_str());
    Serial.printf("║ MQTT Client:  %-16s ║\n", mqttClientId.c_str());
    Serial.println("╚════════════════════════════════╝");
}
