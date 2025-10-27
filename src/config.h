#ifndef CONFIG_H
#define CONFIG_H

/**
 * Main Configuration File
 * 
 * This file contains hardware pins and timing configurations.
 * Sensitive credentials (WiFi/MQTT) are in config_private.h
 * 
 * If config_private.h doesn't exist, copy config_template.h:
 *   cp src/config_template.h src/config_private.h
 * Then edit config_private.h with your credentials.
 */

// Include private credentials (WiFi SSID/Password, MQTT credentials)
// This file is in .gitignore and won't be committed to version control
#include "config_private.h"

// MQTT Buffer Configuration
#define MQTT_BUFFER_SIZE    2048

// SEN66 I2C Configuration
#define I2C_SDA             21
#define I2C_SCL             22

// GC9A01A Display Pins
#define TFT_SDA             23
#define TFT_SCL             18
#define TFT_DC              2
#define TFT_CS              15
#define TFT_RST             5
#define TFT_BL              3

// RGB LED Configuration
#define LED_PIN             48
#define NUM_LEDS            1

// ALS sensor Configuration
#define ALS_SDA             21
#define ALS_SCL             22
#define ALS_LED_PIN         4

// Timing Configuration (in milliseconds)
#define SENSOR_READ_INTERVAL    30000  // 30 seconds - how often to read sensor
#define RECONNECT_INTERVAL      5000   // 5 seconds - retry delay for connections
#define HEARTBEAT_INTERVAL      10000  // 10 seconds - status heartbeat
#define DISPLAY_UPDATE_INTERVAL 3000   // 3 seconds - display refresh rate

// WiFi Connection
#define WIFI_CONNECT_TIMEOUT    20     // Max attempts for WiFi connection
#define WIFI_CONNECT_DELAY      500    // Delay between WiFi connection attempts (ms)

// MQTT Connection  
#define MQTT_KEEPALIVE_SECONDS  60     // MQTT keep-alive interval (seconds)

#endif // CONFIG_H
