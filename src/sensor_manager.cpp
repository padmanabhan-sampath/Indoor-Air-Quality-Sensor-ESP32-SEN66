#include "sensor_manager.h"

// make sure that we use the proper definition of NO_ERROR
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

SensorManager::SensorManager() : initialized(false), error(0) {
}

bool SensorManager::init() {
    Serial.println("╔════════════════════════════════╗");
    Serial.println("║   Initializing SEN66 Sensor    ║");
    Serial.println("╚════════════════════════════════╝");
    
    // Initialize I2C
    Wire.begin(I2C_SDA, I2C_SCL);
    sensor.begin(Wire, SEN66_I2C_ADDR_6B);

    // Reset sensor
    error = sensor.deviceReset();
    if (error != NO_ERROR) {
        Serial.print("✗ Error in deviceReset(): ");
        errorToString(error, errorMessage, sizeof(errorMessage));
        Serial.println(errorMessage);
        initialized = false;
        return false;
    }
    
    delay(1200); // Wait for sensor to reset
    
    // Get and print serial number
    int8_t serialNumber[32] = {0};
    error = sensor.getSerialNumber(serialNumber, 32);
    if (error != NO_ERROR) {
        Serial.print("✗ Error in getSerialNumber(): ");
        errorToString(error, errorMessage, sizeof(errorMessage));
        Serial.println(errorMessage);
    } else {
        Serial.print("Serial Number: ");
        printByteArray((uint8_t*)serialNumber, 32);
        Serial.println();
    }
    
    // Start continuous measurement
    error = sensor.startContinuousMeasurement();
    if (error != NO_ERROR) {
        Serial.print("✗ Error in startContinuousMeasurement(): ");
        errorToString(error, errorMessage, sizeof(errorMessage));
        Serial.println(errorMessage);
        initialized = false;
        return false;
    }
    
    Serial.println("✓ SEN66 sensor initialized successfully");
    initialized = true;
    return true;
}

bool SensorManager::read(SensorData& reading) {
    if (!initialized) {
        Serial.println("⚠ Sensor not initialized!");
        reading.valid = false;
        return false;
    }
    
    error = sensor.readMeasuredValues(
        reading.pm1p0, reading.pm2p5, reading.pm4p0,
        reading.pm10p0, reading.humidity, reading.temperature,
        reading.vocIndex, reading.noxIndex, reading.co2
    );
    
    if (error != NO_ERROR) {
        Serial.print("✗ Error reading sensor values: ");
        errorToString(error, errorMessage, sizeof(errorMessage));
        Serial.println(errorMessage);
        reading.valid = false;
        return false;
    }
    
    reading.valid = true;
    return true;
}

void SensorManager::printData(const SensorData& reading) {
    if (!reading.valid) {
        Serial.println("⚠ Sensor data invalid!");
        return;
    }
    
    Serial.println("╔════════════════════════════════════════╗");
    Serial.println("║        SEN66 Sensor Readings          ║");
    Serial.println("╠════════════════════════════════════════╣");
    Serial.printf("║ PM1.0:        %6.2f µg/m³            ║\n", reading.pm1p0);
    Serial.printf("║ PM2.5:        %6.2f µg/m³            ║\n", reading.pm2p5);
    Serial.printf("║ PM4.0:        %6.2f µg/m³            ║\n", reading.pm4p0);
    Serial.printf("║ PM10.0:       %6.2f µg/m³            ║\n", reading.pm10p0);
    Serial.println("╠════════════════════════════════════════╣");
    Serial.printf("║ Temperature:  %6.2f °C              ║\n", reading.temperature);
    Serial.printf("║ Humidity:     %6.2f %%               ║\n", reading.humidity);
    Serial.println("╠════════════════════════════════════════╣");
    Serial.printf("║ VOC Index:    %6.2f                  ║\n", reading.vocIndex);
    Serial.printf("║ NOx Index:    %6.2f                  ║\n", reading.noxIndex);
    Serial.printf("║ CO2:          %6d ppm               ║\n", reading.co2);
    Serial.println("╚════════════════════════════════════════╝");
}

bool SensorManager::getSerialNumber(uint8_t* buffer, size_t size) {
    if (!initialized) {
        return false;
    }
    
    error = sensor.getSerialNumber((int8_t*)buffer, size);
    if (error != NO_ERROR) {
        errorToString(error, errorMessage, sizeof(errorMessage));
        Serial.println(errorMessage);
        return false;
    }
    
    return true;
}

void SensorManager::printByteArray(uint8_t* array, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        Serial.print(array[i], HEX);
        if (i < len - 1) {
            Serial.print(" ");
        }
    }
}
