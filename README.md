# FRDM-MCXA153 Digital Walkie-Talkie

> Documentation draft generated from Agent 0 and Agent 1 outputs.  
> AI assists. Humans decide.

## 1. Introduction

This project is a pocket-sized digital walkie-talkie prototype built around two NXP FRDM-MCXA153 development boards. Each unit captures voice through a MAX4466 electret microphone preamp, processes low-rate audio on the NXP MCXA153 MCU, transfers audio packets over an nRF24L01+ PA/LNA radio link, and reconstructs audio through a PWM output path, passive filtering, a coupling capacitor, a PAM8403 amplifier, and a small speaker.

The purpose of the project is to give third-year Computer Science students a practical embedded systems challenge that combines GPIO input, ADC sampling, timer/PWM output, buffering, SPI radio communication, I2C display output, diagnostics, and power-system review. The starting idea is a digital walkie-talkie, adapted to the mandatory FRDM-MCXA153 platform.

The project is useful for students because it exposes real engineering tradeoffs: audio quality versus timing, radio latency versus packet loss, memory budget versus buffering, and portable power versus safety. It is also useful for reviewers because the behavior is easy to demonstrate: one unit transmits speech while the paired unit receives and plays it.

The NXP FRDM-MCXA153 board with the NXP MCXA153 MCU is the mandatory target board for this project. It is a fixed requirement, not an assumption or optional recommendation.

> This documentation is a draft and must be validated by students and instructors before implementation.

## 2. General Description

### 2.1 Project Summary

- **Project name:** FRDM-MCXA153 Digital Walkie-Talkie
- **Short summary:** A two-unit half-duplex digital walkie-talkie prototype using the mandatory NXP FRDM-MCXA153 board as the controller for voice capture, packet radio transfer, PWM-based audio playback, user controls, and status display.
- **Main objective:** Build a demonstrable push-to-talk voice communicator that teaches real-time audio sampling, buffering, SPI radio communication, PWM audio reconstruction, power design, and staged embedded-system validation.
- **Intended users:** Third-year Computer Science students; instructors and reviewers.
- **Operating environment:** Indoor lab, classroom, or short-range demonstration environment with controlled RF conditions and supervised prototype testing.
- **Selected scope:** Recommended summer school version, with a required core local-audio milestone and optional advanced extensions.
- **Main behavior:** Each handheld unit waits in idle or receive mode. When the user presses the push-to-talk button, the transmitting unit captures microphone audio, packetizes low-rate samples, sends them over the nRF24L01+ radio module, and the paired unit receives, buffers, reconstructs, filters, amplifies, and plays the audio.

**Inputs**

- Momentary push-to-talk button through a GPIO-capable input.
- Electret microphone audio through a MAX4466 preamp and ADC-capable input.
- Incoming nRF24L01+ packet data through a SPI-capable interface.
- Optional power switch.
- Optional buttons for volume, channel, diagnostics, or test mode.

**Outputs**

- PWM-derived audio through passive filtering, coupling capacitor, PAM8403 amplifier, and 1 W speaker.
- 0.96 inch I2C OLED status display.
- Optional status LEDs for power, transmit, receive, and error states.
- Serial or USB debug logs for bring-up and testing.
- Optional diagnostic counters for packet loss, buffer underrun, and battery state.

**Out of scope**

- Replacing the FRDM-MCXA153 with another main controller board.
- Inventing exact MCU pin assignments before board routing and peripheral mux review.
- Inventing exact SDK function names before MCUXpresso configuration.
- Commercial walkie-talkie product design or RF certification.
- Long-range guaranteed radio coverage.
- Full-duplex voice operation.
- High-fidelity music-quality audio.
- Driving a speaker directly from MCU pins.
- Connecting 5 V logic signals to MCU pins without verification or level shifting.
- Unsupervised Li-ion battery charging or enclosure operation before safety review.

### 2.2 Feature Tiers

| Tier | Description | Main Features | Extra Components | Main Risks | Suitability |
|---|---|---|---|---|---|
| Core student version | Single-unit audio and control trainer using the FRDM-MCXA153, MAX4466 microphone preamp, PTT button, PWM audio output chain, and optional OLED or serial diagnostics. | PTT state machine; ADC microphone sampling; bounded circular buffer; PWM playback; passive filter; amplifier; local loopback; status output. | MAX4466; PTT button; RC filter; coupling capacitor; PAM8403; speaker; optional LEDs/OLED. | Audio clipping; PWM noise; timing jitter; unsafe speaker drive if amplifier is omitted. | Suitable with staged labs and provided component guidance. |
| Recommended summer school version | Two complete FRDM-MCXA153 walkie-talkie units with half-duplex live voice over nRF24L01+ PA/LNA modules. | Two symmetric endpoints; half-duplex PTT protocol; low-rate voice; SPI packetization; receive buffering; diagnostics; OLED status; power-rail checks. | Two full hardware sets; nRF24L01+ PA/LNA modules; OLED displays; portable power components if approved. | Packet loss; RF current peaks; rail noise; RAM pressure; display/log timing interference. | Suitable with simplification and a required local loopback milestone. |
| Advanced extension | Enhanced portable digital voice communicator with stronger diagnostics, configurable audio modes, improved filtering or compression, battery monitoring, enclosure-aware acoustic testing, and optional PC-side visualization. | Battery monitoring; jitter buffer tuning; dropout concealment; companding experiment; PC diagnostics; acoustic layout study; optional active filter. | Battery voltage divider; enclosure materials; optional active filter parts; measurement equipment; optional PC logging script. | Scope creep; analog design burden; false battery estimates; harder debugging after enclosure. | Optional for teams that finish the recommended behavior early. |

### 2.3 Scenarios

| ID | Scenario | Description |
|---|---|---|
| SC-001 | Startup and setup | The unit initializes visible status and core peripherals so the student can see whether the prototype is ready. |
| SC-002 | Normal operation | The device enters transmit mode while the user holds PTT so speech can be sent to the paired unit. |
| SC-003 | User interaction | The unit shows transmit, receive, idle, and error indications so the user knows what the unit is doing. |
| SC-004 | Sensor/input processing | Microphone samples are captured into a bounded buffer for inspection, loopback, or transmission. |
| SC-005 | Actuator/output behavior | Received or loopback audio is converted to speaker output through the amplifier path. |
| SC-006 | Communication and logging | Radio packet counters and buffer diagnostics help distinguish audio problems from RF problems. |
| SC-007 | Advanced behavior | Optional battery and packet-loss diagnostics provide deeper prototype evaluation. |
| SC-008 | Error and fault handling | Error states are exposed and unsafe outputs are avoided during debugging. |
| SC-009 | Debugging and maintenance | Staged test modes allow each subsystem to be validated before full integration. |
| SC-010 | Safety and reliability | Power, voltage, current, privacy, and battery constraints are reviewed before implementation starts. |

### 2.4 User Stories

| ID | User Story |
|---|---|
| US-001 | As a student developer, I need the unit to initialize visible status and core peripherals, so that I can tell whether the prototype is ready for testing. |
| US-002 | As a walkie-talkie user, I need the device to enter transmit mode while I hold PTT, so that I can speak to the paired unit. |
| US-003 | As a walkie-talkie user, I need clear transmit, receive, idle, and error indications, so that I know what the unit is doing. |
| US-004 | As a student developer, I need microphone samples to be captured into a bounded buffer, so that audio can be inspected, looped back, or transmitted. |
| US-005 | As a listener, I need received or loopback audio to be converted to speaker output through the amplifier path, so that speech can be heard. |
| US-006 | As a student developer, I need radio packet counters and buffer diagnostics, so that I can distinguish audio problems from RF problems. |
| US-007 | As an advanced student team, I need optional battery and packet-loss diagnostics, so that the prototype can be evaluated more deeply. |
| US-008 | As an instructor, I need the system to expose error states and avoid unsafe outputs, so that students can debug without damaging hardware. |
| US-009 | As a student developer, I need staged test modes, so that each subsystem can be validated before full integration. |
| US-010 | As a lab instructor, I need power, voltage, current, privacy, and battery constraints reviewed, so that implementation starts only after major hazards are controlled. |

### 2.5 Use Case Diagram

```mermaid
flowchart LR
    Student[Student]
    User[Walkie-talkie user]
    Instructor[Instructor / Reviewer]
    AdvancedTeam[Optional advanced team]

    UC1((Initialize system))
    UC2((Run output-only test))
    UC3((Run microphone capture test))
    UC4((Run local loopback))
    UC5((Hold push-to-talk))
    UC6((Transmit audio packets))
    UC7((Receive and play audio))
    UC8((View status and debug logs))
    UC9((Review safety checklist))
    UC10((Add advanced diagnostics))

    Student --> UC1
    Student --> UC2
    Student --> UC3
    Student --> UC4
    User --> UC5
    UC5 --> UC6
    UC6 --> UC7
    Student --> UC8
    Instructor --> UC9
    Instructor --> UC8
    AdvancedTeam --> UC10
    UC10 --> UC8
```

### 2.6 Hardware and Software Block Diagram

```mermaid
flowchart LR
    PWR[Power source: USB/bench or reviewed 18650 system]
    FRDM[FRDM-MCXA153 main controller]
    PTT[PTT button]
    MIC[MAX4466 microphone preamp]
    RF[nRF24L01+ PA/LNA radio]
    OLED[0.96 inch I2C OLED]
    DBG[USB/UART debug]
    PWM[PWM audio output]
    FILT[Passive RC filter + coupling capacitor]
    AMP[PAM8403 amplifier]
    SPK[1 W speaker]
    BATT[Optional battery monitor]
    PC[Optional PC log visualization]

    PWR --> FRDM
    PWR --> AMP
    PWR --> RF
    PWR --> MIC
    PWR --> OLED
    PTT --> FRDM
    MIC --> FRDM
    FRDM <--> RF
    FRDM --> OLED
    FRDM <--> DBG
    FRDM --> PWM
    PWM --> FILT
    FILT --> AMP
    AMP --> SPK
    BATT --> FRDM
    DBG --> PC
```

**Power flow:** Early development should use supervised bench or USB-compatible power where appropriate. The proposed portable design uses a protected 18650 cell, TP4056 charger/protection module, MT3608 boost converter to 5 V for the amplifier branch, and a regulated 3.3 V rail for FRDM-MCXA153 logic, nRF24L01+, MAX4466, and OLED after electrical review.

**Data/control flow:** PTT controls the transmit/receive state. Microphone audio flows through the MAX4466 to an ADC-capable input and a bounded audio buffer. In core mode, samples flow to the PWM playback path locally. In recommended mode, samples are packetized, sent over the nRF24L01+ radio, received by the paired unit, buffered, and sent to the PWM playback path.

**Compatibility concerns:** Exact pins are not assigned. All module voltage levels, pull-ups, output swings, current draw, and MCU I/O limits must be verified. The 5 V amplifier rail does not imply 5 V MCU I/O compatibility.

**Protection and decoupling needs:** The nRF24L01+ PA/LNA and PAM8403 amplifier need local bulk and ceramic decoupling. The microphone supply may need filtering. The battery path needs protection, current budgeting, thermal review, and safe enclosure practices.

**Datasheet checks required:** FRDM-MCXA153 board power-entry options, MCXA153 I/O limits, ADC input range, timer/PWM routing, SPI/I2C routing, nRF24L01+ module current peaks, OLED pull-up voltage, MAX4466 supply/output range, PAM8403 input and power requirements, charger/protection module ratings, and regulator thermal behavior.

## 3. Hardware Design

### 3.1 Bill of Materials

| # | Component | Qty | Tier | Purpose | Likely Interface | Voltage / Power Notes | Risks / Checks |
|---:|---|---:|---|---|---|---|---|
| 1 | NXP FRDM-MCXA153 board | 2 | Core | Main controller platform for each endpoint. | GPIO; ADC; PWM; SPI; I2C; USB/UART debug | Mandatory board; 3.3 V logic assumed unless board documentation states otherwise. | Confirm board pinout, power entry, and I/O limits. |
| 2 | MAX4466 electret microphone preamp module | 2 | Core | Capture speech audio with enough gain for ADC sampling. | ADC-capable input | Verify supply range and ADC-safe output swing. | Noise pickup; clipping; low gain; ADC overvoltage. |
| 3 | Momentary PTT button | 2 | Core | Control half-duplex transmit mode. | GPIO-capable input | 3.3 V logic assumed. | Debounce and pull-up/pull-down configuration required. |
| 4 | PWM reconstruction filter parts | 2 sets | Core | Convert PWM duty changes into voice-band analog signal. | PWM-capable output to passive RC filter | Values TBD and must be tested. | Carrier leakage; DC offset; distortion; loading. |
| 5 | Coupling capacitor | 2 | Core | Block DC before amplifier input. | Analog audio path | Value TBD after bench testing. | Wrong value can reduce audio quality or preserve DC offset. |
| 6 | PAM8403 Class-D amplifier module | 2 | Core | Drive the speaker from filtered audio. | Analog input from filter/coupling path | Source brief proposes 5 V amplifier rail; input compatibility must be verified. | High current; switching noise; grounding issues. |
| 7 | 1 W 4 ohm or 8 ohm speaker | 2 | Core | Audible voice playback. | Amplifier output | Do not drive directly from MCU pins. | Excess volume; feedback; amplifier loading. |
| 8 | Status LEDs and resistors | TBD | Core | Basic power/TX/RX/error status. | GPIO-capable outputs | Use current-limiting resistors. | Incorrect resistor can exceed I/O current. |
| 9 | nRF24L01+ PA/LNA radio module | 2 | Recommended | Exchange audio packets between endpoints. | SPI-capable pins plus GPIO-capable control/interrupt lines | 3.3 V logic required; needs strong local decoupling. | TX current peaks; brownouts; packet loss; module variant differences. |
| 10 | 0.96 inch I2C OLED display | 2 | Recommended | Show state, diagnostics, and optional battery estimate. | I2C-capable pins | Verify display voltage and pull-up voltage. | 5 V pull-ups; memory use; display updates blocking audio timing. |
| 11 | SPST power switch | 2 | Recommended | Enable/disable portable operation. | Power path | Current rating and placement need review. | Unsafe switching or wiring if not reviewed. |
| 12 | Protected 18650 Li-ion cell | 2 | Recommended | Portable power source. | Power subsystem | Use protected/name-brand cell if approved. | Charging, short-circuit, heat, enclosure hazards. |
| 13 | 18650 holder | 2 | Recommended | Battery mounting. | Power subsystem | Must prevent shorts and loose contacts. | Mechanical and safety risk. |
| 14 | TP4056 charger/protection module | 2 | Recommended | Battery charging and protection. | Power subsystem | Use protected variant and verify ratings. | Unsafe charging if incorrect module or wiring is used. |
| 15 | MT3608 boost converter | 2 | Recommended | Generate 5 V amplifier rail. | Power subsystem | Set output and validate ripple/current. | Switching noise; heat; incorrect output voltage. |
| 16 | 3.3 V regulator | 2 | Recommended | Supply logic/radio/microphone/OLED rail. | Power subsystem | Thermal and dropout behavior must be checked. | Brownout; heat; noise; board power-entry conflict. |
| 17 | Bulk and ceramic decoupling capacitors | TBD | Recommended | Reduce rail dips and switching noise. | Power subsystem | Local to radio, amplifier, board, and modules. | Missing decoupling can cause resets and audio noise. |
| 18 | Battery voltage divider | 2 | Advanced | Measure battery level. | ADC-capable input | Divider must keep ADC input in safe range. | Overvoltage; inaccurate readings under load. |
| 19 | Optional active filter stage | TBD | Advanced | Improve PWM carrier rejection if passive filter is insufficient. | Analog audio path | Op-amp and rails TBD. | Added analog complexity; wrong op-amp can clip. |
| 20 | Enclosure and acoustic damping | 2 | Advanced | Improve handheld demo and reduce feedback. | Mechanical | Must avoid battery shorts and heat buildup. | Feedback; harder debugging; safety concerns. |
| 21 | Oscilloscope or logic analyzer | TBD | Advanced | Validate PWM, SPI, timing, and power behavior. | External measurement equipment | Use safe test points. | Needed for confident debugging; availability unresolved. |

### 3.2 Hardware Block Diagram Description

Each endpoint uses one FRDM-MCXA153 board as the main controller. Core hardware includes the MAX4466 microphone preamp, PTT button, PWM audio reconstruction filter, coupling capacitor, PAM8403 amplifier, 1 W speaker, and status/debug output. Recommended hardware adds the nRF24L01+ PA/LNA radio module, OLED display, second symmetric endpoint, and reviewed portable power components. Advanced hardware may add a battery monitor, optional active filter, additional controls, enclosure work, and measurement/logging support.

The main sensor is the microphone/preamp chain. The main output chain is PWM to passive filter to coupling capacitor to amplifier to speaker. User inputs include the PTT button and optional mode/volume/channel controls. UI/debug outputs include OLED, LEDs, USB/UART serial logging, and optional PC-side visualization.

Voltage compatibility must be checked for every external module. I2C pull-ups must not pull MCU pins above the approved logic level. The nRF24L01+ PA/LNA and PAM8403 amplifier require current and decoupling review. The proposed battery power path requires instructor approval before use.

Required datasheet checks include FRDM-MCXA153 pinout, MCXA153 electrical limits, ADC input range, timer/PWM routing, SPI/I2C routing, module voltage ratings, module current ratings, regulator thermal limits, and Li-ion charging/protection behavior.

### 3.3 Pin Allocation Draft

| Component | Tier | Signal | Required MCU Capability | Suggested Pin / Capability | Voltage Level | Direction | Interface | Verification Needed |
|---|---|---|---|---|---|---|---|---|
| PTT button | Core | PTT state | GPIO input with pull-up or pull-down option | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | 3.3 V logic assumed | Input | GPIO | Pin mux, debounce circuit, pull configuration. |
| MAX4466 | Core | Microphone analog output | ADC-capable input | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | ADC-safe analog range required | Input | ADC | ADC range, bias, gain, filtering, module supply. |
| PWM filter | Core | PWM audio | PWM-capable timer output | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | 3.3 V logic/PWM assumed | Output | PWM | Timer channel, output routing, filter loading. |
| Status LED | Core | Status indicator | GPIO output | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | 3.3 V logic assumed | Output | GPIO | Current limit and resistor value. |
| nRF24L01+ PA/LNA | Recommended | SCK, MOSI, MISO, chip select, control/interrupt lines | SPI-capable pins plus GPIO-capable pins | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | 3.3 V logic required | Bidirectional | SPI + GPIO | Radio module logic level, decoupling, IRQ/control requirements. |
| OLED display | Recommended | SCL, SDA | I2C-capable pins | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | 3.3 V pull-ups required unless level shifted | Bidirectional | I2C | Pull-up voltage, address, bus speed, memory footprint. |
| USB/UART debug | Core | Logs and diagnostics | USB interface or UART-capable pins | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | Board-defined | Bidirectional | USB/UART | Debug path selection and log rate. |
| Battery monitor | Advanced | Divided battery voltage | ADC-capable input | Generic FRDM-MCXA153 capability only - exact pin requires board pinout and datasheet verification. | ADC-safe analog range required | Input | ADC | Divider ratio, input protection, current drain. |

### 3.4 Electrical Schematics

- TODO: Add final schematic image or link.
- TODO: Add microphone preamp connection diagram.
- TODO: Add PWM filter and amplifier wiring diagram.
- TODO: Add nRF24L01+ radio wiring diagram.
- TODO: Add OLED connection diagram.
- TODO: Add power distribution diagram.
- TODO: Add battery charging/protection review notes before portable operation.

### 3.5 Signal Diagrams and Measurements

- TODO: Add PWM signal capture before and after the passive filter.
- TODO: Add microphone/ADC signal capture or logged sample plot.
- TODO: Add serial debug capture showing state transitions.
- TODO: Add SPI/radio packet timing capture if a logic analyzer is available.
- TODO: Add 3.3 V rail measurement during radio TX.
- TODO: Add 5 V amplifier rail measurement during audio playback.
- TODO: Add current measurement for idle, transmit, receive, and playback states.
- TODO: Add timing analysis for audio sampling, PWM update, display refresh, and radio handling.

## 4. Software Design

### 4.1 Development Environment

Recommended environment:

- MCUXpresso IDE or a project environment already configured for NXP FRDM-MCXA153.
- NXP MCUXpresso SDK support for FRDM-MCXA153, selected after confirming the installed SDK version.
- Board startup, clock, GPIO, ADC, timer/PWM, SPI, I2C, DMA, and debug/serial examples where available.
- C programming language.
- On-board debug probe or supported NXP debug interface.
- USB or UART serial logging.

TODO: Confirm exact development environment, SDK version, build system, and flashing/debugging workflow.

### 4.2 Firmware Architecture

**Architecture style:** Interrupt-driven bare-metal superloop is the draft baseline.

**Reason for choice:** This architecture is understandable for a student prototype while still allowing timing-sensitive audio and radio events to be handled through timers, interrupts, DMA, or approved equivalents. No RTOS is required by the current requirements.

**Main modules and responsibilities**

- Platform initialization: configure board support, clocks, and debug output.
- State machine: manage idle, transmit, receive, loopback, test, and error states.
- PTT input: read and debounce the push-to-talk button.
- Audio capture: sample microphone input and write into bounded buffers.
- Audio playback: update PWM output from local or received audio samples.
- Radio communication: packetize transmit samples and receive nRF24L01+ payloads.
- Diagnostics: count packets, dropped packets, underruns, and state transitions.
- UI output: update OLED, LEDs, or serial status without disturbing audio timing.
- Power/safety checks: block unapproved battery operation and report unsafe states.

**Startup sequence**

1. Initialize clocks, board support, and debug output using approved configuration.
2. Initialize GPIO, ADC, timer/PWM, SPI, I2C, buffers, and state variables.
3. Run basic self-checks for configured modules.
4. Enter idle or receive-ready state.
5. Wait for PTT, test-mode selection, or diagnostic command.

**Main loop/task flow**

- Service state transitions.
- Process non-timing-critical diagnostics.
- Refresh display at a rate that does not disturb audio.
- Report errors and counters.
- Keep controls responsive even during packet loss or buffer events.

**Interrupt/event handling**

- Use hardware-timed mechanisms or approved equivalents for audio sampling and PWM updates.
- Use interrupt, event, polling, or DMA-assisted radio handling only after the SDK and board configuration are confirmed.
- Avoid long blocking operations in timing-sensitive paths.

**Communication/data logging flow**

- Transmit mode: microphone samples -> transmit buffer -> packetizer -> nRF24L01+ -> diagnostics.
- Receive mode: nRF24L01+ payload -> receive buffer -> PWM playback -> diagnostics.
- Debug output should include packet counts, missing packets, underruns, state transitions, and relevant test-mode status.

**Advanced feature flow**

- Battery monitor: safe divider -> ADC reading -> approximate battery state -> OLED/log.
- Optional audio processing: baseline samples -> companding/dropout concealment/adaptive buffer -> playback or packetization.
- PC visualization: serial logs -> saved data file -> plotted diagnostics.

**Error handling and safe state strategy**

- On buffer underrun, increment diagnostics and continue bounded operation.
- On radio error, report the condition and keep local controls responsive.
- On unapproved battery or power condition, do not operate from that path.
- On unsafe audio test condition, stop or mute speaker output.
- On module compatibility uncertainty, pause integration until human review.

**Configuration constants**

Sample rate target, audio sample size, buffer length, radio payload size, debug log rate, display refresh interval, debounce time, PWM carrier target, and battery thresholds are configuration items. Numeric values remain provisional unless approved by instructors.

### 4.3 Main Algorithms and Data Structures

- **State machine:** idle, transmit, receive, local capture, local playback, loopback, output test, input test, radio test, and error states.
- **Button debounce:** software debounce or reviewed hardware debounce before state transitions.
- **Circular audio buffers:** bounded buffers for capture, transmit, receive, and playback. Buffer sizes must preserve RAM headroom.
- **Audio sampling flow:** hardware-timed or approved periodic ADC sampling into a buffer.
- **PWM playback flow:** periodic PWM duty updates from local or received audio samples.
- **Packet framing:** audio samples are grouped into nRF24L01+ payloads with simple framing or sequence counters.
- **Diagnostics counters:** transmitted packets, received packets, missing/dropped packets, buffer underruns, state transitions, and errors.
- **Fault handling:** report faults, avoid blocking, and maintain PTT/status responsiveness.
- **Optional advanced algorithms:** jitter buffering, dropout concealment, simple companding, battery-state estimation, and PC-side visualization.

Do not write firmware code in this document. Implementation details must be added after board, SDK, and module verification.

### 4.4 Functional Requirements Summary

| ID | Tier | Requirement | Priority | Verification | Acceptance Criterion |
|---|---|---|---|---|---|
| FR-001 | Core | The system shall use the NXP FRDM-MCXA153 board as the main controller platform. | Must | Inspection | Hardware review shows FRDM-MCXA153 is the only main controller in each endpoint. |
| FR-002 | Core | On startup, the system shall initialize the PTT input, audio input path, audio output path, status output, debug interface, and internal state machine. | Must | Demonstration | Startup status is observable and no TX or speaker output is active before initialization completes. |
| FR-003 | Core | When the PTT button state changes, the system shall debounce the input before changing operating state. | Must | Test | Repeated button bounce does not cause more than one state transition per intentional press or release during observation. |
| FR-004 | Core | When local capture mode is active, the system shall sample the MAX4466 microphone signal through an ADC-capable input into a bounded audio buffer. | Must | Test | Debug evidence shows changing sample values when speech or a test tone is applied, with no buffer write outside the allocated buffer. |
| FR-005 | Core | When output test mode is active, the system shall drive a PWM-capable output with audio sample values for the filter and amplifier path. | Must | Test | Oscilloscope or audio evidence shows a PWM signal at the output test point and audible output after the amplifier path. |
| FR-006 | Core | The system shall support a local loopback mode that routes captured microphone samples to the PWM output path without using the radio link. | Must | Demonstration | Speech or a tone applied to the microphone path is heard through the speaker path during loopback mode. |
| FR-007 | Core | The system shall provide visible or serial status for idle, capture, playback, loopback, and error states. | Must | Demonstration | Each listed state produces a documented status indication during testing. |
| FR-008 | Recommended | Each endpoint shall include microphone input, speaker output, PTT input, status display or indicators, and an nRF24L01+ PA/LNA radio module. | Must | Inspection | Both endpoints pass the same hardware checklist before two-unit testing. |
| FR-009 | Recommended | When PTT is held on one endpoint, that endpoint shall enter transmit mode and the paired endpoint shall remain in receive mode unless its own error state prevents reception. | Must | Demonstration | OLED, LED, or serial evidence shows TX on one endpoint and RX on the other while PTT is held. |
| FR-010 | Recommended | While in transmit mode, the system shall packetize captured audio samples for transfer over the nRF24L01+ SPI radio interface. | Must | Test | Packet counters increase while PTT is held and sample payloads are observed at the receiver or diagnostic interface. |
| FR-011 | Recommended | While in receive mode, the system shall place received audio payloads into a receive buffer and feed them to the PWM playback path. | Must | Demonstration | Received packets produce audible output or a documented diagnostic audio signal on the paired endpoint. |
| FR-012 | Recommended | The system shall count transmitted packets, received packets, dropped or missing packets, and buffer underrun events. | Must | Test | Diagnostic output changes counters during normal transfer and during an induced radio interruption. |
| FR-013 | Recommended | The system shall show idle, transmit, receive, link/test, battery-if-implemented, and error state on the OLED or equivalent status output. | Should | Demonstration | Human reviewer can identify the current state without reading source code. |
| FR-014 | Recommended | If the receive buffer underruns or radio packets are missing, the system shall indicate the event through diagnostics without blocking the main state machine. | Must | Test | Induced packet loss increments diagnostics and the unit continues responding to PTT and status updates. |
| FR-015 | Recommended | The system shall include staged test modes or documented build steps for output-only, input-only, local loopback, radio packet, and full voice-link validation. | Must | Inspection | Test menu, compile-time mode, or documented procedure exists for all five validation stages. |
| FR-016 | Core | If an unsafe or unverified power condition is identified, the system shall not be operated from the battery power path until human review is complete. | Must | Inspection | Review checklist marks battery power approved before battery-powered operation is attempted. |
| FR-017 | Advanced | The system should measure battery voltage through a verified divider and report an approximate battery state on the status output. | Should | Test | Measured ADC-derived value tracks a known safe input voltage within instructor-approved tolerance. |
| FR-018 | Advanced | The system could implement packet-loss concealment, adaptive buffering, or simple companding after the recommended voice link works. | Could | Demonstration | Before-and-after logs or audio demonstrations show the feature effect without breaking baseline voice transfer. |
| FR-019 | Advanced | The system could export diagnostic logs to a PC-side visualization workflow for packet timing, audio levels, and buffer status. | Could | Demonstration | A saved log or screenshot shows at least one plotted diagnostic signal. |

### 4.5 Non-Functional Requirements Summary

| ID | Tier | Category | Requirement | Metric / Threshold | Verification |
|---|---|---|---|---|---|
| NFR-001 | Core | Power | All external components connected to the FRDM-MCXA153 shall be electrically compatible with the board logic level and current limits, or shall use appropriate interface circuitry. | No unverified signal may exceed FRDM-MCXA153 I/O limits. | Inspection and measurement |
| NFR-002 | Core | Safety | The speaker shall not be driven directly from an MCU pin. | Speaker output path must include an external amplifier or approved audio interface. | Inspection |
| NFR-003 | Core | Timing | Audio capture and playback timing shall be generated from hardware-timed mechanisms or an instructor-approved equivalent. | AI assumption: jitter must be low enough that speech or test tone is intelligible during loopback. | Oscilloscope/log analysis and demo |
| NFR-004 | Core | Memory | Audio buffers shall be bounded and sized with documented RAM headroom for stack, RF buffers, display buffers, and diagnostics. | Unresolved threshold: final RAM headroom to be approved after linker map review. | Analysis |
| NFR-005 | Recommended | Reliability | Radio packet loss shall be visible through diagnostics. | At least transmitted, received, missing/drop, and underrun counters shall be observable. | Test |
| NFR-006 | Recommended | Power | The nRF24L01+ PA/LNA and amplifier rails shall include local decoupling and current-budget review before full-power tests. | Component datasheet and module-specific decoupling checklist completed. | Inspection and measurement |
| NFR-007 | Recommended | Usability | The current state shall be visible without attaching a debugger. | Idle, TX, RX, and error states visible using OLED, LEDs, or serial terminal. | Demonstration |
| NFR-008 | Recommended | Privacy-security | Demo speech shall not include sensitive personal information, and any storage or transmission behavior shall be documented. | No sensitive speech in approved demo script. | Inspection |
| NFR-009 | Recommended | Maintainability | The firmware shall keep exact pin selections and hardware configuration documented separately from application behavior. | One pin allocation table or config document exists before wiring freeze. | Inspection |
| NFR-010 | Advanced | Safety | Battery-powered operation shall require instructor approval of cell protection, charger module, regulator heat, current budget, and enclosure layout. | Review checklist completed before battery demo. | Inspection |
| NFR-011 | Advanced | Timing | Display and debug output shall be rate-limited so audio and radio timing are not visibly degraded. | AI assumption: no audible dropout caused solely by display/log updates during reviewer test. | Demonstration |

### 4.6 Test Plan Summary

| Test ID | Requirement | Tier | Test Type | Expected Result | Evidence |
|---|---|---|---|---|---|
| TC-001 | FR-001 | Core | Inspection | FRDM-MCXA153 is main controller. | Photo and checklist |
| TC-002 | FR-002 | Core | Demonstration | Startup completes and idle/ready state is shown. | Serial log or video |
| TC-003 | FR-003 | Core | Test | One transition per intentional press/release. | Serial log or video |
| TC-004 | FR-004 | Core | Test | Sample values change with microphone input. | Serial log; measured voltage |
| TC-005 | FR-005 | Core | Test | PWM is observed and speaker produces audio through amplifier path. | Oscilloscope capture; video |
| TC-006 | FR-006 | Core | Demonstration | Local loopback audio is heard through speaker path. | Video; serial log |
| TC-007 | FR-007 | Core | Demonstration | Each core state has visible or serial indication. | Photo; video; log |
| TC-008 | FR-008 | Recommended | Inspection | Both endpoints include required modules. | Checklist and photos |
| TC-009 | FR-009 | Recommended | Demonstration | TX/RX states switch as expected while PTT is held. | Video or serial logs |
| TC-010 | FR-010 | Recommended | Test | TX packet count increases and receiver observes payloads. | Serial log; optional logic analyzer |
| TC-011 | FR-011 | Recommended | Demonstration | Paired endpoint plays received audio or diagnostic signal. | Video/audio recording/log |
| TC-012 | FR-012; FR-014 | Recommended | Test | Packet/drop/underrun counters change and system remains responsive. | Serial log |
| TC-013 | FR-013 | Recommended | Demonstration | OLED or equivalent status is human-readable. | Photos/video |
| TC-014 | FR-015 | Recommended | Inspection | Five staged validation tests are documented. | Checklist result |
| TC-015 | FR-016 | Core | Inspection | Battery operation is blocked until approval. | Signed checklist |
| TC-016 | FR-017 | Advanced | Test | Battery reading tracks known safe input. | Measured voltage and log |
| TC-017 | FR-018 | Advanced | Demonstration | Advanced audio feature effect is observable without breaking baseline transfer. | Before/after logs or audio |
| TC-018 | FR-019 | Advanced | Demonstration | At least one diagnostic signal is plotted. | Saved log and screenshot |

### 4.7 Traceability Summary

| User Story | Requirement(s) | Test Case(s) | Evidence | Gap |
|---|---|---|---|---|
| US-001 | FR-002 | TC-002 | Serial log or video | None |
| US-002 | FR-003; FR-008; FR-009 | TC-003; TC-008; TC-009 | Checklist; video; logs | None |
| US-003 | FR-007; FR-013 | TC-007; TC-013 | Photo; video; log | None |
| US-004 | FR-004 | TC-004 | Serial log; measured voltage | None |
| US-005 | FR-005; FR-011 | TC-005; TC-011 | Oscilloscope; video; log | None |
| US-006 | FR-010; FR-012; FR-014 | TC-010; TC-012 | Serial log; optional logic analyzer | None |
| US-007 | FR-017; FR-018; FR-019 | TC-016; TC-017; TC-018 | Logs; plots; screenshots | Advanced items optional |
| US-008 | FR-014; FR-016 | TC-012; TC-015 | Logs and checklist | None |
| US-009 | FR-006; FR-015 | TC-006; TC-014 | Video and checklist | None |
| US-010 | FR-001; FR-016 | TC-001; TC-015 | Photos and checklist | None |

## 5. Risk Matrix

| ID | Category | Tier Affected | Severity | Probability | Impact | Mitigation | Human Approval Required |
|---|---|---|---|---|---|---|---|
| R-001 | Technical integration | Core | High | Medium | PWM audio may be noisy, distorted, or weak. | Validate output chain first; measure filter behavior; keep active filter optional. | Yes |
| R-002 | Timing/blocking behavior | Core/Recommended | High | Medium | Jitter or blocking display/log code can distort capture or playback. | Use hardware-timed mechanisms or approved equivalent; rate-limit display/logging. | Yes |
| R-003 | 3.3 V compatibility | Core/Recommended | High | Medium | 5 V assumptions or pull-ups can damage MCU inputs. | Verify every module logic level, pull-up voltage, and output swing before wiring. | Yes |
| R-004 | Power current | Recommended | High | Medium | RF PA/LNA and amplifier current peaks can cause brownouts, resets, or noise. | Add local decoupling; complete current budget; measure rails under load. | Yes |
| R-005 | Safety | Recommended/Advanced | High | Medium | Li-ion misuse can create heat, short, or charging hazards. | Require protected cell, approved charger/protection module, supervised testing, and enclosure review. | Yes |
| R-006 | Memory | Recommended | Medium | Medium | Audio, RF, display, stack, and diagnostics buffers may exceed RAM budget. | Keep buffers short; review linker map; disable advanced features if needed. | No |
| R-007 | Reliability | Recommended | Medium | Medium | nRF24L01+ no-ack mode can produce audible dropouts. | Expose packet-loss counters; approve dropout behavior; tune buffers. | Yes |
| R-008 | Privacy/security | Recommended | Medium | Low | Voice could include personal information and RF traffic should not be treated as private. | Use non-sensitive demo speech; document storage and transmission behavior. | Yes |
| R-009 | Advanced feature scope | Advanced | Medium | Medium | Compression, visualization, active filtering, or enclosure work can delay baseline demo. | Implement only after recommended voice link works. | No |
| R-010 | Incomplete datasheet review | Core/Recommended | High | Medium | Wrong pin, power-entry, or module assumptions can damage hardware or block implementation. | Complete pinout, electrical, power, and module datasheet review before wiring freeze. | Yes |
| R-011 | Unsafe movement or missing stop behavior | Not applicable | Low | Low | This project has no motors or autonomous movement; the closest safety concern is uncontrolled speaker output or unsafe power operation. | Keep speaker volume controlled and block unapproved battery operation. | Yes |

## 6. Assumptions and Open Questions

### 6.1 Confirmed Facts

- The project idea is stored in `.agents/project_brief_digital_walkie_talkie.md`.
- The project is a pocket-sized digital walkie-talkie.
- The project must use the NXP FRDM-MCXA153 board and NXP MCXA153 MCU.
- The design uses two NXP FRDM-MCXA153 development boards.
- Each unit uses an electret microphone with MAX4466 preamp.
- Audio is digitized through the MCU ADC.
- Wireless transfer uses nRF24L01+ PA/LNA modules.
- Operation is half-duplex and push-to-talk controlled.
- Audio reconstruction uses PWM, passive RC low-pass filtering, coupling capacitor, PAM8403 amplifier, and a 1 W speaker.
- A 0.96 inch I2C OLED displays status.
- Battery power is proposed using an 18650 cell with charging/protection and regulated rails.
- PWM audio reconstruction quality is a major risk.
- The planned staged testing sequence is output chain, input chain, local loopback, then RF link.

### 6.2 AI Assumptions

- **A-001:** The project should proceed as a two-endpoint half-duplex walkie-talkie for the recommended summer school version.
- **A-002:** Live low-rate voice is the target behavior, with fallback to local loopback or short voice snippets if timing or RF issues prevent live streaming.
- **A-003:** The named external modules are acceptable if their electrical ratings are verified against the FRDM-MCXA153 board and MCU limits.
- **A-004:** The proposed 18650 power architecture is treated as a prototype design requiring review, not as an already approved student-safe power subsystem.
- **A-005:** Exact sample rate, PWM carrier, filter values, packet mode, and DMA use are design targets from the brief and must be confirmed during requirements and implementation.
- **Agent 1 assumption:** The first human-reviewed implementation plan should require the core local-audio milestone before RF integration.
- **Agent 1 assumption:** Numeric timing and quality targets remain provisional until instructors approve them.
- **Agent 1 assumption:** The recommended version may be accepted with intelligible lab-range speech rather than consumer-quality audio.

### 6.3 Open Questions

| ID | Question | Why It Matters | Owner | Status |
|---|---|---|---|---|
| Q-001 | What minimum speech intelligibility, latency, and range are required for the final demo? | These targets determine sample rate, buffer size, radio settings, and whether live voice is feasible. | Student / Instructor | Open |
| Q-002 | Will students have access to an oscilloscope or logic analyzer? | PWM filter validation and timing debug are much harder by ear and serial logs alone. | Student / Instructor | Open |
| Q-003 | Are the exact MAX4466, PAM8403, OLED, TP4056, MT3608, regulator, and nRF24L01+ modules already selected and available? | Breakout-board variants differ in voltage range, pull-ups, current draw, and wiring needs. | Student / Instructor | Open |
| Q-004 | Is battery operation required for grading, or can the first assessed version use bench or USB power? | Battery operation adds safety, power, thermal, and enclosure requirements. | Student / Instructor | Open |
| Q-005 | How should requirements phrase no-ack radio mode versus reliability and packet loss? | No-ack mode can bound latency but accepts audible dropouts. | Student / Instructor | Open |
| Q-006 | What exact board power-entry method is approved for the FRDM-MCXA153? | The brief proposes direct 3.3 V powering, which must match board documentation and avoid regulator conflicts. | Student / Instructor | Open |

## 7. Human Review Checklist

- [ ] Scope approved
- [ ] Selected feature tier approved
- [ ] FRDM-MCXA153 confirmed as mandatory board
- [ ] FRDM-MCXA153 pinout checked
- [ ] Voltage compatibility checked
- [ ] Current limits checked
- [ ] Power budget checked
- [ ] External modules checked
- [ ] Advanced components approved or removed
- [ ] Sensor/actuator interfaces confirmed
- [ ] Firmware architecture approved
- [ ] Timing and memory constraints reviewed
- [ ] Test plan reviewed
- [ ] Traceability reviewed
- [ ] Safety/privacy/security risks reviewed
- [ ] AI assumptions accepted or rejected
- [ ] Implementation allowed to start

## 8. Obtained Results

TODO: Complete after implementation.

Describe:

- what was implemented;
- what works;
- what does not work yet;
- measurements and test results;
- photos or screenshots;
- demo observations;
- limitations.

## 9. Conclusions

TODO: Complete at the end of the project.

Discuss:

- what was learned;
- what worked well;
- what was difficult;
- what would be improved in a future version;
- how Gen AI helped or failed to help.

## 10. Download

TODO: Add links or attach:

- source code archive;
- schematic files;
- build instructions;
- README;
- ChangeLog;
- test logs;
- demo video;
https://youtube.com/shorts/nr1cfUHDGxQ?is=DoZpNHxcZau92Ic3
- final presentation.

## 11. Project Journal

| Date | Work Completed | Problems / Risks | Next Steps | Author |
|---|---|---|---|---|
| TODO | TODO | TODO | TODO | TODO |
| TODO | TODO | TODO | TODO | TODO |
| TODO | TODO | TODO | TODO | TODO |
| TODO | TODO | TODO | TODO | TODO |

## 12. Bibliography / Resources

### Hardware Resources

- TODO: FRDM-MCXA153 board documentation.
- TODO: MCXA153 datasheet / reference manual.
- TODO: MAX4466 microphone preamp module documentation.
- TODO: nRF24L01+ PA/LNA module documentation.
- TODO: PAM8403 amplifier module documentation.
- TODO: OLED display documentation.
- TODO: TP4056 charger/protection documentation.
- TODO: MT3608 boost converter documentation.
- TODO: 18650 battery safety documentation.

### Software Resources

- TODO: NXP MCUXpresso SDK documentation.
- TODO: FRDM-MCXA153 SDK examples for GPIO, ADC, PWM/timer, SPI, I2C, DMA, and debug output.
- TODO: nRF24L01+ driver documentation or selected implementation notes.
- TODO: OLED driver documentation, if used.
- TODO: Project repository.

### Learning Resources

- TODO: Course/lab notes.
- TODO: Tutorials or papers used.
- TODO: Embedded audio sampling and PWM audio references.
- TODO: Radio packet communication references.
- TODO: GenAI prompts or review notes used during development.

## 13. Documentation Status

READY FOR HUMAN REVIEW

- The mandatory NXP FRDM-MCXA153 platform is represented as a fixed requirement.
- Core, recommended, and advanced scope levels are separated.
- Exact pins and SDK APIs are intentionally left unresolved until board, SDK, and module verification.
- Power, voltage, timing, memory, RF behavior, privacy, and Li-ion battery risks remain explicit review gates.
- Implementation should wait until the human review checklist resolves the critical electrical and safety items.

## 14. Implementation Guidance

Repository-wide implementation rules for humans and coding agents are in
[`AGENTS.md`](AGENTS.md). The staged modular firmware architecture, component
boundaries, synchronization model, and acceptance gates are in
[`walkie_talkie/docs/IMPLEMENTATION_PLAN.md`](walkie_talkie/docs/IMPLEMENTATION_PLAN.md).
Every agent that changes repository files must leave a concise continuation note
in
[`walkie_talkie/docs/AGENT_HANDOFF.md`](walkie_talkie/docs/AGENT_HANDOFF.md).
