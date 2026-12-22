# Remote Patient Risk Monitoring System

An ESP32-based IoT patient monitoring and risk alert system developed using FreeRTOS, MQTT, SPIFFS, and Adafruit IO. The project integrates patient and environmental monitoring, intelligent control mechanisms, and offline data handling in a unified Wokwi simulation.

## Project Overview

The Remote Patient Risk Monitoring System is designed to demonstrate how embedded systems and IoT technologies can be combined to monitor simulated patient and environmental parameters.

The system uses multiple FreeRTOS tasks to handle sensor simulation, data processing, alerts, display updates, and MQTT communication concurrently. Data is published to Adafruit IO dashboards, while SPIFFS provides offline buffering when MQTT communication is unavailable.

**Development and validation:** Wokwi ESP32 simulation.

## Technologies Used

- **Microcontroller:** ESP32 DevKit C V4
- **RTOS:** FreeRTOS
- **Programming language:** C/C++ (Arduino framework)
- **Communication:** MQTT over Wi-Fi
- **Cloud dashboard:** Adafruit IO
- **Offline storage:** SPIFFS
- **Simulation platform:** Wokwi
- **Display:** OLED SSD1306
- **Other libraries:** DallasTemperature, OneWire, ESP32Servo

## Implemented Modules

### 1. Multi-Sensor Expansion Using FreeRTOS
- Concurrent patient and environmental monitoring tasks.
- FreeRTOS queues for inter-task communication.
- Mutex-based serial output protection.
- Task watchdog monitoring.
- Queue capacity and saturation testing.

### 2. Dual-Role IoT Monitoring System
- Separate medical and facility monitoring tasks.
- Patient health parameters and environmental conditions distributed to dedicated dashboards.
- Alert-condition testing for abnormal readings.

### 3. Smart Medication Dosage Adjustment System
- Simulated dosage adjustment using a potentiometer.
- Normal, warning, and critical dosage ranges.
- OLED status display and alert indication.
- Confirmation mechanism for critical conditions.

### 4. Intelligent Remote Bed Elevation Control
- Simulated servo-based bed elevation.
- Manual potentiometer control.
- Preset positions at 10°, 45°, and 90°.
- OLED display of current and target positions.

### 5. Smart Dynamic Sampling Rate
- Manual and automatic sampling modes.
- Configurable sampling interval from 5 to 60 seconds.
- Faster sampling when abnormal conditions are detected.
- Longer sampling intervals during stable conditions.

### 6. Advanced Offline Detection
- MQTT connectivity monitoring.
- Offline patient and environmental data buffering using SPIFFS.
- Automatic MQTT reconnection.
- Replay of buffered records after reconnection.
- Resumption of live MQTT publishing.

## System Architecture

The ESP32 runs concurrent FreeRTOS tasks for sensor simulation, monitoring, alert handling, display updates, and MQTT communication.

Patient and environmental data are distributed through queues. MQTT publishes the readings to Adafruit IO. When MQTT communication is unavailable, records are buffered locally using SPIFFS and replayed after reconnection.

## Adafruit IO Monitoring

The system publishes simulated patient and environmental readings to the following feeds:

**Patient monitoring**
- Body temperature
- Heart rate
- SpO2
- Motion detection

**Environmental monitoring**
- Room temperature
- Air quality index
- Oxygen level

A combined flag feed is also used for alert status.

## Running the Simulation

1. Open the Wokwi project using the link below.
2. Ensure the required libraries are available.
3. Configure your own Wi-Fi and Adafruit IO credentials in a local `secrets.h` file.
4. Compile and start the ESP32 simulation.
5. Observe sensor readings, task activity, and alert messages in the Serial Monitor.
6. Monitor published values through your Adafruit IO dashboard.
7. Use the MQTT test button to simulate communication failure and observe offline buffering and recovery.

**Wokwi project:** https://wokwi.com/projects/482265753768013825

Do not commit `secrets.h` or expose API keys in the repository.

## Validation

The integrated project was tested in Wokwi. Validation included:

- FreeRTOS task and queue operation.
- Queue saturation and mutex behaviour.
- Simulated patient and environmental alert conditions.
- Dosage adjustment and bed elevation controls.
- Manual and automatic sampling intervals.
- MQTT disconnection simulation.
- SPIFFS offline buffering and record replay.
- MQTT reconnection and resumption of live publishing.

These results demonstrate simulation-based functionality. Physical hardware deployment and clinical validation are outside the scope of this project.

## Project Limitations

- Sensor readings are simulated in Wokwi.
- Medication dosage adjustment is a software demonstration, not a medical recommendation or real medication control.
- Bed elevation is simulated using a virtual servo.
- The system has not been validated for clinical or real-world patient-care use.

## Repository Structure

```text
Remote-Patient-Risk-Monitoring-System/
├── sketch.ino
├── diagram.json
├── libraries.txt
├── partitions.csv
├── wokwi-project.txt
└── README.md
```

## Author

**S Rithik**

B.Tech – Information Technology

Sathyabama Institute of Science and Technology

---

*Developed as an IoT and embedded systems internship project.*
