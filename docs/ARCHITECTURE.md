# System Architecture

## Remote Patient Risk Monitoring System

### Architecture Overview

The system uses an ESP32 microcontroller running FreeRTOS to coordinate concurrent monitoring, control, alert, and communication tasks.

### Architecture Diagram

```mermaid
flowchart TD
    A[ESP32 DevKit C V4]

    A --> B[FreeRTOS Task Management]

    B --> C[Patient Monitoring]
    B --> D[Environment Monitoring]
    B --> E[Medication Dosage Control]
    B --> F[Bed Elevation Control]
    B --> G[Dynamic Sampling Controller]
    B --> H[Alert and OLED Display Tasks]
    B --> I[MQTT Communication Task]

    C --> J[Patient Data Queues]
    D --> K[Environment Data Queues]

    J --> I
    K --> I

    I --> L{MQTT Connected?}

    L -->|Yes| M[Adafruit IO]
    L -->|No| N[SPIFFS Offline Storage]

    N --> O[MQTT Reconnection]
    O --> P[Replay Buffered Records]
    P --> M

    M --> Q[Patient Monitoring Feeds]
    M --> R[Environmental Monitoring Feeds]
    M --> S[Alert Flag Feed]
```

### Main Components

1. **ESP32:** Main controller responsible for executing the system.
2. **FreeRTOS:** Manages concurrent tasks and inter-task communication.
3. **Patient monitoring:** Handles simulated body temperature, heart rate, SpO2 and motion readings.
4. **Environmental monitoring:** Handles room temperature, air quality and oxygen-level readings.
5. **Medication dosage control:** Simulates dosage adjustment and alert conditions.
6. **Bed elevation control:** Simulates manual and preset servo positioning.
7. **Dynamic sampling controller:** Changes sampling intervals based on operating mode and abnormal conditions.
8. **MQTT communication:** Publishes monitoring data to Adafruit IO.
9. **SPIFFS:** Buffers records during MQTT disconnection and supports replay after reconnection.

### Communication Flow

- FreeRTOS queues transfer patient and environmental data between tasks.
- MQTT publishes the readings to Adafruit IO.
- SPIFFS stores records when MQTT is unavailable.
- After reconnection, buffered records are replayed and live publishing resumes.

### Validation Environment

All components and interactions were developed and tested using the Wokwi ESP32 simulation environment.
