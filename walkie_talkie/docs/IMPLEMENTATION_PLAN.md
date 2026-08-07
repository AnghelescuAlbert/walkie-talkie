# Firmware Implementation Plan

## 1. Purpose

This plan converts the product requirements in the repository `README.md` into
a modular firmware implementation sequence for the FRDM-MCXA153. It defines
module ownership, semaphore-ready event boundaries, integration gates, and
acceptance evidence. It does not approve unresolved pins, voltage levels,
peripheral instances, or battery operation.

The current project is an MCUXpresso LED bring-up example. Preserve it as a known
build/debug baseline until the new startup skeleton builds and blinks the board
LED through the new layers.

## 2. Target architecture

```text
main
  |
  +-- application
  |     +-- app_state_machine
  |     +-- app_events
  |     +-- app_controller
  |     +-- operating/test modes
  |
  +-- services
  |     +-- audio_pipeline
  |     +-- audio_ring
  |     +-- voice_packet
  |     +-- radio_link
  |     +-- diagnostics
  |     +-- status_presenter
  |
  +-- component drivers
  |     +-- ptt_button
  |     +-- microphone_adc
  |     +-- audio_pwm
  |     +-- nrf24l01
  |     +-- ssd1306_oled
  |     +-- status_led
  |     +-- battery_adc (advanced/optional)
  |
  +-- BSP / platform
        +-- board startup and generated configuration
        +-- pin/peripheral bindings
        +-- clocks and IRQ routing
        +-- monotonic time and critical sections
```

Dependency direction is downward only. Drivers may use BSP/MCUX SDK interfaces,
but they may not call services or the application. Services may combine drivers,
but they may not commit top-level state transitions. `main` stays small: start
the platform, initialize the application, then dispatch events to the
application controller.

## 3. Proposed source tree

```text
walkie_talkie/
  CMakeLists.txt
  config/
    project_config.h
    board_bindings.h
  platform/
    platform_init.c
    platform_init.h
    platform_sync.c
    platform_sync.h
    platform_time.c
    platform_time.h
  app/
    main.c
    app_controller.c
    app_controller.h
    app_events.c
    app_events.h
    app_state_machine.c
    app_state_machine.h
  drivers/
    ptt_button.c/.h
    microphone_adc.c/.h
    audio_pwm.c/.h
    nrf24l01.c/.h
    ssd1306_oled.c/.h
    status_led.c/.h
    battery_adc.c/.h             # optional, advanced tier
  services/
    audio_ring.c/.h
    audio_pipeline.c/.h
    voice_packet.c/.h
    radio_link.c/.h
    diagnostics.c/.h
    status_presenter.c/.h
  tests/
    host/
    hardware/
  docs/
    IMPLEMENTATION_PLAN.md
    AGENT_HANDOFF.md
    PINOUT_AND_POWER.md
    TEST_RESULTS.md
```

The exact filenames may change only when the replacement preserves these layer
boundaries and the reason is recorded in the handoff log.

## 4. Public interfaces and ownership

### 4.1 Common status

Create a small project status enum with values such as success, invalid
argument, not initialized, busy, timeout, overflow, underrun, I/O error, and
hardware fault. Do not leak every vendor-specific status through the
application; preserve detailed SDK status in diagnostics where useful.

### 4.2 Audio data

- Choose an explicitly sized sample type after ADC/PWM validation.
- Process audio in fixed-size blocks.
- The application owns capture, transmit, receive, and playback storage.
- ADC/DMA produces capture blocks; the audio pipeline consumes them.
- The radio link produces received blocks; PWM/DMA consumes playback blocks.
- A block cannot be reused until its consumer releases it.
- Overflow policy is explicit per path. Dropping the oldest receive block and
  dropping the newest capture block are different policies and need separate
  counters.

`audio_ring` must be hardware-independent and host tested for empty, full,
wraparound, overflow, underrun, and index rollover.

### 4.3 Driver shape

Prefer caller-owned contexts:

```c
project_status_t component_init(component_t *self,
                                const component_config_t *config);
project_status_t component_start(component_t *self);
project_status_t component_stop(component_t *self);
project_status_t component_try_service(component_t *self);
```

Only expose functions that make sense for that device. `init` must leave outputs
safe if it fails. Repeated `stop` must be harmless. Define whether repeated
`init` is rejected or idempotent.

### 4.4 Event/synchronization adapter

`app_events` defines event names and application behavior.
`platform_sync` implements event publication:

- bare-metal build: atomic bitset/counters;
- RTOS build: binary/counting semaphores, queues, or task notifications.

The application must not depend directly on FreeRTOS types in public service or
driver headers. This makes the initial superloop and a later task-based build
share the same component APIs.

Binary events are suitable for "service this source." Counting events or ring
occupancy must preserve repeated audio blocks. Never use a binary semaphore
where coalescing two completions would lose audio.

## 5. Application state model

Initial states:

| State | Purpose | Allowed timing-critical flows |
|---|---|---|
| `STARTUP` | Initialize and self-check with speaker muted | None until each device is ready |
| `IDLE_RX_READY` | Default half-duplex state | Radio receive; UI/PTT events |
| `TRANSMIT` | Capture, packetize, and transmit while PTT is held | ADC capture and radio TX |
| `RECEIVE_PLAYBACK` | Buffer and play valid received voice | Radio RX and PWM playback |
| `TEST_OUTPUT` | Produce a bounded known waveform | PWM playback |
| `TEST_INPUT` | Capture blocks for level diagnostics | ADC capture |
| `TEST_LOOPBACK` | Route local capture to playback | ADC and PWM |
| `TEST_RADIO` | Transfer deterministic test packets | Radio IRQ/TX/RX |
| `FAULT_MUTED` | Preserve controls/diagnostics with audio safe | UI/PTT/fault recovery only |

Implement transition logic as a table or one reviewable switch in
`app_state_machine.c`. Entry/exit actions call services; ISRs never transition
state. Define PTT collision behavior before the two-unit voice phase. The
baseline recommendation is half-duplex, with local PTT taking precedence only
after stopping playback and placing the radio into the verified TX sequence.

## 6. Component plan

### PTT button

- GPIO input and electrical polarity come from board bindings.
- Edge ISR only publishes `ptt_edge_pending`.
- Driver/service applies time-based debounce outside the ISR.
- Expose stable pressed/released state and a change indication.
- Test intentional presses, release, bounce bursts, and stuck input.

### MAX4466 microphone / ADC

- The MAX4466 has no firmware control bus; its driver owns the MCU ADC sampling
  path associated with that physical component.
- Use hardware-timed sampling; prefer DMA block completion if supported and
  verified.
- Measure/record bias, minimum, maximum, clipping count, and optional DC offset.
- Do not print individual samples in the real-time path.
- Validate ADC range electrically before connection.

### PWM audio output

- Initialize at a safe muted/midscale duty defined by the verified analog path.
- Separate PWM carrier setup from sample/block submission.
- Hardware timing requests the next block through
  `audio_playback_needed`.
- On underrun, apply the documented safe sample policy and increment a counter.
- Stop/mute must be bounded and callable during fault handling.

### nRF24L01+

- Separate SPI/GPIO transport from register/protocol logic if practical.
- Driver owns CE/CSN/IRQ device behavior, not voice packet framing.
- All waits have timeouts. IRQ service reads and clears verified status causes.
- Validate register readback and deterministic test payloads before audio.
- Account for PA/LNA supply current and local decoupling before high-power mode.

### SSD1306 OLED

- Keep framebuffer choice configurable because RAM is limited.
- Update from cached status at a fixed low rate.
- Never update from an ISR or while holding an audio/radio critical section.
- I2C transactions must fail with a timeout and must not stall audio.

### Status LEDs

- Map logical ready/TX/RX/fault indications to board polarity in bindings.
- Provide set/toggle APIs without embedding application-state decisions.
- Keep LED bring-up as the first platform smoke test.

### Battery ADC

- Do not implement or enable until the advanced tier and battery hardware are
  approved.
- Divider ratio and ADC limits require documented electrical review.
- Battery percentage is an estimate and must not be used as a safety cutoff
  without an approved design.

## 7. Voice packet baseline

Keep framing independent of the radio driver. The initial packet should contain:

- protocol version;
- stream/session identifier if required by reset behavior;
- monotonically wrapping sequence number;
- payload/sample count or fixed-size versioned payload;
- audio sample bytes;
- optional flags reserved for documented use.

Use explicit byte serialization; do not transmit a compiler-padded C struct.
Add compile-time checks that the encoded packet fits the verified radio payload.
The receiver validates version and length before touching the playback ring.
Sequence gaps increment a missing-packet counter. Do not add compression or
retransmission until raw deterministic packets and local loopback pass.

## 8. Implementation phases and gates

### Phase 0 — Freeze facts and keep the baseline

Deliver:

- confirmed SDK/toolchain/build/debug procedure;
- `PINOUT_AND_POWER.md` with sources and unresolved items;
- successful build/flash of the existing LED example;
- captured baseline flash/RAM map.

Gate: no external module is wired to an unverified signal or rail.

### Phase 1 — Skeleton and diagnostics

Deliver:

- target source tree and CMake source grouping;
- common status/config types;
- platform initialization, time, and synchronization adapter;
- application state machine with startup, idle, and fault states;
- status LED and bounded diagnostic counters.

Gate: clean build, LED smoke test, visible startup-to-idle transition, safe
output defaults.

### Phase 2 — Output-only path

Deliver:

- `audio_ring`;
- PWM audio driver;
- deterministic tone/test-sample generator;
- output test mode and underrun diagnostics.

Gate: TC-005 evidence, measured PWM carrier/duty behavior, amplifier-only speaker
drive, safe mute verified.

### Phase 3 — Input-only path

Deliver:

- microphone ADC driver with hardware-timed block capture;
- capture-level diagnostics and clipping counter;
- input test mode.

Gate: TC-004 evidence, bounded capture buffers, measured ADC-safe signal range.

### Phase 4 — Local loopback

Deliver:

- audio pipeline connecting capture blocks to playback blocks;
- rate/bias conversion if measurement proves it necessary;
- local loopback state and latency/overflow/underrun counters.

Gate: TC-006 intelligible or measurable loopback without unbounded blocking.

### Phase 5 — PTT and UI

Deliver:

- debounced PTT driver;
- state transitions and prompt release behavior;
- OLED/status presenter with rate limiting and I2C timeouts.

Gate: TC-003 and TC-007; display/log activity causes no observed audio dropout.

### Phase 6 — Radio transport

Deliver:

- nRF24L01 transport/driver;
- deterministic register and packet tests;
- radio IRQ event service;
- TX/RX/error/timeout diagnostics.

Gate: two boards exchange numbered test payloads; induced interruption is
reported and controls remain responsive.

### Phase 7 — Voice framing and RF integration

Deliver:

- versioned voice packet codec;
- radio-link service;
- transmit and receive/playback states;
- missing-packet and receive-ring policies.

Gate: TC-009 through TC-012, first with generated audio and then speech.

### Phase 8 — Robustness and documentation

Deliver:

- repeated start/stop/PTT tests;
- fault injection for missing radio, busy bus, buffer pressure, and timeouts;
- linker-map RAM review and timing measurements;
- five staged hardware procedures and collected results.

Gate: all core/recommended acceptance criteria are either evidenced or clearly
marked blocked with owner and next action.

### Phase 9 — Optional advanced work

Only after Phase 8: battery measurement, packet-loss concealment, companding,
adaptive jitter buffers, PC visualization, or enclosure-related tuning. Each
feature needs its own configuration switch and must not break the baseline.

## 9. Definition of done for a module

A module is complete only when:

- its public responsibility and non-responsibilities are documented;
- configuration, ownership, ISR safety, timeouts, and error results are clear;
- source and header compile without warnings in the project build;
- normal, boundary, and failure behavior is tested at the appropriate level;
- diagnostic coverage exists for runtime failures;
- no application policy leaked into a component driver;
- CMake and relevant documentation are updated;
- hardware claims have dated evidence in `docs/TEST_RESULTS.md`;
- the agent added a handoff entry.

## 10. Immediate next tasks

1. Confirm the exact MCUXpresso SDK revision and existing preset build command.
2. Create `PINOUT_AND_POWER.md` from official FRDM-MCXA153 and selected-module
   documentation; leave unavailable module variants unresolved.
3. Record the current LED example build, flash, and debug baseline.
4. Implement only the Phase 1 skeleton, preserving the LED behavior.
5. Review the proposed sample/block configuration before beginning Phase 2.

Do not begin with the radio or OLED. The shortest route to a working voice link
is a measured, bounded local audio pipeline.
