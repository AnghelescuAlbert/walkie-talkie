# Walkie-Talkie Repository Instructions

These instructions apply to the entire repository. The product definition and
safety constraints in `README.md` are authoritative. The firmware project is in
`walkie_talkie/`.

## 1. Required workflow

Before changing firmware:

1. Read `README.md`, this file, and
   `walkie_talkie/docs/IMPLEMENTATION_PLAN.md`.
2. Read the latest entries in `walkie_talkie/docs/AGENT_HANDOFF.md`.
3. Inspect `git status` and preserve unrelated or pre-existing user changes.
4. Identify the requirement and implementation phase affected by the change.
5. Verify board, SDK, and module facts from authoritative documentation before
   choosing pins, voltages, clocks, IRQs, peripheral instances, or SDK APIs.

Do not silently turn a provisional value from the README into a fixed design
value. Put tunable values in project configuration and document the evidence
used to select them.

## 2. Scope and architecture rules

- Keep the FRDM-MCXA153 as the only application controller.
- Build the core local-audio milestones before integrating the RF voice link.
- Keep application policy out of component drivers. `main` and the application
  state machine decide whether the unit is idle, transmitting, receiving,
  testing, muted, or in an error state.
- Keep every physical component behind its own driver pair. Do not combine
  unrelated devices in one source file.
- Keep generated MCUXpresso files separate from hand-written code. Do not edit a
  file marked as generated unless regeneration is the explicit task.
- Keep board-specific pins, peripheral instances, clocks, IRQs, and electrical
  polarity in the BSP/configuration layer. Drivers must not scatter board pin
  numbers or peripheral base addresses through their implementation.
- Prefer static allocation. Do not use heap allocation in steady-state firmware.
- All queues and buffers must be bounded, with overflow and underrun behavior
  defined and counted.
- Timing-critical ADC/PWM work belongs in timer, DMA, or short ISR paths.
  Display updates, logging, packet interpretation, and state transitions belong
  outside ISRs.
- Drivers must have deterministic, non-blocking service functions. If an SDK
  call can wait indefinitely, wrap it with a timeout or use an asynchronous API.
- No driver may own the top-level application loop, create hidden tasks, or
  perform an unbounded wait.

The target source layout is defined in the implementation plan. Add new modules
to the narrowest matching layer instead of creating a general-purpose
`utils.c`.

## 3. Component-driver contract

Each physical component must have a separate public header and implementation,
for example:

- `drivers/ptt_button.[ch]`
- `drivers/microphone_adc.[ch]`
- `drivers/audio_pwm.[ch]`
- `drivers/nrf24l01.[ch]`
- `drivers/ssd1306_oled.[ch]`
- `drivers/status_led.[ch]`
- `drivers/battery_adc.[ch]` only if the advanced tier is approved

Every driver must:

- expose an explicit `init` function and return a project status code;
- accept configuration/dependency data instead of relying on mutable globals;
- document which functions are safe from ISR context;
- keep ISR handlers short and forward events/data to application-owned storage;
- expose errors to the caller rather than changing application state directly;
- provide a bounded `service`, `read`, `write`, or `try_*` interface as
  appropriate;
- define ownership and lifetime for every buffer passed across its boundary;
- be independently testable with hardware fakes or a host-side unit where
  practical;
- avoid direct dependencies on other component drivers.

Device protocols and algorithms that are independent of the MCU should be
separated from the MCUX SDK transport glue. For example, the nRF24L01 register
logic must not contain the application voice packet policy.

## 4. Semaphore-ready synchronization

Synchronization is owned by the application layer, not by component drivers.
The baseline may use volatile event flags in a bare-metal superloop; an RTOS
build may map the same events to semaphores or task notifications.

Required event boundaries are:

- `audio_capture_ready`: an ADC/DMA block is ready to consume;
- `audio_playback_needed`: the PWM/DMA path needs the next block;
- `radio_irq_pending`: the radio IRQ requires servicing;
- `ptt_edge_pending`: a debounced-input service pass is needed;
- `ui_refresh_due`: a rate-limited status refresh is due;
- `fault_pending`: one or more modules reported a fault.

Rules:

- ISRs may publish an event and copy only the minimum fixed-size metadata.
- The application loop/task takes the event, calls the relevant service, and
  performs state transitions.
- Never hold a lock while calling a slow peripheral, logging, refreshing the
  display, or waiting for another event.
- Single-producer/single-consumer audio rings are preferred. If indexes are
  shared with an ISR, document atomicity and critical-section requirements.
- A semaphore signals that work exists; it must not be used as the audio data
  container. Audio remains in an application-owned bounded ring/block pool.
- On bare metal, event flags must be captured and cleared atomically. Under an
  RTOS, ISR publication must use the SDK/RTOS `FromISR` mechanism and request a
  context switch only when required.
- State changes are serialized in the application state machine. Drivers never
  take the application-state mutex or semaphore.

## 5. State-machine rules

Use one explicit application state enum. At minimum it must represent startup,
idle/receive-ready, transmit, receive/playback, local tests, and fault/muted
operation. Only the application state-machine module may commit a top-level
state transition.

Every transition must define:

- trigger/event;
- guard conditions;
- entry actions;
- exit actions;
- timeout/failure behavior;
- visible status;
- the requirement and test case it satisfies.

PTT release and critical faults must be handled promptly even during radio loss.
Speaker output must start muted and return to a safe duty/muted state on
initialization failure, underrun policy, or fault entry.

## 6. Configuration, safety, and generated code

- Centralize sample rate, audio block size, ring capacity, PWM carrier target,
  radio payload format, debounce interval, display interval, and timeouts in
  configuration headers. Add compile-time assertions for dependent sizes.
- Keep the radio payload at or below the verified nRF24L01 payload limit. Give
  every voice packet a version and sequence number.
- Validate all buffer lengths against the linker map and retain documented RAM
  headroom.
- Never drive the speaker from an MCU pin. The approved path is PWM, filter,
  coupling capacitor, PAM8403, then speaker.
- Do not assume that a module powered from 5 V has 3.3 V-safe I/O.
- Do not enable battery-powered operation until the README human-review gate is
  completed.
- Do not commit build output, private SDK paths, editor caches, captured voice,
  or generated binaries unless the user explicitly requests them.

## 7. Verification requirements

For each implementation change:

- build the affected preset/configuration;
- run relevant host tests or compile-only tests;
- record hardware tests separately from simulated or compile-only tests;
- do not claim hardware behavior without measured evidence;
- add or update diagnostic counters when introducing a failure path;
- verify that ISRs contain no logging, display refresh, heap use, or blocking
  calls;
- update documentation when public interfaces, configuration, wiring, or test
  procedures change.

Use the staged acceptance order in the implementation plan. A later phase must
not be reported complete when an earlier required gate is still unverified.

## 8. Mandatory agent handoff

Every agent that changes repository files must append one short entry to
`walkie_talkie/docs/AGENT_HANDOFF.md` before finishing. Never rewrite or delete
older entries.

Each entry must state:

- date and author/agent label;
- requested task;
- files changed;
- concise implementation summary;
- verification actually performed and its result;
- assumptions, unresolved risks, and exact next step.

If no files were changed, a handoff entry is optional. Do not claim a build,
test, measurement, or hardware result that was not performed.

The final response to the user must repeat the important verification result and
unresolved blocker; the handoff log is not a substitute for user-facing status.
