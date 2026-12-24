# Remote Patient Risk Monitoring System

An ESP32-based IoT patient monitoring and risk alert system developed using FreeRTOS, MQTT, SPIFFS, and Adafruit IO. The project integrates patient and environmental monitoring, intelligent control mechanisms, and offline data handling in a unified Wokwi simulation.

## Project Overview

The Remote Patient Risk Monitoring System demonstrates how embedded systems and IoT technologies can be combined to monitor simulated patient and environmental parameters.

The ESP32 coordinates 12 FreeRTOS tasks responsible for sensor simulation, data processing, alerts, display updates, control functions, Wi-Fi management, and MQTT communication.

Monitoring data is published to Adafruit IO dashboards, while SPIFFS provides local offline buffering when MQTT communication is unavailable.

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
- Patient health parameters and environmental conditions distributed to dedicated monitoring tasks.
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

The ESP32 runs 12 concurrent FreeRTOS tasks for monitoring, data processing, alert handling, local control, display updates, Wi-Fi management, and MQTT communication.

Patient and environmental information is transferred through FreeRTOS queues. A mutex protects shared serial output, while watchdog monitoring supports task execution supervision.

MQTT publishes monitoring data to Adafruit IO. When MQTT communication is unavailable, patient and environmental records are buffered locally using SPIFFS and replayed after reconnection.

## Adafruit IO Monitoring

The system publishes simulated patient and environmental readings through eight live monitoring feeds.

**Patient monitoring**
- Body temperature
- Heart rate
- SpO2
- Motion detection

**Environmental monitoring**
- Room temperature
- Air quality index
- Ambient oxygen level

A combined flag feed is also used for alert status.

The Adafruit IO dashboard includes eight live monitoring widgets and six historical charts for observing measurement trends.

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

## Project Evidence

Screenshots documenting system implementation and Wokwi simulation validation are available in the [`Evidence`](./Evidence/) folder.

The evidence includes the complete circuit, FreeRTOS execution, patient and environmental monitoring, control modules, MQTT communication, offline buffering, and Adafruit IO dashboard.

## Validation

The integrated project was tested using Wokwi. Validation included:

- FreeRTOS task creation and queue operation.
- Queue saturation and mutex behaviour.
- Simulated patient and environmental alert conditions.
- Dosage adjustment and bed elevation controls.
- Manual and automatic sampling intervals.
- MQTT disconnection simulation.
- SPIFFS offline buffering and record replay.
- MQTT reconnection and resumption of live publishing.
- Adafruit IO feed and dashboard updates.

These results demonstrate simulation-based functionality. Physical hardware deployment and clinical validation are outside the scope of this project.

## Project Limitations

- Sensor readings are simulated in Wokwi.
- Medication dosage adjustment is a software demonstration, not a medical recommendation or real medication control.
- Bed elevation is simulated using a virtual servo.
- Partial offline replay failures may result in duplicate cloud records when previously published records are retried.
- Persistence across physical power failures has not been independently validated.
- The system has not been validated for clinical or real-world patient-care use.

## Repository Structure

```text
Remote-Patient-Risk-Monitoring-System/
│
├── Evidence/
│   ├── 01_wokwi_circuit.png
│   ├── 02_system_initialization.png
│   ├── 03_freertos_execution.png
│   ├── 04_offline_buffering.png
│   ├── 05_wifi_connection_and_sampling.png
│   ├── 06_medication_dosage_control.png
│   ├── 07_bed_elevation_control.png
│   ├── 08_dynamic_sampling_and_mqtt_test.png
│   ├── 09_mqtt_reconnection_attempt.png
│   ├── 10_oled_monitoring_display.png
│   └── 11_adafruit_io_complete_dashboard.png
│
├── docs/
│   ├── ARCHITECTURE.md
│   ├── ASSUMPTIONS.md
│   ├── BUG_LOG.md
│   ├── SELF_ATTESTATION.md
│   ├── TECHNICAL_REPORT.md
│   └── WORKFLOW.md
│
├── sketch.ino
├── diagram.json
├── libraries.txt
├── partitions.csv
├── wokwi-project.txt
├── README.md
└── .gitignore
```

### Folder Description

- **Evidence/** – Screenshots documenting the circuit, system initialization, FreeRTOS execution, monitoring modules, MQTT communication, and Adafruit IO dashboard.
- **docs/** – Project architecture, workflow, technical report, bug log, assumptions, and self-attestation documentation.
- **sketch.ino** – Main ESP32 application source code.
- **diagram.json** – Wokwi circuit configuration.
- **libraries.txt** – Required project libraries.
- **partitions.csv** – ESP32 flash partition configuration.
- **wokwi-project.txt** – Wokwi project configuration.
- **README.md** – Project overview and execution instructions.
- **.gitignore** – Excludes local and sensitive files from Git tracking.

## Author

**S Rithik**

B.Tech – Information Technology

Sathyabama Institute of Science and Technology

---

*Developed as an IoT and embedded systems internship project.*
