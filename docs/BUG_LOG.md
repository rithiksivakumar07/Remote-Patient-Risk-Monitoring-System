# Bug Log
## Remote Patient Risk Monitoring System

This document records significant development and integration issues encountered during the implementation and Wokwi validation of the project.

| ID | Issue | Cause / Observation | Resolution | Status |
|---|---|---|---|---|
| BUG-01 | Ultrasonic sensor returned zero echo time | Initial sensor simulation and connection configuration did not produce valid echo readings. | Tested the sensor configuration and continued validation using the working sensor setup. | Resolved |
| BUG-02 | ESP8266 and Arduino IDE compatibility issues | Board configuration and development environment setup required troubleshooting. | The integrated project was developed using ESP32 DevKit C V4 in Wokwi. | Resolved |
| BUG-03 | Continuous buzzer activation | Buzzer remained active during an earlier USB-connected test. | Removed the unnecessary buzzer configuration from that earlier project setup. | Resolved |
| BUG-04 | MQTT task watchdog timeout | MQTT connection and offline replay operations caused watchdog timing issues. | Reviewed connection handling and added watchdog servicing during offline replay. | Validated in subsequent Wokwi tests |
| BUG-05 | Duplicate environmental MQTT publishing | An older environmental queue publishing block remained alongside the newer success-checked implementation. | Removed the duplicate block to prevent repeated queue consumption and unchecked publishing. | Resolved |
| BUG-06 | Offline data replay and recovery | Buffered patient and environmental records needed to be retained during simulated MQTT failure and replayed after reconnection. | Implemented SPIFFS buffering, MQTT reconnection, and offline record replay. | Validated |
| BUG-07 | SPIFFS initial mount failure | Wokwi initially reported a mount error during SPIFFS initialisation. | Used `SPIFFS.begin(true)` to permit formatting and mounting during initialisation. | Validated in simulation |
| BUG-08 | Manual bed elevation target fluctuation | Small potentiometer changes could cause minor target fluctuations. | The manual control remained functional during Wokwi validation. Further filtering may be considered. | Improvement identified |

## Validation Notes

- MQTT failure and recovery were tested through the Wokwi test button.
- Offline patient and environmental records were buffered in SPIFFS.
- Successful MQTT reconnection and buffered record replay were observed.
- Watchdog stability was observed in subsequent validation runs.
- All validation described in this document was conducted in Wokwi simulation.

## Notes

This bug log documents development observations and their resolutions. It does not represent physical hardware fault testing.
