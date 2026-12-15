# Nulllab Encoder Motor Arduino Lib

[English](README.md) | 简体中文

## 概述

**Encoder Motor Arduino Lib**（`nulllab_encoder_motor`）是用于 ESP32 开发板上带 AB（正交）编码器直流电机的 Arduino 库，把电机驱动、编码器计数与闭环速度控制集成在一个对象中。

主要能力：

- **两种驱动方式**：用 PID 按目标转速（RPM）闭环驱动，或直接设置 PWM 占空比（-1023 ~ 1023，正数正转、负数反转）；
- **闭环转速**：后台每 50 ms 从编码器采样一次转速，由可配置的 PID 调节，积分项带抗饱和限幅；
- **64 位脉冲计数**：继承自 AB 编码器库，在实际转速和运行时间下不会回绕；在 A 相下降沿更新，正转加一、反转减一；
- **实时反馈**：随时读取当前转速、目标转速、PWM 占空比和脉冲计数，并可将计数清零；
- **使用简单 C++ 库**：包含一个头文件、创建一个对象、调用 `Init()` 即可，Arduino IDE 会自动编译源文件。

> 需要 **ESP32 Arduino 内核** 示例接线适用于 ESP32-S3 系列开发板，不支持 AVR 或其它架构；同时依赖 **nulllab_ab_encoder** 和 **nulllab_motor_driver**。

## 前置条件

- 带 AB（正交）增量编码器的直流电机；
- 与两引脚（正极 / 负极）接口兼容的电机驱动板；
- ESP32-S3 系列开发板。

### 接线

把电机驱动的控制引脚和编码器的 A、B 输出接到 GPIO，作为构造函数的 `positive_pin`、`negative_pin`、`a_pin`、`b_pin`。示例中 E0 位置的接法如下：

| 信号          |   ESP32 开发板   |
| ------------- | ---------------- |
| 电机 +（驱动） | GPIO 42   |
| 电机 -（驱动） | GPIO 41   |
| 编码器 A    | GPIO 38   |
| 编码器 B    | GPIO 12   |
| GND      | GND       |
| VCC      | 按模块规格     |

示例同时驱动四路电机（E0 ~ E3），每路电机各用一组驱动引脚和一组编码器 GPIO。

## 安装

通过 Arduino 库管理器安装：

1. 打开 Arduino IDE，依次进入 **工具 → 管理库**（Tools → Manage Libraries）；
2. 搜索 `nulllab_encoder_motor` 并安装；
3. 一并安装依赖库 `nulllab_ab_encoder` 和 `nulllab_motor_driver`；
4. 选择 ESP32 开发板，如提示则安装 ESP32 Arduino 内核；
5. 在工程中 `#include "nulllab_encoder_motor.h"` 即可使用。

## 示例

本库提供五个示例，分别演示编码器相位检测、正反转切换、直接 PWM 驱动、模拟输入调速和闭环转速控制。可在 Arduino IDE 中通过 文件 → 示例 → encoder_motor_arduino_lib → 示例名 打开，或直接查看 examples/ 下的源码。

### 示例 1：detect_phase_relation

`examples/detect_phase_relation/detect_phase_relation.ino` 只接一路编码电机到 E0 位置，用于判断该电机的编码器相位关系：程序以固定 PWM 占空比驱动电机，根据实测转速的正负号，在串口打印创建 `EncoderMotor` 对象时应传 `kAPhaseLeads` 还是 `kBPhaseLeads`。可在 Arduino IDE 中通过 **文件 → 示例 → encoder_motor_arduino_lib → detect_phase_relation** 打开，或直接查看源码：[examples/detect\_phase\_relation/detect\_phase\_relation.ino](examples/detect_phase_relation/detect_phase_relation.ino)。

#### 工作流程

- `setup()` 以 115200 bps 启动串口，打印 ESP32 内核版本，对 E0 电机调用 `Init()`，再调用 `RunPwmDuty(1023)` 让电机满占空比转动；
- `loop()` 每 200 ms 读取一次 `SpeedRpm()`：转速为正表示 A 相超前 B 相，打印 `kAPhaseLeads`；转速为负表示 B 相超前 A 相，打印 `kBPhaseLeads`；转速为零则打印 `The motor is not running currently.`；请把打印出的值用于自己程序中构造对象时的 `phase_relation` 参数。

> 示例中构造电机时固定传的是 `kAPhaseLeads`；打印出的枚举只是建议值，不会修改正在运行的程序。

#### 预期串口输出（115200 bps）

```text
setting up
ESP_ARDUINO_VERSION: 3.3.10
setup completed
[1234] RPM: 128 . The phase of A leads B. Constructed with the nulllab::EncoderMotor::PhaseRelation::kAPhaseLeads enum.
[1434] RPM: 126 . The phase of A leads B. Constructed with the nulllab::EncoderMotor::PhaseRelation::kAPhaseLeads enum.
...
```

若编码器两相接线相反，则输出为：

```text
[1234] RPM: -125 . The phase of B leads A. Constructed with the nulllab::EncoderMotor::PhaseRelation::kBPhaseLeads enum.
...
```

> `[1234]` 为自开机起的 `millis()` 毫秒数；转速数值仅为示例。

### 示例 2：forward_stop_backward

`examples/forward_stop_backward/forward_stop_backward.ino` 让四路电机按“正转 100 RPM 两秒 → 停止两秒 → 反转 100 RPM 两秒”的节奏循环切换，每 100 ms 打印一次反馈值。可在 Arduino IDE 中通过 **文件 → 示例 → encoder_motor_arduino_lib → forward_stop_backward** 打开，或直接查看源码：[examples/forward\_stop\_backward/forward\_stop\_backward.ino](examples/forward_stop_backward/forward_stop_backward.ino)。

#### 工作流程

- `setup()` 以 115200 bps 启动串口，打印 ESP32 内核版本，然后对四个 `EncoderMotor` 对象分别调用 `Init()`；
- `loop()` 用一个三状态状态机每 2000 ms 切换一次：依次调用 `RunSpeed(100)`（正转）、`Stop()`（停止）和 `RunSpeed(-100)`（反转），每 100 ms 打印一次目标转速、实测转速、PWM 占空比和脉冲计数；
- 打印的“目标转速”始终是 `100`，因为 `printf()` 使用的是常量 `rpm`；输出中出现负的实测转速表示电机正在反转。

#### 预期串口输出（115200 bps）

```text
setting up
ESP_ARDUINO_VERSION: 3.3.10
setup completed
target speed rpm:  100, current speed rpm:[   0,   0,   0,   0], pwm duties:[  512,  512,  512,  512], pulse counts:[0, 0, 0, 0]
target speed rpm:  100, current speed rpm:[  37,  41,  35,  39], pwm duties:[  620,  604,  635,  611], pulse counts:[12, 14, 11, 13]
...
target speed rpm:  100, current speed rpm:[   0,   0,   0,   0], pwm duties:[    0,    0,    0,    0], pulse counts:[38, 41, 35, 39]
...
target speed rpm:  100, current speed rpm:[ -37, -41, -35, -39], pwm duties:[ -620, -604, -635, -611], pulse counts:[27, 29, 24, 26]
...
```

> 上述数值仅为示意，实际转速、占空比和计数取决于电机、电源与负载。

### 示例 3：run_pwm

`examples/run_pwm/run_pwm.ino` 直接用固定 PWM 占空比 1023（满占空比正转）驱动四路电机，不走 RPM 闭环 PID。可在 Arduino IDE 中通过 **文件 → 示例 → encoder_motor_arduino_lib → run_pwm** 打开，或直接查看源码：[examples/run\_pwm/run\_pwm.ino](examples/run_pwm/run_pwm.ino)。

#### 工作流程

- `setup()` 以 115200 bps 启动串口，打印 ESP32 内核版本，然后对四个 `EncoderMotor` 对象分别调用 `Init()`；
- `loop()` 每轮对四路电机调用 `RunPwmDuty(1023)`，每 100 ms 打印一次目标占空比、实测转速、实际 PWM 占空比和脉冲计数；
- 占空比为正表示正转、为负表示反转；此模式不调节转速，实测转速取决于电源与负载。

#### 预期串口输出（115200 bps）

```text
setting up
ESP_ARDUINO_VERSION: 3.3.10
setup completed
target pwm duty:  1023, current speed rpm:[   0,   0,   0,   0], pwm duties:[ 1023, 1023, 1023, 1023], pulse counts:[0, 0, 0, 0]
target pwm duty:  1023, current speed rpm:[ 136, 132, 139, 134], pwm duties:[ 1023, 1023, 1023, 1023], pulse counts:[48, 47, 50, 48]
...
```

> 上述数值仅为示意，实际转速和计数取决于电机、电源与负载。

### 示例 4：run_rpm_with_analog_input

`examples/run_rpm_with_analog_input/run_rpm_with_analog_input.ino` 把模拟引脚 GPIO 4 上的电压映射为目标转速，并对四路电机进行闭环调速。可在 Arduino IDE 中通过 **文件 → 示例 → encoder_motor_arduino_lib → run_rpm_with_analog_input** 打开，或直接查看源码：[examples/run\_rpm\_with\_analog\_input/run\_rpm\_with\_analog\_input.ino](examples/run_rpm_with_analog_input/run_rpm_with_analog_input.ino)。

#### 工作流程

- `setup()` 以 115200 bps 启动串口，打印 ESP32 内核版本，对四个 `EncoderMotor` 对象分别调用 `Init()`，再用 `pinMode(4, INPUT)` 把 GPIO 4 配置为模拟输入；
- `loop()` 读取 `analogRead(4)`（0 ~ 4095），映射到 −21 ~ 21 后乘以 5，得到 −105 ~ +105 RPM 的目标转速，并对四路电机调用 `RunSpeed()`；
- 每 100 ms 打印一次目标转速、实测转速、PWM 占空比和脉冲计数；模拟量中点（约 2048）对应 0 RPM，0 对应 −105 RPM，4095 对应 +105 RPM。目标值在 ±10 RPM 内属于死区，PWM 输出为 0。

#### 预期串口输出（115200 bps）

```text
setting up
ESP_ARDUINO_VERSION: 3.3.10
setup completed
target speed rpm:    0, current speed rpm:[   0,   0,   0,   0], pwm duties:[  512,  512,  512,  512], pulse counts:[0, 0, 0, 0]
target speed rpm:   75, current speed rpm:[  33,  36,  31,  34], pwm duties:[  650,  634,  662,  641], pulse counts:[11, 13, 10, 12]
...
```

> 上述数值仅为示意；目标转速随模拟输入变化，实际转速、占空比和计数取决于电机、电源与负载。

### 示例 5：run_speed

`examples/run_speed/run_speed.ino` 驱动四路电机以 100 RPM 运转，并定时打印反馈值，建议从这里入手。可在 Arduino IDE 中通过 **文件 → 示例 → encoder_motor_arduino_lib → run_speed** 打开，或直接查看源码：[examples/run\_speed/run\_speed.ino](examples/run_speed/run_speed.ino)。

#### 工作流程

- `setup()` 以 115200 bps 启动串口，打印 ESP32 内核版本，然后对四个 `EncoderMotor` 对象分别调用 `Init()`；
- `loop()` 每轮对四路电机调用 `RunSpeed(100)`，每 100 ms 打印一次目标转速、实测转速、PWM 占空比和脉冲计数。

#### 预期串口输出（115200 bps）

```text
setting up
ESP_ARDUINO_VERSION: 3.3.10
setup completed
target speed rpm: 100, current speed rpm: [   0,    0,    0,    0], pwm duties:[  512,  512,  512,  512], pulse counts:[0, 0, 0, 0]
target speed rpm: 100, current speed rpm: [  37,   41,   35,   39], pwm duties:[  620,  604,  635,  611], pulse counts:[12, 14, 11, 13]
...
```

> 上述数值仅为示意，实际转速、占空比和计数取决于电机、电源与负载。

## 配置与 API

### 构造函数

```cpp
nulllab::EncoderMotor motor(positive_pin, negative_pin, a_pin, b_pin, ppr, reduction_ration, phase_relation);
```

| 参数               | 说明                                                        |
| ------------------ | ----------------------------------------------------------- |
| `positive_pin`     | 连接电机驱动器正极输入端的 GPIO                               |
| `negative_pin`     | 连接电机驱动器负极输入端的 GPIO                               |
| `a_pin`            | 连接编码器 A 相的 GPIO                                       |
| `b_pin`            | 连接编码器 B 相的 GPIO                                        |
| `ppr`              | 编码器每转脉冲数（减速前）                                    |
| `reduction_ration` | 减速比；输出端每转对应的计数值为 `ppr * reduction_ration`      |
| `phase_relation`   | 正转时 A 相超前 B 相传 `kAPhaseLeads`，否则传 `kBPhaseLeads` |

### 调速与计数方式

转速由后台线程每 50 ms 根据编码器计数计算一次，以 `ppr * reduction_ration` 作为每转脉冲数。`RunSpeed()` 会启动另一个线程，把 PID 输出作用于 PWM 占空比；目标值在 ±10 RPM 内视为死区，PWM 输出为 0。默认速度 PID 为 P=3.0、I=1.0、D=1.0，可用 `SetSpeedPid()` 调整。编码器采用单倍频（1x）解码：只在 A 相下降沿计一次数。

### API

| 方法                                          | 说明                                 |
| --------------------------------------------- | ------------------------------------ |
| `EncoderMotor(...)`                         | 构造函数，参数见上表                         |
| `Init()`                                    | 初始化驱动器、编码器和后台线程，调用一次               |
| `SetSpeedPid(p, i, d)`                      | 设置速度 PID 系数                        |
| `GetSpeedPid(&p, &i, &d)`                   | 读取当前速度 PID 系数                      |
| `RunPwmDuty(pwm_duty)`                      | 直接设置 PWM 占空比（-1023 ~ 1023），会停止闭环驱动 |
| `RunSpeed(speed_rpm)`                       | 设置目标转速（RPM）并启动闭环驱动                 |
| `Stop()`                                    | 停止电机并清零 PID 积分项                    |
| `EncoderPulseCount() const`                 | 返回当前编码器脉冲计数（`int64_t`）             |
| `ResetPulseCount()`                         | 将脉冲计数清零                            |
| `SpeedRpm() const`                          | 返回当前转速（RPM）                        |
| `TargetRpm() const`                         | 返回目标转速（RPM）                        |
| `PwmDuty() const`                           | 返回当前 PWM 占空比（-1023 ~ 1023）         |

完整 API 参考见头文件：[src/nulllab\_encoder\_motor.h](src/nulllab_encoder_motor.h)。

## 故障排查

**Q：电机转向反了，或者计数方向反了？**

交换相位关系：把 `kAPhaseLeads` 改成 `kBPhaseLeads`，或反之。可运行 `examples/detect_phase_relation/detect_phase_relation.ino`，由库输出应使用的参数值。

**Q：实测转速抖动或达不到目标值？**

用 `SetSpeedPid()` 调整 PID（默认 3.0 / 1.0 / 1.0）。同时检查 `ppr` 和 `reduction_ration` 是否与实际电机一致，两者都会影响转速计算。

**Q：目标转速很小时电机不转？**

±10 RPM 以内属于死区，PWM 输出为 0。请增大目标转速，或改用 `RunPwmDuty()` 实现极低速运行。

**Q：编译报 `nulllab_ab_encoder.h` 或 `nulllab_motor_driver.h` 相关错误？**

请安装依赖库 `nulllab_ab_encoder` 和 `nulllab_motor_driver`。

**Q：编译报 PCNT / `driver/pulse_cnt.h` 相关错误？**

本库需要 ESP32 Arduino 内核，请选择 ESP32-S3 系列开发板；AVR 等架构无法编译。

**Q：串口监视器没有输出？**

示例使用 115200 bps 波特率，请确保串口监视器设置一致。

## 许可证

本项目基于 [MIT License](LICENSE) 发布。
