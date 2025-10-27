#ifndef CONFIG_PRIVATE_H
#define CONFIG_PRIVATE_H

/**
 * Private Configuration Template
 * 
 * This file contains sensitive credentials that should NOT be committed to version control.
 * 
 * Setup Instructions:
 * 1. Copy this file to config_private.h:
 *    cp src/config_template.h src/config_private.h
 * 
 * 2. Edit config_private.h and fill in your actual credentials
 * 
 * 3. The config_private.h file is already in .gitignore and will not be committed
 */

// ====================================
// WiFi Configuration
// ====================================
// Replace with your WiFi network name and password
#define WIFI_SSID           "Your_WiFi_SSID"
#define WIFI_PASSWORD       "Your_WiFi_Password"

// ====================================
// MQTT Configuration
// ====================================
// Replace with your MQTT broker details
#define MQTT_BROKER         "192.168.1.100"      // MQTT broker IP address
#define MQTT_PORT           1883                 // MQTT broker port (default: 1883)
#define MQTT_USERNAME       "mqtt_user"          // MQTT username (or "" if not used)
#define MQTT_PASSWORD       "mqtt_password"      // MQTT password (or "" if not used)

#endif // CONFIG_PRIVATE_H
