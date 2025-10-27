#include <Arduino.h>
#include "display_manager.h"
#include "config.h"

/**
 * Display Test Harness - WiFi/MQTT Reconnection Scenario
 * 
 * This test demonstrates:
 * 1. Initialization progress screen
 * 2. Sensor data display
 * 3. WiFi/MQTT disconnection scenarios with status messages
 * 4. Reconnection without overwriting sensor data
 * 
 * Build and upload:
 *   pio run -e display_test -t upload
 *   pio device monitor -e display_test
 */

DisplayManager displayManager;

void setup() {
    Serial.begin(115200);
    delay(100);
    
    Serial.println("\n=== Display Test: WiFi/MQTT Reconnection ===");
    
    // Initialize display
    displayManager.init();
    Serial.println("Display initialized");
    
    // Test initialization progress sequence
    Serial.println("\n--- Phase 1: Initialization ---");
    
    displayManager.showInitProgress(0, "Configuring display...");
    delay(1000);
    
    displayManager.showInitProgress(1, "Reading SEN66 sensor...");
    delay(1000);
    
    displayManager.showInitProgress(2, "Connecting to WiFi...");
    delay(1500);
    
    displayManager.showInitProgress(3, "Connecting MQTT...");
    delay(1500);
    
    displayManager.showInitProgress(4, "Ready!");
    delay(2000);
    
    Serial.println("--- Initialization Complete ---\n");
}

void loop() {
    // Phase 2: Show sensor data
    Serial.println("=== Phase 2: Normal Operation ===");
    Serial.println("Showing sensor data...");
    
    SensorDisplayData sensorData;
    sensorData.pm1p0 = 8.5;
    sensorData.pm2p5 = 12.3;
    sensorData.pm4p0 = 15.8;
    sensorData.pm10p0 = 18.6;
    sensorData.temperature = 22.5;
    sensorData.humidity = 45.0;
    sensorData.co2 = 420;
    sensorData.vocIndex = 85.0;
    sensorData.noxIndex = 40.0;
    sensorData.wifiConnected = true;
    sensorData.mqttConnected = true;
    
    // Show sensor data multiple times to establish it
    for (int i = 0; i < 3; i++) {
        displayManager.showSensorDataCompact(sensorData);
        delay(2000);
    }
    
    // Phase 3: Simulate WiFi disconnection
    Serial.println("\n=== Phase 3: WiFi Disconnection ===");
    sensorData.wifiConnected = false;
    displayManager.showSensorDataCompact(sensorData);
    delay(1000);
    
    // Show WiFi reconnection attempts with status messages
    Serial.println("WiFi reconnection attempts...");
    for (int retry = 1; retry <= 3; retry++) {
        char msg[50];
        snprintf(msg, sizeof(msg), "WiFi retry %d/3...", retry);
        displayManager.showStatusMessage(msg, GC9A01A_YELLOW);
        delay(2000);
        
        // Update sensor data to show it's not overwritten
        sensorData.pm2p5 += 0.2;
        sensorData.temperature += 0.1;
        displayManager.showSensorDataCompact(sensorData);
        delay(1000);
    }
    
    // WiFi reconnected
    Serial.println("WiFi reconnected!");
    displayManager.showStatusMessage("WiFi connected!", GC9A01A_GREEN);
    sensorData.wifiConnected = true;
    delay(2000);
    
    // Clear status message and show sensor data
    displayManager.showStatusMessage("", GC9A01A_BLACK);  // Clear the status message
    displayManager.showSensorDataCompact(sensorData);
    delay(2000);
    
    // Phase 4: Simulate MQTT disconnection
    Serial.println("\n=== Phase 4: MQTT Disconnection ===");
    sensorData.mqttConnected = false;
    displayManager.showSensorDataCompact(sensorData);
    delay(1000);
    
    // Show MQTT reconnection attempts
    Serial.println("MQTT reconnection attempts...");
    for (int retry = 1; retry <= 5; retry++) {
        char msg[50];
        snprintf(msg, sizeof(msg), "MQTT retry %d/5...", retry);
        displayManager.showStatusMessage(msg, GC9A01A_YELLOW);
        delay(2000);
        
        // Update sensor data to show it's not overwritten
        sensorData.co2 += 5;
        sensorData.humidity += 0.5;
        displayManager.showSensorDataCompact(sensorData);
        delay(1000);
    }
    
    // MQTT reconnected
    Serial.println("MQTT reconnected!");
    displayManager.showStatusMessage("MQTT connected!", GC9A01A_GREEN);
    sensorData.mqttConnected = true;
    delay(2000);
    
    // Clear status message and show sensor data
    displayManager.showStatusMessage("", GC9A01A_BLACK);  // Clear the status message
    displayManager.showSensorDataCompact(sensorData);
    delay(2000);
    
    // Phase 5: Both disconnect
    Serial.println("\n=== Phase 5: Both Disconnect ===");
    sensorData.wifiConnected = false;
    sensorData.mqttConnected = false;
    displayManager.showSensorDataCompact(sensorData);
    delay(1000);
    
    displayManager.showStatusMessage("Connection lost!", GC9A01A_RED);
    delay(3000);
    
    displayManager.showStatusMessage("Reconnecting...", GC9A01A_YELLOW);
    delay(2000);
    
    // Both reconnect
    Serial.println("Both reconnected!");
    displayManager.showStatusMessage("All systems online", GC9A01A_GREEN);
    sensorData.wifiConnected = true;
    sensorData.mqttConnected = true;
    delay(2000);
    
    // Clear status message and show sensor data
    displayManager.showStatusMessage("", GC9A01A_BLACK);  // Clear the status message
    displayManager.showSensorDataCompact(sensorData);
    delay(3000);
    
    Serial.println("\n=== Test Complete - Restarting ===\n");
    delay(3000);
}
