# Body Control Module (BCM) — ESP32-S3

An automotive Body Control Module prototype built on **ESP32-S3** using pure **ESP-IDF** (no Arduino), static memory allocation, and modular components. The firmware manages central door locking, turn signals, hazard lights, and an instant hardware-interrupt crash sensor, using non-blocking `esp_timer` tasks for button FSM debouncing and potentiometer ADC sampling.

---

## Hardware Wiring Schematic

```text
                        ESP32-S3-DevKitC-1 (N16R8)
                     ┌──────────────────────────────┐
                     │                              │
  3.3V ──[BTN1]──────┤ GPIO4  (Internal Pull-Down)  │  Door Lock
  3.3V ──[BTN2]──────┤ GPIO5  (Internal Pull-Down)  │  Left Turn Signal
  3.3V ──[BTN3]──────┤ GPIO6  (Internal Pull-Down)  │  Hazard Lights
  3.3V ──[BTN4]──────┤ GPIO7  (ISR: POSEDGE)        │  Crash Sensor
                     │                              │
  3.3V ──┐           │                              │
       [B10K]────────┤ GPIO10 (ADC1_CH9)            │  Blink Rate Potentiometer
  GND  ──┘           │                              │
                     │                              │
                     │ GPIO11 ──[220 Ω]──┐          │
                     │                   ▼ B        │
                     │             ┌───────────┐    │
                     │             │  BC547B   │    │
                     │             └─┬───────┬─┘    │
                     │             E │       │ C    │
                     │               ▼       │      │
                     │              GND      ├───[ - Buzzer + ]─── 3.3V
                     │                              │
                     │               ┌──────────────┴──────────────┐
                     │ GPIO12 ───────┤ IN    Songle Relay Module   │
                     │ 3.3V   ───────┤ VCC   (COM/NO/NC open)      │
                     │ GND    ───────┤ GND                         │
                     │               └─────────────────────────────┘
                     └──────────────────────────────┘
```

*(Note: Because the Songle relay module includes an onboard transistor driver and flyback diode, `GPIO12` connects directly to `IN`. If using a bare 5-pin relay instead, drive it through the spare BC547B transistor with a `330 Ω` base resistor and a `1N4001`/`1N4148` flyback diode across the coil.)*

---

## Pin Mapping

| GPIO     | Direction / Mode      | Peripheral        | Function                                              |
| :------- | :-------------------- | :---------------- | :---------------------------------------------------- |
| `GPIO4`  | Input (`PULLDOWN`)    | `BTN1`            | Door Lock / Valet Mode (FSM polled @ 10 ms)           |
| `GPIO5`  | Input (`PULLDOWN`)    | `BTN2`            | Left Turn Signal (FSM polled @ 10 ms)                 |
| `GPIO6`  | Input (`PULLDOWN`)    | `BTN3`            | Hazard Lights / Diagnostics (FSM polled @ 10 ms)      |
| `GPIO7`  | Input (`POSEDGE` ISR) | `BTN4`            | Crash Sensor (Hardware Interrupt)                     |
| `GPIO10` | Analog (`ADC1_CH9`)   | `B10K` Pot        | Blinker & Hazard flash rate control (sampled @ 50 ms) |
| `GPIO11` | Output                | `BC547B` → Buzzer | Audio feedback & turn-signal relay click simulation   |
| `GPIO12` | Output                | Relay Module `IN` | Central door lock relay actuation                     |

---

## Equipment List

* **Microcontroller:** ESP32-S3-DevKitC-1 N16R8
* **Transistors:** 1× BC547B (TO-92) *(+1× spare BC547B if using a bare relay)*
* **Resistors:** 1× 220 Ω *(+1× 330 Ω spare)*
* **Actuators:**
  * 1× 5V/3.3V Songle Relay Module (with onboard optocoupler/transistor & flyback diode)
  * 1× Active Buzzer
* **Inputs:**
  * 4× Tactile Push Buttons
  * 1× B10K Linear Potentiometer (10 kΩ)
* **Prototyping & Debug:** 830-point breadboard, jumper wires, USB-C data cable, 24 MHz / 8-channel logic analyzer (optional, for bounce verification)

---

## Architecture & How It Works

The project is split into three independent ESP-IDF components wired together strictly inside `src/app_main.c`:

* **`button_fsm`:** Runs a 4-state debounce finite state machine (`IDLE` → `PRESSED` → `HELD` → `RELEASE`) with a `50 ms` debounce window and `2000 ms` long-press threshold, ticked every `10 ms` by a periodic `esp_timer`. Also manages the `GPIO7` hardware ISR (`IRAM_ATTR`), which pushes events into a FreeRTOS queue (`xQueueSendFromISR`) for immediate handling by a high-priority `crash_task`.
* **`load_driver`:** Encapsulates GPIO output control for the relay and transistor-driven buzzer.
* **`pot_sensor`:** Uses a second independent `50 ms` periodic `esp_timer` to read `ADC1_CH9` (`0..4095` at 12-bit resolution, `ADC_ATTEN_DB_12`) and stores the latest reading in a `volatile` variable.
* **`blink_task`:** A background FreeRTOS task that maps the potentiometer reading linearly to a `200 ms – 800 ms` period (`period_ms = 200 + (raw * 600) / 4095`) and toggles the buzzer when turn signals or hazard lights are active.

---

## Expected System Behavior

| Input / Event     | Trigger Condition | System Reaction                                                                               |
| :---------------- | :---------------- | :-------------------------------------------------------------------------------------------- |
| **BTN1 (Door      | Short press (`< 2 | Toggles door lock state, switches relay (`GPIO12`), and plays a confirmation chirp (`80 ms`   |
|                   |                   | on                                                                                            |
| Lock)**           | s`)               | lock, `40 ms` on unlock).                                                                     |
| **BTN1 (Door      | Long press (`≥ 2  | Toggles **Valet Mode** and plays a `300 ms` confirmation beep.                                |
| Lock)**           | s`)               |                                                                                               |
| **BTN2 (Left      | Short press (`< 2 | Toggles left turn signal blinking on/off (logs state; `blink_task` pulses buzzer).            |
| Turn)**           | s`)               |                                                                                               |
| **BTN2 (Left      | Long press (`≥ 2  | Triggers lane-change mode log (`3 blinks` stub).                                              |
| Turn)**           | s`)               |                                                                                               |
| **BTN3 (Hazard)** | Short press (`< 2 | Toggles hazard lights on/off (`blink_task` pulses buzzer).                                    |
|                   | s`)               |                                                                                               |
| **BTN3 (Hazard)** | Long press (`≥ 2  | Runs **System Diagnostics**: activates both relay and buzzer simultaneously for `200 ms` .    |
|                   | s`)               |                                                                                               |
| **BTN4 (Crash     | Rising edge (`LOW | **Immediate ISR response:** wakes `crash_task` , forces hazard lights ON, and triggers a      |
|                   |                   | `150 ms`                                                                                      |
| Sensor)**         | → HIGH`)          | relay + buzzer alert pulse regardless of current system state.                                |
| **Potentiomet     | Knob rotation     | Smoothly adjusts the blinking tempo of active turn/hazard signals between **200 ms** (fast)   |
|                   |                   | and                                                                                           |
| er (`B10K`)**     | (`0..3.3 V`)      | **800 ms** (slow).                                                                            |
