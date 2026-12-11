/**
 * @~Chinese
 * @file detect_phase_relation.ino
 * @brief 示例：将编码电机按照示例程序中的说明接入到指定位置E0，程序运行成功后，会根据电机正转时编码器AB相的实际相位关系，
 * 在串口打印输出是使用 @ref kAPhaseLeads 还是 @ref
 * kBPhaseLeads，以此帮助用户确定在创建EncoderMotor对象时phase_relation参数应设置的值。
 * @example detect_phase_relation.ino
 * 将编码电机按照示例程序中的说明接入到指定位置E0，程序运行成功后，会根据电机正转时编码器AB相的实际相位关系，
 * 在串口打印输出是使用 @ref kAPhaseLeads 还是 @ref
 * kBPhaseLeads，以此帮助用户确定在创建EncoderMotor对象时phase_relation参数应设置的值。
 */
/**
 * @~English
 * @file detect_phase_relation.ino
 * @brief
 * Example: Connect the encoded motor to the specified positions E0 as described in the example program.
 * After the program runs successfully, it will print out whether kAPhaseLeads or kBPhaseLeads should be used based on the
 * actual phase relationship between the A and B phases of the encoder during forward rotation of the motor, helping the user
 * determine the value that should be set for the phase_relation parameter when creating an EncoderMotor object.
 * @example detect_phase_relation.ino
 * Connect the encoded motor to the specified positions E0 as described in the example program.
 * After the program runs successfully, it will print out whether kAPhaseLeads or kBPhaseLeads should be used based on the
 * actual phase relationship between the A and B phases of the encoder during forward rotation of the motor, helping the user
 * determine the value that should be set for the phase_relation parameter when creating an EncoderMotor object.
 */

#include "nulllab_encoder_motor.h"

namespace {
constexpr uint32_t kPPR = 12;              // Pulses per revolution.
constexpr uint32_t kReductionRation = 90;  // Reduction ratio.

constexpr gpio_num_t kMotorPinPos = GPIO_NUM_42;
constexpr gpio_num_t kMotorPinNeg = GPIO_NUM_41;
constexpr gpio_num_t kEncoderPinA = GPIO_NUM_38;
constexpr gpio_num_t kEncoderPinB = GPIO_NUM_12;

nulllab::EncoderMotor g_encoder_motor_0(  // E0
    kMotorPinPos,                         // The pin number of the motor's positive pole.
    kMotorPinNeg,                         // The pin number of the motor's negative pole.
    kEncoderPinA,                         // The pin number of the encoder's A phase.
    kEncoderPinB,                         // The pin number of the encoder's B phase.
    kPPR,                                 // Pulses per revolution.
    kReductionRation,                     // Reduction ratio.
    nulllab::EncoderMotor::kAPhaseLeads   // Phase relationship (A phase leads or B phase leads, referring to the situation when
                                          // the motor is rotating forward)
);
}  // namespace

void setup() {
  Serial.begin(115200);
  printf("setting up\n");
  printf("ESP_ARDUINO_VERSION: %d.%d.%d\n", ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH);
  g_encoder_motor_0.Init();
  g_encoder_motor_0.RunPwmDuty(1023);
  printf("setup completed\n");
}

void loop() {
  const auto rpm = g_encoder_motor_0.SpeedRpm();
  if (rpm > 0) {
    printf(
        "[%lu] RPM: %ld . The phase of A leads B. Constructed with the nulllab::EncoderMotor::PhaseRelation::kAPhaseLeads "
        "enum.\n",
        millis(),
        rpm);
  } else if (rpm < 0) {
    printf(
        "[%lu] RPM: %ld . The phase of B leads A. Constructed with the nulllab::EncoderMotor::PhaseRelation::kBPhaseLeads "
        "enum.\n",
        millis(),
        rpm);
  } else {
    printf("The motor is not running currently.\n");
  }
  delay(200);
}