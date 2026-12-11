# Encoder Motor Arduino Lib

|                      |          |
| -------------------- | -------  |
| [English](README.md) | 简体中文 |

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

`examples/run_speed/run_speed.ino` 驱动四路电机以 100 RPM 运转，并定时打印反馈值，建议从这里入手。可在 Arduino IDE 中通过 **文件 → 示例 → encoder_motor_arduino_lib → run_speed** 打开，或直接查看源码：[examples/run\_speed/run\_speed.ino](examples/run_speed/run_speed.ino)。

其它示例：`detect_phase_relation`（检测编码器相位关系）、`forward_stop_backward`（正转 / 停止 / 反转）、`run_pwm`（直接设置 PWM 占空比）、`run_rpm_with_analog_input`（用模拟输入设定目标转速）。

### 工作流程

- `setup()` 以 115200 bps 启动串口，打印 ESP32 内核版本，然后对四个 `EncoderMotor` 对象分别调用 `Init()`；
- `loop()` 每轮对四路电机调用 `RunSpeed(100)`，每 100 ms 打印一次目标转速、实测转速、PWM 占空比和脉冲计数。

### 预期串口输出（115200 bps）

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
