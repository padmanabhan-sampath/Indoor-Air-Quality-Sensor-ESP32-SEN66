#include <Arduino.h>
#include <WiFi.h>

// Increase MQTT packet size before including PubSubClient
#define MQTT_MAX_PACKET_SIZE 2048

#include <PubSubClient.h>

// Manager includes
#include "rgb_led_manager.h"
#include "config.h"
#include "device_info.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "display_manager.h"
#include "sensor_manager.h"

// Manager instances
DeviceInfo deviceInfo;
DisplayManager displayManager;
SensorManager sensorManager;

// Helper function to print byte array (deprecated - moved to SensorManager)
void print_byte_array(uint8_t* array, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        Serial.print(array[i], HEX);
        if (i < len - 1) {
            Serial.print(" ");
        }
    }
}

// make sure that we use the proper definition of NO_ERROR
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

// Simple state management
typedef enum {
    STATE_INIT,
    STATE_WIFI_CONNECTING,
    STATE_WIFI_CONNECTED,
    STATE_MQTT_CONNECTING,
    STATE_RUNNING,
    STATE_ERROR
} system_state_t;

// Global manager instances
static WiFiManager wifiManager;
static WiFiClient wifiClient;
static MQTTManager mqttManager(wifiClient, deviceInfo);
static system_state_t systemState = STATE_INIT;
static system_state_t lastSystemState = STATE_INIT; // Track state changes
static unsigned long lastSensorRead = 0;
static unsigned long lastReconnectAttempt = 0;
static unsigned long lastHeartbeat = 0;
static unsigned long lastDisplayUpdate = 0;
static SensorData sensorData = {0};
static bool sensorsDisplayed = false; // Track if we've shown sensor data
static int reconnectAttempts = 0; // Count reconnection attempts

// LED and connectivity functions
void updateLEDStatus() {
    switch (systemState) {
        case STATE_INIT:
        case STATE_WIFI_CONNECTING:
        case STATE_MQTT_CONNECTING:
            ledManager.setStatus(LED_STATUS_CONNECTING);
            break;
        case STATE_RUNNING:
            ledManager.setStatus(LED_STATUS_OK);
            break;
        case STATE_ERROR:
            ledManager.setStatus(LED_STATUS_ERROR);
            break;
        default:
            ledManager.setStatus(LED_STATUS_OFF);
            break;
    }
}

void connectWiFi() {
    // Check if already connected
    if (wifiManager.isConnected()) {
        systemState = STATE_WIFI_CONNECTED;
        reconnectAttempts = 0; // Reset counter on success
        
        // Use appropriate display based on whether sensors are showing
        if (sensorsDisplayed) {
            displayManager.showStatusMessage("WiFi OK", GC9A01A_GREEN);
            delay(1000);
        } else {
            displayManager.showInitProgress(2, "WiFi connected");
        }
        return;
    }
    
    systemState = STATE_WIFI_CONNECTING;
    reconnectAttempts++;
    
    // Show status based on context
    if (sensorsDisplayed) {
        // Don't overwrite sensor display, just show status at bottom
        char msg[40];
        snprintf(msg, sizeof(msg), "WiFi reconnect %d...", reconnectAttempts);
        displayManager.showStatusMessage(msg, GC9A01A_YELLOW);
    } else {
        displayManager.showInitProgress(2, "Connecting to WiFi...");
    }
    
    // Attempt connection using WiFiManager
    if (wifiManager.connect()) {
        systemState = STATE_WIFI_CONNECTED;
        reconnectAttempts = 0; // Reset counter on success
        
        if (sensorsDisplayed) {
            displayManager.showStatusMessage("WiFi OK", GC9A01A_GREEN);
            delay(1000);
            // Clear status message so it doesn't persist
            displayManager.showStatusMessage("", GC9A01A_BLACK);
        } else {
            displayManager.showInitProgress(2, "WiFi connected");
            delay(1000);
        }
        
        // Print status for debugging
        wifiManager.printStatus();
    } else {
        systemState = STATE_ERROR;
        
        if (sensorsDisplayed) {
            char msg[40];
            snprintf(msg, sizeof(msg), "WiFi fail (try %d)", reconnectAttempts);
            displayManager.showStatusMessage(msg, GC9A01A_RED);
        } else {
            displayManager.showInitProgress(2, "WiFi failed!");
        }
        delay(2000);
    }
}

void connectMQTT() {
    // Check if already connected
    if (mqttManager.isConnected()) {
        systemState = STATE_RUNNING;
        reconnectAttempts = 0; // Reset counter on success
        
        // Use appropriate display based on whether sensors are showing
        if (sensorsDisplayed) {
            displayManager.showStatusMessage("MQTT OK", GC9A01A_GREEN);
            delay(1000);
            // Clear status message so it doesn't persist
            displayManager.showStatusMessage("", GC9A01A_BLACK);
        } else {
            displayManager.showInitProgress(3, "MQTT connected");
        }
        return;
    }
    
    systemState = STATE_MQTT_CONNECTING;
    reconnectAttempts++;
    
    // Show status based on context
    if (sensorsDisplayed) {
        // Don't overwrite sensor display, just show status at bottom
        char msg[40];
        snprintf(msg, sizeof(msg), "MQTT reconnect %d...", reconnectAttempts);
        displayManager.showStatusMessage(msg, GC9A01A_YELLOW);
    } else {
        displayManager.showInitProgress(3, "Connecting MQTT...");
    }
    
    // Attempt connection using MQTTManager
    if (mqttManager.connect()) {
        systemState = STATE_RUNNING;
        reconnectAttempts = 0; // Reset counter on success
        
        if (sensorsDisplayed) {
            displayManager.showStatusMessage("MQTT OK", GC9A01A_GREEN);
            delay(1000);
            // Clear status message so it doesn't persist
            displayManager.showStatusMessage("", GC9A01A_BLACK);
        } else {
            displayManager.showInitProgress(4, "System ready!");
            delay(1500);
        }
    } else {
        systemState = STATE_ERROR;
        
        if (sensorsDisplayed) {
            char msg[40];
            snprintf(msg, sizeof(msg), "MQTT fail (try %d)", reconnectAttempts);
            displayManager.showStatusMessage(msg, GC9A01A_RED);
        } else {
            displayManager.showInitProgress(3, "MQTT failed!");
        }
        delay(2000);
    }
}

void setup() {
    // Initialize Serial - use hardware serial for ESP32-C6
    Serial.begin(115200);
    
    // Wait for Serial to be ready
    unsigned long serialTimeout = millis() + 2000; // 2 second timeout
    while (!Serial && millis() < serialTimeout) {
        delay(10);
    }

    //Setinng ALS sensor LED OFF
    pinMode(ALS_LED_PIN, OUTPUT);
    digitalWrite(ALS_LED_PIN, LOW);
    
    delay(100);
    Serial.println();
    Serial.println();
    
    Serial.println("=== ESP32 IAQ Sensor Starting ===");
    Serial.printf("Free heap: %d bytes\n", ESP.getFreeHeap());
    Serial.printf("Chip Model: %s\n", ESP.getChipModel());
    Serial.printf("Chip Revision: %d\n", ESP.getChipRevision());
    Serial.printf("Flash Size: %d MB\n", ESP.getFlashChipSize() / (1024 * 1024));
    
    // Initialize WiFi Manager (sets WiFi mode internally)
    wifiManager.init(WIFI_SSID, WIFI_PASSWORD);
    
    // Generate unique device identifiers from MAC address
    deviceInfo.init();
    
    // Initialize LED manager
    ledManager.init();
    ledManager.setBrightness(10); // Reduced from 50 to 10 for lower brightness
    // Don't start task - we'll update manually
    
    // Initialize GC9A01A display
    Serial.println("Initializing display...");
    displayManager.init();
    displayManager.showInitProgress(0, "Display ready");
    delay(1000);
    
    // Initialize SEN66 sensor
    Serial.println("Initializing SEN66 sensor...");
    displayManager.showInitProgress(1, "Reading SEN66...");
    
    if (!sensorManager.init()) {
        Serial.println("Failed to initialize SEN66 sensor!");
        displayManager.showInitProgress(1, "Sensor failed!");
        ledManager.setStatus(LED_STATUS_ERROR);
        delay(2000);
        // Continue anyway - we can still show system status
    } else {
        Serial.println("✓ SEN66 sensor initialized");
        displayManager.showInitProgress(1, "Sensor ready");
        delay(1000);
    }
    
    // Initialize WiFi - show progress on display
    Serial.println("Connecting to WiFi...");
    displayManager.showInitProgress(2, "Connecting to WiFi...");
    
    // Set display manager for MQTT manager
    mqttManager.setDisplayManager(&displayManager);
    
    // Initialize MQTT Manager
    mqttManager.init();
    
    Serial.println("Initialization complete");
}

void loop() {
    unsigned long currentTime = millis();
    
    // Update LED status
    updateLEDStatus();
    ledManager.update(); // Update LED if not using task
    
    // State machine for connection management
    switch (systemState) {
        case STATE_INIT:
            Serial.println("State: INIT - Starting WiFi connection");
            connectWiFi();
            break;
            
        case STATE_WIFI_CONNECTING:
            // WiFi connection is handled in connectWiFi()
            Serial.print(".");
            break;
            
        case STATE_WIFI_CONNECTED:
            Serial.println("State: WIFI_CONNECTED - Starting MQTT connection");
            connectMQTT();
            break;
            
        case STATE_MQTT_CONNECTING:
            // MQTT connection is handled in connectMQTT()
            Serial.print(":");
            break;
            
        case STATE_RUNNING:
            // Check WiFi connection using WiFiManager
            if (!wifiManager.isConnected()) {
                systemState = STATE_INIT;
                Serial.println("WiFi disconnected, reconnecting...");
                // Show reconnection status without overwriting sensor display
                if (sensorsDisplayed) {
                    displayManager.showStatusMessage("WiFi lost!", GC9A01A_RED);
                    delay(1000);
                }
                break;
            }
            
            // Check MQTT connection using MQTTManager
            if (!mqttManager.isConnected()) {
                systemState = STATE_WIFI_CONNECTED;
                Serial.println("MQTT disconnected, reconnecting...");
                // Show reconnection status without overwriting sensor display
                if (sensorsDisplayed) {
                    displayManager.showStatusMessage("MQTT lost!", GC9A01A_RED);
                    delay(1000);
                }
                break;
            }
            
            // Read and publish sensor data
            if (currentTime - lastSensorRead >= SENSOR_READ_INTERVAL) {
                Serial.println("Reading sensor data...");
                if (sensorManager.read(sensorData)) {
                    sensorManager.printData(sensorData);
                    mqttManager.publishSensorData(sensorData);
                } else {
                    Serial.println("Failed to read sensor data");
                }
                lastSensorRead = currentTime;
            }
            
            // Update display with sensor data
            if (currentTime - lastDisplayUpdate >= DISPLAY_UPDATE_INTERVAL) {
                if (sensorData.valid) {
                    // Convert SensorData to SensorDisplayData
                    SensorDisplayData displayData;
                    displayData.pm1p0 = sensorData.pm1p0;
                    displayData.pm2p5 = sensorData.pm2p5;
                    displayData.pm4p0 = sensorData.pm4p0;
                    displayData.pm10p0 = sensorData.pm10p0;
                    displayData.humidity = sensorData.humidity;
                    displayData.temperature = sensorData.temperature;
                    displayData.vocIndex = sensorData.vocIndex;
                    displayData.noxIndex = sensorData.noxIndex;
                    displayData.co2 = sensorData.co2;
                    displayData.wifiConnected = wifiManager.isConnected();
                    displayData.mqttConnected = mqttManager.isConnected();
                    
                    // Use compact single-screen display
                    displayManager.showSensorDataCompact(displayData);
                    sensorsDisplayed = true; // Mark that sensor display is active
                }
                lastDisplayUpdate = currentTime;
            }
            
            // Keep MQTT alive
            mqttManager.loop();
            break;
            
        case STATE_ERROR:
            // Wait before retry
            if (currentTime - lastReconnectAttempt >= RECONNECT_INTERVAL) {
                systemState = STATE_INIT;
                lastReconnectAttempt = currentTime;
                Serial.println("Retrying connection...");
            }
            break;
    }
    
    delay(100); // Small delay to prevent watchdog
    
    // Heartbeat message to show system is running
    if (currentTime - lastHeartbeat >= HEARTBEAT_INTERVAL) {
        Serial.printf("Heartbeat - State: %d, Free Heap: %d, Uptime: %lu seconds\n", 
                     systemState, ESP.getFreeHeap(), millis() / 1000);
        lastHeartbeat = currentTime;
    }
}

