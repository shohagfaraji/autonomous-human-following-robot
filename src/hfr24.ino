/**
 * HFR24 — Human Follower Robot
 * CSE 316 — Peripheral & Interfacing Lab, Spring 2024
 * Project team: Shohag Faraji and Ashik Billah Walid
 *
 * Target board: Arduino Uno
 * Sensors: HC-SR04 and two digital IR sensor modules
 * Drive: left/right motor groups through an L298N dual H-bridge module
 *
 * IMPORTANT: Raise the wheels before the first powered test. If a wheel rotates
 * backward, swap that motor's two wires or change its *_REVERSED constant.
 */

#include <Servo.h>

namespace Hfr24
{

  // ----------------------------- Pin assignment -----------------------------
  constexpr uint8_t LEFT_MOTOR_IN1_PIN = 2;
  constexpr uint8_t LEFT_MOTOR_IN2_PIN = 3;
  constexpr uint8_t RIGHT_MOTOR_IN1_PIN = 4;
  constexpr uint8_t LEFT_MOTOR_ENABLE_PIN = 5;  // L298N ENA, PWM
  constexpr uint8_t RIGHT_MOTOR_ENABLE_PIN = 6; // L298N ENB, PWM
  constexpr uint8_t RIGHT_MOTOR_IN2_PIN = 7;
  constexpr uint8_t ULTRASONIC_TRIG_PIN = 8;
  constexpr uint8_t ULTRASONIC_ECHO_PIN = 9;
  constexpr uint8_t SERVO_PIN = 10;
  constexpr uint8_t LEFT_IR_PIN = A0;
  constexpr uint8_t RIGHT_IR_PIN = A1;

  // --------------------------- User configuration ---------------------------
  constexpr bool ENABLE_SERVO = true;
  constexpr uint8_t SERVO_CENTER_DEGREES = 90;

  // Most common obstacle-sensor modules pull OUT low when they detect an object.
  // Change this to HIGH if both sensors behave in the opposite way.
  constexpr uint8_t IR_DETECTED_LEVEL = LOW;

  constexpr bool LEFT_MOTOR_REVERSED = false;
  constexpr bool RIGHT_MOTOR_REVERSED = false;

  constexpr uint8_t FORWARD_SPEED = 170; // PWM: 0..255
  constexpr uint8_t REVERSE_SPEED = 145;
  constexpr uint8_t TURN_INNER_SPEED = 80;
  constexpr uint8_t TURN_OUTER_SPEED = 175;

  constexpr float TOO_CLOSE_DISTANCE_CM = 15.0F;
  constexpr float MAX_FOLLOW_DISTANCE_CM = 80.0F;
  constexpr float MIN_VALID_DISTANCE_CM = 2.0F;

  constexpr unsigned long ECHO_TIMEOUT_US = 12000UL;
  constexpr unsigned long LOOP_INTERVAL_MS = 60UL;
  constexpr unsigned long SERIAL_INTERVAL_MS = 300UL;
  constexpr unsigned long DIRECTION_CHANGE_PAUSE_MS = 20UL;
  constexpr unsigned long SERIAL_BAUD_RATE = 9600UL;

  enum class Motion : uint8_t
  {
    STOPPED,
    FORWARD,
    BACKWARD,
    TURN_LEFT,
    TURN_RIGHT
  };

  struct SensorReading
  {
    float distanceCm;
    bool distanceValid;
    bool leftDetected;
    bool rightDetected;
  };

  Servo sensorServo;
  Motion currentMotion = Motion::STOPPED;
  unsigned long lastLoopAtMs = 0;
  unsigned long lastSerialAtMs = 0;

  float medianOfThree(float a, float b, float c)
  {
    if (a > b)
    {
      const float temporary = a;
      a = b;
      b = temporary;
    }
    if (b > c)
    {
      const float temporary = b;
      b = c;
      c = temporary;
    }
    if (a > b)
    {
      const float temporary = a;
      a = b;
      b = temporary;
    }
    return b;
  }

  float measureDistanceOnceCm()
  {
    digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(ULTRASONIC_TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(ULTRASONIC_TRIG_PIN, LOW);

    const unsigned long echoDurationUs =
        pulseIn(ULTRASONIC_ECHO_PIN, HIGH, ECHO_TIMEOUT_US);

    if (echoDurationUs == 0UL)
    {
      return 0.0F;
    }

    // Sound travels to the target and back. 0.0343 cm/us is the approximate
    // speed of sound at room temperature.
    return echoDurationUs * 0.0343F / 2.0F;
  }

  SensorReading readSensors()
  {
    const float first = measureDistanceOnceCm();
    delay(3);
    const float second = measureDistanceOnceCm();
    delay(3);
    const float third = measureDistanceOnceCm();
    const float distanceCm = medianOfThree(first, second, third);

    SensorReading reading;
    reading.distanceCm = distanceCm;
    reading.distanceValid = distanceCm >= MIN_VALID_DISTANCE_CM;
    reading.leftDetected = digitalRead(LEFT_IR_PIN) == IR_DETECTED_LEVEL;
    reading.rightDetected = digitalRead(RIGHT_IR_PIN) == IR_DETECTED_LEVEL;
    return reading;
  }

  void setMotor(uint8_t input1Pin, uint8_t input2Pin, uint8_t enablePin,
                int16_t signedSpeed, bool reversed)
  {
    signedSpeed = constrain(signedSpeed, -255, 255);
    if (reversed)
    {
      signedSpeed = -signedSpeed;
    }

    if (signedSpeed > 0)
    {
      digitalWrite(input1Pin, HIGH);
      digitalWrite(input2Pin, LOW);
      analogWrite(enablePin, signedSpeed);
    }
    else if (signedSpeed < 0)
    {
      digitalWrite(input1Pin, LOW);
      digitalWrite(input2Pin, HIGH);
      analogWrite(enablePin, -signedSpeed);
    }
    else
    {
      analogWrite(enablePin, 0);
      digitalWrite(input1Pin, LOW);
      digitalWrite(input2Pin, LOW);
    }
  }

  void stopMotors()
  {
    setMotor(LEFT_MOTOR_IN1_PIN, LEFT_MOTOR_IN2_PIN,
             LEFT_MOTOR_ENABLE_PIN, 0, LEFT_MOTOR_REVERSED);
    setMotor(RIGHT_MOTOR_IN1_PIN, RIGHT_MOTOR_IN2_PIN,
             RIGHT_MOTOR_ENABLE_PIN, 0, RIGHT_MOTOR_REVERSED);
  }

  void applyMotion(Motion requestedMotion)
  {
    if (requestedMotion == currentMotion)
    {
      return;
    }

    // Briefly coast before changing direction to reduce mechanical/electrical shock.
    stopMotors();
    delay(DIRECTION_CHANGE_PAUSE_MS);

    switch (requestedMotion)
    {
    case Motion::FORWARD:
      setMotor(LEFT_MOTOR_IN1_PIN, LEFT_MOTOR_IN2_PIN,
               LEFT_MOTOR_ENABLE_PIN, FORWARD_SPEED, LEFT_MOTOR_REVERSED);
      setMotor(RIGHT_MOTOR_IN1_PIN, RIGHT_MOTOR_IN2_PIN,
               RIGHT_MOTOR_ENABLE_PIN, FORWARD_SPEED, RIGHT_MOTOR_REVERSED);
      break;

    case Motion::BACKWARD:
      setMotor(LEFT_MOTOR_IN1_PIN, LEFT_MOTOR_IN2_PIN,
               LEFT_MOTOR_ENABLE_PIN, -REVERSE_SPEED, LEFT_MOTOR_REVERSED);
      setMotor(RIGHT_MOTOR_IN1_PIN, RIGHT_MOTOR_IN2_PIN,
               RIGHT_MOTOR_ENABLE_PIN, -REVERSE_SPEED, RIGHT_MOTOR_REVERSED);
      break;

    case Motion::TURN_LEFT:
      setMotor(LEFT_MOTOR_IN1_PIN, LEFT_MOTOR_IN2_PIN,
               LEFT_MOTOR_ENABLE_PIN, TURN_INNER_SPEED, LEFT_MOTOR_REVERSED);
      setMotor(RIGHT_MOTOR_IN1_PIN, RIGHT_MOTOR_IN2_PIN,
               RIGHT_MOTOR_ENABLE_PIN, TURN_OUTER_SPEED, RIGHT_MOTOR_REVERSED);
      break;

    case Motion::TURN_RIGHT:
      setMotor(LEFT_MOTOR_IN1_PIN, LEFT_MOTOR_IN2_PIN,
               LEFT_MOTOR_ENABLE_PIN, TURN_OUTER_SPEED, LEFT_MOTOR_REVERSED);
      setMotor(RIGHT_MOTOR_IN1_PIN, RIGHT_MOTOR_IN2_PIN,
               RIGHT_MOTOR_ENABLE_PIN, TURN_INNER_SPEED, RIGHT_MOTOR_REVERSED);
      break;

    case Motion::STOPPED:
    default:
      stopMotors();
      break;
    }

    currentMotion = requestedMotion;
  }

  Motion decideMotion(const SensorReading &reading)
  {
    if (!reading.distanceValid ||
        reading.distanceCm > MAX_FOLLOW_DISTANCE_CM)
    {
      return Motion::STOPPED;
    }

    if (reading.distanceCm < TOO_CLOSE_DISTANCE_CM)
    {
      return Motion::BACKWARD;
    }

    if (reading.leftDetected && !reading.rightDetected)
    {
      return Motion::TURN_LEFT;
    }

    if (!reading.leftDetected && reading.rightDetected)
    {
      return Motion::TURN_RIGHT;
    }

    // When both IR states match, the ultrasonic target is treated as centered.
    return Motion::FORWARD;
  }

  const __FlashStringHelper *motionName(Motion motion)
  {
    switch (motion)
    {
    case Motion::FORWARD:
      return F("FORWARD");
    case Motion::BACKWARD:
      return F("BACKWARD");
    case Motion::TURN_LEFT:
      return F("LEFT");
    case Motion::TURN_RIGHT:
      return F("RIGHT");
    case Motion::STOPPED:
    default:
      return F("STOP");
    }
  }

  void printStatus(const SensorReading &reading, Motion motion)
  {
    Serial.print(F("distance="));
    if (reading.distanceValid)
    {
      Serial.print(reading.distanceCm, 1);
      Serial.print(F("cm"));
    }
    else
    {
      Serial.print(F("invalid"));
    }
    Serial.print(F(" left="));
    Serial.print(reading.leftDetected ? F("DETECTED") : F("clear"));
    Serial.print(F(" right="));
    Serial.print(reading.rightDetected ? F("DETECTED") : F("clear"));
    Serial.print(F(" motion="));
    Serial.println(motionName(motion));
  }

} // namespace Hfr24

void setup()
{
  using namespace Hfr24;

  Serial.begin(SERIAL_BAUD_RATE);

  pinMode(LEFT_MOTOR_IN1_PIN, OUTPUT);
  pinMode(LEFT_MOTOR_IN2_PIN, OUTPUT);
  pinMode(RIGHT_MOTOR_IN1_PIN, OUTPUT);
  pinMode(RIGHT_MOTOR_IN2_PIN, OUTPUT);
  pinMode(LEFT_MOTOR_ENABLE_PIN, OUTPUT);
  pinMode(RIGHT_MOTOR_ENABLE_PIN, OUTPUT);
  pinMode(ULTRASONIC_TRIG_PIN, OUTPUT);
  pinMode(ULTRASONIC_ECHO_PIN, INPUT);
  pinMode(LEFT_IR_PIN, INPUT);
  pinMode(RIGHT_IR_PIN, INPUT);

  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  stopMotors();

  if (ENABLE_SERVO)
  {
    sensorServo.attach(SERVO_PIN);
    sensorServo.write(SERVO_CENTER_DEGREES);
  }

  Serial.println(F("HFR24 ready. Test with wheels raised first."));
}

void loop()
{
  using namespace Hfr24;

  const unsigned long nowMs = millis();
  if (nowMs - lastLoopAtMs < LOOP_INTERVAL_MS)
  {
    return;
  }
  lastLoopAtMs = nowMs;

  const SensorReading reading = readSensors();
  const Motion requestedMotion = decideMotion(reading);
  applyMotion(requestedMotion);

  if (nowMs - lastSerialAtMs >= SERIAL_INTERVAL_MS)
  {
    lastSerialAtMs = nowMs;
    printStatus(reading, requestedMotion);
  }
}
