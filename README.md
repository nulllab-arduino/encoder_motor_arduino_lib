# Encoder Motor Arduino Lib

|         |                             |
| ------- | --------------------------- |
| English | [简体中文](README.zh-CN.md) |

## Overview

**Encoder Motor Arduino Lib** (`nulllab_encoder_motor`) is an Arduino library for driving DC motors with AB (quadrature) encoders on ESP32 boards. It combines motor driving, encoder counting, and closed-loop speed control in one object.

Key features:

- **Two drive modes**: run at a target speed (RPM) with a PID controller, or set the PWM duty cycle directly (-1023 to 1023, positive = forward, negative = reverse);
- **Closed-loop RPM**: speed is sampled every 50 ms from the encoder and regulated by a configurable PID, with an anti-windup integral limit;
- **64-bit pulse count**: inherited from the AB encoder library, it never wraps at practical speeds and runtimes; counts are updated on the falling edge of phase A, +1 forward and -1 reverse;
- **Live feedback**: read current speed, target speed, PWM duty, and pulse count at any time, and reset the count to zero;
- **Simple C++ library**: include one header, create an object, call `Init()`; the Arduino IDE compiles the source file for you.

> Requires the **ESP32 Arduino core** and is intended for ESP32-S3-class boards (the examples use S3 GPIO pins). Not available on AVR or other architectures. It also depends on **nulllab_ab_encoder** and **nulllab_motor_driver**.

## Hardware Requirements

- A DC motor with an AB (quadrature) incremental encoder;
- A motor driver board compatible with the two-pin (positive / negative) interface;
- An ESP32-S3-class board.

### Wiring

Connect the motor driver's control pins and the encoder's A/B outputs to GPIOs, then pass them to the constructor as `positive_pin`, `negative_pin`, `a_pin`, and `b_pin`. Slot E0 in the bundled examples uses:

| Signal           | ESP32 board     |
| ---------------- | --------------- |
| Motor + (driver) | GPIO 42         |
| Motor - (driver) | GPIO 41         |
| Encoder A        | GPIO 38         |
| Encoder B        | GPIO 12         |
| GND              | GND             |
| VCC              | per module spec |

The examples wire four motors (E0-E3) at once; each motor uses its own pin pair and encoder GPIO pair.

## Installation

Install the library through the Arduino Library Manager:

1. In the Arduino IDE, open **Tools → Manage Libraries**;
2. Search for `nulllab_encoder_motor` and install it;
3. Also install the dependencies `nulllab_ab_encoder` and `nulllab_motor_driver`;
4. Select an ESP32 board and install the ESP32 Arduino core if prompted;
5. `#include "nulllab_encoder_motor.h"` in your sketch to start using it.

> If you use arduino-cli or PlatformIO, install this library and both dependencies before compiling.

## Example

The bundled example `examples/run_speed/run_speed.ino` drives four motors at 100 RPM and prints their feedback periodically. Open it in the Arduino IDE via **File → Examples → encoder_motor_arduino_lib → run_speed**, or browse the source directly: [examples/run\_speed/run\_speed.ino](examples/run_speed/run_speed.ino).

Other examples: `detect_phase_relation` (identify the encoder phase relation), `forward_stop_backward` (100 RPM forward / stop / reverse), `run_pwm` (direct PWM duty), and `run_rpm_with_analog_input` (target RPM from an analog pin).

### How it works

- `setup()` starts the serial port at 115200 bps, prints the ESP32 core version, then calls `Init()` on each `EncoderMotor`;
- `loop()` calls `RunSpeed(100)` on all four motors every iteration and prints target RPM, measured RPM, PWM duty, and pulse counts every 100 ms.

### Expected serial output (115200 bps)

```text
setting up
ESP_ARDUINO_VERSION: 3.3.10
setup completed
target speed rpm: 100, current speed rpm: [   0,    0,    0,    0], pwm duties:[  512,  512,  512,  512], pulse counts:[0, 0, 0, 0]
target speed rpm: 100, current speed rpm: [  37,   41,   35,   39], pwm duties:[  620,  604,  635,  611], pulse counts:[12, 14, 11, 13]
...
```

> The numbers above are illustrative only; actual RPM, duty, and counts depend on your motor, supply, and load.

## Configuration and API

### Constructor

```cpp
nulllab::EncoderMotor motor(positive_pin, negative_pin, a_pin, b_pin, ppr, reduction_ration, phase_relation);
```

| Parameter          | Description                                                                                 |
| ------------------ | ------------------------------------------------------------------------------------------- |
| `positive_pin`     | GPIO connected to the motor driver's positive input                                         |
| `negative_pin`     | GPIO connected to the motor driver's negative input                                         |
| `a_pin`            | GPIO connected to encoder phase A                                                           |
| `b_pin`            | GPIO connected to encoder phase B                                                           |
| `ppr`              | Encoder pulses per revolution (before reduction)                                            |
| `reduction_ration` | Gearbox reduction ratio; effective counts per output revolution is `ppr * reduction_ration` |
| `phase_relation`   | `kAPhaseLeads` if phase A leads B on forward rotation, otherwise `kBPhaseLeads`             |

### Speed control and counting

Speed is measured in a background thread every 50 ms from the encoder count, using `ppr * reduction_ration` as pulses per revolution. `RunSpeed()` starts a second thread that applies the PID output to the PWM duty; targets within ±10 RPM are treated as a dead zone and drive the PWM to 0. The default speed PID is P=3.0, I=1.0, D=1.0; use `SetSpeedPid()` to tune it. The encoder uses 1x decoding, so one count occurs per full cycle of phase A on its falling edge.

### API

| Method                                      | Description                                                      |
| ------------------------------------------- | ---------------------------------------------------------------- |
| `EncoderMotor(...)`                         | Constructor; see table above                                     |
| `Init()`                                    | Initialize driver, encoder, and background threads; call once    |
| `SetSpeedPid(p, i, d)`                      | Set the speed PID coefficients                                   |
| `GetSpeedPid(&p, &i, &d)`                   | Read the current speed PID coefficients                          |
| `RunPwmDuty(pwm_duty)`                      | Set PWM duty directly (-1023 to 1023); stops closed-loop driving |
| `RunSpeed(speed_rpm)`                       | Set the target speed in RPM and start closed-loop driving        |
| `Stop()`                                    | Stop the motor and clear the PID integral                        |
| `EncoderPulseCount() const`                 | Return the current encoder pulse count (`int64_t`)               |
| `ResetPulseCount()`                         | Reset the pulse count to 0                                       |
| `SpeedRpm() const`                          | Return the current speed in RPM                                  |
| `TargetRpm() const`                         | Return the target speed in RPM                                   |
| `PwmDuty() const`                           | Return the current PWM duty (-1023 to 1023)                      |

For the full API reference, see the header file: [src/nulllab\_encoder\_motor.h](src/nulllab_encoder_motor.h).

## Troubleshooting

**Q: The motor runs in the wrong direction, or the count goes the wrong way?**

Swap the phase relation: use `kBPhaseLeads` instead of `kAPhaseLeads` (or vice versa). Run `examples/detect_phase_relation/detect_phase_relation.ino` to have the library report the correct value.

**Q: The measured RPM oscillates or never reaches the target?**

Tune the PID with `SetSpeedPid()` (defaults are 3.0 / 1.0 / 1.0). Also check that `ppr` and `reduction_ration` match your motor; both scale the RPM calculation.

**Q: The motor does not move at a small target speed?**

Targets within ±10 RPM fall in the dead zone and command zero duty. Use a larger target or `RunPwmDuty()` for very slow movement.

**Q: Compile errors about `nulllab_ab_encoder.h` or `nulllab_motor_driver.h`?**

Install the dependencies `nulllab_ab_encoder` and `nulllab_motor_driver`.

**Q: Compile errors about PCNT / `driver/pulse_cnt.h`?**

This library requires the ESP32 Arduino core. Select an ESP32-S3-class board; it will not compile on AVR or other architectures.

**Q: Nothing at all on the serial monitor?**

The examples use a 115200 bps baud rate — make sure the serial monitor matches.

## License

This project is released under the [MIT License](LICENSE).
