# Pinout and Power Notes

## Configured signals

| Function | MCU signal | Package/board pin | Firmware binding | Status |
|---|---|---|---|---|
| Push-to-talk | GPIO3_29 | P3_29 / SW2 | `BOARD_PTT_*` | Generated pin mux inspected |
| Microphone input | ADC0_A13 | P3_30 | `BOARD_MIC_ADC_CHANNEL` = 13 | Generated pin mux inspected |
| Audio UART TX | LPUART0_TXD | P0_3 | `BOARD_AUDIO_UART` | Generated pin mux inspected |
| Audio UART RX | LPUART0_RXD | P0_2 | Not used by this demo | Generated pin mux inspected |
| nRF24 SPI | LPSPI1 | P2_12/P2_16/P2_13/P2_6 | `BOARD_NRF24_SPI` | Generated pin mux inspected |
| nRF24 CE | GPIO3_14 | P3_14 | `BOARD_NRF24_CE_GPIO` | Generated pin mux inspected |
| nRF24 IRQ | GPIO3_15 | P3_15 | `BOARD_NRF24_IRQ_GPIO` | Generated pin mux inspected |

The generated MCUXpresso sources configure the pin mux and initialize ADC0.
Hand-written platform/driver code configures the LPTMR0-to-ADC0 trigger,
LPADC command 1, eDMA channel 0, and LPUART0 operation.

## MAX4466 wiring gate

- Connect MAX4466 `OUT` only to P3_30 / ADC0_A13.
- Connect grounds together.
- Power the module only from a rail verified to keep its output inside the
  MCXA153 ADC input range.
- Measure the idle bias and speech peaks before extended capture.
- Do not connect the microphone output until the voltage range has been checked
  with a meter or oscilloscope.

## Current demo configuration

- ADC clock: generated 12 MHz ADC0 clock.
- Sample trigger: LPTMR0 from the 16 kHz clock, divided to 8 kHz.
- ADC format: 12-bit result converted to signed 16-bit PCM around code 2048.
- DMA: DMA0 channel 0, four application-owned blocks of 64 samples.
- UART: LPUART0, 230400 baud, 8 data bits, no parity, one stop bit.

The exact MAX4466 module supply/output characteristics and measured bias remain
hardware verification items.
