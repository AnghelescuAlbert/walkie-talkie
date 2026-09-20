# 📻 Digital Walkie-Talkie

**A half-duplex wireless voice communicator built from scratch on bare-metal ARM Cortex-M33.**

![C](https://img.shields.io/badge/C-00599C?style=flat&logo=c&logoColor=white)
![ARM Cortex-M33](https://img.shields.io/badge/ARM-Cortex--M33-0091BD?style=flat&logo=arm&logoColor=white)
![NXP MCUXpresso](https://img.shields.io/badge/NXP-MCUXpresso_SDK-111111?style=flat)
![Platform](https://img.shields.io/badge/Platform-FRDM--MCXA153-green?style=flat)
![License](https://img.shields.io/badge/License-Academic_Project-blue?style=flat)

![Walkie-talkie assembled unit — FRDM-MCXA153 with custom perfboard, nRF24L01+ radio, 18650 battery, and boost converter](WhatsApp%20Image%202026-09-13%20at%2018.49.09.jpeg)

*Complete unit: NXP FRDM-MCXA153 board + custom perfboard with radio, power management, and audio circuitry*

---

## What It Does

- **Two-way voice communication** between a pair of handheld units over 2.4 GHz radio
- **Push-to-talk (PTT) operation** — press a button to talk, release to listen, just like a real walkie-talkie
- **Fully self-contained** — runs from a single rechargeable 18650 Li-ion cell with USB-C charging
- **Real-time audio** — captures voice from a microphone, compresses it, transmits wirelessly, and plays it on the remote unit's speaker with low latency
- **Built entirely from components** — no audio codec ICs, no radio SoCs with built-in stacks; every stage of the audio and radio pipeline is handled in firmware

---

## Technical Highlights

### 🎤 Audio Capture Pipeline

![Full electrical schematic — Cirkit Designer](schema_electrica.png)

*Full electrical schematic (Cirkit Designer) — power supply, microphone preamp, RC filter, amplifier, and radio interconnections*

- **Electret microphone → MAX4466 preamp** provides a clean, amplified analog signal to the MCU's ADC
- **Hardware-timer-triggered ADC** at 8 kHz sample rate — the timer fires the conversion, not a software loop, guaranteeing jitter-free sampling
- **DMA-driven sample transfer** using ping-pong buffers — the CPU never touches individual samples; an entire 64-sample block arrives ready to process
- **DC-blocking high-pass filter** in firmware removes microphone offset before encoding
- **G.711 A-law compression** (ITU standard) compresses 16-bit → 8-bit, halving RF bandwidth while preserving voice intelligibility

### 🔊 Audio Playback Pipeline

- **Dual-CTimer glitch-free PWM architecture** — CTimer1 generates a 375 kHz PWM carrier for audio reconstruction, while CTimer2 paces DMA at 8 kHz to feed new duty-cycle values. This separation eliminates audible glitches from mid-cycle duty updates
- **Passive RC low-pass filter** smooths the PWM into an analog waveform
- **PAM8403 Class-D amplifier** drives an 8Ω / 1W speaker — powered from the 5V rail to isolate switching noise from the 3.3V analog domain
- **Anti-jitter receive buffer** (128-sample pre-buffer) absorbs RF timing variance before playback begins, preventing audio stuttering

### 📡 Wireless Communication

```mermaid
flowchart LR
    subgraph PIPELINE_TX["Transmit Path (TX)"]
        direction LR
        MIC["Microphone\nMAX4466"] -->|Analog| ADC["LPADC0\n(8 kHz)"]
        ADC -->|DMA| BUF_IN["Ping-Pong\nBuffers"]
        BUF_IN --> HPF["DC-Blocker\nFilter"]
        HPF --> ENC["G.711 A-law\nCompress"]
        ENC --> PKT["Packet Engine\n(Session + SeqNo)"]
        PKT -->|SPI| RF_TX["nRF24L01+\n(Transmit)"]
    end

    RF_TX -.->|2.4 GHz| RF_RX

    subgraph PIPELINE_RX["Receive Path (RX)"]
        direction LR
        RF_RX["nRF24L01+\n(Receive)"] -->|SPI| UNPK["Packet Check\n& Loss Concealment"]
        UNPK --> JIT["Anti-Jitter\nBuffer"]
        JIT --> DEC["G.711 A-law\nDecompress"]
        DEC --> PWM["CTimer PWM\n(375 kHz)"]
        PWM --> FILT["RC Filter\n+ PAM8403"]
        FILT --> SPK["Speaker"]
    end
```

- **nRF24L01+ PA/LNA module** with external antenna, communicating over SPI (LPSPI1)
- **No-acknowledge ShockBurst mode** — deliberately disabled ACKs for low, predictable latency (retransmits add unacceptable jitter for real-time audio)
- **Versioned voice packets** with session ID and sequence numbers for packet loss detection
- **Packet loss concealment** on the receive side handles dropped packets gracefully

### 🔋 Power Management

- **Single 18650 Li-ion cell** (3.7V nominal) as the sole power source
- **TP4056** charge controller with USB-C input and built-in battery protection
- **MT3608 boost converter** steps up to 5V for the amplifier and radio module
- **Dual-rail design** — the 5V rail feeds the noisy PAM8403 amplifier and nRF24L01+ PA stage, while a separate 3.3V linear regulator (on the FRDM board) powers the MCU and the sensitive MAX4466 microphone preamp, preventing power supply noise coupling into the audio signal

### ⚡ Firmware Architecture

```mermaid
sequenceDiagram
    autonumber
    actor User as User
    participant PTT as PTT Button
    participant App as Application (FSM)
    participant AudioIn as Mic Capture (ADC/DMA)
    participant RF as Radio (nRF24)
    participant Peer as Peer Unit (RX)
    participant AudioOut as Playback (PWM/Amp)
    actor Speaker as Speaker

    Note over User,Speaker: Transmit Flow (TX)
    User->>PTT: Press PTT button
    PTT->>App: PTT Pressed event
    App->>RF: Set Transmit mode
    App->>AudioIn: Start mic capture
    loop During speech
        AudioIn->>App: Sampled audio block
        App->>App: Compress & packetize
        App->>RF: Send voice packet via SPI
        RF->>Peer: 2.4 GHz radio
    end

    Note over User,Speaker: Receive Flow (RX)
    Peer->>RF: Audio packet received
    RF->>App: Packet arrival notification
    App->>App: Decode & anti-jitter buffer
    App->>AudioOut: Send audio block to PWM/DMA
    AudioOut->>Speaker: Voice playback

    Note over User,Speaker: Return to Idle
    User->>PTT: Release PTT
    PTT->>App: PTT Released event
    App->>AudioIn: Stop microphone
    App->>RF: Set Receive mode (Listen)
```

- **Bare-metal superloop** — no RTOS, all timing handled through hardware timers, DMA, and interrupt-driven event flags
- **Explicit state machine** (Idle → TX → RX) governs all mode transitions
- **DMA used extensively** — ADC capture, PWM playback pacing, and SPI radio communication all use DMA to minimize CPU intervention
- **Event-driven design** — ISRs set flags, the main loop services them; no blocking waits anywhere in the audio path

---

## Engineering Challenges Solved

Real embedded projects don't compile and work on the first try. Here are problems I diagnosed and fixed:

### 🔇 Electrical Noise Coupling into Audio

**Problem:** Audible buzzing/hum in the speaker output, worse during radio transmission.

**Root cause:** Ground loops between the 5V amplifier rail and 3.3V MCU rail, compounded by USB power supply switching noise coupling into the microphone preamp.

**Fix:** Implemented a dual-rail power architecture with separate ground return paths. Decoupling capacitors at the microphone preamp supply pin. Moved to battery-only operation during audio testing to confirm the USB supply was a contributing noise source, then designed the power board to keep the paths isolated.

### 💥 Buffer Overflow Causing Audio Corruption

**Problem:** Audio playback would periodically distort or produce garbled output after running for several seconds.

**Root cause:** The receive-path buffer write pointer was overrunning the read pointer under certain packet timing conditions — a classic ring buffer overflow where the producer lapped the consumer.

**Fix:** Added proper bounds checking with overflow detection counters. Implemented a defined overflow policy (drop oldest data) rather than silently corrupting the buffer. Added sequence-number tracking to detect and count lost packets separately from buffer overflows.

### ⚡ Board Short Circuit

**Problem:** A unit stopped powering on entirely during assembly of the custom perfboard.

**Root cause:** A solder bridge on the densely-wired perfboard created a direct short between a power rail and ground.

**Fix:** Systematic multimeter continuity testing across all power rails, identified and removed the bridge. Established a post-soldering verification checklist for subsequent boards to catch shorts before applying power.

---

## Tech Stack

| Category | Components |
|---|---|
| **MCU** | NXP MCXA153 (ARM Cortex-M33) on FRDM-MCXA153 dev board |
| **Radio** | nRF24L01+ PA/LNA (2.4 GHz, SPI interface) |
| **Audio Input** | Electret microphone + MAX4466 preamp module |
| **Audio Output** | PAM8403 Class-D amplifier → 8Ω / 1W speaker |
| **Power** | 18650 Li-ion cell, TP4056 charger (USB-C), MT3608 boost converter |
| **Language** | C (bare-metal, no RTOS) |
| **SDK** | MCUXpresso SDK |
| **IDE** | MCUXpresso IDE |
| **Schematic Tool** | Cirkit Designer |
| **Audio Codec** | G.711 A-law (ITU-T standard) |
| **Key Peripherals Used** | LPADC, CTimer (PWM), LPSPI, eDMA, GPIO interrupts |

---

## System Architecture

![System block diagram — MCU, power supply, audio I/O, and radio module interconnections](diagrama_bloc.png)

*System block diagram: NXP FRDM-MCXA153 at center, with TX/RX audio processing chains, nRF24L01+ radio link, and dual-rail power supply*

---

## Lessons Learned

- **Separate your power domains early.** I lost significant debugging time to noise issues that disappeared once I properly isolated the analog and digital/power-amplifier rails. In hindsight, this should have been a day-one design decision, not a post-debugging fix.
- **DMA is worth the setup complexity.** Timer-triggered ADC with DMA ping-pong buffers eliminated an entire class of sampling jitter bugs. The initial configuration is verbose, but the resulting system is deterministic in a way that interrupt-driven sample-by-sample capture can never match.
- **No-ACK mode was the right call for real-time audio.** The nRF24L01+'s auto-retransmit is designed for reliable data, not low-latency streaming. Disabling it and handling packet loss at the application layer (concealment, jitter buffer) gave much better perceived audio quality than the "reliable" mode with its unpredictable retry delays.
- **Test with battery power, not just USB.** Several noise and ground-loop issues only manifested (or disappeared) when switching between USB and battery power. Testing with the final power source early would have caught these sooner.

---

*Built as an embedded systems course project · NXP FRDM-MCXA153 · 2026*
