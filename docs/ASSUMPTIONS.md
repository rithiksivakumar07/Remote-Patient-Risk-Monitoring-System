# Assumptions and Design Decisions
## Remote Patient Risk Monitoring System

### 1. Development Environment

- The complete project is developed and validated using the Wokwi simulation platform.
- The ESP32 DevKit C V4 is the selected microcontroller.
- Sensor readings and hardware interactions are simulated.
- Physical hardware deployment and testing are not included in the current project scope.

### 2. Patient Monitoring

- Patient temperature, heart rate, SpO2, and motion readings represent simulated measurements.
- Configured thresholds are demonstration values used to identify abnormal conditions.
- These thresholds are not clinical diagnostic criteria.
- The system demonstrates monitoring and alert workflows rather than providing medical diagnoses.

### 3. Environmental Monitoring

- Room temperature, air quality index, and ambient oxygen levels are simulated.
- Environmental readings are assumed to be available to the monitoring tasks.
- Configured thresholds are used for demonstration and alert generation.

### 4. FreeRTOS Task Management

- Monitoring, communication, control, and display functions operate through FreeRTOS tasks.
- FreeRTOS queues are used for inter-task data transfer.
- Mutexes are used to protect shared serial output.
- Watchdog monitoring is used to identify task execution problems.

### 5. Medication Dosage Adjustment

- Dosage input is simulated using a potentiometer.
- The configured 0–100 mg/hr range is a demonstration input range.
- Normal, warning, and critical ranges are software-defined.
- Critical conditions use a confirmation mechanism.
- No actual medication is administered or controlled.
- The module must not be used for real clinical dosage decisions.

### 6. Bed Elevation Control

- A virtual servo represents the bed elevation mechanism.
- The simulated operating range is 0–90 degrees.
- Preset positions are 10, 45, and 90 degrees.
- Manual positioning is performed using a potentiometer.
- The simulation does not establish the mechanical safety of a physical hospital bed.

### 7. Dynamic Sampling Rate

- The manual sampling interval is configurable from 5 to 60 seconds.
- Automatic sampling uses configured patient and environmental abnormality conditions.
- Abnormal conditions trigger faster sampling.
- Stable conditions allow longer sampling intervals.
- Sampling behaviour is demonstrated using simulated readings.

### 8. MQTT Communication

- MQTT is used to communicate with Adafruit IO.
- Wi-Fi connectivity is provided by the Wokwi simulation environment.
- Adafruit IO credentials are configured separately in a local `secrets.h` file.
- The MQTT test button simulates communication failure for validation.
- Simulated MQTT failure does not necessarily represent a complete physical Wi-Fi outage.

### 9. Offline Storage and Recovery

- SPIFFS is used to store patient and environmental records during MQTT disconnection.
- Stored records are replayed after successful MQTT reconnection.
- Offline replay follows the implemented publication-success checks.
- The current implementation may replay previously published records if a partial replay fails and is retried; therefore, duplicate delivery is possible.
- Persistence across ESP32 restarts and power failures has not been independently validated.

### 10. Cloud Monitoring

- Adafruit IO provides cloud feeds for patient and environmental information.
- Feed updates depend on successful MQTT communication.
- Cloud dashboards are used to observe simulated monitoring values.
- The system does not provide a certified healthcare monitoring service.

### 11. Security

- Credentials are maintained separately from the public source repository.
- The `secrets.h` file is excluded from Git tracking.
- Production deployment would require additional security review, credential management, and communication-security validation.

### 12. Scope and Limitations

The project demonstrates an integrated IoT and embedded monitoring architecture through simulation.

It does not claim:

- Clinical accuracy.
- Medical-device certification.
- Real-time emergency response capability.
- Physical sensor accuracy.
- Mechanical safety of a real bed.
- Validated medication administration.
- Production-level security or reliability.

### 13. Future Scope

Future development may include physical ESP32 deployment, real sensor integration, secure communication, improved data integrity, advanced analytics, and extensive hardware and safety validation.

---

**Project:** Remote Patient Risk Monitoring System  
**Development Environment:** Wokwi  
**Controller:** ESP32 DevKit C V4  
**Author:** S Rithik
