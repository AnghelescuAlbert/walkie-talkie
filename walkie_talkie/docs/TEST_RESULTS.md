# Test Results

## 2026-07-24 — MAX4466 ADC-DMA UART demo

### Firmware build

- Command: `cmake --preset debug && cmake --build --preset debug`
- Result: passed with the installed MCUX SDK and ARM GCC toolchain.
- Linked image:
  - interrupt region: 384 bytes / 512 bytes;
  - text/flash region: 29,656 bytes / 130,560 bytes;
  - data region: 4,728 bytes / 24 KiB.

### Host protocol tests

- C protocol encoder compiled with `-std=c11 -Wall -Wextra -Werror`.
- C control/audio frame layout and independent CRC assertions passed.
- Python `unittest` parser tests passed: 2 tests.
- Covered parser resynchronization, valid signed PCM decoding, and bad-CRC
  rejection.
- Python source passed `py_compile`.

### Not yet verified

- Firmware flashing and execution on FRDM-MCXA153.
- MAX4466 output voltage and idle ADC bias.
- Measured ADC sample rate and DMA block cadence.
- SW2 press/release behavior on hardware.
- LPUART0/MCU-Link transfer at 230400 baud.
- Laptop PortAudio playback and the 100 ms prebuffer on a real serial stream.
