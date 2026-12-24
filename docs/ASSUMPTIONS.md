# Assumptions and Design Decisions

## Remote Patient Risk Monitoring System

### 1. Development Environment

- The complete project is developed and validated using the Wokwi simulation platform.
- The ESP32 DevKit C V4 is the selected microcontroller.
- Sensor readings and hardware interactions are simulated.
- Physical hardware deployment and testing are not included in the current project scope.
- The Arduino framework and FreeRTOS are used for embedded application development.

### 2. Patient Monitoring

- Patient temperature, heart rate, SpO2, and motion readings represent simulated measurements.
- Configured thresholds are demonstration values used to identify abnormal conditions.
- These thresholds are not clinical diagnostic criteria.
- The system demonstrates monitoring and alert workflows rather than providing medical diagnoses.

### 3. Environmental Monitoring

- Room temperature, air quality index, and ambient oxygen levels are simulated.
- Environmental readings are assumed to be available to the monitoring tasks.
- Configured thresholds are used for demonstration and alert generation.
- Environmental monitoring values do not represent calibrated measurements from certified instruments.

### 4. FreeRTOS Task Management

- Monitoring, communication, control, and display functions operate through 12 FreeRTOS tasks.
- FreeRTOS queues are used for inter-task data transfer.
- Patient and environmental data use separate queue structures and distribution queues.
- A serial mutex is used to protect shared serial output.
- Watchdog monitoring is used to identify task execution problems.
- Task priorities and stack sizes are configured according to the requirements of the implemented system.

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
- The servo movement is intended to demonstrate control logic rather than actual patient positioning.

### 7. Dynamic Sampling Rate

- The manual sampling interval is configurable from 5 to 60 seconds.
- Automatic sampling uses configured patient and environmental abnormality conditions.
- Abnormal conditions trigger the configured faster sampling interval of 5 seconds.
- Stable conditions allow the sampling interval to increase to 60 seconds.
- Sampling behaviour is demonstrated using simulated readings.
- The configured thresholds and sampling intervals are demonstration parameters.

### 8. MQTT Communication

- MQTT is used to communicate with Adafruit IO.
- Wi-Fi connectivity is provided by the Wokwi simulation environment.
- Adafruit IO credentials are configured separately in a local `secrets.h` file.
- The MQTT test button simulates MQTT communication failure for validation.
- Simulated MQTT failure does not necessarily represent a complete physical Wi-Fi outage.
- MQTT publishing depends on successful network and broker connectivity.

### 9. Offline Storage and Recovery

- SPIFFS is used to store patient and environmental records during MQTT disconnection.
- Stored records are replayed after successful MQTT reconnection.
- Offline replay follows the implemented publication-success checks.
- The current implementation may replay previously published records if a partial replay fails and is retried; therefore, duplicate delivery is possible.
- SPIFFS initialization uses `SPIFFS.begin(true)`, which permits filesystem formatting if mounting fails.
- Formatting after a mount failure may remove previously buffered records.
- Persistence across ESP32 restarts and power failures has not been independently validated.

### 10. Cloud Monitoring

- Adafruit IO provides cloud feeds for patient and environmental information.
- The dashboard contains eight live monitoring feeds and six historical charts.
- Feed updates depend on successful MQTT communication.
- Cloud dashboards are used to observe simulated monitoring values.
- Temporary data rate throttling may affect the frequency of dashboard updates.
- The system does not provide a certified healthcare monitoring service.

### 11. Security

- Credentials are maintained separately from the public source repository.
- The `secrets.h` file is excluded from Git tracking.
- MQTT communication uses the configured secure client connection.
- Production deployment would require additional security review, credential management, certificate validation, and communication-security testing.
- The current simulation does not establish production-level security.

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
- Validation under actual hospital operating conditions.

### 13. Future Scope

Future development may include:

- Physical ESP32 deployment.
- Integration of real patient and environmental sensors.
- Improved input filtering and control stability.
- Enhanced offline data integrity and duplicate prevention.
- Secure communication and production-grade credential management.
- Advanced analytics and intelligent risk assessment.
- Extensive hardware, performance, and safety validation.

---

**Project:** Remote Patient Risk Monitoring System  
**Development Environment:** Wokwi  
**Controller:** ESP32 DevKit C V4  
**Author:** S Rithik
