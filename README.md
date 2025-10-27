# ESP32 SEN66 Indoor Air Quality (IAQ) Sensor with Home Assistant Integration

Multi-device indoor air quality monitoring system using ESP32-C6, SEN66 sensor, and GC9A01A round LCD display. Integrates with Home Assistant via MQTT for real-time air quality monitoring.

<p align="center">
   <img src="image.png" alt="ESP32-C6 IAQ Sensor with GC9A01A Display" width="400">
</p>

## Features

- **Comprehensive Air Quality Monitoring**
  - PM1.0, PM2.5, PM4.0, PM10 particulate matter
  - Temperature and Relative Humidity
  - VOC Index (Volatile Organic Compounds)
  - NOx Index (Nitrogen Oxides)
  - CO₂ concentration

- **Home Assistant Integration**
  - Automatic MQTT device discovery
  - Individual sensor entities for each metric
  - Multi-device support with MAC-based unique IDs


## Hardware Requirements

### Main Components
- **ESP32-C6-DevKitC-1** (RISC-V microcontroller)
- **Sensirion SEN66** (Environmental sensor module)
- **GC9A01A** (240x240 round LCD display)

### Pin Configuration

#### GC9A01A Display (SPI)
- TFT_SDA (MOSI): GPIO 23
- TFT_SCL (SCK): GPIO 18
- TFT_DC: GPIO 2
- TFT_CS: GPIO 15
- TFT_RST: GPIO 5
- TFT_BL (Backlight): GPIO 3

#### SEN66 Sensor (I2C)
- I2C_SDA: GPIO 21
- I2C_SCL: GPIO 22

## Software Setup


### **Development Environment**
- **VSCode + PlatformIO** for code development
- **GitHub Copilot** for AI-assisted coding
- **Home Assistant** running on Docker (old laptop)

### Prerequisites
- [PlatformIO](https://platformio.org/) IDE or CLI
- Python 3.x (for PlatformIO)

### Setup

1. **Clone the repository**
   ```bash
   git clone https://github.com/yourusername/iaq_wifi_mqtt.git
   cd iaq_wifi_mqtt
   ```

2. **Configure credentials**
   ```bash
   # Copy the template to create your private config
   cp src/config_template.h src/config_private.h
   
   # Edit config_private.h with your credentials
   # Set your WiFi SSID/password and MQTT broker details
   ```

3. **Edit `src/config_private.h`** with your settings:
   ```cpp
   #define WIFI_SSID           "Your_WiFi_SSID"
   #define WIFI_PASSWORD       "Your_WiFi_Password"
   
   #define MQTT_BROKER         "192.168.1.100"
   #define MQTT_PORT           1883
   #define MQTT_USERNAME       "mqtt_user"
   #define MQTT_PASSWORD       "mqtt_password"
   ```
4. **Edit `src/config.h`** to change pin assignments if needed.


## Home Assistant Integration

### Multi-Device Support
Each device automatically generates unique identifiers based on its MAC address. No manual configuration is needed for running multiple sensors.


### MQTT Broker Setup
Ensure you have an MQTT broker running (Mosquitto, etc.) and accessible from your network.

### Auto-Discovery
The sensor automatically publishes **MQTT discovery messages** on startup, creating these entities:
- `sensor.iaq_sensor_xxxxx_pm2_5`
- `sensor.iaq_sensor_xxxxx_temperature` 
- `sensor.iaq_sensor_xxxxx_humidity`
- `sensor.iaq_sensor_xxxxx_voc_index`
- `sensor.iaq_sensor_xxxxx_nox_index`
- `sensor.iaq_sensor_xxxxx_co2`


### Device Identification
- **Device ID**: Generated from MAC address (e.g., `iaq_sensor_a1b2c3`)
- **Device Name**: Generated from MAC address (e.g., `IAQ Sensor A1B2C3`)


## Project Structure

```
iaq_wifi_mqtt/
├── src/
│   ├── main.cpp                  # Main application
│   ├── config.h                  # Hardware & timing config
│   ├── config_template.h         # Template for credentials
│   ├── config_private.h          # Your credentials (gitignored)
│   ├── device_info.h/cpp         # MAC-based device ID
│   ├── wifi_manager.h/cpp        # WiFi connection
│   ├── mqtt_manager.h/cpp        # MQTT & HA discovery
│   ├── sensor_manager.h/cpp      # SEN66 sensor interface
│   ├── display_manager.h/cpp     # GC9A01A display
│   └── rgb_led_manager.h/cpp     # Status LED
├── test/
│   └── display_test/
│       └── main.cpp              # Display test harness
├── platformio.ini                # PlatformIO configuration
└── README.md
```


### Adding New Sensors
1. Add sensor reading code to `sensor_manager.cpp`
2. Update `SensorData` struct in `sensor_manager.h`
3. Add MQTT publishing in `mqtt_manager.cpp`
4. Update display layout in `display_manager.cpp`



## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.


## Acknowledgments

- Sensirion for SEN66 sensor library
- Adafruit for NeoPixel, GFX, and GC9A01A libraries
- Home Assistant community for MQTT integration patterns
- Code generation using GitHub Copilot
