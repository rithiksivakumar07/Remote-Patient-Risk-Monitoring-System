# System Architecture

## Remote Patient Risk Monitoring System

### 1. Architecture Overview

The Remote Patient Risk Monitoring System is designed using an ESP32 microcontroller running FreeRTOS. The architecture coordinates concurrent patient monitoring, environmental monitoring, medication dosage control, bed elevation control, dynamic sampling, alert management, and cloud communication.

The system uses a modular, task-based architecture to support independent operations, queue-based communication, synchronization, and offline data management.

All components and interactions are implemented and validated using the Wokwi ESP32 simulation environment.

### 2. Architecture Diagram

```mermaid
flowchart TD
    A["ESP32 DevKit V4"]

    subgraph INPUTS["Input and Simulation Layer"]
        B["Patient Monitoring Inputs<br/>Temperature, Heart Rate, SpO2, Motion"]
        C["Environmental Inputs<br/>Room Temperature, AQI, Oxygen"]
        D["Control Inputs<br/>Dosage Pot, Bed Controls, Sampling Pot"]
    end

    subgraph RTOS["FreeRTOS Processing Layer — 12 Tasks"]
        E["sensorTask"]
        F["environmentTask"]
        G["receiverTask"]
        H["environmentReceiverTask"]
        I["alertTask"]
        J["medicalDashboardTask"]
        K["facilityDashboardTask"]
        L["dosageControlTask"]
        M["bedElevationTask"]
        N["samplingControllerTask"]
        O["mqttTask"]
        P["wifiConnectionTask"]

        Q["Patient Data Queues<br/>Main and Distribution Queues"]
        R["Environment Data Queues<br/>Main and Distribution Queues"]

        S["Serial Mutex"]
        T["Task Watchdog"]
    end

    subgraph LOCAL["Local Output Layer"]
        U["OLED Display"]
        V["LED and Buzzer Alerts"]
        W["Servo Motor<br/>Bed Elevation"]
    end

    subgraph NETWORK["Network and Cloud Layer"]
        X["Wi-Fi Connection"]
        Y["MQTT Communication"]
        Z{"MQTT Connected?"}
        AA["Adafruit IO"]
        AB["8 Monitoring Feeds<br/>6 Historical Charts"]
    end

    subgraph OFFLINE["Offline Data Management"]
        AC["SPIFFS Storage<br/>/offline.csv"]
        AD["Buffered Record Replay"]
    end

    A --> B
    A --> C
    A --> D

    B --> E
    C --> F

    E --> Q
    F --> R

    Q --> G
    R --> H

    G --> I
    G --> J
    H --> K

    D --> L
    D --> M
    D --> N

    I --> V
    J --> U
    K --> U
    L --> U
    L --> V
    M --> U
    M --> W

    Q --> O
    R --> O

    O --> Y
    P --> X
    X --> Y

    Y --> Z
    Z -->|Yes| AA
    Z -->|No| AC

    AC --> AD
    AD -->|After reconnection| AA

    AA --> AB

    S -.-> E
    S -.-> F
    S -.-> I
    T -.-> RTOS
```

### 3. Main Components

1. **ESP32 Microcontroller:** Acts as the central controller and executes the monitoring, control, and communication operations.

2. **FreeRTOS Task Management:** Coordinates 12 concurrent tasks responsible for different system functionalities.

3. **Patient Monitoring:** Handles simulated body temperature, heart rate, SpO2, and motion readings.

4. **Environmental Monitoring:** Handles room temperature, air quality index (AQI), and ambient oxygen-level readings.

5. **Medication Dosage Control:** Simulates medication dosage adjustment, monitoring, and alert conditions based on configured dosage ranges.

6. **Bed Elevation Control:** Simulates manual bed positioning and preset elevation control using a servo motor.

7. **Dynamic Sampling Controller:** Adjusts sensor sampling intervals according to the selected operating mode and detected abnormal conditions.

8. **Alert and Dashboard Management:** Provides local alert indications and separates medical and facility monitoring information.

9. **MQTT Communication:** Publishes patient and environmental monitoring information to Adafruit IO using MQTT.

10. **Wi-Fi Connection Management:** Handles wireless network connectivity required for cloud communication.

11. **Queue-Based Communication:** Uses patient and environmental data queues, including distribution queues, for inter-task data transfer.

12. **Synchronization and Task Monitoring:** Uses a serial mutex to protect shared serial output and the task watchdog to monitor task execution.

13. **SPIFFS Offline Storage:** Stores monitoring records when MQTT communication is unavailable and supports buffered data replay after reconnection.

### 4. FreeRTOS Task Architecture

The system uses the following 12 FreeRTOS tasks:

| Task | Responsibility |
|---|---|
| sensorTask | Patient sensor data acquisition |
| environmentTask | Environmental data acquisition |
| receiverTask | Patient data queue processing |
| environmentReceiverTask | Environmental data queue processing |
| alertTask | Alert condition monitoring |
| medicalDashboardTask | Medical monitoring information |
| facilityDashboardTask | Environmental and facility information |
| dosageControlTask | Medication dosage simulation |
| bedElevationTask | Bed elevation control |
| samplingControllerTask | Dynamic sampling interval management |
| mqttTask | MQTT publishing and offline record handling |
| wifiConnectionTask | Wi-Fi connection management |

The tasks communicate through FreeRTOS queues and use synchronization mechanisms where required. Task watchdog monitoring is used to detect unresponsive task execution.

### 5. Communication Flow

The system follows the communication sequence below:

1. Patient and environmental monitoring inputs generate simulated readings.
2. Sensor tasks process the readings and send data through FreeRTOS queues.
3. Receiver tasks distribute the data to the relevant monitoring and processing tasks.
4. Alert, medical dashboard, and facility dashboard tasks process the corresponding information.
5. The MQTT task publishes patient and environmental readings to Adafruit IO when connectivity is available.
6. When MQTT communication is unavailable, monitoring records are buffered in SPIFFS.
7. After MQTT reconnection, buffered records are replayed to Adafruit IO.
8. Normal live data publishing resumes after the buffered records are processed.

### 6. Local Output and Control

The system provides local monitoring and control through the following simulated components:

- **OLED Display:** Displays monitoring information, dosage status, and bed elevation information.
- **LED Indicators:** Provide visual indications for alert conditions.
- **Buzzer:** Provides audible alert output when activated by the alert logic.
- **Servo Motor:** Simulates bed elevation positioning through manual and preset controls.

### 7. Cloud Monitoring and Dashboard

Adafruit IO is used as the cloud monitoring platform. The ESP32 communicates with the platform through MQTT.

The dashboard contains eight live monitoring feeds:

1. Body Temperature
2. Heart Rate Monitor
3. SpO2
4. Motion Detector
5. Ambient Oxygen Level
6. Room Temperature
7. Air Quality Index
8. Flag

Six historical charts provide monitoring trends for heart rate, body temperature, SpO2, room temperature, air quality, and ambient oxygen levels.

### 8. Offline Data Management

SPIFFS provides local storage for monitoring records during MQTT communication failures.

The offline data management process consists of:

- Detecting MQTT disconnection.
- Buffering patient and environmental records in `/offline.csv`.
- Maintaining buffered records until connectivity is restored.
- Reconnecting to MQTT.
- Replaying buffered records to Adafruit IO.
- Resuming normal live publishing.

This mechanism helps preserve monitoring data during temporary communication interruptions.

### 9. Validation Environment

All components, task interactions, simulated sensor behaviour, network communication, dashboard integration, and offline-storage operations were developed and tested using the Wokwi ESP32 simulation environment.

The system was validated through simulation-based functional tests, queue behaviour checks, MQTT connectivity tests, offline buffering and replay tests, and monitoring dashboard verification.

Physical hardware deployment and clinical validation were outside the scope of this project.
