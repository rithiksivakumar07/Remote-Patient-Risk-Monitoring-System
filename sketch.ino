#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include "SPIFFS.h"

#include <WiFiClientSecure.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_task_wdt.h"
#include "secrets.h"


#define ALERT_PIN 4
#define CONFIRM_BUTTON 27

// Task 4: bed elevation control pins
#define BED_SERVO_PIN 18
#define BED_POT_PIN 35
#define PRESET_10_BUTTON 13
#define PRESET_45_BUTTON 19
#define PRESET_90_BUTTON 23

// Task 5: Smart Dynamic Sampling Rate
#define SAMPLING_POT_PIN 36
#define SAMPLING_MODE_BUTTON 2

#define MQTT_TEST_BUTTON_PIN 15

Servo bedServo;

// Shared OLED status (updated while holding serialMutex)
int currentDosageRate = 0;
const char *currentDosageStatus = "NORMAL";
const char *currentDosageAlertMessage = "SYSTEM NORMAL";
int currentBedAngle = 0;
int targetBedAngle = 0;
const char *bedControlMode = "MANUAL";

// Task 5 shared sampling state
volatile bool automaticSamplingMode = false;
volatile uint32_t activeSamplingIntervalMs = 5000UL;
volatile uint32_t manualSamplingIntervalMs = 5000UL;
volatile bool patientAbnormal = false;
volatile bool environmentAbnormal = false;

// Dosage alert control
bool dosageAlertConfirmed = false;
unsigned long lastAlertTime = 0;

const unsigned long alertCooldown = 5000;
const unsigned long alertDuration = 3000;
const unsigned long blinkInterval = 150;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    OLED_RESET
);

// 1. Patient data structure
struct PatientData {
    float temperature;
    int heartRate;
    int spo2;
    bool motionDetected;
    unsigned long timestamp;
};
struct EnvironmentData {
    float roomTemperature;
    int airQualityIndex;
    float oxygenLevel;
    unsigned long timestamp;
};


// ==========================================
// TASK 6: SPIFFS OFFLINE STORAGE FUNCTIONS
// ==========================================

bool appendPatientRecord(const PatientData &patient) {
    File file = SPIFFS.open("/offline.csv", FILE_APPEND);

    if (!file) {
        Serial.println("[SPIFFS] Failed to open patient record file!");
        return false;
    }

    size_t bytesWritten = file.printf(
        "P,%lu,%.2f,%d,%d,%d\n",
        (unsigned long)patient.timestamp,
        patient.temperature,
        patient.heartRate,
        patient.spo2,
        patient.motionDetected ? 1 : 0
    );

    file.flush();
    file.close();

    if (bytesWritten == 0) {
        Serial.println("[SPIFFS] Patient record write failed!");
        return false;
    }

    Serial.println("[SPIFFS] Patient record saved successfully!");
    return true;
}


bool appendEnvironmentRecord(const EnvironmentData &environment) {
    File file = SPIFFS.open("/offline.csv", FILE_APPEND);

    if (!file) {
        Serial.println("[SPIFFS] Failed to open environment record file!");
        return false;
    }

    size_t bytesWritten = file.printf(
        "E,%lu,%.2f,%d,%.2f\n",
        (unsigned long)environment.timestamp,
        environment.roomTemperature,
        environment.airQualityIndex,
        environment.oxygenLevel
    );

    file.flush();
    file.close();

    if (bytesWritten == 0) {
        Serial.println("[SPIFFS] Environment record write failed!");
        return false;
    }

    Serial.println("[SPIFFS] Environment record saved successfully!");
    return true;
}


// 2. Queue handle
QueueHandle_t patientQueue;
QueueHandle_t environmentQueue;

// Patient data distribution queues
QueueHandle_t mqttPatientQueue;
QueueHandle_t alertPatientQueue;
QueueHandle_t displayPatientQueue;

// Environment data distribution queues
QueueHandle_t mqttEnvironmentQueue;
QueueHandle_t alertEnvironmentQueue;
QueueHandle_t displayEnvironmentQueue;

SemaphoreHandle_t serialMutex;
// ============================================
// TASK 6: ADAFRUIT IO MQTT CONFIGURATION
// ============================================

#define AIO_SERVER "io.adafruit.com"
#define AIO_SERVERPORT 8883
#define MQTT_RETRY_INITIAL_MS  2000UL
#define MQTT_RETRY_MAX_MS      60000UL



bool mqttConnected = false;

unsigned long nextMqttAttemptAt = 0;
unsigned long mqttRetryInterval = MQTT_RETRY_INITIAL_MS;

volatile bool simulateMqttFailure = false;

float offlineTemperature;
int offlineHeartRate;
int offlineSpo2;
int offlineMotion;

float offlineRoomTemperature;
int offlineAQI;
float offlineOxygen;


WiFiClientSecure secureClient;

Adafruit_MQTT_Client mqtt(
    &secureClient,
    AIO_SERVER,
    AIO_SERVERPORT,
    AIO_USERNAME,
    AIO_KEY
);

Adafruit_MQTT_Publish bodyTemperatureFeed(
    &mqtt, AIO_USERNAME "/feeds/body-temperature-c"
);

Adafruit_MQTT_Publish heartRateFeed(
    &mqtt, AIO_USERNAME "/feeds/heart-rate-monitor"
);

Adafruit_MQTT_Publish spo2Feed(
    &mqtt, AIO_USERNAME "/feeds/spo2-percent"
);

Adafruit_MQTT_Publish motionFeed(
    &mqtt, AIO_USERNAME "/feeds/motion-detector"
);

Adafruit_MQTT_Publish flagFeed(
    &mqtt, AIO_USERNAME "/feeds/flag"
);

Adafruit_MQTT_Publish roomTemperatureFeed(
    &mqtt, AIO_USERNAME "/feeds/room-temperature"
);

Adafruit_MQTT_Publish airQualityFeed(
    &mqtt, AIO_USERNAME "/feeds/air-quality-index"
);

Adafruit_MQTT_Publish oxygenLevelFeed(
    &mqtt, AIO_USERNAME "/feeds/oxygen-level"
);


// ============================================
// TASK 6: PUBLISH ONE OFFLINE CSV RECORD
// ============================================

bool publishOfflineRecord(const String &record) {

    char recordType;
    unsigned long timestamp;

    // Patient record:
    // P,timestamp,temperature,heartRate,spo2,motion

    if (sscanf(
            record.c_str(),
            "%c,%lu,%f,%d,%d,%d",
            &recordType,
            &timestamp,
            &offlineTemperature,
            &offlineHeartRate,
            &offlineSpo2,
            &offlineMotion
        ) == 6 && recordType == 'P') {

        Serial.println("[REPLAY] Publishing offline patient record...");

        bool temperatureOK = bodyTemperatureFeed.publish(offlineTemperature);
        bool heartRateOK = heartRateFeed.publish((int32_t)offlineHeartRate);
        bool spo2OK = spo2Feed.publish((int32_t)offlineSpo2);
        bool motionOK = motionFeed.publish((int32_t)offlineMotion);

        return temperatureOK && heartRateOK && spo2OK && motionOK;
    }

    // Environment record:
    // E,timestamp,roomTemperature,AQI,oxygenLevel

    if (sscanf(
            record.c_str(),
            "%c,%lu,%f,%d,%f",
            &recordType,
            &timestamp,
            &offlineRoomTemperature,
            &offlineAQI,
            &offlineOxygen
        ) == 5 && recordType == 'E') {

        Serial.println("[REPLAY] Publishing offline environment record...");

        bool temperatureOK = roomTemperatureFeed.publish(offlineRoomTemperature);
        bool aqiOK = airQualityFeed.publish((int32_t)offlineAQI);
        bool oxygenOK = oxygenLevelFeed.publish(offlineOxygen);

        return temperatureOK && aqiOK && oxygenOK;
    }

    Serial.println("[REPLAY] Invalid offline record format!");
    return false;
    
}

bool replayOfflineRecords() {

    if (!mqtt.connected()) {
        Serial.println("[OFFLINE] MQTT is not connected. Replay skipped.");
        return false;
    }

    if (!SPIFFS.exists("/offline.csv")) {
        Serial.println("[OFFLINE] No buffered file found.");
        return true;
    }

    File file = SPIFFS.open("/offline.csv", FILE_READ);

    if (!file) {
        Serial.println("[OFFLINE] Failed to open offline.csv!");
        return false;
    }

    Serial.println("[OFFLINE] Starting buffered data replay...");

    bool allRecordsPublished = true;
    int replayedCount = 0;

    while (file.available()) {

        String record = file.readStringUntil('\n');
        record.trim();

        if (record.length() == 0) {
            continue;
        }

        if (!mqtt.connected()) {
            allRecordsPublished = false;
            break;
        }

        if (publishOfflineRecord(record)) {

            replayedCount++;

            Serial.print("[OFFLINE] Record replayed: ");
            Serial.println(replayedCount);

        } else {

            Serial.println("[OFFLINE] Publish failed. Retaining buffered file.");
            allRecordsPublished = false;
            break;
        }

        // Reset watchdog after processing each offline record.
        esp_task_wdt_reset();
    }

    file.close();

    if (allRecordsPublished) {

        if (SPIFFS.remove("/offline.csv")) {
            Serial.print("[OFFLINE] Replay completed. Records published: ");
            Serial.println(replayedCount);
            return true;
        }

        Serial.println("[OFFLINE] Replay succeeded, but file removal failed.");
        return false;
    }

    Serial.println("[OFFLINE] Replay incomplete. Original file retained.");
    return false;
}



void monitorQueueDepth(const char *queueName, QueueHandle_t queue) {
    if (queue == NULL) {
        return;
    }

    UBaseType_t waiting = uxQueueMessagesWaiting(queue);
    UBaseType_t capacity = uxQueueSpacesAvailable(queue) + waiting;

    if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        Serial.print("[QUEUE] ");
        Serial.print(queueName);
        Serial.print(" | Messages: ");
        Serial.print(waiting);
        Serial.print("/");
        Serial.println(capacity);

        xSemaphoreGive(serialMutex);
    }
}


// Wait responsively for the current sampling interval.
// The controller can change activeSamplingIntervalMs while this task waits.
void waitForNextSamplingCycle(unsigned long sampleStartMs) {

    while (true) {

        uint32_t currentIntervalMs = activeSamplingIntervalMs;

        if ((uint32_t)(millis() - sampleStartMs) >= currentIntervalMs) {
            break;
        }

        vTaskDelay(pdMS_TO_TICKS(100));
        esp_task_wdt_reset();
    }
}

void environmentTask(void *parameter) {

    EnvironmentData environment;
    registerTaskWithWatchdog("Environment Task");
    unsigned long previousEnvironmentSampleMs = 0;

    while (1) {
        
        unsigned long sampleStartMs = millis();
        unsigned long sampleDeltaMs = (previousEnvironmentSampleMs == 0)
            ? 0 : (sampleStartMs - previousEnvironmentSampleMs);
        previousEnvironmentSampleMs = sampleStartMs;

        // Generate simulated environmental readings
        environment.roomTemperature = 28.5;
        environment.airQualityIndex = random(20, 101);
        environment.oxygenLevel = 20.9;
        environment.timestamp = sampleStartMs;

        if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            Serial.print("[SAMPLE TIMING] Environment sample timestamp: ");
            Serial.print(environment.timestamp);
            Serial.print(" ms | Delta: ");
            Serial.print(sampleDeltaMs);
            Serial.println(" ms");
            xSemaphoreGive(serialMutex);
        }

        environmentAbnormal =
            (environment.airQualityIndex > 100 ||
             environment.oxygenLevel < 19.5);

        // Distribute environmental data
        BaseType_t envQueue1 = xQueueSend(environmentQueue, &environment, 0);
        BaseType_t envQueue2 = xQueueSend(mqttEnvironmentQueue, &environment, 0);
        BaseType_t envQueue3 = xQueueSend(alertEnvironmentQueue, &environment, 0);
        BaseType_t envQueue4 = xQueueSend(displayEnvironmentQueue, &environment, 0);

        // Protect Serial output
        if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

            if (envQueue1 == pdPASS &&
                envQueue2 == pdPASS &&
                envQueue3 == pdPASS &&
                envQueue4 == pdPASS) {

                Serial.println("Environment data distributed successfully!");

            }
            else {
                Serial.println("Environment data distribution incomplete!");
            }

            xSemaphoreGive(serialMutex);
        }

        // Monitor the main environment queue
        monitorQueueDepth("Environment Queue", environmentQueue);
        monitorQueueDepth("MQTT Environment Queue", mqttEnvironmentQueue);
        monitorQueueDepth("Alert Environment Queue", alertEnvironmentQueue);
        monitorQueueDepth("Display Environment Queue", displayEnvironmentQueue);

        // Respond to sampling-interval changes while waiting.
       waitForNextSamplingCycle(sampleStartMs);
    }
}

void environmentReceiverTask(void *parameter) {

    EnvironmentData receivedEnvironment;

    // Register Environment Receiver with Watchdog
    registerTaskWithWatchdog("Environment Receiver");

    while (1) {

        if (xQueueReceive(
                environmentQueue,
                &receivedEnvironment,
                pdMS_TO_TICKS(1000)
            ) == pdPASS) {

            if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

                Serial.println("\nEnvironment Receiver: Data received!");

                Serial.print("Room Temperature: ");
                Serial.println(receivedEnvironment.roomTemperature);

                Serial.print("Air Quality Index: ");
                Serial.println(receivedEnvironment.airQualityIndex);

                Serial.print("Ambient Oxygen Level: ");
                Serial.println(receivedEnvironment.oxygenLevel);

                xSemaphoreGive(serialMutex);
            }
        }

        // Reset watchdog even when no data arrives
        esp_task_wdt_reset();
    }
}

// 3. Receiver Task
void receiverTask(void *parameter) {

    PatientData receivedPatient;

    // Register Patient Receiver with Watchdog
    registerTaskWithWatchdog("Patient Receiver");

    while (1) {

        if (xQueueReceive(
                patientQueue,
                &receivedPatient,
                pdMS_TO_TICKS(1000)
            ) == pdPASS) {

            if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

                Serial.println("\nReceiver Task: Data received!");

                Serial.print("Temperature: ");
                Serial.println(receivedPatient.temperature);

                Serial.print("Heart Rate: ");
                Serial.println(receivedPatient.heartRate);

                Serial.print("SpO2: ");
                Serial.println(receivedPatient.spo2);

                Serial.print("Motion: ");
                Serial.println(receivedPatient.motionDetected);

                xSemaphoreGive(serialMutex);
            }
        }

        // Reset watchdog even when no data arrives
        esp_task_wdt_reset();
    }
}


void mqttTask(void *parameter) {

    PatientData patient;
    EnvironmentData environment;

    bool patientAlertActive = false;
    bool environmentAlertActive = false;

    bool patientDataReady = false;
    bool environmentDataReady = false;

    int32_t lastPublishedFlag = -1;

    registerTaskWithWatchdog("MQTT Task");

    while (true) {

        // ============================================
        // 1. WIFI AND MQTT CONNECTION MANAGEMENT
        // ============================================

        // Check the MQTT test button.
        checkMqttTestButton();

        bool wifiAvailable =
            (WiFi.status() == WL_CONNECTED);

        // --------------------------------------------
        // SIMULATED MQTT FAILURE
        // Wi-Fi remains connected.
        // --------------------------------------------

        if (simulateMqttFailure) {

            if (mqtt.connected()) {
                mqtt.disconnect();
            }

            mqttConnected = false;

            mqttRetryInterval = MQTT_RETRY_INITIAL_MS;
            nextMqttAttemptAt = 0;
        }

        // --------------------------------------------
        // WIFI UNAVAILABLE
        // --------------------------------------------

        else if (!wifiAvailable) {

            mqttConnected = false;

            if (mqtt.connected()) {
                mqtt.disconnect();
            }

            mqttRetryInterval = MQTT_RETRY_INITIAL_MS;
            nextMqttAttemptAt = 0;
        }

        // --------------------------------------------
        // WIFI AVAILABLE, MQTT DISCONNECTED
        // --------------------------------------------

        else if (!mqtt.connected()) {

            mqttConnected = false;

            unsigned long currentTime = millis();

            if (nextMqttAttemptAt == 0 ||
                (int32_t)(currentTime - nextMqttAttemptAt) >= 0) {

                Serial.println(
                    "[MQTT] Attempting Adafruit IO connection..."
                );

                secureClient.setInsecure();
                secureClient.setHandshakeTimeout(4);

                int8_t mqttResult = mqtt.connect();

                if (mqttResult == 0) {

                    mqttConnected = true;

                    mqttRetryInterval = MQTT_RETRY_INITIAL_MS;
                    nextMqttAttemptAt = 0;

                    Serial.println(
                        "[MQTT] CONNECTION SUCCESSFUL!"
                    );

                    // TASK 6: Replay buffered data after reconnection
                      replayOfflineRecords();

                } else {

                    Serial.print(
                        "[MQTT] CONNECTION FAILED: "
                    );

                    Serial.println(
                        mqtt.connectErrorString(mqttResult)
                    );

                    mqtt.disconnect();

                    // Schedule next retry.
                    nextMqttAttemptAt =
                        millis() + mqttRetryInterval;

                    Serial.print(
                        "[MQTT] Next retry in "
                    );

                    Serial.print(
                        mqttRetryInterval / 1000
                    );

                    Serial.println(" seconds.");

                    // Exponential backoff.
                    mqttRetryInterval *= 2;

                    if (mqttRetryInterval > MQTT_RETRY_MAX_MS) {
                        mqttRetryInterval = MQTT_RETRY_MAX_MS;
                    }
                }
            }
        }

        // --------------------------------------------
        // MQTT ALREADY CONNECTED
        // --------------------------------------------

        else {

            mqttConnected = true;
        }


        // ============================================
        // TASK 6: SAVE DATA WHILE MQTT IS OFFLINE
        // ============================================

        if (!mqttConnected || !mqtt.connected()) {

            PatientData offlinePatient;
            EnvironmentData offlineEnvironment;

            // Save one pending patient record.
            if (xQueuePeek(
                    mqttPatientQueue,
                    &offlinePatient,
                    0
                ) == pdPASS) {

                if (appendPatientRecord(offlinePatient)) {

                    // Remove from queue only after successful storage.
                    xQueueReceive(
                        mqttPatientQueue,
                        &offlinePatient,
                        0
                    );

                    Serial.println(
                        "[OFFLINE] Patient record buffered in SPIFFS."
                    );
                }
            }

            // Save one pending environmental record.
            if (xQueuePeek(
                    mqttEnvironmentQueue,
                    &offlineEnvironment,
                    0
                ) == pdPASS) {

                if (appendEnvironmentRecord(offlineEnvironment)) {

                    // Remove from queue only after successful storage.
                    xQueueReceive(
                        mqttEnvironmentQueue,
                        &offlineEnvironment,
                        0
                    );

                    Serial.println(
                        "[OFFLINE] Environment record buffered in SPIFFS."
                    );
                }
            }
        }



        // ============================================
        // 2. PUBLISH SENSOR DATA
        // ============================================

        if (!simulateMqttFailure &&
            mqttConnected &&
            mqtt.connected()) {

            
// ----------------------------------------
// PATIENT DATA
// ----------------------------------------

if (xQueuePeek(
        mqttPatientQueue,
        &patient,
        0
    ) == pdPASS) {

    bool patientPublishSuccess = false;

    patientAlertActive =
        (patient.heartRate < 60 ||
         patient.heartRate > 100) ||
        (patient.spo2 < 95) ||
        (patient.temperature < 36.0 ||
         patient.temperature > 38.0);

    if (xSemaphoreTake(
            serialMutex,
            portMAX_DELAY
        ) == pdTRUE) {

        Serial.println(
            "\n--- MQTT: Publishing Patient Data ---"
        );

        bool temperatureOK =
            bodyTemperatureFeed.publish(patient.temperature);

        bool heartRateOK =
            heartRateFeed.publish((int32_t)patient.heartRate);

        bool spo2OK =
            spo2Feed.publish((int32_t)patient.spo2);

        bool motionOK =
            motionFeed.publish(
                (int32_t)(patient.motionDetected ? 1 : 0)
            );

        patientPublishSuccess =
            temperatureOK &&
            heartRateOK &&
            spo2OK &&
            motionOK;

        if (patientPublishSuccess) {
            Serial.println(
                "[MQTT] All patient feeds published successfully."
            );
        } else {
            Serial.println(
                "[MQTT] Patient publishing incomplete. Record retained."
            );
        }

        xSemaphoreGive(serialMutex);
    }

    if (patientPublishSuccess) {

        xQueueReceive(
            mqttPatientQueue,
            &patient,
            0
        );

        patientDataReady = true;

    } else {
        patientDataReady = false;
    }
}


// ----------------------------------------
// ENVIRONMENTAL DATA
// ----------------------------------------

if (xQueuePeek(
        mqttEnvironmentQueue,
        &environment,
        0
    ) == pdPASS) {

    bool environmentPublishSuccess = false;

    environmentAlertActive =
        (environment.airQualityIndex > 100) ||
        (environment.oxygenLevel < 19.5);

    if (xSemaphoreTake(
            serialMutex,
            portMAX_DELAY
        ) == pdTRUE) {

        Serial.println(
            "\n--- MQTT: Publishing Environment Data ---"
        );

        bool roomTemperatureOK =
            roomTemperatureFeed.publish(
                environment.roomTemperature
            );

        bool aqiOK =
            airQualityFeed.publish(
                (int32_t)environment.airQualityIndex
            );

        bool oxygenOK =
            oxygenLevelFeed.publish(
                environment.oxygenLevel
            );

        environmentPublishSuccess =
            roomTemperatureOK &&
            aqiOK &&
            oxygenOK;

        if (environmentPublishSuccess) {
            Serial.println(
                "[MQTT] All environmental feeds published successfully."
            );
        } else {
            Serial.println(
                "[MQTT] Environmental publishing incomplete. Record retained."
            );
        }

        xSemaphoreGive(serialMutex);
    }

    if (environmentPublishSuccess) {

        xQueueReceive(
            mqttEnvironmentQueue,
            &environment,
            0
        );

        environmentDataReady = true;

    } else {
        environmentDataReady = false;
    }
}


          


            // ----------------------------------------
            // COMBINED ALERT FLAG
            // ----------------------------------------

            if (patientDataReady && environmentDataReady) {

                int32_t flagValue =
                    (patientAlertActive ||
                     environmentAlertActive) ? 1 : 0;

                if (flagValue != lastPublishedFlag) {

                    if (flagFeed.publish(flagValue)) {

                        if (xSemaphoreTake(
                                serialMutex,
                                portMAX_DELAY
                            ) == pdTRUE) {

                            Serial.print(
                                "[MQTT] Flag updated: "
                            );

                            Serial.println(flagValue);

                            xSemaphoreGive(serialMutex);
                        }

                        lastPublishedFlag = flagValue;

                    } else {

                        Serial.println(
                            "[MQTT] Flag publish FAILED"
                        );
                    }
                }
            }

            // Process incoming MQTT packets.
            mqtt.processPackets(10);
        }


        // ============================================
        // 3. WATCHDOG AND TASK SCHEDULING
        // ============================================

        esp_task_wdt_reset();

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void alertTask(void *parameter) {

    PatientData patient;
    EnvironmentData environment;

    registerTaskWithWatchdog("Alert Task");

    while (true) {

        // =====================================
        // MEDICAL STAFF ALERTS
        // =====================================

        if (xQueueReceive(
                alertPatientQueue,
                &patient,
                0
            ) == pdPASS) {

            if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

                if (patient.heartRate < 60 || patient.heartRate > 100) {
                    Serial.println("\n[MEDICAL ALERT] Abnormal Heart Rate!");
                    Serial.print("Heart Rate: ");
                    Serial.print(patient.heartRate);
                    Serial.println(" BPM");
                }

                if (patient.spo2 < 95) {
                    Serial.println("\n[MEDICAL ALERT] Low SpO2!");
                    Serial.print("SpO2: ");
                    Serial.print(patient.spo2);
                    Serial.println(" %");
                }

                if (patient.temperature < 36.0 || patient.temperature > 38.0) {
                    Serial.println("\n[MEDICAL ALERT] Abnormal Body Temperature!");
                    Serial.print("Temperature: ");
                    Serial.print(patient.temperature);
                    Serial.println(" C");
                }

                xSemaphoreGive(serialMutex);
            }
        }

        // =====================================
        // FACILITY STAFF ALERTS
        // =====================================

        if (xQueueReceive(
                alertEnvironmentQueue,
                &environment,
                0
            ) == pdPASS) {

            if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

                if (environment.airQualityIndex > 100) {
                    Serial.println("\n[FACILITY ALERT] Poor Air Quality!");
                    Serial.print("AQI: ");
                    Serial.println(environment.airQualityIndex);
                }

                if (environment.oxygenLevel < 19.5) {
                    Serial.println("\n[FACILITY ALERT] Low Ambient Oxygen!");
                    Serial.print("Oxygen Level: ");
                    Serial.print(environment.oxygenLevel);
                    Serial.println(" %");
                }

                xSemaphoreGive(serialMutex);
            }
        }

        esp_task_wdt_reset();

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// Medical Staff Dashboard Task
void medicalDashboardTask(void *parameter) {

    PatientData patient;

    registerTaskWithWatchdog("Medical Dashboard Task");

    while (true) {

        if (xQueueReceive(
                displayPatientQueue,
                &patient,
                pdMS_TO_TICKS(1000)
            ) == pdPASS) {

            if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

                Serial.println("\n========== MEDICAL STAFF DASHBOARD ==========");

                Serial.print("Body Temperature: ");
                Serial.print(patient.temperature);
                Serial.println(" C");

                Serial.print("Heart Rate: ");
                Serial.print(patient.heartRate);
                Serial.println(" BPM");

                Serial.print("SpO2: ");
                Serial.print(patient.spo2);
                Serial.println(" %");

                Serial.println("=============================================");

                xSemaphoreGive(serialMutex);
            }
        }

        esp_task_wdt_reset();
    }
}


// Facility Staff Dashboard Task
void facilityDashboardTask(void *parameter) {

    EnvironmentData environment;

    registerTaskWithWatchdog("Facility Dashboard Task");

    while (true) {

        if (xQueueReceive(
                displayEnvironmentQueue,
                &environment,
                pdMS_TO_TICKS(1000)
            ) == pdPASS) {

            if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

                Serial.println("\n========== FACILITY STAFF DASHBOARD ==========");

                Serial.print("Room Temperature: ");
                Serial.print(environment.roomTemperature);
                Serial.println(" C");

                Serial.print("Air Quality Index: ");
                Serial.println(environment.airQualityIndex);

                Serial.print("Ambient Oxygen: ");
                Serial.print(environment.oxygenLevel);
                Serial.println(" %");

                Serial.println("==============================================");

                xSemaphoreGive(serialMutex);
            }
        }

        esp_task_wdt_reset();
    }
}

// 4. Sensor Task

void sensorTask(void *parameter) {

    PatientData patient;
    registerTaskWithWatchdog("Sensor Task");
    unsigned long previousPatientSampleMs = 0;

    while (1) {
        
        unsigned long sampleStartMs = millis();
        unsigned long sampleDeltaMs = (previousPatientSampleMs == 0)
            ? 0 : (sampleStartMs - previousPatientSampleMs);
        previousPatientSampleMs = sampleStartMs;

        // Generate simulated patient readings
        patient.temperature = 37.2;
        patient.heartRate = random(60, 101);
        patient.spo2 = random(95, 100);
        patient.motionDetected = true;
        patient.timestamp = sampleStartMs;

        if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            Serial.print("[SAMPLE TIMING] Patient sample timestamp: ");
            Serial.print(patient.timestamp);
            Serial.print(" ms | Delta: ");
            Serial.print(sampleDeltaMs);
            Serial.println(" ms");
            xSemaphoreGive(serialMutex);
        }

        patientAbnormal =
            (patient.heartRate < 60 || patient.heartRate > 100 ||
             patient.spo2 < 95 ||
             patient.temperature < 36.0 || patient.temperature > 38.0);

        // Distribute patient data to four queues
        BaseType_t queue1 = xQueueSend(patientQueue, &patient, 0);
        BaseType_t queue2 = xQueueSend(mqttPatientQueue, &patient, 0);
        BaseType_t queue3 = xQueueSend(alertPatientQueue, &patient, 0);
        BaseType_t queue4 = xQueueSend(displayPatientQueue, &patient, 0);

        // Protect Serial output using mutex
        if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

            if (queue1 == pdPASS &&
                queue2 == pdPASS &&
                queue3 == pdPASS &&
                queue4 == pdPASS) {

                Serial.println("Patient data distributed successfully!");

            }
            else {
                Serial.println("Patient data distribution incomplete!");
            }

            xSemaphoreGive(serialMutex);
        }

        // Monitor the main patient queue
        monitorQueueDepth("Patient Queue", patientQueue);
        monitorQueueDepth("MQTT Patient Queue", mqttPatientQueue);
        monitorQueueDepth("Alert Patient Queue", alertPatientQueue);
        monitorQueueDepth("Display Patient Queue", displayPatientQueue);

        // Respond to sampling-interval changes while waiting.
        waitForNextSamplingCycle(sampleStartMs);
    }
}

void registerTaskWithWatchdog(const char *taskName) {

    esp_err_t result = esp_task_wdt_add(NULL);

    if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

        if (result == ESP_OK) {

            Serial.print(taskName);
            Serial.println(" registered with Watchdog!");

            esp_err_t status = esp_task_wdt_status(NULL);

            if (status == ESP_OK) {
                Serial.print(taskName);
                Serial.println(": Watchdog subscription verified!");
            }
            else {
                Serial.print(taskName);
                Serial.println(": Watchdog subscription verification failed!");
            }

        }
        else {
            Serial.print("Watchdog registration failed: ");
            Serial.println(esp_err_to_name(result));
        }

        xSemaphoreGive(serialMutex);
    }
}

void displaySystemStatus() {

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("REMOTE CARE SYSTEM");
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    display.setCursor(0, 14);
    display.print("Dose: ");
    display.print(currentDosageRate);
    display.print(" mg/hr ");
    display.println(currentDosageStatus);

    display.setCursor(0, 26);
    display.print("Alert: ");
    display.println(currentDosageAlertMessage);

    display.setCursor(0, 39);
    display.print("Bed: ");
    display.print(currentBedAngle);
    display.print("/");
    display.print(targetBedAngle);
    display.println(" deg");

    display.setCursor(0, 52);
    display.print("Sample: ");
    display.print(activeSamplingIntervalMs / 1000UL);
    display.print("s ");
    display.println(automaticSamplingMode ? "AUTO" : "MANUAL");

    display.display();
}

// ============================================
// TASK 9: DOSAGE CONTROL TASK
// ============================================

void dosageControlTask(void *parameter) {

    registerTaskWithWatchdog("Dosage Control Task");

    int dosageRate = 0;
    int previousDosage = -1;

    const char *dosageStatus = "NORMAL";
    const char *alertMessage = "SYSTEM NORMAL";

    // Button debounce variables
    int lastButtonReading = HIGH;
    int stableButtonState = HIGH;

    unsigned long lastDebounceTime = 0;

    // Alert timing variables
    unsigned long alertStartTime = 0;
    unsigned long lastBlinkTime = 0;

    bool alertOutputState = false;
    bool alertWindowActive = false;

    unsigned long lastDisplayUpdate = 0;
    unsigned long lastSerialUpdate = 0;

    while (true) {

        unsigned long currentTime = millis();

        // ------------------------------------
        // 1. READ POTENTIOMETER
        // ------------------------------------

        int potValue = analogRead(34);

        dosageRate = map(potValue, 0, 4095, 0, 100);
        dosageRate = constrain(dosageRate, 0, 100);

        // ------------------------------------
        // 2. DETERMINE DOSAGE STATUS
        // ------------------------------------

        if (dosageRate <= 50) {
            dosageStatus = "NORMAL";
        }
        else if (dosageRate <= 80) {
            dosageStatus = "WARNING";
        }
        else {
            dosageStatus = "CRITICAL";
        }

        // Reset confirmation when dosage is no longer critical
        if (dosageRate <= 80) {

            dosageAlertConfirmed = false;
            alertWindowActive = false;
            alertOutputState = false;

            digitalWrite(ALERT_PIN, LOW);

            alertMessage = "SYSTEM NORMAL";
        }
        else if (!dosageAlertConfirmed) {

        if (lastAlertTime != 0 &&
            currentTime - lastAlertTime < alertCooldown) {

            alertMessage = "ALERT COOLDOWN";
        }
        else {
            alertMessage = "PRESS TO CONFIRM";
        }
    }

        // ------------------------------------
        // 3. READ AND DEBOUNCE BUTTON
        // ------------------------------------

        int buttonReading = digitalRead(CONFIRM_BUTTON);

        if (buttonReading != lastButtonReading) {
            lastDebounceTime = currentTime;
            lastButtonReading = buttonReading;
        }

        if (currentTime - lastDebounceTime >= 40) {

            if (buttonReading != stableButtonState) {

                stableButtonState = buttonReading;

                // Button pressed: HIGH -> LOW
                if (stableButtonState == LOW &&
                    dosageRate > 80 &&
                    !dosageAlertConfirmed &&
                    (lastAlertTime == 0 || currentTime - lastAlertTime >= alertCooldown)) {

                    dosageAlertConfirmed = true;
                    alertWindowActive = true;

                    alertStartTime = currentTime;
                    lastAlertTime = currentTime;
                    lastBlinkTime = currentTime;

                    alertOutputState = true;
                    digitalWrite(ALERT_PIN, HIGH);

                    alertMessage = "ALERT CONFIRMED";

                    if (xSemaphoreTake(
                            serialMutex,
                            pdMS_TO_TICKS(100)
                        ) == pdTRUE) {

                        Serial.println(
                            "CRITICAL DOSAGE ALERT CONFIRMED!"
                        );

                        Serial.println(
                            "Red LED and buzzer activated."
                        );

                        xSemaphoreGive(serialMutex);
                    }
                }
            }
        }

        // ------------------------------------
        // 4. NONBLOCKING ALERT CONTROL
        // ------------------------------------

        if (dosageRate > 80 && alertWindowActive) {

            if (currentTime - alertStartTime >= alertDuration) {

                alertWindowActive = false;
                alertOutputState = false;

                digitalWrite(ALERT_PIN, LOW);

                dosageAlertConfirmed = false;
                alertMessage = "ALERT COOLDOWN";
            }
            else if (currentTime - lastBlinkTime >= blinkInterval) {

                lastBlinkTime = currentTime;

                alertOutputState = !alertOutputState;

                digitalWrite(
                    ALERT_PIN,
                    alertOutputState ? HIGH : LOW
                );
            }
        }

        // ------------------------------------
        // 5. UPDATE OLED
        // ------------------------------------

        if (currentTime - lastDisplayUpdate >= 200) {

            lastDisplayUpdate = currentTime;

            if (xSemaphoreTake(
                    serialMutex,
                    pdMS_TO_TICKS(100)
                ) == pdTRUE) {

                currentDosageRate = dosageRate;
                currentDosageStatus = dosageStatus;
                currentDosageAlertMessage = alertMessage;

                displaySystemStatus();

                xSemaphoreGive(serialMutex);
            }
        }

        // ------------------------------------
        // 6. SERIAL MONITOR
        // ------------------------------------

        if (dosageRate != previousDosage ||
            currentTime - lastSerialUpdate >= 1000) {

            previousDosage = dosageRate;
            lastSerialUpdate = currentTime;

            if (xSemaphoreTake(
                    serialMutex,
                    pdMS_TO_TICKS(100)
                ) == pdTRUE) {

                Serial.print("Potentiometer ADC: ");
                Serial.println(potValue);

                Serial.print("Simulated Dosage: ");
                Serial.print(dosageRate);
                Serial.println(" mg/hr");

                Serial.print("Dosage Status: ");
                Serial.println(dosageStatus);

                Serial.print("Alert State: ");
                Serial.println(alertMessage);

                xSemaphoreGive(serialMutex);
            }
        }

        // ------------------------------------
        // 7. WATCHDOG AND TASK DELAY
        // ------------------------------------

        esp_task_wdt_reset();

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

// ============================================
// TASK 10: BED ELEVATION CONTROL TASK
// ============================================

void bedElevationTask(void *parameter) {

    registerTaskWithWatchdog("Bed Elevation Task");

    const int buttonPins[3] = {
        PRESET_10_BUTTON,
        PRESET_45_BUTTON,
        PRESET_90_BUTTON
    };

    const int presetAngles[3] = {10, 45, 90};

    int lastButtonReading[3] = {HIGH, HIGH, HIGH};
    int stableButtonState[3] = {HIGH, HIGH, HIGH};
    unsigned long lastDebounceTime[3] = {0, 0, 0};

    // TEMPORARY TEST: Disable GPIO35 ADC reading
    int lastPotValue = analogRead(BED_POT_PIN);
    int servoAngle = 0;

    unsigned long lastDisplayUpdate = 0;

    while (true) {

        unsigned long now = millis();

        // 1. Read the manual angle potentiometer.
        // TEMPORARY TEST: Disable GPIO35 ADC reading
        int potValue = analogRead(BED_POT_PIN);

        // A deliberate potentiometer movement switches to MANUAL mode.
        if (abs(potValue - lastPotValue) > 40) {
            targetBedAngle = map(potValue, 0, 4095, 0, 90);
            targetBedAngle = constrain(targetBedAngle, 0, 90);
            bedControlMode = "MANUAL";
            lastPotValue = potValue;
        }

        // 2. Read and debounce the three preset buttons.
        for (int i = 0; i < 3; i++) {

            int reading = digitalRead(buttonPins[i]);

            if (reading != lastButtonReading[i]) {
                lastDebounceTime[i] = now;
                lastButtonReading[i] = reading;
            }

            if (now - lastDebounceTime[i] >= 40) {

                if (reading != stableButtonState[i]) {

                    stableButtonState[i] = reading;

                    // Active-LOW press selects a preset angle.
                    if (stableButtonState[i] == LOW) {

                        targetBedAngle = presetAngles[i];
                        bedControlMode = "PRESET";

                        // Prevent the current pot position from
                        // immediately overriding the preset.
                        lastPotValue = potValue;

                        if (xSemaphoreTake(
                                serialMutex,
                                pdMS_TO_TICKS(100)
                            ) == pdTRUE) {

                            Serial.print("BED PRESET SELECTED: ");
                            Serial.print(targetBedAngle);
                            Serial.println(" degrees");

                            xSemaphoreGive(serialMutex);
                        }
                    }
                }
            }
        }

        // 3. Smoothly move the servo toward the target angle.
        if (servoAngle < targetBedAngle) {
            servoAngle++;
        }
        else if (servoAngle > targetBedAngle) {
            servoAngle--;
        }

        bedServo.write(servoAngle);

        // 4. Update shared OLED values under the mutex.
        if (xSemaphoreTake(
                serialMutex,
                pdMS_TO_TICKS(100)
            ) == pdTRUE) {

            currentBedAngle = servoAngle;

            if (now - lastDisplayUpdate >= 200) {
                lastDisplayUpdate = now;
                displaySystemStatus();
            }

            xSemaphoreGive(serialMutex);
        }

        // 5. Report angle changes and maintain watchdog.
        static int previousReportedAngle = -1;

        if (servoAngle != previousReportedAngle) {

            previousReportedAngle = servoAngle;

            if (xSemaphoreTake(
                    serialMutex,
                    pdMS_TO_TICKS(100)
                ) == pdTRUE) {

                Serial.print("BED CURRENT ANGLE: ");
                Serial.print(servoAngle);
                Serial.print(" degrees | TARGET: ");
                Serial.print(targetBedAngle);
                Serial.print(" degrees | MODE: ");
                Serial.println(bedControlMode);

                xSemaphoreGive(serialMutex);
            }
        }

        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// 5. Setup
// ============================================
// TASK 11: SMART DYNAMIC SAMPLING CONTROLLER
// ============================================



void samplingControllerTask(void *parameter) {
    registerTaskWithWatchdog("Sampling Controller");

    pinMode(SAMPLING_MODE_BUTTON, INPUT_PULLUP);

    int lastRawButton = HIGH;
    int stableButtonState = HIGH;

    unsigned long lastDebounceMs = 0;
    unsigned long lastPrintMs = 0;

    int filteredADC = 0;

    while (true) {
        // --------------------------------
        // 1. Read and average potentiometer
        // --------------------------------
        int rawADC = 0;

        for (int i = 0; i < 5; i++) {
            rawADC += analogRead(SAMPLING_POT_PIN);
            vTaskDelay(pdMS_TO_TICKS(10));
        }

        rawADC /= 5;

        // --------------------------------
        // 2. Smooth ADC variations
        // --------------------------------
        if (filteredADC == 0) {
            filteredADC = rawADC;
        } else {
            filteredADC = (filteredADC * 3 + rawADC) / 4;
        }

        // --------------------------------
        // 3. Read and debounce mode button
        // --------------------------------
        int rawButton = digitalRead(SAMPLING_MODE_BUTTON);
        unsigned long now = millis();

        if (rawButton != lastRawButton) {
            lastRawButton = rawButton;
            lastDebounceMs = now;
        }

        if ((now - lastDebounceMs) >= 40 &&
            rawButton != stableButtonState) {

            stableButtonState = rawButton;

            if (stableButtonState == LOW) {
                automaticSamplingMode = !automaticSamplingMode;

                if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                    Serial.print("[SAMPLING] Mode changed to: ");
                    Serial.println(
                        automaticSamplingMode ? "AUTO" : "MANUAL"
                    );
                    xSemaphoreGive(serialMutex);
                }
            }
        }

        // --------------------------------
        // 4. Automatic / Manual sampling
        // --------------------------------
        if (automaticSamplingMode) {

            bool abnormal = patientAbnormal || environmentAbnormal;

            activeSamplingIntervalMs =
                abnormal ? 5000UL : 60000UL;

        } else {

            if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                Serial.print("[SAMPLING INPUT] Raw ADC: ");
                Serial.print(rawADC);
                Serial.print(" | Filtered ADC: ");
                Serial.println(filteredADC);
                xSemaphoreGive(serialMutex);
            }

            int selectedSeconds = map(
                filteredADC, 0, 4095, 5, 60
            );

            selectedSeconds = constrain(
                selectedSeconds, 5, 60
            );

            manualSamplingIntervalMs =
                (uint32_t)selectedSeconds * 1000UL;

            activeSamplingIntervalMs =
                manualSamplingIntervalMs;
        }

        // --------------------------------
        // 5. Display current sampling mode
        // --------------------------------
        now = millis();

        if (now - lastPrintMs >= 1000UL) {
            lastPrintMs = now;

            if (xSemaphoreTake(serialMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                Serial.print("[SAMPLING] Mode: ");
                Serial.print(
                    automaticSamplingMode ? "AUTO" : "MANUAL"
                );

                Serial.print(" | Active interval: ");
                Serial.print(
                    activeSamplingIntervalMs / 1000UL
                );

                Serial.println(" seconds");

                xSemaphoreGive(serialMutex);
            }
        }

        // --------------------------------
        // 6. Watchdog and task delay
        // --------------------------------
        esp_task_wdt_reset();

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// void samplingControllerTask(void *parameter) {
//     analogReadResolution(12);
//     analogSetPinAttenuation(36, ADC_11db);

//     while (true) {
//         int raw = analogRead(36);

//         Serial.printf("[GPIO36 TEST] ADC = %d\n", raw);

//         vTaskDelay(pdMS_TO_TICKS(500));
//     }
// }

// ============================================
// TASK 6: WIFI CONNECTION TEST
// ============================================


void wifiConnectionTask(void *parameter) {

    registerTaskWithWatchdog("WiFi Connection Task");

    WiFi.mode(WIFI_STA);

    Serial.println("\n[WIFI] Starting direct connection...");

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);

    unsigned long connectionStart = millis();
    unsigned long lastStatusPrint = 0;

    while (WiFi.status() != WL_CONNECTED &&
           millis() - connectionStart < 30000) {

        if (millis() - lastStatusPrint >= 2000) {

            Serial.print("[WIFI] Status: ");
            Serial.println(WiFi.status());

            lastStatusPrint = millis();
        }

        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    bool wasConnected = (WiFi.status() == WL_CONNECTED);

    if (wasConnected) {
              // Configure secure MQTT transport for testing
        

        if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

            Serial.println("\n[WIFI] Connected successfully!");

            Serial.print("[WIFI] IP Address: ");
            Serial.println(WiFi.localIP());

            Serial.print("[WIFI] Signal Strength: ");
            Serial.print(WiFi.RSSI());
            Serial.println(" dBm");

            xSemaphoreGive(serialMutex);
        }

    } else {

        Serial.println("[WIFI] CONNECTION TIMEOUT");
        Serial.print("[WIFI] Final status: ");
        Serial.println(WiFi.status());
    }

    unsigned long lastMonitorPrint = 0;

    while (true) {

        bool currentlyConnected = (WiFi.status() == WL_CONNECTED);

        if (currentlyConnected != wasConnected) {

            if (currentlyConnected) {

                Serial.println("[WIFI] CONNECTION RESTORED!");

                Serial.print("[WIFI] IP Address: ");
                Serial.println(WiFi.localIP());

            } else {

                Serial.println("[WIFI] CONNECTION LOST!");
            }

            wasConnected = currentlyConnected;
        }

        if (currentlyConnected &&
            millis() - lastMonitorPrint >= 5000) {

            Serial.println("[WIFI] Connection ACTIVE");
            Serial.print("[WIFI] Status: ");
            Serial.println(WiFi.status());

            Serial.print("[WIFI] IP Address: ");
            Serial.println(WiFi.localIP());

            Serial.print("[WIFI] RSSI: ");
            Serial.print(WiFi.RSSI());
            Serial.println(" dBm");

            lastMonitorPrint = millis();
        }

        esp_task_wdt_reset();

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void checkMqttTestButton() {
    static bool lastButtonState = HIGH;
    static unsigned long lastDebounceTime = 0;

    bool currentState = digitalRead(MQTT_TEST_BUTTON_PIN);

    if (currentState != lastButtonState) {
        lastDebounceTime = millis();
    }

    if ((millis() - lastDebounceTime) > 40) {
        static bool stableButtonState = HIGH;

        if (currentState != stableButtonState) {
            stableButtonState = currentState;

            if (stableButtonState == LOW) {
                simulateMqttFailure = !simulateMqttFailure;

                Serial.println(
                    simulateMqttFailure
                    ? "[TEST] MQTT FAILURE SIMULATION ENABLED"
                    : "[TEST] MQTT FAILURE SIMULATION DISABLED"
                );
            }
        }
    }

    lastButtonState = currentState;
}

void setup() {

    Serial.begin(115200);// TASK 6: Initialize SPIFFS offline storage
    if (!SPIFFS.begin(true)) {
        Serial.println("[SPIFFS] Mount failed!");
        Serial.println("[SPIFFS] Offline storage unavailable.");
    } else {
        Serial.println("[SPIFFS] Mounted successfully!");

        Serial.print("[SPIFFS] Total storage: ");
        Serial.print(SPIFFS.totalBytes());
        Serial.println(" bytes");

        Serial.print("[SPIFFS] Used storage: ");
        Serial.print(SPIFFS.usedBytes());
        Serial.println(" bytes");
    }


    Wire.begin(21, 22);
    pinMode(ALERT_PIN, OUTPUT);
    digitalWrite(ALERT_PIN, LOW);
    pinMode(CONFIRM_BUTTON, INPUT_PULLUP);

    pinMode(PRESET_10_BUTTON, INPUT_PULLUP);
    pinMode(PRESET_45_BUTTON, INPUT_PULLUP);
    pinMode(PRESET_90_BUTTON, INPUT_PULLUP);
    pinMode(SAMPLING_MODE_BUTTON, INPUT_PULLUP);
    pinMode(MQTT_TEST_BUTTON_PIN, INPUT_PULLUP);

    analogReadResolution(12);
    analogSetPinAttenuation(SAMPLING_POT_PIN, ADC_11db);

    bedServo.setPeriodHertz(50);
    bedServo.attach(BED_SERVO_PIN, 500, 2400);
    bedServo.write(0);

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("OLED initialization failed!");
        return;
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("OLED INITIALIZED");
    display.display();

    Serial.println("OLED initialized successfully!");
    

    // 1. Create Serial Mutex
    serialMutex = xSemaphoreCreateMutex();

    if (serialMutex == NULL) {
        Serial.println("Serial Mutex creation failed!");
        return;
    }

    Serial.println("Serial Mutex created successfully!");
    

    // 2. Create Patient Queue
    patientQueue = xQueueCreate(
        5,
        sizeof(PatientData)
    );

    if (patientQueue == NULL) {
        Serial.println("Patient queue creation failed!");
        return;
    }

    Serial.println("Patient queue created successfully!");


    // 3. Create Environment Queue
    environmentQueue = xQueueCreate(
        5,
        sizeof(EnvironmentData)
    );

    if (environmentQueue == NULL) {
        Serial.println("Environment queue creation failed!");
        return;
    }

    Serial.println("Environment queue created successfully!");


    // 4. Create Patient Distribution Queues
    mqttPatientQueue = xQueueCreate(5, sizeof(PatientData));
    alertPatientQueue = xQueueCreate(5, sizeof(PatientData));
    displayPatientQueue = xQueueCreate(5, sizeof(PatientData));


    // 5. Create Environment Distribution Queues
    mqttEnvironmentQueue = xQueueCreate(5, sizeof(EnvironmentData));
    alertEnvironmentQueue = xQueueCreate(5, sizeof(EnvironmentData));
    displayEnvironmentQueue = xQueueCreate(5, sizeof(EnvironmentData));


    // 6. Verify Distribution Queues
    if (mqttPatientQueue == NULL ||
        alertPatientQueue == NULL ||
        displayPatientQueue == NULL ||
        mqttEnvironmentQueue == NULL ||
        alertEnvironmentQueue == NULL ||
        displayEnvironmentQueue == NULL) {

        Serial.println("Distribution queue creation failed!");
        return;
    }

    Serial.println("All distribution queues created successfully!");



    // 7. Create Patient Receiver Task
    BaseType_t receiverCreated = xTaskCreate(
        receiverTask,
        "Receiver Task",
        4096,
        NULL,
        2,
        NULL
    );

    if (receiverCreated != pdPASS) {
        Serial.println("Receiver Task creation failed!");
        return;
    }


    // 8. Create Environment Receiver Task
    BaseType_t environmentReceiverCreated = xTaskCreate(
        environmentReceiverTask,
        "Environment Receiver",
        4096,
        NULL,
        2,
        NULL
    );

    if (environmentReceiverCreated != pdPASS) {
        Serial.println("Environment Receiver creation failed!");
        return;
    }


    // 9. Create MQTT Task
    BaseType_t mqttCreated = xTaskCreate(
        mqttTask,
        "MQTT Task",
        8192,
        NULL,
        2,
        NULL
    );

    if (mqttCreated != pdPASS) {
        Serial.println("MQTT Task creation failed!");
        return;
    }


    // 10. Create Alert Task
    BaseType_t alertCreated = xTaskCreate(
        alertTask,
        "Alert Task",
        4096,
        NULL,
        3,
        NULL
    );

    if (alertCreated != pdPASS) {
        Serial.println("Alert Task creation failed!");
        return;
    }

    
    // 11. Create Medical Dashboard Task
    BaseType_t medicalDashboardCreated = xTaskCreate(
        medicalDashboardTask,
        "Medical Dashboard",
        4096,
        NULL,
        2,
        NULL
    );

    if (medicalDashboardCreated != pdPASS) {
        Serial.println("Medical Dashboard Task creation failed!");
        return;
    }


    // 12. Create Facility Dashboard Task
    BaseType_t facilityDashboardCreated = xTaskCreate(
        facilityDashboardTask,
        "Facility Dashboard",
        4096,
        NULL,
        2,
        NULL
    );

    if (facilityDashboardCreated != pdPASS) {
        Serial.println("Facility Dashboard Task creation failed!");
        return;
    }



    // 12. Create Sensor Task
    BaseType_t sensorCreated = xTaskCreate(
        sensorTask,
        "Sensor Task",
        4096,
        NULL,
        3,
        NULL
    );

    if (sensorCreated != pdPASS) {
        Serial.println("Sensor Task creation failed!");
        return;
    }


    // 13. Create Environment Task
    BaseType_t environmentCreated = xTaskCreate(
        environmentTask,
        "Environment Task",
        4096,
        NULL,
        2,
        NULL
    );

    if (environmentCreated != pdPASS) {
        Serial.println("Environment Task creation failed!");
        return;
    }
    // 13. Create Dosage Control Task
    BaseType_t dosageControlCreated = xTaskCreate(
        dosageControlTask,
        "Dosage Control",
        4096,
        NULL,
        3,
        NULL
    );

    if (dosageControlCreated != pdPASS) {
        Serial.println("Dosage Control Task creation failed!");
        return;
    }


    // 14. Create Bed Elevation Control Task
    BaseType_t bedElevationCreated = xTaskCreate(
        bedElevationTask,
        "Bed Elevation",
        4096,
        NULL,
        2,
        NULL
    );

    if (bedElevationCreated != pdPASS) {
        Serial.println("Bed Elevation Task creation failed!");
        return;
    }

    // 15. Create Smart Dynamic Sampling Controller Task
    BaseType_t samplingControllerCreated = xTaskCreate(
        samplingControllerTask,
        "Sampling Controller",
        4096,
        NULL,
        2,
        NULL
    );

    if (samplingControllerCreated != pdPASS) {
        Serial.println("Sampling Controller Task creation failed!");
        return;
    }
    // TASK 6: Wi-Fi Connection Task

    BaseType_t wifiTaskCreated = xTaskCreate(
        wifiConnectionTask,
        "WiFi Connection",
        4096,
        NULL,
        2,
        NULL
    );

    if (wifiTaskCreated != pdPASS) {
        Serial.println("WiFi Connection Task creation failed!");
        return;
    }

    // 16. Final Startup Message
    if (xSemaphoreTake(serialMutex, portMAX_DELAY) == pdTRUE) {

        Serial.println("All twelve FreeRTOS tasks created successfully!");


        xSemaphoreGive(serialMutex);
    }
    // Temporary mutex contention test tasks

}
// 6. Main loop
void loop() {

    vTaskDelay(pdMS_TO_TICKS(1000));
}
