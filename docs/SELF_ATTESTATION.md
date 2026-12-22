# Self-Attestation Checklist
## Remote Patient Risk Monitoring System

### 1. Project Implementation

- [x] ESP32 DevKit C V4 configured in Wokwi.
- [x] FreeRTOS-based concurrent task architecture implemented.
- [x] Patient monitoring module implemented.
- [x] Environmental monitoring module implemented.
- [x] Dual-role monitoring architecture implemented.
- [x] Simulated medication dosage adjustment implemented.
- [x] Simulated bed elevation control implemented.
- [x] Manual and automatic sampling-rate control implemented.
- [x] MQTT communication with Adafruit IO integrated.
- [x] SPIFFS-based offline data buffering implemented.
- [x] MQTT reconnection and buffered record replay implemented.

### 2. Functional Validation

- [x] FreeRTOS task creation verified.
- [x] Queue communication tested.
- [x] Queue saturation tested.
- [x] Mutex-based serial output protection tested.
- [x] Watchdog failure behaviour demonstrated in an isolated test.
- [x] Patient and environmental alert conditions tested using controlled simulated values.
- [x] Dosage input mapping tested.
- [x] Critical dosage confirmation workflow tested.
- [x] Bed elevation manual control tested.
- [x] Bed elevation preset positions tested.
- [x] Manual sampling interval tested.
- [x] Automatic sampling behaviour tested.
- [x] MQTT live publishing verified.
- [x] Offline buffering during simulated MQTT failure verified.
- [x] MQTT reconnection verified.
- [x] Buffered record replay verified.
- [x] Live MQTT publishing after recovery verified.

### 3. Integration and Documentation

- [x] Integrated Wokwi project created.
- [x] Required libraries listed.
- [x] ESP32 partition configuration included.
- [x] GitHub repository created.
- [x] Main project source uploaded.
- [x] README documentation prepared.
- [x] System architecture documented.
- [x] System workflow documented.
- [x] Technical report prepared.
- [x] Bug log prepared.
- [x] Assumptions document prepared.

### 4. Security and Project Management

- [x] Adafruit IO key regenerated after exposure.
- [x] Credentials excluded from GitHub.
- [x] `secrets.h` excluded through `.gitignore`.
- [ ] Final GitHub repository review completed.
- [ ] Screenshots organised.
- [ ] Demonstration video recorded.
- [ ] Final internship report reviewed.
- [ ] Final submission checklist completed.

### 5. Validation Limitations

- Testing was conducted in Wokwi simulation.
- Physical ESP32 hardware testing was not performed.
- Sensor readings are simulated.
- Clinical validation and medical-device certification were not performed.
- Production-level security and reliability have not been established.

### 6. Declaration

I confirm that the project implementation and validation activities described in this document reflect the work performed in the Wokwi simulation environment.

I understand that simulation-based validation does not establish physical hardware performance or clinical suitability.

**Project:** Remote Patient Risk Monitoring System

**Author:** S Rithik

**Institution:** Sathyabama Institute of Science and Technology

**Date:** 22/12/2026
