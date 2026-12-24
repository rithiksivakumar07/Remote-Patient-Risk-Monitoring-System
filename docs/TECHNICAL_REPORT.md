# Technical Report
# Remote Patient Risk Monitoring System

**Project Domain:** Internet of Things (IoT), Embedded Systems and Real-Time Operating Systems

**Development Platform:** Wokwi

**Controller:** ESP32 DevKit C V4

**Author:** S Rithik

**Degree:** B.Tech – Information Technology

**Institution:** Sathyabama Institute of Science and Technology

---

## 1. Abstract

The Remote Patient Risk Monitoring System is an IoT-based embedded system developed to demonstrate concurrent patient and environmental monitoring, intelligent control mechanisms, and reliable data communication.

The system uses an ESP32 microcontroller with FreeRTOS to execute multiple tasks concurrently. Simulated patient parameters, including body temperature, heart rate, oxygen saturation (SpO2), and motion, are monitored alongside environmental parameters such as room temperature, air quality index, and oxygen level.

The project integrates six major modules: Multi-Sensor Expansion Using FreeRTOS, Dual-Role IoT Monitoring, Smart Medication Dosage Adjustment, Intelligent Remote Bed Elevation Control, Smart Dynamic Sampling Rate, and Advanced Offline Detection.

MQTT communication is used to publish monitoring data to Adafruit IO. SPIFFS provides local offline data buffering during communication failures. After reconnection, buffered records are replayed to the cloud platform.

The complete system was implemented and validated through Wokwi simulation, demonstrating task coordination, monitoring logic, alert handling, dynamic sampling, and offline communication recovery.

## 2. Introduction

Healthcare monitoring systems increasingly use IoT technologies to support continuous observation of patient conditions and surrounding environments.

Traditional monitoring approaches may require continuous manual observation and may face limitations when monitoring data cannot be transmitted because of network interruptions.

This project demonstrates an integrated embedded monitoring solution using an ESP32 microcontroller, FreeRTOS, MQTT, and cloud-based dashboards.

The system combines patient monitoring, environmental monitoring, simulated control mechanisms, alert handling, and offline data management in a single application.

## 3. Problem Statement

A monitoring system must handle multiple activities concurrently while maintaining reliable communication and responding to abnormal conditions.

The main challenges addressed in this project are:

- Managing multiple monitoring and control operations concurrently.
- Organising communication between independent tasks.
- Identifying abnormal patient and environmental readings.
- Providing separate patient and facility monitoring information.
- Supporting configurable monitoring intervals.
- Maintaining monitoring data when MQTT communication becomes unavailable.
- Restoring cloud communication and replaying buffered records after reconnection.

## 4. Project Objectives

The objectives are:

1. Implement concurrent monitoring using FreeRTOS.
2. Establish queue-based inter-task communication.
3. Develop separate medical and facility monitoring functions.
4. Implement simulated medication dosage adjustment and alert logic.
5. Implement remote bed elevation control using a servo model.
6. Develop automatic and manual sampling-rate control.
7. Implement MQTT communication with Adafruit IO.
8. Develop SPIFFS-based offline buffering and replay.
9. Validate integrated functionality through Wokwi simulation.

## 5. Development Environment and Technologies

| Component | Technology |
|---|---|
| Microcontroller | ESP32 DevKit C V4 |
| Programming language | C/C++ |
| Development framework | Arduino framework |
| Real-time operating system | FreeRTOS |
| Simulation platform | Wokwi |
| Communication protocol | MQTT |
| Cloud platform | Adafruit IO |
| Offline storage | SPIFFS |
| Display | SSD1306 OLED |
| Temperature sensor model | DS18B20 |
| Motion sensor model | PIR |
| Position actuator model | Servo motor |

### 5.1 FreeRTOS

FreeRTOS manages concurrent tasks, task priorities, queues, mutexes, and watchdog monitoring.

### 5.2 MQTT

MQTT provides communication between the ESP32 simulation and Adafruit IO. Patient and environmental readings are published to dedicated feeds.

### 5.3 SPIFFS

SPIFFS provides local storage for patient and environmental records during MQTT communication failures.

## 6. System Implementation

The project was implemented as six integrated functional modules using an ESP32 microcontroller and FreeRTOS.

The final application contains 12 FreeRTOS tasks responsible for patient monitoring, environmental monitoring, data distribution, alert handling, medical and facility dashboards, medication dosage control, bed elevation control, dynamic sampling, MQTT communication, and Wi-Fi connection management.

The modules operate concurrently using FreeRTOS queues, synchronization mechanisms, and watchdog monitoring.

### 6.1 Task 1 – Multi-Sensor Expansion Using FreeRTOS

This module establishes the concurrent execution framework.

**Implementation:**

- Created independent tasks for patient sensing, environmental monitoring, data distribution, MQTT communication, alert handling, and display updates.
- Used FreeRTOS queues to transfer patient and environmental records.
- Used mutex protection for shared serial output.
- Integrated task watchdog monitoring.
- Monitored queue capacity and queue utilisation.

**Validation:**

- Verified task creation and execution.
- Tested queue saturation and rejected queue operations.
- Tested mutex-based output protection.
- Conducted a watchdog failure demonstration in an isolated test configuration.

### 6.2 Task 2 – Dual-Role IoT Monitoring System

This module separates patient monitoring from facility environmental monitoring.

**Medical monitoring:**

- Body temperature
- Heart rate
- SpO2

**Facility monitoring:**

- Room temperature
- Air quality index
- Ambient oxygen level

Separate FreeRTOS tasks and data distribution queues are used for both monitoring roles.

**Validation:**

Controlled readings were used to verify abnormal conditions, including elevated heart rate, reduced SpO2, elevated temperature, high AQI, and low oxygen level.

### 6.3 Task 3 – Smart Medication Dosage Adjustment System

This module demonstrates simulated medication dosage adjustment.

**Implementation:**

- A potentiometer provides the simulated dosage input.
- The input is mapped to a dosage range of 0–100 mg/hr.
- Normal, warning, and critical operating ranges are defined.
- An OLED displays dosage information and system status.
- Critical conditions require confirmation through a push button.
- LED and buzzer indicators provide simulated alerts.

**Validation:**

Different potentiometer values were tested to verify dosage mapping, warning and critical states, confirmation handling, and alert recovery.

This module is a software demonstration only. It does not calculate medically appropriate dosages or control actual medication delivery.

### 6.4 Task 4 – Intelligent Remote Bed Elevation Control

This module simulates bed positioning using a servo motor.

**Implementation:**

- Manual positioning through a potentiometer.
- Preset positions at 10°, 45°, and 90°.
- Smooth servo movement towards the target position.
- OLED display of current and target elevation.

**Validation:**

Manual adjustment and all three preset positions were tested in Wokwi.

### 6.5 Task 5 – Smart Dynamic Sampling Rate

This module adjusts the monitoring interval according to operating mode and monitored conditions.

**Implementation:**

- Manual and automatic operating modes.
- Configurable sampling interval from 5 to 60 seconds.
- Automatic faster sampling when configured abnormal conditions are detected.
- Longer sampling intervals during stable conditions.
- Potentiometer-based manual interval selection.

**Validation:**

The minimum and maximum manual sampling intervals were tested. Abnormal readings were used to verify automatic fast sampling, while stable readings were used to verify the longer sampling interval.

### 6.6 Task 6 – Advanced Offline Detection

This module provides data buffering and recovery during MQTT communication failures.

**Implementation:**

- MQTT connection monitoring.
- Simulated MQTT failure using a dedicated test button.
- Patient and environmental record buffering using SPIFFS.
- Reconnection attempts using a retry mechanism.
- Offline record replay after successful reconnection.
- Resumption of live MQTT publishing.

**Validation:**

MQTT failure was simulated while the monitoring system continued operating. Patient and environmental records were stored locally. Following reconnection, buffered records were replayed and live publishing resumed.

A final targeted Wokwi test at a five-second sampling interval verified offline buffering and successful replay of four records in the recovery cycle.

### 6.7 Integrated FreeRTOS Task Architecture

The final implementation coordinates the following 12 FreeRTOS tasks:

| Task | Responsibility |
|---|---|
| sensorTask | Patient sensor data acquisition |
| environmentTask | Environmental data acquisition |
| receiverTask | Patient data processing |
| environmentReceiverTask | Environmental data processing |
| alertTask | Alert condition monitoring |
| medicalDashboardTask | Medical monitoring information |
| facilityDashboardTask | Environmental and facility monitoring |
| dosageControlTask | Medication dosage simulation |
| bedElevationTask | Bed elevation control |
| samplingControllerTask | Dynamic sampling management |
| mqttTask | MQTT publishing and offline data handling |
| wifiConnectionTask | Wi-Fi connection management |

Patient and environmental information is transferred through their respective FreeRTOS queue structures and distribution queues.

A serial mutex protects shared serial output, while task watchdog monitoring helps identify unresponsive task execution.

## 7. System Integration

The six modules were integrated into a unified ESP32 application.

FreeRTOS queues provide communication between monitoring tasks and their respective processing and publishing tasks. Mutex protection is used for shared serial output, and watchdog monitoring supports task execution supervision.

Patient and environmental information is published to Adafruit IO through dedicated MQTT feeds. The combined flag feed communicates alert status.

The Adafruit IO dashboard contains eight live monitoring feeds and six historical charts covering patient and environmental parameters.

When MQTT communication becomes unavailable, the offline detection module stores patient and environmental records in SPIFFS. Following successful reconnection, buffered records are replayed to the corresponding cloud feeds, and normal live publishing resumes.

The integrated application combines monitoring, local control, cloud communication, and offline data management within a single FreeRTOS-based system.

## 8. Testing and Validation

Testing was conducted using Wokwi simulation and the Adafruit IO dashboard.

| Test area | Validation performed |
|---|---|
| FreeRTOS | Task creation and concurrent execution |
| Queues | Queue communication and saturation |
| Mutex | Shared serial output protection |
| Watchdog | Watchdog failure demonstration |
| Patient monitoring | Simulated patient parameter readings |
| Environmental monitoring | Simulated environmental readings |
| Dosage control | Input mapping and alert conditions |
| Bed elevation | Manual and preset positioning |
| Dynamic sampling | Manual and automatic intervals |
| MQTT | Cloud publishing |
| Offline detection | SPIFFS buffering during simulated failure |
| Recovery | MQTT reconnection and record replay |

The final offline recovery test confirmed that records were buffered during simulated disconnection, replayed after reconnection, and followed by resumed live publishing.

The system was validated through simulation; physical ESP32 deployment was not performed.

### 8.1 Offline Recovery Validation

A targeted Wokwi test was performed to validate offline data buffering and recovery.

During simulated MQTT disconnection:

- Patient and environmental monitoring continued.
- Monitoring records were stored in SPIFFS.
- The system maintained buffered records until communication recovery.

After MQTT reconnection:

- Buffered records were replayed.
- A final targeted recovery test verified successful replay of four records.
- Normal live MQTT publishing resumed.

This test demonstrated the implemented offline buffering and recovery workflow within the simulation environment.

The current replay mechanism may produce duplicate cloud entries if a partial replay fails and is retried. Exactly-once delivery has not been established.

## 9. Challenges and Solutions

### 9.1 Concurrent Task Management

**Challenge:** Coordinating multiple monitoring and communication activities.

**Solution:** FreeRTOS tasks, queues, mutexes, and watchdog monitoring were integrated.

### 9.2 MQTT Communication Failure

**Challenge:** Maintaining monitoring operations when cloud communication is unavailable.

**Solution:** SPIFFS offline buffering and automatic MQTT reconnection were implemented.

### 9.3 Data Replay

**Challenge:** Restoring buffered data after communication recovery.

**Solution:** Buffered patient and environmental records were read and replayed through the MQTT publishing mechanism.

### 9.4 Sampling Interval Management

**Challenge:** Supporting different monitoring intervals based on operating conditions.

**Solution:** A dynamic sampling controller was implemented with manual and automatic modes.

## 10. Limitations

- All patient and environmental sensor readings are simulated.
- The project was developed and validated using Wokwi.
- Physical hardware testing has not been conducted.
- Medication dosage adjustment is a software demonstration, not a clinical decision system.
- Bed elevation is simulated using a servo motor.
- The project is not certified for medical or clinical use.
- Partial offline replay failures may result in duplicate cloud records.
- SPIFFS formatting after a mount failure may remove previously buffered records.
- Persistence across physical power failures has not been independently validated.
- Network and cloud availability depend on the simulation environment and external service availability.

## 11. Future Enhancements

Potential future improvements include:

- Deployment on physical ESP32 hardware.
- Integration of actual patient monitoring sensors.
- Secure device authentication and encrypted communication.
- Improved data integrity and offline storage management.
- Enhanced cloud analytics and historical visualisation.
- More advanced abnormal-condition detection.
- Role-based access control and user authentication.
- Extensive hardware reliability and safety testing.

## 12. Conclusion

The Remote Patient Risk Monitoring System demonstrates the integration of IoT communication, real-time task management, simulated patient monitoring, environmental monitoring, and offline data recovery.

The six implemented modules provide a unified framework for concurrent monitoring, alert handling, simulated control operations, dynamic sampling, and reliable MQTT communication.

The use of FreeRTOS enables concurrent task execution, while MQTT and Adafruit IO provide cloud connectivity. SPIFFS supports offline record buffering and replay during communication interruptions.

The integrated system was successfully validated through Wokwi simulation, demonstrating the intended software and communication workflows.

The project provides a practical foundation for further exploration of embedded systems, IoT architecture, and real-time monitoring applications.

---

## Project Resources

**GitHub Repository:**  
https://github.com/rithiksivakumar07/Remote-Patient-Risk-Monitoring-System

**Wokwi Simulation:**  
https://wokwi.com/projects/482265753768013825

**Cloud Platform:**  
Adafruit IO

---

**Author:** S Rithik
**Institution:** Sathyabama Institute of Science and Technology  
**Degree:** B.Tech – Information Technology
