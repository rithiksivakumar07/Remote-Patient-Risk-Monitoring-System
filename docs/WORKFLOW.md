# System Workflow

## Remote Patient Risk Monitoring System

### 1. Introduction

This document describes the operational workflow of the Remote Patient Risk Monitoring System. The system uses an ESP32 microcontroller with FreeRTOS to coordinate patient monitoring, environmental monitoring, medication dosage simulation, bed elevation control, dynamic sampling, alerts, and cloud communication.

The complete workflow is implemented and validated in the Wokwi simulation environment.

### 2. System Initialization

When the ESP32 starts, the system performs the following initialization operations:

1. Initializes the serial communication interface.
2. Initializes the required input and output components.
3. Initializes the OLED display and servo motor.
4. Initializes SPIFFS for offline data storage.
5. Initializes Wi-Fi and MQTT communication.
6. Creates the required FreeRTOS queues and synchronization resources.
7. Creates and starts the system's FreeRTOS tasks.
8. Registers the relevant tasks with the task watchdog.

### 3. Patient Monitoring Workflow

1. The patient monitoring task generates simulated patient readings.
2. The monitored parameters include body temperature, heart rate, SpO2, and motion status.
3. Patient data is organized into a structured data record.
4. The data is transferred through FreeRTOS queues.
5. Receiver and distribution tasks process the data.
6. Medical dashboard and alert tasks use the received information.
7. The MQTT task handles cloud publishing when connectivity is available.

### 4. Environmental Monitoring Workflow

1. The environmental monitoring task generates simulated environmental readings.
2. The monitored parameters include room temperature, air quality index, and ambient oxygen level.
3. Environmental readings are organized into an environmental data record.
4. The data is transferred through FreeRTOS queues.
5. The environmental receiver task processes the readings.
6. The facility dashboard task handles environmental monitoring information.
7. The MQTT task publishes the environmental readings to Adafruit IO when connected.

### 5. Medication Dosage Control Workflow

1. The dosage potentiometer provides a simulated dosage adjustment input.
2. The system maps the input value to the configured dosage range.
3. The dosage controller evaluates the selected dosage level.
4. The dosage status is classified into normal, warning, or critical ranges.
5. Warning and critical conditions activate the configured alert logic.
6. Critical conditions require confirmation through the control button.
7. The OLED display presents the dosage status and relevant information.

This feature is a simulation of dosage monitoring and does not control actual medication delivery.

### 6. Bed Elevation Control Workflow

1. The user selects manual or preset bed elevation control.
2. In manual mode, the potentiometer determines the target elevation.
3. In preset mode, the available buttons select predefined elevation positions.
4. The bed elevation task calculates the target position.
5. The servo motor moves gradually towards the selected position.
6. The OLED display presents the current and target elevation information.

The simulated bed elevation range is 0 to 90 degrees.

### 7. Dynamic Sampling Workflow

1. The sampling controller monitors the selected operating mode.
2. In manual mode, the potentiometer determines the sampling interval.
3. The manual sampling interval can be adjusted between 5 and 60 seconds.
4. In automatic mode, the controller evaluates patient and environmental abnormal conditions.
5. Abnormal conditions select a shorter sampling interval.
6. Stable conditions select a longer sampling interval.
7. The active sampling interval is used by the monitoring process.

Configured automatic sampling behaviour:

- Abnormal conditions: 5-second sampling interval.
- Stable conditions: 60-second sampling interval.

### 8. Alert Management Workflow

1. Patient and dosage monitoring information is evaluated by the relevant processing tasks.
2. The alert task monitors configured patient risk conditions.
3. When an alert condition is detected, the corresponding LED and buzzer indications are activated.
4. Dosage alerts follow their configured warning and critical handling logic.
5. The OLED display presents relevant monitoring or alert information.
6. Alert outputs follow the configured timing and cooldown behaviour.

### 9. MQTT and Cloud Communication Workflow

1. The Wi-Fi connection task manages wireless network connectivity.
2. The MQTT task establishes communication with Adafruit IO.
3. Patient monitoring data is published to the corresponding MQTT feeds.
4. Environmental monitoring data is published to its corresponding feeds.
5. The alert flag feed is updated when the monitored flag state changes.
6. Adafruit IO displays the incoming information through live monitoring widgets and historical charts.

### 10. Offline Storage and Data Replay Workflow

When MQTT communication becomes unavailable, the system follows an offline data management process:

1. The MQTT task detects that the connection is unavailable.
2. Pending patient and environmental records are retrieved from their respective queues.
3. Records are appended to the SPIFFS file `/offline.csv`.
4. Successfully stored queue records are removed from their respective queues.
5. The system continues its monitoring operations while buffering records.
6. When MQTT connectivity is restored, the system initiates offline record replay.
7. Buffered records are parsed and published to their corresponding Adafruit IO feeds.
8. Successfully completed replay allows normal live publishing to continue.

If replay encounters a publishing failure, the buffered file is retained for a subsequent retry. Previously published records may be duplicated during a partial replay retry.

### 11. Overall System Workflow Diagram

```mermaid
flowchart TD
    A["ESP32 Startup"]
    B["Initialize Components, SPIFFS, Wi-Fi and MQTT"]
    C["Create FreeRTOS Queues and Start Tasks"]

    A --> B
    B --> C

    C --> D["Patient Monitoring"]
    C --> E["Environmental Monitoring"]
    C --> F["Medication Dosage Control"]
    C --> G["Bed Elevation Control"]
    C --> H["Dynamic Sampling Controller"]

    D --> I["Patient Data Queues"]
    E --> J["Environmental Data Queues"]

    I --> K["Patient Data Processing"]
    J --> L["Environmental Data Processing"]

    K --> M["Alert and Medical Dashboard"]
    L --> N["Facility Dashboard"]

    F --> O["Dosage Status and Alerts"]
    G --> P["Servo and OLED Output"]

    M --> Q["MQTT Communication"]
    N --> Q

    Q --> R{"MQTT Connected?"}

    R -->|Yes| S["Publish Live Monitoring Data"]
    R -->|No| T["Buffer Records in SPIFFS"]

    T --> U["Wait for MQTT Reconnection"]
    U --> V["Replay Buffered Records"]
    V --> S

    S --> W["Adafruit IO Dashboard"]
```

### 12. Monitoring Dashboard Workflow

The Adafruit IO dashboard provides live and historical monitoring information.

The dashboard contains eight live feeds:

1. Body Temperature
2. Heart Rate Monitor
3. SpO2
4. Motion Detector
5. Ambient Oxygen Level
6. Room Temperature
7. Air Quality Index
8. Flag

Six historical charts provide visual trends for:

- Heart Rate History
- Body Temperature History
- SpO2 History
- Room Temperature History
- Air Quality History
- Ambient Oxygen History

### 13. Validation and Testing

The system workflow was tested using the Wokwi ESP32 simulation environment.

Validation activities included:

- FreeRTOS task execution and queue communication.
- Patient and environmental monitoring.
- Medication dosage status and alert handling.
- Manual and preset bed elevation control.
- Manual and automatic sampling interval adjustment.
- MQTT connectivity and cloud publishing.
- SPIFFS offline record buffering.
- MQTT reconnection and buffered record replay.
- Adafruit IO live feed and historical chart verification.

All validation was performed in simulation. Physical hardware deployment and clinical validation were outside the scope of this project.
