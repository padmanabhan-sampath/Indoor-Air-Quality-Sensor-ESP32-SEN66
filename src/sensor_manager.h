#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Arduino.h>
#include <Wire.h>
#include <SensirionI2cSen66.h>
#include "config.h"

/**
 * @brief Sensor data structure containing all SEN66 readings
 * 
 * This structure is used throughout the system to pass sensor data
 * between modules (sensor, display, MQTT, etc.)
 */
struct SensorData {
    float pm1p0;        // PM1.0 mass concentration (µg/m³)
    float pm2p5;        // PM2.5 mass concentration (µg/m³)
    float pm4p0;        // PM4.0 mass concentration (µg/m³)
    float pm10p0;       // PM10.0 mass concentration (µg/m³)
    float humidity;     // Relative humidity (%)
    float temperature;  // Temperature (°C)
    float vocIndex;     // VOC index (0-500)
    float noxIndex;     // NOx index (0-500)
    uint16_t co2;       // CO2 concentration (ppm)
    bool valid;         // Data validity flag
};

/**
 * @brief Manages SEN66 multi-sensor operations
 * 
 * This class handles:
 * - SEN66 sensor initialization
 * - Continuous measurement mode
 * - Reading all 9 sensor values
 * - Data validation
 * - Error handling
 */
class SensorManager {
public:
    SensorManager();
    
    /**
     * @brief Initialize the SEN66 sensor
     * Must be called in setup() after I2C is configured
     * @return true if initialization successful, false otherwise
     */
    bool init();
    
    /**
     * @brief Read all sensor values
     * @param reading Reference to SensorData structure to fill
     * @return true if read successful, false otherwise
     */
    bool read(SensorData& reading);
    
    /**
     * @brief Print sensor data to Serial in formatted table
     * @param reading SensorData structure containing data to print
     */
    void printData(const SensorData& reading);
    
    /**
     * @brief Get sensor serial number
     * @param buffer Buffer to store serial number
     * @param size Size of buffer
     * @return true if successful, false otherwise
     */
    bool getSerialNumber(uint8_t* buffer, size_t size);
    
    /**
     * @brief Check if sensor is initialized
     * @return true if initialized, false otherwise
     */
    bool isInitialized() const { return initialized; }

private:
    SensirionI2cSen66 sensor;
    bool initialized;
    char errorMessage[64];
    int16_t error;
    
    /**
     * @brief Helper to print byte array (for serial number)
     */
    void printByteArray(uint8_t* array, uint16_t len);
};

#endif // SENSOR_MANAGER_H
