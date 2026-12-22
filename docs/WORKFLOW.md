# System Workflow

## Remote Patient Risk Monitoring System

### 1. System Startup

- ESP32 initializes the required peripherals and configurations.
- SPIFFS is mounted for offline data storage.
- FreeRTOS queues and synchronization mechanisms are initialized.
- Monitoring, control, alert, display and communication tasks are created.

### 2. Data Acquisition

- Patient monitoring tasks collect simulated temperature, heart rate, SpO2 and motion readings.
- Environmental monitoring tasks collect room temperature, air quality and oxygen-level readings.
- Data is transferred between tasks using FreeRTOS queues.

### 3. Data Processing and Monitoring

- Patient and environmental readings are evaluated against configured thresholds.
- Alert conditions are identified.
- The medication dosage module evaluates the simulated dosage setting.
- The bed elevation module processes manual and preset position commands.
- The sampling controller adjusts the sampling interval according to the selected mode and monitored conditions.

### 4. Display and Alert Handling

- OLED displays relevant monitoring and control information.
- Alert tasks handle configured warning and critical conditions.
- LED and buzzer indicators provide simulated alerts.

### 5. MQTT Communication

- The MQTT task checks the connection to Adafruit IO.
- When connected, patient and environmental readings are published to their respective feeds.
- Successful publication is followed by removal of the corresponding queued record.

### 6. Offline Data Handling

- When MQTT communication is unavailable, patient and environmental records are stored in SPIFFS.
- The system continues its monitoring operations.
- MQTT reconnection is attempted using a retry mechanism.
- Once the connection is restored, buffered records are replayed.
- Live MQTT publishing resumes after the replay process.

### Workflow Diagram

```mermaid
flowchart TD
    A([System Start]) --> B[Initialize ESP32 and Peripherals]
    B --> C[Mount SPIFFS]
    C --> D[Initialize FreeRTOS Queues and Tasks]
    D --> E[Acquire Patient and Environmental Data]

    E --> F[Process Readings and Evaluate Thresholds]
    F --> G[Update OLED and Handle Alerts]
    F --> H[Medication Dosage Evaluation]
    F --> I[Bed Elevation Control]
    F --> J[Dynamic Sampling Controller]

    G --> K[MQTT Communication Task]
    K --> L{MQTT Connected?}

    L -->|Yes| M[Publish Data to Adafruit IO]
    M --> N{All Feed Publications Successful?}
    N -->|Yes| O[Remove Published Queue Record]
    N -->|No| P[Retain Queue Record]
    P --> K

    L -->|No| Q[Buffer Records in SPIFFS]
    Q --> R[Retry MQTT Connection]
    R --> L

    O --> E
    P --> E

    Q --> S{Connection Restored?}
    S -->|No| R
    S -->|Yes| T[Replay Offline Records]
    T --> U[Resume Live MQTT Publishing]
    U --> E
```

### Validation

The workflow was validated through Wokwi simulation, including monitoring operations, control functions, MQTT disconnection simulation, SPIFFS buffering, reconnection and offline record replay.

All testing was performed in a simulated environment; physical hardware validation was not conducted.
