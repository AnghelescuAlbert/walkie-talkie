# MAX4466 ADC-DMA UART Audio Demo

## Overview

This demo captures a MAX4466 microphone through ADC0_A13 using a hardware-timed
8 kHz LPADC/eDMA pipeline. While SW2 is held, signed 16-bit mono PCM blocks are
framed with sequence numbers and CRC-16, then transmitted through LPUART0 at
230400 baud. A Python utility receives the frames and plays them through the
laptop audio output.

The full module, event, state, ownership, framing, and playback design is
documented in `docs/AUDIO_UART_DEMO_ARCHITECTURE.md`.

## Supported Boards
- [FRDM-MCXA153](#board-specific-information-for-frdmmcxa153)

---

## Board-Specific Information for frdmmcxa153

### Hardware requirements
- Type-C USB cable
- FRDM-MCXA153 board
- MAX4466 microphone module with ADC-safe output
- Personal Computer

### Board settings

- SW2: GPIO3_29.
- MAX4466 output: P3_30 / ADC0_A13.
- LPUART0 TX/RX: P0_3/P0_2.
- UART format: 230400 baud, 8 data bits, no parity, one stop bit, no flow control.

Review `docs/PINOUT_AND_POWER.md` before connecting the MAX4466.

### Prepare the Demo
1. Connect the reviewed MAX4466 supply, ground, and output wiring.
2. Connect the Type-C cable to the MCU-Link port (J15).
3. Build and flash the `debug` preset.
4. Install the host dependencies:

   ```sh
   python3 -m venv .venv
   .venv/bin/pip install -r tools/requirements.txt
   ```

5. Find the MCU-Link serial device and start the player:

   ```sh
   .venv/bin/python tools/uart_audio_player.py --port /dev/ttyACM0
   ```

   On Windows, use a port such as `COM5`. The player buffers 100 ms by
   default to absorb USB/UART scheduling jitter. Change it with
   `--delay-ms 50`, or disable it with `--delay-ms 0`.

### Running the demo

Hold SW2 while speaking into the microphone. Release SW2 to stop capture after
the queued DMA blocks have been transmitted. Do not open the same serial port
in a terminal while the Python player is running.

The stream is binary, not a printable serial log. The player reports CRC-safe
start/stop events and sequence gaps to stderr. Hardware playback still requires
on-board testing; a successful build alone does not validate microphone voltage,
ADC bias, UART routing, or laptop audio output.
