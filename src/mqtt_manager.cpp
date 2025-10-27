#include "mqtt_manager.h"
#include "display_manager.h"

// Static instance for callback
static MQTTManager* mqttManagerInstance = nullptr;

MQTTManager::MQTTManager(WiFiClient& wifiClient, DeviceInfo& deviceInfo)
    : mqttClient(wifiClient), deviceInfo(deviceInfo), displayManager(nullptr) {
    mqttManagerInstance = this;
}

void MQTTManager::init() {
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(messageCallback);
    mqttClient.setKeepAlive(MQTT_KEEPALIVE_SECONDS);
    mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
    
    Serial.println("╔════════════════════════════════╗");
    Serial.println("║   MQTT Configuration           ║");
    Serial.println("╠════════════════════════════════╣");
    Serial.printf("║ Broker:       %-16s ║\n", MQTT_BROKER);
    Serial.printf("║ Port:         %-16d ║\n", MQTT_PORT);
    Serial.printf("║ Buffer Size:  %-16d ║\n", MQTT_BUFFER_SIZE);
    Serial.printf("║ Keep Alive:   %-16d ║\n", MQTT_KEEPALIVE_SECONDS);
    Serial.println("╚════════════════════════════════╝");
}

bool MQTTManager::connect() {
    if (mqttClient.connected()) {
        return true;
    }
    
    Serial.print("Connecting to MQTT broker: ");
    Serial.println(MQTT_BROKER);
    Serial.printf("MQTT Client ID: %s\n", deviceInfo.getMqttClientId().c_str());
    Serial.printf("Device ID: %s\n", deviceInfo.getDeviceId().c_str());
    Serial.printf("Device Name: %s\n", deviceInfo.getDeviceName().c_str());
    
    // Attempt connection
    if (mqttClient.connect(deviceInfo.getMqttClientId().c_str(), 
                          MQTT_USERNAME, MQTT_PASSWORD)) {
        Serial.println("✓ MQTT connected successfully!");
        Serial.printf("MQTT Client State: %d\n", mqttClient.state());
        
        // Test basic MQTT publishing
        publishTestMessage();
        
        // Wait before config
        delay(1000);
        
        // Publish Home Assistant auto-discovery configuration
        Serial.println("Publishing auto-discovery config...");
        publishAutoDiscoveryConfig();
        
        return true;
    } else {
        Serial.print("✗ MQTT connection failed, error code: ");
        Serial.println(mqttClient.state());
        Serial.println("Error codes: -4=conn timeout, -3=conn lost, -2=conn failed, -1=disconnected, 0=connected");
        
        return false;
    }
}

bool MQTTManager::isConnected() {
    return mqttClient.connected();
}

void MQTTManager::loop() {
    mqttClient.loop();
}

int MQTTManager::getState() {
    return mqttClient.state();
}

void MQTTManager::setDisplayManager(DisplayManager* display) {
    displayManager = display;
}

void MQTTManager::publishTestMessage() {
    if (!mqttClient.connected()) {
        return;
    }
    
    // Test with a simple message first
    String testTopic = "homeassistant/sensor/test_device/state";
    String testPayload = "{\"value\":123.45}";
    
    Serial.println("Publishing test message...");
    Serial.println("Test topic: " + testTopic);
    Serial.println("Test payload: " + testPayload);
    
    if (mqttClient.publish(testTopic.c_str(), testPayload.c_str())) {
        Serial.println("✓ Test message published successfully");
    } else {
        Serial.println("✗ Test message failed");
        Serial.println("MQTT state: " + String(mqttClient.state()));
    }
    
    // Also test if we can subscribe to a topic
    String subTopic = "homeassistant/status";
    if (mqttClient.subscribe(subTopic.c_str())) {
        Serial.println("✓ Subscribed to " + subTopic);
    } else {
        Serial.println("✗ Failed to subscribe to " + subTopic);
    }
}

void MQTTManager::publishAutoDiscoveryConfig() {
    if (!mqttClient.connected()) {
        Serial.println("MQTT not connected, skipping auto-discovery");
        return;
    }
    
    Serial.println("Publishing Home Assistant auto-discovery configs...");
    Serial.println("Device ID: " + deviceInfo.getDeviceId());
    Serial.println("Device Name: " + deviceInfo.getDeviceName());
    
    // Sensor configurations
    struct {
        const char* metric;
        const char* name;
        const char* unit;
        const char* device_class;
    } sensors[] = {
        {"pm1_0", "PM1.0", "µg/m³", "pm1"},
        {"pm2_5", "PM2.5", "µg/m³", "pm25"},
        {"pm4_0", "PM4.0", "µg/m³", NULL},
        {"pm10_0", "PM10.0", "µg/m³", "pm10"},
        {"temperature", "Temperature", "°C", "temperature"},
        {"humidity", "Humidity", "%", "humidity"},
        {"voc_index", "VOC Index", NULL, "aqi"},
        {"nox_index", "NOx Index", NULL, "aqi"},
        {"co2", "CO₂", "ppm", "carbon_dioxide"}
    };
    
    int successCount = 0;
    int failCount = 0;
    
    for (int i = 0; i < 9; i++) {
        // Check connection before each publish
        if (!mqttClient.connected()) {
            Serial.println("MQTT disconnected during config publish!");
            break;
        }
        
        if (publishSensorConfig(sensors[i].metric, sensors[i].name, 
                               sensors[i].unit, sensors[i].device_class)) {
            successCount++;
        } else {
            failCount++;
        }
        
        // Call loop to keep connection alive
        mqttClient.loop();
        delay(300); // Delay between publishes to avoid overwhelming broker
    }
    
    Serial.printf("Auto-discovery config publish complete: %d/%d successful, %d failed\n", 
                  successCount, successCount + failCount, failCount);
}

bool MQTTManager::publishSensorConfig(const char* metric, const char* name, 
                                     const char* unit, const char* deviceClass) {
    // Build topics
    String configTopic = String("homeassistant/sensor/") + deviceInfo.getDeviceId() + "_" + metric + "/config";
    String stateTopic = String("homeassistant/sensor/") + deviceInfo.getDeviceId() + "_" + metric + "/state";
    
    // Build JSON config payload
    String config = "{";
    config += "\"state_topic\":\"" + stateTopic + "\",";
    config += "\"unique_id\":\"" + deviceInfo.getDeviceId() + "_" + String(metric) + "\",";
    config += "\"device\":{";
    config += "\"identifiers\":[\"" + deviceInfo.getDeviceId() + "\"],";
    config += "\"manufacturer\":\"Sensirion\",";
    config += "\"model\":\"SEN66 Multi-Sensor\",";
    config += "\"name\":\"" + deviceInfo.getDeviceName() + "\"";
    config += "},";
    config += "\"name\":\"" + String(name) + "\",";
    config += "\"value_template\":\"{{ value_json.value }}\",";
    
    if (unit != NULL) {
        config += "\"unit_of_measurement\":\"" + String(unit) + "\",";
    }
    
    if (deviceClass != NULL) {
        config += "\"device_class\":\"" + String(deviceClass) + "\",";
    }
    
    config += "\"state_class\":\"measurement\"";
    config += "}";
    
    Serial.printf("Publishing config for %s (%d bytes)\n", metric, config.length());
    
    bool success = mqttClient.publish(configTopic.c_str(), config.c_str(), true); // retained=true
    
    if (success) {
        Serial.printf("✓ Published %s config\n", metric);
    } else {
        Serial.printf("✗ Failed to publish %s config (state: %d)\n", metric, mqttClient.state());
    }
    
    return success;
}

void MQTTManager::publishSensorData(const SensorData& data) {
    if (!mqttClient.connected()) {
        Serial.println("MQTT not connected, skipping sensor publish");
        return;
    }
    
    // Only publish if we have valid sensor data
    if (!data.valid) {
        Serial.println("Cannot publish - sensor data invalid");
        return;
    }
    
    // Publish each metric as a separate MQTT topic
    struct {
        const char* metric;
        float value;
    } sensorValues[] = {
        {"pm1_0", data.pm1p0},
        {"pm2_5", data.pm2p5},
        {"pm4_0", data.pm4p0},
        {"pm10_0", data.pm10p0},
        {"temperature", data.temperature},
        {"humidity", data.humidity},
        {"voc_index", data.vocIndex},
        {"nox_index", data.noxIndex},
        {"co2", (float)data.co2}
    };
    
    Serial.println("Publishing sensor data for device: " + deviceInfo.getDeviceId());
    
    int successCount = 0;
    
    for (int i = 0; i < 9; i++) {
        // Check connection before each publish
        if (!mqttClient.connected()) {
            Serial.println("MQTT disconnected during sensor publish!");
            break;
        }
        
        // Build topic and payload
        String stateTopic = String("homeassistant/sensor/") + deviceInfo.getDeviceId() + "_" + sensorValues[i].metric + "/state";
        String payload = "{\"value\":" + String(sensorValues[i].value, 2) + "}";
        
        // Call loop to keep connection alive
        mqttClient.loop();
        
        if (mqttClient.publish(stateTopic.c_str(), payload.c_str())) {
            successCount++;
        } else {
            Serial.printf("Failed to publish %s (state: %d)\n", sensorValues[i].metric, mqttClient.state());
        }
        
        delay(50); // Small delay between publishes
    }
    
    Serial.printf("Sensor data publish complete: %d/9 successful\n", successCount);
}

void MQTTManager::messageCallback(char* topic, byte* payload, unsigned int length) {
    Serial.print("Message arrived [");
    Serial.print(topic);
    Serial.print("] ");
    for (unsigned int i = 0; i < length; i++) {
        Serial.print((char)payload[i]);
    }
    Serial.println();
}
