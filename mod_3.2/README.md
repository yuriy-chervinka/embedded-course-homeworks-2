# ADC Data Calibration & Linearity Analysis — ESP32-S3

An embedded measurement project built on **ESP32-S3** using **ESP-IDF** (`adc_oneshot` + `adc_cali`). Every `100 ms`, the firmware samples a potentiometer voltage divider, computes voltage manually from the raw 12-bit reading, converts the same reading using ESP32-S3's factory eFuse **Curve Fitting** calibration, calculates the relative percentage error, and prints a formatted comparison table to the serial console.

---

## Key Technical Nuances for ESP32-S3

* **Calibration Scheme (`Curve Fitting`):** Unlike the original ESP32 (which used *Line Fitting*), the ESP32-S3 stores factory eFuse calibration coefficients tailored for **Curve Fitting** (`adc_cali_create_scheme_curve_fitting`), compensating for non-linearities across the ADC input range.
* **Internal Reference & Attenuation (`ADC_ATTEN_DB_12`):** The ESP32-S3 internal reference voltage (\(V_{\text{ref}}\)) is approximately **1100 mV**. With `12 dB` attenuation enabled, the 12-bit full-scale output (`4095`) corresponds to approximately **3100 mV** rather than the full `3300 mV` supply rail—causing the ADC to saturate at `4095` slightly before the potentiometer reaches its physical `3.3 V` stop.
* **Manual Voltage Formula:**
  \[U_{\text{manual}} = \frac{\text{RAW}}{2^{12} - 1} \times V_{\text{full\_scale}} = \frac{\text{RAW}}{4095.0} \times 3100.0\text{ mV}\]
* **Relative Error Formula:**
  \[\text{Error}(\%) = \frac{\vert{}U_{\text{manual}} - U_{\text{cali}}\vert{}}{U_{\text{cali}}} \times 100\%\]
  *(When \(U_{\text{cali}} = 0\text{ mV}\), error is reported as `0.00%` to prevent division by zero.)*

---

## Hardware Wiring Schematic

```text
                    ESP32-S3-DevKitC-1 (N16R8)
                 ┌──────────────────────────────┐
  3.3V ──┐       │                              │
       [B10K]────┤ GPIO10 (ADC1_CH9)            │  Potentiometer Wiper (0..3.3 V)
  GND  ──┘       │                              │
                 └──────────────────────────────┘
```

---

## Pin Mapping

| GPIO | Direction / Mode | Peripheral | Function |
| :--- | :--- | :--- | :--- |
| `GPIO10` | Analog (`ADC1_CH9`) | `B10K` Potentiometer | Reads wiper voltage (`12-bit`, `ADC_ATTEN_DB_12`) |

---

## Equipment List

* **Microcontroller:** ESP32-S3-DevKitC-1 N16R8
* **Components:**
  * 1× B10K Linear Potentiometer (~10 kΩ)
* **Prototyping:** Breadboard, jumper wires, USB-C data cable

---

## Architecture & How It Works

* **`adc_cal_reader` Component:**
  * Initializes `ADC1_CH9` (`GPIO10`) in oneshot mode at 12-bit resolution (`0..4095`) with `ADC_ATTEN_DB_12`.
  * Initializes hardware eFuse Curve Fitting calibration via `adc_cali_create_scheme_curve_fitting`.
  * Computes `RAW`, `U_manual(mV)`, `U_cali(mV)`, and `Error(%)` inside a self-contained `adc_measurement_t` struct.
* **Main Loop (`src/app_main.c`):**
  * Triggers a measurement every `100 ms` (`vTaskDelay`) and prints each reading alongside active ADC parameters (`12dB` attenuation, `12-bit` width).
  * Reprints the table header every 25 rows for readability in the serial monitor.

---

## Expected System Behavior & Serial Output

Rotating the potentiometer across its travel updates the serial table every `100 ms`:

```text
ADC Configuration: Bitwidth=12-bit (0..4095) | Atten=12dB | Vref_int=1100mV | U_max=3100mV
RAW    U_manual(mV)   U_cali(mV)   Error(%)   Atten   Bits
-----------------------------------------------------------
 512        387.6           398       2.61    12dB     12
1024        775.2           801       3.22    12dB     12
2048       1550.4          1589       2.43    12dB     12
3072       2325.7          2398       3.02    12dB     12
```

### Observed Non-Linearity Regions
* **Lower Deadband (`RAW < 100`, `0..80 mV`):** Near `0 V`, the internal ADC amplifier exhibits a deadzone where `RAW` stays pinned at `0` even as wiper voltage begins rising slightly above ground.
* **Upper Saturation Zone (`RAW > 3800`, `2900..3300 mV`):** Above `~2.9 V`, the ADC response curve bends and saturates at `4095` around `~3.1 V`, making any voltage between `3.1 V` and `3.3 V` indistinguishable.
