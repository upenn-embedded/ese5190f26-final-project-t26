# Final Project

**Team Number:**

**Team Name:**

| Team Member Name | Email Address                     |
|------------------|-----------------------------------|
| Demetrius Bosket | dbosket@engineering.com           |
| Aliya Rose       | rose7@engineering.upenn.edu       |
| Ryan Jermany     | rjermany@engineering.upenn.edu    |

**GitHub Repository URL:**

**GitHub Pages Website URL:** [for final submission]*

## Final Project Proposal

### 1. Abstract

### 2. Motivation

### 3. System Block Diagram
![System Block Diagram](ESE5190_System_Block_Diagram.png)

### 4. Design Sketches

### 5. Software Requirements Specification (SRS)

| ID     | Description                                                                                                                                                                                                              |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SRS-01 | The system shall measure the force applied to each of the four instrumented fingers through the corresponding force sensors at least every 100 milliseconds.                                                                                                                 |
| SRS-02 | The system shall detect whether each of the four instrumented fingers has made contact with the football based on the measured data.                                                                                                                                           |
| SRS-03 | Upon detecting finger contact, the system shall illuminate the corresponding RGB LED within 100 milliseconds. |
| SRS-04 | The system shall measure the orientation of each hand using an IMU at least every 100 milliseconds.                                                                                |
| SRS-05 | Upon detecting a catch, the system shall record which of the four instrumented fingers made contact with the ball and the corresponding measured force.                                                                                |
| SRS-06 | Upon detecting a catch, the system shall display the recorded finger contact and force information on the wrist mounted display within 500 milliseconds.                                                                               |
| SRS-07 | The system shall identify a catch event using the combined measurements from the four finger sensors.                                                                               |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

Here, you will define any special terms, acronyms, or abbreviations you plan to use for hardware

**6.2 Functionality**

| ID     | Description                                                                                                                        |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | The system shall transmit data wirelessly to a console device (laptop, tablet, or base station). |
| HRS-02 | The system shall include at least two different types of sensors (i.e. force, bend, or motion).                                                           |
| HRS-03 | The system shall include a microcontroller that acquires and processes sensor data on the glove.      |
| HRS-04 | The system shall operate for at least TBD hours on a single full charge.                       |

### 7. Bill of Materials (BOM)


### 8. Final Demo Goals


### 9. Sprint Planning

| Milestone  | Functionality Achieved |
| ---------- | ---------------------- |
| Sprint #0 (Oct 11 → Nov 6) | Design, Architecture, and Parts Procurement: Architecture, interfaces, and parts list finalized in time for to begin development. |
| Sprint #1 (Nov 6 → Nov 13) | Subsystem Development: Glove subsystems work on the bench, independently. | 
| Sprint #2 (Nov 14 → Nov 25) | Integration and Test: Subsystems combined on the glove; MVP demo working end to end. | 
| Sprint #3 (Nov 30 → Dec 4)   | Robustness, enclosure, dashboard polish, final demo | 
 
### Sprint 0: Design (→ Nov 6)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Hardware requirements, block diagram, and interface control document (pin map, data struct, packet format) | All Sign Off | Docs in the repo and agreed by the team |
| Wireless protocol selection and power budget | Demetrius | Protocol and power parts chosen with rationale |
| Sensor selection and conditioning circuit design | Aliya, Demetrius| Parts chosen; schematic sketch |
| Console tech stack, dashboard wireframe, and metric definitions | Aliya, Ryan | Stack running; wireframe and metrics reviewed |
| Consolidated BOM | Ryan | Submitted by the Nov 6 parts meeting |
 
### Sprint 1: Subsystems (Nov 6 → Nov 13)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Firmware libraries for force, flex, and IMU sensors | Aliya, Demetrius | Each sensor reads correctly over serial |
| Sensor characterization and calibration | Aliya, Demetrius | Raw values converted to approximate units |
| Sensor aggregation app | Aliya | All sensors sampled and timestamped at defined rates |
| Wireless link bring-up and driver API | Demetrius | MCU sends packets to the laptop; range and throughput tested |
| Power source on the breadboard | Demetrius, Ryan | Stable regulated supply from the battery |
| Console receiver with simulated data and logging | Ryan | Packets parsed, displayed, and saved to CSV |
| Live data visualization v1 | Ryan | Real-time plots of all sensor channels |
 
### Sprint 2: Integration and MVP (Nov 14 → Nov 25)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Full breadboard integration on battery power | Aliya, Demetrius | All sensors run on one MCU, untethered |
| MCU transmit interface | Aliya | Aggregated data packed and sent per the interface doc |
| End-to-end data path | Demetrius | Live sensor data plotted on the console wirelessly |
| Catch detection and event capture | Aliya, Demetrius | Catches detected and sent as event packets |
| Catch metrics and catch log on the dashboard | Ryan | Metrics shown for each catch |
| Glove mock-up integration (sensors, wiring, wrist mount) | Aliya, Demetrius | Hardware secured on the glove; readings valid while worn |
| Iterative on-glove testing and tuning | All | MVP flow works three times in a row |
 
### Hardening and Final Demo (Nov 30 → Dec 4)
 
| Story | Owner | Definition of Done |
|---|---|---|
| Mounting durability and wristband finish | Aliya | No failures across a full test session |
| Link-loss buffering, battery, and range verification | Demetrius | No lost events; runtime and range recorded |
| Dashboard polish and data export | Ryan | Session summary and export work |
| Requirements verification and demo prep | All | Every requirement verified; run sheet ready |

**This is the end of the Project Proposal section. The remaining sections will be filled out based on the milestone schedule.**

## Sprint Review #1

### Last week's progress

### Current state of project

### Next week's plan

## Sprint Review #2

### Last week's progress

### Current state of project

### Next week's plan

## MVP Demo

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

