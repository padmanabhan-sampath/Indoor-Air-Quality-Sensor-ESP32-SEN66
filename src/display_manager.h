#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include "config.h"

// Forward declaration - no need to include sensor_manager.h here
// This reduces compile dependencies for display-only testing

/**
 * @brief Extended sensor data structure for display purposes
 * Includes sensor readings plus connection status
 */
struct SensorDisplayData {
    // Sensor readings (same as SensorData)
    float pm1p0;
    float pm2p5;
    float pm4p0;
    float pm10p0;
    float humidity;
    float temperature;
    float vocIndex;
    float noxIndex;
    uint16_t co2;
    // Display-specific fields
    bool wifiConnected;
    bool mqttConnected;
};

/**
 * @brief Manages GC9A01A round LCD display
 * 
 * This class handles:
 * - Display initialization and backlight control
 * - Status screens (WiFi, MQTT, Sensor initialization)
 * - Sensor data visualization with color-coded values
 * - Connection status indicators
 */
class DisplayManager {
public:
    DisplayManager();
    
    /**
     * @brief Initialize the display hardware
     * Sets up SPI communication, backlight, and shows startup screen
     */
    void init();
    
    /**
     * @brief Show initialization progress checklist
     * @param step Current initialization step (0=Display, 1=Sensors, 2=WiFi, 3=MQTT, 4=Ready)
     * @param statusMessage Optional status message to display at bottom (e.g., "WiFi: Connecting...")
     * Step -1 shows all items without any progress
     */
    void showInitProgress(int step, const char* statusMessage = nullptr);
    
    /**
     * @brief Show all sensor data on a single compact screen optimized for circular display
     * Displays: PM2.5 (top), Temp+RH (sides), CO2 (center), PM10+NOx+VOC (bottom)
     * Uses partial updates for flicker-free display
     * @param data Sensor data to display
     */
    void showSensorDataCompact(const SensorDisplayData& data);
    
    /**
     * @brief Show status message in bottom area only (below PM10)
     * Does not clear the entire screen, only updates the status message area
     * Useful for showing WiFi/MQTT connection status without overwriting sensor data
     * @param message Status message to display (e.g., "WiFi connecting...", "MQTT retry 2/5")
     * @param color Text color for the message
     */
    void showStatusMessage(const char* message, uint16_t color = GC9A01A_CYAN);
    
    /**
     * @brief Turn display backlight on or off
     * @param on True to turn on, false to turn off
     */
    void setBacklight(bool on);

private:
    Adafruit_GC9A01A* tft;
    
    /**
     * @brief Get color based on air quality value
     * @param value Current sensor value
     * @param goodThreshold Value below which is considered good (green)
     * @param moderateThreshold Value below which is considered moderate (yellow)
     * @return Color code (green, yellow, or red)
     */
    uint16_t getAirQualityColor(float value, float goodThreshold, float moderateThreshold);
};

#endif // DISPLAY_MANAGER_H
