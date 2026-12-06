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

## Final Report

Don't forget to make the GitHub pages public website!
If you’ve never made a GitHub pages website before, you can follow this webpage (though, substitute your final project repository for the GitHub username one in the quickstart guide):  [https://docs.github.com/en/pages/quickstart](https://docs.github.com/en/pages/quickstart)

### 1. Video

### 2. Images

<div style="display:flex; justify-content:center; align-items:center; gap:15px; flex-wrap:nowrap; margin-bottom:15px;">

  <img src="finalimages/55801.jpg"
       style="width:220px; height:280px; object-fit:cover; margin:0; float:none;">

  <img src="finalimages/IMG_8983.jpeg"
       style="width:260px; height:330px; object-fit:cover; margin:0; float:none;">

  <img src="finalimages/IMG_8986.jpeg"
       style="width:220px; height:280px; object-fit:cover; margin:0; float:none;">

</div>

<div style="display:flex; justify-content:center; align-items:center; gap:15px; flex-wrap:nowrap;">

  <img src="finalimages/IMG_9007.jpeg"
       style="width:220px; height:280px; object-fit:cover; margin:0; float:none;">

  <img src="finalimages/IMG_9008.jpeg"
       style="width:220px; height:280px; object-fit:cover; margin:0; float:none;">

</div>

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

#### **3.1 Software Requirements Specification (SRS) Results**

| ID     | Description                                                                                                                                                                                                                                                                                                                                                                                           | Validation Outcome                                                                                                                                                                            |
| ------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SRS-01 | The system shall measure the FSR readings from each of the five instrumented fingers and the palm at least every 100 milliseconds.                                                                                                                                                                                                                                                                    | Validated, oscilloscope measurements showed sampling intervals of 58.27–65.87 ms during idle operation and 19.38–24.72 ms during active operation.                                            |
| SRS-02 | The system shall independently detect contact with the football at each of the five instrumented fingers and the palm using predefined FSR thresholds.                                                                                                                                                                                                                                                | Validated, ADC readings and contact flags were monitored through the debugger while applying and removing pressure.                                                                           |
| SRS-03 | Upon classifying a catching attempt as a catch, the system shall illuminate the green LED on the pointer finger within 100 milliseconds and keep it illuminated for three seconds. The LED shall remain off for unsuccessful catching attempts.                                                                                                                                                                | Validated through functional testing. Oscilloscope measurements verified a three-second illumination duration, and the final software activates the LED upon successful catch classification. |
| SRS-04 | The system shall measure the orientation of the hand using an IMU at least every 100 milliseconds.                                                                                                                                                                                                                                                                                                    | Validated, oscilloscope measurements showed orientation update intervals of 55.89–68.27 ms during idle operation and 18.38–25.71 ms during active operation.                                  |
| SRS-05 | Upon detecting a catching attempt, the system shall record which fingers and whether the palm made contact with the football.                                                                                                                                                                                                                                                                         | Validated, individual finger and palm contact locations were recorded and highlighted in green on the LCD hand graphic.                                                                       |
| SRS-06 | Upon classifying a catching attempt, the system shall display the catch/drop result, total number of attempts, palm contact information, and a graphical representation of individual finger contact on the wrist-mounted LCD within 500 milliseconds.                                                                                                                                                | Confirmed through functional testing. Preliminary oscilloscope measurements showed an LCD response time of 312.58 ms.                                                                         |
| SRS-07 | The system shall classify an attempt as a catch when at least two instrumented fingers maintain simultaneous contact for at least 600 milliseconds, finger bending is detected, and the hand moves at least 3 degrees along any axis during the attempt. If these conditions are not satisfied, the attempt shall be classified as a drop. Palm contact shall not be required for a successful catch. | Validated, catch and drop conditions were tested.            |
| SRS-08 | The system shall start a training session when force is applied to the index FSR for three seconds and stop the session when force is applied to both the index and thumb FSRs for three seconds. Upon ending the session, the system shall display the total number of attempts, catches, and drops.                                                                                                 | Validated, both three-second session controls were tested, and the LCD successfully displayed the final session summary.                                                              |

#### **3.2 Hardware Requirements Specification (HRS) Results**

| ID     | Description                                                                                                                                                                             | Validation Outcome                                                                                                                                                |
| ------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | The system shall include an LED on the pointer finger to indicate a successful catch and an LCD display to provide visual feedback to the user (catching results and individual finger contact). | Validated, the LED indicated successful catches, and the LCD displayed catching results and individual contact locations.                                         |
| HRS-02 | The system shall include force-sensitive resistors (FSRs) positioned on all five fingers and the palm to detect contact between the football and the glove.                             | Validated, FSR functionality was verified by monitoring ADC readings with and without applied pressure.                                                           |
| HRS-03 | The system shall include a microcontroller that acquires and processes sensor data on the glove.                                                                                        | Validated, the AVR128DB48 successfully acquired and processed sensor data and controlled the LED and LCD outputs.                                                 |
| HRS-04 | The sensors, wiring, and wrist-mounted electronics shall be securely attached while allowing the wearer to open and close their hand and perform a catching motion.                     | Validated,                               |
| HRS-05 | The system shall include flex sensors positioned along all five fingers to measure finger bending during a catching attempt.                                                            | Validated, flex sensors detected finger bending using calibrated straight and bent reference values of 0 and 3863, respectively, and a bending threshold of 2000. |
| HRS-06 | The system shall include an IMU to measure hand orientation during catching attempts.                                                                                                   | Validated, X, Y, and Z orientation readings were verified through the serial monitor and displayed on the LCD.                                                    |


### 4. Conclusion

### Final Project Proposal

### 1. Abstract

Our final project is a smart football receiver glove designed to collect data about a player’s hand movement and ball contact during a catch. The glove will use flex sensors to measure finger movement and pressure sensors placed along the fingers and palm to determine where the football makes contact with the hand. The sensor data will be processed by a microcontroller mounted near the wrist, with feedback provided through LEDs and an LCD display. 


### 2. Motivation

Catching a football involves several factors, including hand-eye coordination, positioning, timing, and hand movement. Some football players are able to consistently make difficult catches, even while being defended in double or triple coverage, while other players may drop passes that make direct contact with their hands. While exceptional catching ability is often attributed to a player simply being a naturally gifted athlete, we are interested in seeing whether measurable differences in how players use their hands during a catch can provide more insight.
Our project focuses specifically on the hand mechanics involved in catching, rather than attempting to measure every factor that contributes to a successful catch. By measuring finger flex and pressure at different locations on the hand, we want to examine how the fingers close around the football, where the ball contacts the hand, and how these measurements differ between completed catches and drops. The intended purpose is to provide measurable feedback that could help players better understand their catching technique instead of relying only on visual observation. This project is interesting because it combines embedded systems and wearable technology with sports performance, allowing sensor data to provide athletes with more detailed feedback about their catching technique.


### 3. System Block Diagram
![System Block Diagram](5190_System_Block_Diagram.png)

### 4. Design Sketches
![Design Sketch](design_sketch.png)

### 5. Final Demo Goals
For the final demonstration, the smart football receiver glove will be worn by one team member, with the glove on one hand and the microcontroller and supporting electronics secured near the wrist. Another team member will throw a football to the person wearing the glove so that we can demonstrate how the flex and pressure sensors respond during actual catching attempts. We will perform multiple trials, including successful catches and drops, as well as throws at different speeds. The sensor data will be processed by the microcontroller, and the LEDs and LCD display will provide feedback from each attempt.
The main physical constraint for the demonstration will be space. We do not need enough room for long-distance passes, but we will need enough separation between the thrower and receiver to safely throw the football harder or softer and create different catching conditions. The sensors, wiring, and wrist-mounted electronics will also need to be securely attached so that they remain connected and do not interfere with the person’s ability to catch the football.


### 6. Sprints and MVP Demo

## Sprint Review #1 (Nov 6 → Nov 13)

### Last week's progress

Tested one of our fingertip pressure sensors by having two team members apply different levels of force. We used the debugger to observe how the sensor readings changed as pressure was applied. This allowed us to begin testing SRS-01 and SRS-02, although we still need to test all five fingertip sensors and establish a threshold for detecting contact.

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

## Sprint Review #2 (Nov 14 → Nov 20)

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

## MVP Demo (Nov 21 → Nov 25)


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

### 4. Conclusion

The goal of CatchIQ was to turn a football catch into measurable data, and the final glove does that. It senses contact at all five fingertips and the palm, measures finger bending with five flex sensors, tracks hand orientation with an IMU, and classifies each attempt as a catch or drop. After every attempt, the wrist mounted LCD shows the result, the attempt count, and a hand graphic with each contacted area highlighted in green, while the index LED confirms successful catches.

This project taught us how much of embedded design is about managing shared resources and timing. With 11 analog sensors, an LCD, an IMU, and an LED, we ran out of analog inputs on the AVR128DB48 and added an MCP3008 external ADC. Because it shares the SPI bus with the LCD, we learned to give each device its own chip-select line and keep the ADC deselected during LCD traffic. We also learned to use the IMU's built-in FIFO, which stores every gyroscope sample so our Z-rotation stays accurate even when the main loop is busy updating the display. We are proud that the full system runs together on a microcontroller we haven't used before in class.

Our approach changed several times as we tested. We replaced the OLED with an LCD that had a larger screen, reduced the number of finger LEDs from five to a single index finger LED that signals a catch, and moved finger contact feedback to the LCD hand graphic. We shortened the session start and stop hold time from 5 seconds to 3 seconds. When we switched to new flex sensors, the readings increased instead of decreased when bent, so we recalibrated them and reversed the bend check.

One obstacle we did not anticipate was an error where flashing the board would stall on "Erasing" or fail verification, and the IMU was sometimes not detected over I2C. After about three hours of troubleshooting, we found out that the issue was a simple wiring error, where we accidentally connected the AVR's 5V pin to the power rail instead of the 3.3V pin. This problem taught us to check power, grounding, and wiring before assuming the code was at fault. Tuning thresholds was also harder than expected, since each FSR and flex sensor reads differently depending on the sensor and how it sits on the glove, so every sensor needed its own thresholds with hysteresis. Another issue we faced was soldering wires to the perfboard. Unfortunately, the wires could not be securely soldered onto the board, and kept falling off. A potential solution would have been to solder header pins instead to insert the wires. Looking back, we would move the wiring to a perfboard earlier instead of relying on a breadboard for so long and plan the full pin map at the start, before discovering we needed an external ADC.

If we had more time, the next steps would have been to move all the wiring to a perfboard, and also figure out a better way to mount all the components to the glove and wrist. One method recommended by the professor is to use two gloves, with the sensors in between.

## References

[ST7735 Library](https://github.com/adafruit/Adafruit-ST7735-Library)
