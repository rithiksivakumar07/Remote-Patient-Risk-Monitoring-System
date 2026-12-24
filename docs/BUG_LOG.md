# Bug Log

## Remote Patient Risk Monitoring System

### 1. Introduction

This document records significant development, configuration, debugging, and integration issues encountered during the implementation and validation of the Remote Patient Risk Monitoring System.

The recorded issues include development environment problems, sensor simulation observations, FreeRTOS task behaviour, MQTT communication, offline data management, and control-system behaviour.

All project validation described in this document was performed using the Wokwi ESP32 simulation environment.

### 2. Bug and Issue Tracking

| ID | Issue | Cause / Observation | Resolution / Action Taken | Status |
|---|---|---|---|---|
| BUG-01 | Ultrasonic sensor returned zero echo time | Initial sensor simulation and connection configuration did not produce valid echo readings. | Tested the sensor configuration and continued validation using the working sensor setup. | Resolved |
| BUG-02 | ESP8266 and Arduino IDE compatibility issues | Board configuration and development environment setup required troubleshooting. | The integrated project was developed using ESP32 DevKit C V4 in Wokwi. | Resolved |
| BUG-03 | Continuous buzzer activation | Buzzer remained active during an earlier USB-connected test. | Removed the unnecessary buzzer configuration from that earlier project setup. | Resolved |
| BUG-04 | MQTT task watchdog timeout | MQTT connection and offline replay operations caused watchdog timing issues. | Reviewed connection handling and added watchdog servicing during offline replay. | Resolved in subsequent validation |
| BUG-05 | Duplicate environmental MQTT publishing | An older environmental queue publishing block remained alongside the newer success-checked implementation. | Removed the duplicate block to prevent repeated queue consumption and unchecked publishing. | Resolved |
| BUG-06 | Offline data replay and recovery | Buffered patient and environmental records needed to be retained during simulated MQTT failure and replayed after reconnection. | Implemented SPIFFS buffering, MQTT reconnection, and offline record replay. | Validated |
| BUG-07 | SPIFFS initial mount failure | Wokwi initially reported a mount error during SPIFFS initialization. | Used `SPIFFS.begin(true)` to permit formatting and mounting during initialization. | Validated in simulation |
| BUG-08 | Manual bed elevation target fluctuation | Small potentiometer changes could cause minor target fluctuations. | Manual control remained functional during Wokwi validation. Additional filtering may be considered as a future improvement. | Improvement identified |

### 3. Additional Validation Observations

The following behaviours were examined during system integration and testing:

**3.1 FreeRTOS Queue Behaviour**

Queue capacity and queue operations were tested. A full queue rejected an additional item, and a new item was successfully accepted after an existing item was removed.

**3.2 Medication Dosage Control**

Dosage input mapping, normal, warning and critical ranges, confirmation handling, and alert cooldown behaviour were tested using simulated inputs.

**3.3 Dynamic Sampling**

Manual sampling interval adjustment and automatic sampling behaviour were tested. Abnormal conditions selected the configured shorter interval, while stable conditions selected the longer interval.

**3.4 MQTT Data Rate Warning**

Adafruit IO displayed a temporary data rate throttling warning during dashboard integration. Live monitoring and historical charts continued to display data. The existing publishing implementation was retained without modification.

### 4. Validation Notes

- MQTT failure and recovery were tested using the Wokwi simulation test button.
- Offline patient and environmental records were buffered in SPIFFS.
- Successful MQTT reconnection and buffered record replay were observed.
- Watchdog stability was observed in subsequent validation runs.
- Queue capacity and data-transfer behaviour were tested.
- Medication dosage and dynamic sampling behaviours were tested using controlled simulated inputs.
- All validation described in this document was conducted in Wokwi simulation.

### 5. Known Limitations and Future Improvements

- Manual bed elevation control may benefit from additional input filtering or a deadband to reduce minor target fluctuations.
- Partial offline replay failures may cause previously published records to be published again during a subsequent retry.
- SPIFFS initialization using `SPIFFS.begin(true)` can format the filesystem if mounting fails, potentially removing previously buffered records.
- Physical hardware reliability and clinical performance have not been evaluated.

### 6. Conclusion

The identified development and integration issues were addressed or documented through the debugging and validation process. The final simulated implementation supports concurrent monitoring, local control, MQTT communication, offline buffering, and recovery through buffered record replay.

This bug log documents software and simulation observations. It does not represent physical hardware fault testing or clinical validation.
