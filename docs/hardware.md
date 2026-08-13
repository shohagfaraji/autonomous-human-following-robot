# Hardware and wiring

This document defines the canonical wiring used by the HFR24 firmware. Confirm
module voltage ratings and test with the chassis raised before floor operation.

## Functional blocks

| Block | Hardware | Function | Configuration |
|---|---|---|---|
| Controller | Arduino Uno | Reads sensors and commands motion | 5 V logic |
| Range sensing | HC-SR04 | Measures target distance | D8 trigger, D9 echo |
| Direction sensing | Two IR modules | Indicates left/right target direction | A0/A1, active-low default |
| Motor drive | L298N module | Switches left/right motor groups | D2–D7 control |
| Drive train | Four motors and wheels | Differential movement | Two motors per side |
| Power | 7.4 V Li-Ion battery | Supplies the robot | Two-cell battery pack |
| Sensor positioning | Servo motor | Aims the sensor assembly | D10, 90° centre |
| Structure | Lightweight chassis | Mechanical mounting | Four-wheel platform |

## Arduino connections

| Arduino signal | Pin | Connected device pin | Notes |
|---|---|---|---|
| Ultrasonic trigger | D8 | HC-SR04 TRIG | Digital output |
| Ultrasonic echo | D9 | HC-SR04 ECHO | Digital input |
| Left IR | A0 | Left module OUT | Active-low default |
| Right IR | A1 | Right module OUT | Active-low default |
| Left motor input A/B | D2 / D3 | L298N IN1 / IN2 | Direction |
| Right motor input A/B | D4 / D7 | L298N IN3 / IN4 | Direction |
| Motor enables | D5 / D6 | L298N ENA / ENB | PWM speed |
| Servo signal | D10 | Servo signal | Optional, 90° centre |

On the L298N module, remove the ENA and ENB jumpers when connecting D5 and D6
for PWM control. Connect the left-side motors to OUT1/OUT2 and right-side motors
to OUT3/OUT4, matching each side's required polarity. Connect D2, D3, D4, and D7
to IN1, IN2, IN3, and IN4 respectively. Join Arduino GND to driver GND. Verify
the exact module's motor-supply and regulator-jumper requirements before power-up.

## Power and safety checklist

- Confirm all component voltage ratings from their exact part/module datasheets.
- Use an appropriate protected battery pack and charger; do not charge Li-Ion
  cells through the Arduino.
- Do not feed the 7.4 V battery into the Arduino 5 V pin or directly into 5 V
  sensors.
- Verify whether a regulator is present and measure its output before connecting
  the controller or sensors.
- Join logic grounds as required by the verified design.
- Keep motor current out of the Arduino I/O pins; motors must be driven through
  the L298N module.
- Account for the combined stall current of each parallel motor group and the
  L298N voltage drop and thermal limits.
- Test with wheels raised and provide a quick way to disconnect motor power.
- Never operate near stairs, traffic, water, pets, or fragile objects.

## Physical layout

The [top-view photograph](../assets/images/hfr24-top-view.jpg) records the complete
assembled project and its component layout.
