# Ambient Light Controller with Simple Moving Average (SMA) — ESP32-S3

An automatic ambient light controller built on **ESP32-S3** using **ESP-IDF**. The firmware reads an LDR (photoresistor) voltage divider via `ADC1` in oneshot mode, smooths signal noise using a static ring-buffer **Simple Moving Average (SMA)** filter, and controls an indicator LED using dual-threshold **hysteresis** (Schmitt trigger) to eliminate flickering.

---

## Hardware Wiring Schematic

```text
                    ESP32-S3-DevKitC-1 (N16R8)
                 ┌──────────────────────────────┐
  3.3V ──┐       │                              │
       [LDR]     │                              │
         ├───────┤ GPIO10 (ADC1_CH9)            │  Ambient Light Sensor
      [10 kΩ]    │                              │
  GND  ──┘       │                              │
                 │ GPIO11 ──[220 Ω]──┐          │
                 │                   ▼          │
                 │                 [LED]        │  Darkness Indicator
                 │                   │          │
                 │                  GND         │
                 └──────────────────────────────┘
```

*(Note: Wiring the LDR to `3.3V` and the fixed `10 kΩ` resistor to `GND` ensures that brighter light produces a higher ADC reading `0..4095`, while darkness produces a lower reading.)*

---

## Pin Mapping

| GPIO | Direction / Mode | Peripheral | Function |
| :--- | :--- | :--- | :--- |
| `GPIO10` | Analog (`ADC1_CH9`) | LDR + `10 kΩ` Divider | Reads ambient light voltage (`0..3.3 V` via `ADC_ATTEN_DB_12`) |
| `GPIO11` | Output | `220 Ω` → LED | Turns ON in darkness, OFF in bright light |

---

## Equipment List

* **Microcontroller:** ESP32-S3-DevKitC-1 N16R8
* **Sensors & Actuators:**
  * 1× Photoresistor (LDR)
  * 1× Indicator LED (any standard color)
* **Resistors:**
  * 1× 10 kΩ (voltage divider pull-down for LDR)
  * 1× 220 Ω (current-limiting resistor for LED)
* **Prototyping:** Breadboard, jumper wires, USB-C data cable

---

## Architecture & How It Works

The project is split into two reusable, statically allocated components orchestrated inside `src/app_main.c`:

* **`ldr_sensor`:** Wraps ESP-IDF's `adc_oneshot` driver on `ADC1_CH9` (`GPIO10`) with 12-bit resolution (`0..4095`) and `ADC_ATTEN_DB_12` attenuation (~3.3 V full scale).
* **`sma_filter`:** Implements a fixed-size ring buffer (`SMA_WINDOW_SIZE = 16`, max `32`) that maintains a running sum (`O(1)` update time without dynamic heap allocation) to filter out high-frequency light noise and shadows.
* **Hysteresis Controller (`app_main.c`):** Samples the sensor every `50 ms` and compares the filtered SMA output against two separate thresholds (`THRESHOLD_DARK_ON = 1400` and `THRESHOLD_LIGHT_OFF = 1800`), creating a `400`-unit deadband that prevents rapid LED toggling near twilight.

---

## Expected System Behavior

| External Event / Condition | Filtered ADC (`SMA`) Range | System Reaction |
| :--- | :--- | :--- |
| **Ambient light drops (Darkness)** | `SMA <= 1400` | LED (`GPIO11`) turns **ON**; logs warning `Dark detected -> LED ON`. |
| **Ambient light rises (Bright)** | `SMA >= 1800` | LED (`GPIO11`) turns **OFF**; logs info `Light detected -> LED OFF`. |
| **Minor light fluctuations / shadows** | `1400 < SMA < 1800` (Deadband) | LED **holds its previous state** without flickering. |
| **Sudden brief light spike or shadow** | Rapid transient change | Smoothed out by the 16-sample SMA window before reaching threshold logic. |
