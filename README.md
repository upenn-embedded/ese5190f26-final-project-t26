# Final Project

**Team Number: 26**

**Team Name: CatchIQ **

| Team Member Name | Email Address                     |
|------------------|-----------------------------------|
| Demetrius Bosket | dbosket@engineering.com           |
| Aliya Rose       | rose7@engineering.upenn.edu       |
| Ryan Jermany     | rjermany@engineering.upenn.edu    |

**GitHub Repository URL: https://github.com/upenn-embedded/ese5190f26-final-project-t26.git**

**GitHub Pages Website URL:** [for final submission]*

## Final Project Proposal

### 1. Abstract

Our final project is a smart football receiver glove designed to collect data about a player’s hand movement and ball contact during a catch. The glove will use flex sensors to measure finger movement and pressure sensors placed along the fingers and palm to determine where the football makes contact with the hand. The sensor data will be processed by a microcontroller mounted near the wrist, with feedback provided through LEDs and an LCD display. 


### 2. Motivation

Catching a football involves several factors, including hand-eye coordination, positioning, timing, and hand movement. Some football players are able to consistently make difficult catches, even while being defended in double or triple coverage, while other players may drop passes that make direct contact with their hands. While exceptional catching ability is often attributed to a player simply being a naturally gifted athlete, we are interested in seeing whether measurable differences in how players use their hands during a catch can provide more insight.
Our project focuses specifically on the hand mechanics involved in catching, rather than attempting to measure every factor that contributes to a successful catch. By measuring finger flex and pressure at different locations on the hand, we want to examine how the fingers close around the football, where the ball contacts the hand, and how these measurements differ between completed catches and drops. The intended purpose is to provide measurable feedback that could help players better understand their catching technique instead of relying only on visual observation. This project is interesting because it combines embedded systems and wearable technology with sports performance, allowing sensor data to provide athletes with more detailed feedback about their catching technique.


### 3. System Block Diagram
![System Block Diagram](5190_MVP_diagram.png)

### 4. Design Sketches
![Design Sketch](design_sketch.png)

### 5. Software Requirements Specification (SRS)

| ID     | Description                                                                                                                                                                                                              |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SRS-01 | The system shall measure the FSR readings from each of the five instrumented fingers and the palm at least every 100 milliseconds.                                                                                                               |
| SRS-02 | The system shall independently detect contact with the football at each of the five instrumented fingers and the palm using predefined FSR thresholds.                                                                                                                                       |
| SRS-03 | Upon detecting continuous finger contact for at least 600 milliseconds, the system shall illuminate the corresponding green LED within 100 milliseconds and keep it illuminated for three seconds after the catching attempt is classified. |
| SRS-04 | The system shall measure the orientation of the hand using an IMU at least every 100 milliseconds.                                                                                |
| SRS-05 | Upon detecting a catching attempt, the system shall record which instrumented fingers and whether the palm made contact with the football.                                                                          |
| SRS-06 | Upon classifying a catching attempt, the system shall display the catch/drop result, total number of attempts, and palm contact information on the wrist-mounted LCD within 500 milliseconds.                                                                               |
| SRS-07 | The system shall classify an attempt as a catch when at least two instrumented fingers maintain simultaneous contact for at least 600 milliseconds, finger bending is detected, and the hand moves at least 3 degrees along any axis during the attempt. If these conditions are not satisfied, the attempt shall be classified as a drop. Palm contact shall not be required for a successful catch.                                                                              |
| SRS-08 | The system shall start a training session when force is applied to the index FSR for three seconds and stop the session when force is applied to both the index and thumb FSRs for three seconds. Upon ending the session, the system shall display the total number of attempts, catches, and drops.                                                                             |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

FSR - Force Sensitive Resistor
MCU – Microcontroller Unit
IMU – Inertial Measurement Unit

**6.2 Functionality**

| ID     | Description                                                                                                                        |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | The system shall include LEDs and an LCD display to provide visual feedback to the user. |
| HRS-02 | The system shall include force-sensitive resistors (FSRs) positioned on four fingers (index, middle, ring, thumb) and the palm to detect contact between the football and the glove.                                                           |
| HRS-03 | The system shall include a microcontroller that acquires and processes sensor data on the glove.      |
| HRS-04 | The sensors, wiring, and wrist-mounted electronics shall be securely attached while allowing the wearer to open and close their hand and perform a catching motion.                       |
| HRS-05 | The system shall include flex sensors positioned along four fingers (index, middle, ring, thumb) to measure finger bending during a catching attempt.                      |
| HRS-06 | The system shall include an IMU to measure hand orientation during catching attempts.                    |

### 7. Bill of Materials (BOM)
The glove will use an AVR128DB48 Curiosity Nano as the main microcontroller to acquire and process sensor data and control the system outputs. This board was chosen over the ATmega328PB as it has more pins. Four force sensitive resistors (FSR) will measure force at the thumb, index, middle, and ring fingers, while an additional FSR will measure force at the palm. Four flex sensors will measure finger bending, and an IMU will provide hand orientation measurements.

For user feedback, five green LEDs will provide individual visual feedback for each instrumented finger. A wrist mounted LCD display will show catch information. The system will be powered by a USB power bank. All these components combined satisfy our hardware and software requirements.

[Link to BOM](https://docs.google.com/spreadsheets/d/1_B6uWRneqBXu7FqnM_QbYX6_AaVamgAWyCMd1XTN4fg/edit?usp=sharing)

### 8. Final Demo Goals
For the final demonstration, the smart football receiver glove will be worn by one team member, with the glove on one hand and the microcontroller and supporting electronics secured near the wrist. Another team member will throw a football to the person wearing the glove so that we can demonstrate how the flex and pressure sensors respond during actual catching attempts. We will perform multiple trials, including successful catches and drops, as well as throws at different speeds. The sensor data will be processed by the microcontroller, and the LEDs and LCD display will provide feedback from each attempt.
The main physical constraint for the demonstration will be space. We do not need enough room for long-distance passes, but we will need enough separation between the thrower and receiver to safely throw the football harder or softer and create different catching conditions. The sensors, wiring, and wrist-mounted electronics will also need to be securely attached so that they remain connected and do not interfere with the person’s ability to catch the football.


### 9. Sprint Planning

| Milestone  | Functionality Achieved |
| ---------- | ---------------------- |
| Sprint #0 (Oct 11 → Nov 6) | Design, Architecture, and Parts Procurement: Architecture, interfaces, and parts list finalized in time for to begin development. |
| Sprint #1 (Nov 6 → Nov 13) | Subsystem Development: Glove subsystems work on the bench, independently. | 
| Sprint #2 (Nov 14 → Nov 20) | Integration and Test: Subsystems combined on the glove; MVP demo working end to end. | 
| Hardening and Final Demo (Nov 21 → Dec 4)   | Robustness, enclosure, dashboard polish, final demo | 
 
### Sprint 0: Design (→ Nov 6)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Hardware requirements, block diagram, and interface control document (pin map, data struct, packet format) | All Sign Off | Docs in the repo and agreed by the team |
| Power budget | Demetrius | Power parts chosen with rationale |
| Sensor selection and conditioning circuit design | Aliya, Demetrius| Parts chosen; schematic sketch |
| Console tech stack, dashboard wireframe, and metric definitions | Aliya, Ryan | Stack running; wireframe and metrics reviewed |
| Consolidated BOM | Ryan | Submitted by the Nov 6 parts meeting |
 
### Sprint 1: Subsystems (Nov 6 → Nov 13)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Firmware libraries for force, flex, and IMU sensors | Aliya, Demetrius | Each sensor reads correctly over serial |
| Sensor characterization and calibration | Aliya, Demetrius | Raw values converted to approximate units |
| Sensor aggregation app | Aliya | All sensors sampled and timestamped at defined rates |
| Power source on the breadboard | Demetrius, Ryan | Stable regulated supply from the battery |
| Console receiver with simulated data and logging | Ryan | Packets parsed, displayed, and saved to CSV |
| Live data visualization v1 | Ryan | Real-time plots of all sensor channels |
 
### Sprint 2: Integration and MVP (Nov 14 → Nov 25)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Full breadboard integration on battery power | Aliya, Demetrius | All sensors run on one MCU, untethered |
| MCU transmit interface | Aliya | Aggregated data packed and sent per the interface doc |
| End-to-end data path | Demetrius | Live data outputted on the wrist display |
| Catch detection and event capture | Aliya, Demetrius | Catches detected and sent as event packets |
| Catch metrics and catch log on the dashboard | Ryan | Metrics shown for each catch |
| Glove mock-up integration (sensors, wiring, wrist mount) | Aliya, Demetrius | Hardware secured on the glove; readings valid while worn |
| Iterative on-glove testing and tuning | All | MVP flow works three times in a row |
 
### Hardening and Final Demo (Nov 21 → Dec 4)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Mounting durability and wristband finish | Aliya | No failures across a full test session |
| Link-loss buffering, battery, and range verification | Demetrius | No lost events; runtime and range recorded |
| Dashboard polish and data export | Ryan | Session summary and export work |
| Requirements verification and demo prep | All | Every requirement verified; run sheet ready |

**This is the end of the Project Proposal section. The remaining sections will be filled out based on the milestone schedule.**

## Sprint Review #1

### Last week's progress

Tested one of our fingertip pressure sensors by having two team members apply different levels of force. We used the debugger to observe how the sensor readings changed as pressure was applied. This allowed us to begin testing SRS-01 and SRS-02, although we still need to test all four fingertip sensors and establish a threshold for detecting contact.

![One fingertip ADC reading test](/testimages/5190_fingertip_1_test.png)
The 0x0FD7 is the value that populated after we applied our full force to the sensor, the values below are empty because the code is meant to account for all five sensors. 

Partially tested HRS-03 by confirming that our microcontroller can acquire data from one fingertip pressure sensor. 

Began working toward HRS-06, which involves using the IMU to measure hand orientation during catching attempts.

![IMU test showing X, Y, Z angles](/testimages/SRS04_HRS06_imu_orientation.png)
The IMU test we did, showing x, y, and z angles. 


Added code for our fingertip pressure sensors, [flex sensors], and palm pressure sensor. We created separate files (fingertip.c, fingertip.h, flex.c, flex.h, palm.c, and palm.h) to organize our sensor functions.

### Current state of project

We currently have our IMU, LCD display, and one fingertip pressure sensor. We are still waiting for the rest of our components to arrive.

We have begun developing the software for our sensors and have successfully observed changes in pressure readings from one fingertip sensor.

We are still in the subsystem development and testing stage, with additional sensor testing and integration planned for next week.

### Next week's plan

As more of our components arrive, we plan to continue testing the remaining pressure sensors, flex sensors, IMU, and LCD display individually.

Begin testing the pressure sensors with an actual football to see how the readings differ from applying pressure with our fingers.

Continue developing and integrating most of the software and hardware, including sensor readings, contact detection, and display feedback.

Begin testing two sensors together, potentially the thumb and another finger or the palm and one finger, before integrating all of the sensors.

If possible, attach one or two sensors to the glove for initial testing. We do not plan to mount all of the components onto the glove yet, since we want to verify that the sensors work individually and together before full integration.

## Sprint Review #2

### Last week's progress

Continued testing and integrating the hardware and software components for the smart football glove.

Successfully attached our pointer-finger FSR to the actual glove and tested its connection with the LCD.

Began testing the RGB LED and connecting it to the microcontroller.

Continued developing the LCD interface for starting a session and displaying instructions.

Worked on updating several hardware and software requirements based on our progress:

HRS-01: Changed the display requirement from an OLED to an LCD to reflect the display we are currently using.

HRS-04: Continued working toward securely attaching the sensors and equipment to the glove and wrist attachment.

HRS-05: Updated the requirement to include testing whether the flex sensors can detect when a finger is fully bent.
### Flex Sensor Bent
![Alt text](./testimages/SRS07_HRS05_flex-bent.png)
### Flex Sensor Unbent
![Alt text](./testimages/SRS07_HRS05_flex-unbent.png)

SRS-08: Changed the start/stop session hold time from 5 seconds to 3 seconds. We also began implementing the process where the user holds the pointer-finger FSR for 3 seconds to start a session, releases pressure, and is instructed to get into their catch-ready position. The user then has 5 seconds to hold that position while the IMU collects orientation measurements to calculate an average starting position.

### Current state of project
We currently have one working pointer-finger FSR attached to the glove. We are still waiting to integrate the remaining fingertip FSRs.

The LCD is connected and can display the session interface and instructions.

We are developing the process where the user holds the pointer-finger FSR for 3 seconds to start a session, releases pressure, and then has 5 seconds to get into their catch-ready position.

During those 5 seconds, the IMU will collect orientation measurements and calculate an average to establish the user's starting hand position.

We are continuing to integrate the RGB LED, flex sensors, palm FSR, and IMU into the overall system.

The components are still connected through the breadboard. However, the glove can now be worn while testing the one fingertip FSR .

![Glove + current wiring setup](5190_Sprint2_Glove.jpg)


### Next week's plan
Prepare for our MVP demonstration by integrating as many of the remaining components as possible.

Integrate the RGB LED, flex sensors, palm FSR, and IMU with the existing LCD and fingertip FSRs.

Test the integrated system while wearing the glove and using an actual football.

Begin transitioning the hardware from the breadboard to the wrist-mounted setup.

Aim to demonstrate the core functionality of the smart glove, with components (FSR, flex sensor, RGB) on the palm, pointer finger, and thumb. 

## MVP Demo


During our MVP demonstration, we demonstrated the Smart Football Receiver Glove's ability to detect catching attempts, classify catches and drops, measure hand orientation, and provide visual feedback through LEDs and a wrist-mounted LCD interface.

Our current prototype includes two fingertip FSRs (index and thumb), one palm FSR, one flex sensor on the index finger, two green LEDs, an IMU, and an LCD. The user can initiate a training session, perform multiple catching attempts, receive feedback after each attempt, and view a summary of their total attempts, catches, and drops at the end of the session. Although we demonstrated the core functionality of our system, additional sensors, LEDs, threshold testing, and wearable hardware integration are required before the final demonstration.

A catch is recorded when both fingertip sensors meet the grip duration requirement, hand movement is detected, and the flex sensor detects bending during the attempt. A drop is recorded when these conditions are not satisfied, including when only one fingertip or only the palm makes contact. Once the remaining three fingertip sensors are integrated, the catch detection logic will be updated to require contact from at least two of the five fingers rather than specifically the index finger and thumb.

Software Requirements Specification (SRS) Validation

SRS-01	Partially met The remaining three fingertip FSRs need to be integrated. The programmed sampling interval is 100 ms, but actual timing still needs to be validated.
SRS-02	Partially met Contact detection must be extended to the remaining fingers.
SRS-03	Partially met Three additional LEDs must be integrated. 
SRS-04	Fully met Actual sampling timing still needs verification.
SRS-05	Partially met The system records qualifying fingertip contact during each attempt and provides feedback through the corresponding LEDs, but the remaining three fingertip FSRs need to be integrated. Palm contact is recorded and displayed on the LCD. 
SRS-06	Partially met/Needs revision Individual force measurements are not currently displayed.
SRS-07	Fully me
During the MVP demonstration, the system used the following conditions to classify catching attempts:
Parameter	Current requirement
Index FSR contact	ADC value ≥ 520
Thumb FSR contact	ADC value ≥ 320
Grip duration	Both fingers held for at least 600 ms
Hand movement	At least 3° along any axis
Flex sensor	ADC value ≤ 2000
Palm contact	Optional
Release confirmation	50 ms
SRS-08	Fully met


Hardware Requirements Specification (HRS) Validation

HRS-01	Partially met Three additional green LEDs must be added.
HRS-02	Partially met	The remaining FSRs must be added to the middle, ring, and pinky fingers.
HRS-03	Fully met
HRS-04	Partially met	The electronics are still connected to an external breadboard and have not been mounted on the wrist.
HRS-05	Partially metAdditional flex sensors must be integrated along the remaining fingers.
HRS-06	Fully met

What is the riskiest part remaining of your project?
The two riskiest remaining components are hardware integration and the accuracy of the catch/drop classification.

How do you plan to de-risk this?
To reduce the risk associated with hardware integration, we plan to transfer the circuit onto a smaller protoboard and use tape, adhesive, and appropriate wire management to securely attach the sensors and electronics to the glove. We will test the glove's mobility and electrical connections throughout the integration process.

To reduce the risk associated with catch/drop detection, we will conduct repeated catching and dropping experiments, collect sensor readings, and adjust the thresholds based on the measured data. We will also test different finger combinations, grip durations, and hand movements to improve the reliability of the classification algorithm.

![Catch Detection](mvpdemo/catchdetected.jpeg)

![Drop Detection](mvpdemo/dropdetected.jpeg)

![End of Session Summary](mvpdemo/sessionendsummary.jpeg)

![Current Setup](mvpdemo/setup.jpeg)

![Leds During Catch](mvpdemo/ledswithcontact.jpeg)

*Updated Block Diagram

## Final Report

Don't forget to make the GitHub pages public website!
If you’ve never made a GitHub pages website before, you can follow this webpage (though, substitute your final project repository for the GitHub username one in the quickstart guide):  [https://docs.github.com/en/pages/quickstart](https://docs.github.com/en/pages/quickstart)

### 1. Video

### 2. Images

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

| ID     | Description                                                                                               | Validation Outcome                                                                          |
| ------ | --------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------- |
| SRS-01 | The IMU 3-axis acceleration will be measured with 16-bit depth every 100 milliseconds +/-10 milliseconds. | Confirmed, logged output from the MCU is saved to "validation" folder in GitHub repository. |

#### 3.2 Hardware Requirements Specification (HRS) Results

| ID     | Description                                                                                                                        | Validation Outcome                                                                                                      |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | A distance sensor shall be used for obstacle detection. The sensor shall detect obstacles at a maximum distance of at least 10 cm. | Confirmed, sensed obstacles up to 15cm. Video in "validation" folder, shows tape measure and logged output to terminal. |
|        |                                                                                                                                    |                                                                                                                         |

### 4. Conclusion


## References

[ST7735 Library](https://github.com/adafruit/Adafruit-ST7735-Library)
