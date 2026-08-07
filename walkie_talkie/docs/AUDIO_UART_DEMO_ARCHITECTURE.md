# MAX4466 ADC-DMA UART Demo Architecture

## System flow

```text
MAX4466 OUT
    |
    v
ADC0_A13 -- LPTMR0 hardware trigger at 8 kHz
    |
    v
LPADC result FIFO -- DMA request per conversion
    |
    v
DMA0 channel 0 -- 64 samples/block
    |
    v
4-block application-owned ring
    |
    v
12-bit unsigned ADC -> signed 16-bit PCM
    |
    v
WTAU frame + sequence + CRC-16
    |
    v
LPUART0 interrupt-driven TX at 230400 baud
    |
    v
USB/UART serial device on laptop
    |
    v
Python frame parser -> 100 ms prebuffer -> PortAudio speakers
```

SW2 controls only the application state. It does not directly start peripherals
from an interrupt.

## Layer responsibilities

| Layer | Modules | Responsibility |
|---|---|---|
| Generated BSP | `pin_mux`, `clock_config`, `peripherals`, `hardware_init` | Pin routing, clocks, initial GPIO and ADC0 setup |
| Configuration | `config/project_config.h`, `config/board_bindings.h` | Tunable values and all board-specific bindings |
| Platform | `platform_init`, `platform_time` | LPTMR-to-ADC INPUTMUX routing and 1 ms monotonic time |
| Drivers | `ptt_button`, `microphone_adc`, `audio_uart` | One physical interface per driver, no application policy |
| Services | `audio_stream_protocol` | Hardware-independent frame serialization and CRC |
| Application | `app_events`, `app_state_machine`, `audio_uart_demo` | Event dispatch, state transitions, block ownership, and pipeline coordination |
| Entry point | `led_blinky.c` | Board initialization, demo initialization, and repeated bounded service calls |
| Laptop | `tools/uart_audio_player.py` | Frame validation, sequence diagnostics, prebuffer, and speaker playback |

Generated MCUXpresso files are not manually edited by this implementation.

## Capture timing and DMA

LPTMR0 uses the 16 kHz clock and a period of two ticks, producing an 8 kHz
hardware trigger. INPUTMUX routes that trigger to ADC0 trigger 0. LPADC command
1 samples channel A13 and places each conversion result in its FIFO. The FIFO
watermark produces a DMA request.

DMA0 channel 0 copies one 32-bit LPADC result word per request. A major DMA loop
fills 64 samples, or 8 ms of audio. The DMA ISR then:

1. clears the channel interrupt;
2. marks the completed block ready;
3. publishes `audio_capture_ready`;
4. arms the next free block.

The ISR does not convert samples, frame data, transmit UART bytes, log, or change
application state.

Four blocks are statically allocated by the application and passed to the
microphone driver. A block is not reusable until UART transmission completes and
the application releases it. If all blocks become occupied, capture is paused
instead of overwriting unread audio, and `capture_stall_count` is incremented.

## Application synchronization

`app_events` is an atomic bare-metal event bitset. DMA and UART callbacks publish
events from ISR context. `AudioUartDemo_RunOnce()` takes the events and performs
the non-ISR work.

This boundary is semaphore-ready:

- `audio_capture_ready` can become a semaphore/task notification;
- `uart_tx_done` can become another notification;
- PCM remains in the bounded block storage, not inside a semaphore.

The drivers do not depend on FreeRTOS types, so an RTOS migration does not
require rewriting their public APIs.

## Push-to-talk state machine

```text
STARTUP -> IDLE -> TRANSMIT -> DRAINING -> IDLE
    \         \        \           \
     +---------+--------+-----------+--> FAULT_MUTED
```

- `STARTUP`: initialize platform, button, UART, ADC/DMA, and state.
- `IDLE`: poll and debounce active-low SW2; capture is stopped.
- `TRANSMIT`: send a START frame, run ADC/DMA, and transmit completed blocks.
- `DRAINING`: SW2 was released; stop new ADC triggers, transmit all complete
  queued blocks, then send a STOP frame.
- `FAULT_MUTED`: stop capture and preserve a bounded safe loop.

Only `app_state_machine.c` stores and validates top-level state transitions.
SW2 is polled with a 20 ms time-based debounce, so button bounce does not run
peripheral operations in an ISR.

## PCM conversion and UART framing

The ADC result is interpreted as a 12-bit unsigned sample. Firmware subtracts
the nominal midpoint 2048 and shifts left four bits to produce signed,
little-endian 16-bit PCM.

Every UART frame contains:

| Field | Size |
|---|---:|
| Magic `WTAU` | 4 bytes |
| Protocol version | 1 byte |
| Frame type: START, AUDIO, or STOP | 1 byte |
| Sequence number | 2 bytes |
| Sample rate | 2 bytes |
| Sample count | 2 bytes |
| Payload size | 2 bytes |
| PCM payload | variable |
| CRC-16/CCITT | 2 bytes |

At 8 kHz and 16 bits/sample, raw PCM needs 128 kbit/s. UART also adds start/stop
bits and frame overhead, so 115200 baud is insufficient. The demo therefore
uses 230400 baud. UART transmission is interrupt-driven and the source frame
buffer remains owned by the application until `uart_tx_done`.

## Laptop playback delay

The Python utility scans for the `WTAU` magic, validates version/length/CRC, and
reports sequence gaps. On START it creates a mono signed-16-bit output stream but
does not start the speakers immediately.

By default it collects 100 ms of PCM, then starts PortAudio and writes the
prebuffer. This creates deliberate latency but reduces underruns caused by
USB/UART and operating-system scheduling jitter. `--delay-ms` changes the
tradeoff:

- `--delay-ms 0`: minimum latency, least jitter protection;
- `--delay-ms 50`: shorter compromise;
- `--delay-ms 100`: default;
- a larger value: more protection and more audible latency.

If SW2 is released before the delay target is reached, the player starts,
flushes the short buffered recording, then closes the stream.

## Verification boundary

The firmware build and host protocol/parser tests verify API compatibility,
linking, framing, CRC, resynchronization, and static memory use. They do not
verify MAX4466 voltage, ADC bias, actual 8 kHz trigger timing, DMA behavior on
silicon, virtual COM behavior at 230400 baud, or laptop speaker output. Those
remain hardware tests.
