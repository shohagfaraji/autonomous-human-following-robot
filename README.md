# HFR24

## Human Follower Robot, 24th Revision

**An Autonomous Human-Following Robot**  
**CSE 316 — Peripheral & Interfacing Lab · Spring 2024**

![HFR24 assembled robot](assets/images/hfr24-assembled-robot.png)

*HFR24 assembled for the CSE 316 Peripheral & Interfacing Lab.*

HFR24 is an Arduino Uno-based mobile robot that follows a person
using an HC-SR04 ultrasonic distance sensor and two IR sensors. An L298N motor
driver module controls the left and right motor groups for forward, backward,
and rotational movement.
It is powered by a 7.4 V Li-Ion battery and built on a lightweight modular
chassis.

## Features

- Real-time distance sensing with an HC-SR04 ultrasonic sensor
- Direction sensing using left and right IR sensors
- Differential motor control through an L298N dual H-bridge module
- Configurable following range and motion decisions
- Forward, backward, proportional left/right steering, and fail-safe stop actions
- Modular Arduino Uno-based design
- Optional sensor servo support, enabled by default at a fixed 90° centre angle
- Median-of-three ultrasonic filtering, echo timeout, and serial diagnostics

## System architecture

```mermaid
flowchart LR
    P[Person / target] --> U[HC-SR04<br/>distance sensor]
    P --> IL[Left IR sensor]
    P --> IR[Right IR sensor]
    U --> A[Arduino Uno<br/>decision logic]
    IL --> A
    IR --> A
    A -. optional D10 .-> S[Servo motor]
    A --> D[L298N motor driver]
    B[7.4 V Li-Ion battery] --> D
    B --> R[Appropriate regulated<br/>logic supply]
    R --> A
    D --> ML[Left motor group]
    D --> MR[Right motor group]
```

The dashed servo path is optional and can be disabled in firmware. See
[hardware documentation](docs/hardware.md) for electrical safety notes.

## Hardware requirements

| Item | Quantity | Status / purpose |
|---|---:|---|
| Arduino Uno | 1 | Main controller |
| HC-SR04 ultrasonic sensor | 1 | Distance sensing |
| IR sensor modules | 2 | Left/right direction sensing |
| L298N motor-driver module | 1 | Visible dual H-bridge interface |
| Gear motors and wheels | 4 each | Visible four-wheel differential drive |
| 7.4 V Li-Ion battery | 1 | Robot power source |
| Servo motor | 1 | Sensor mount; controlled from D10 |
| Lightweight chassis | 1 | Acrylic or equivalent |
| Jumper wires and supporting components | As needed | Electrical connections |

## Software requirements

- [Arduino IDE](https://www.arduino.cc/en/software) 2.x or Arduino CLI
- Arduino AVR Boards platform (for Arduino Uno)
- USB data cable and the appropriate serial driver for the board
- Arduino `Servo` library (included with the Arduino AVR platform)

## Pin configuration

This is the canonical wiring defined by `src/hfr24.ino`.

| Signal | Arduino pin | Direction | Verification |
|---|---|---|---|
| HC-SR04 TRIG | D8 | Output | 10 µs trigger pulse |
| HC-SR04 ECHO | D9 | Input | Timed with a 12 ms timeout |
| Left IR output | A0 | Input | Digital input; active-low by default |
| Right IR output | A1 | Input | Digital input; active-low by default |
| L298N IN1 / IN2 | D2 / D3 | Output | Left motor-group direction |
| L298N IN3 / IN4 | D4 / D7 | Output | Right motor-group direction |
| L298N ENA / ENB | D5 / D6 | PWM output | Left / right speed |
| Servo signal | D10 | Output | Optional; centred at 90° |

See [docs/hardware.md](docs/hardware.md) before completing the wiring.

## Circuit and wiring

The [project top-view photograph](assets/images/hfr24-top-view.jpg) documents the
assembled layout. The connection table above and the L298N terminal guide in
[docs/hardware.md](docs/hardware.md) provide the wiring reference.

![Top view of the HFR24 wiring and components](assets/images/hfr24-top-view.jpg)

At minimum, verify a common ground between the Arduino, sensor supply, motor
driver logic, and motor supply. Do not connect a 7.4 V battery directly to a 5 V
pin or to a sensor rated for 5 V. Confirm the battery, regulator, L298N supply
pins, enable pins, and motor wiring against their datasheets before powering on.

## Working principle

The intended control cycle is:

1. Read distance from the ultrasonic sensor.
2. Read the left and right IR sensors.
3. Reject invalid or out-of-range distance data.
4. Select a stop, straight, or turning command from the sensor state.
5. Apply the command through the L298N and repeat.

```mermaid
flowchart TD
    A([Start]) --> B[Initialize pins; stop motors;<br/>centre optional servo]
    B --> C[Measure ultrasonic distance]
    C --> D[Read left and right IR sensors]
    D --> E{Distance valid and<br/>inside configured range?}
    E -- Invalid or over 80 cm --> F[Stop motors]
    E -- Under 15 cm --> J[Move backward]
    E -- 15 to 80 cm --> G{Compare active-low<br/>IR detections}
    G --> H[Select forward / left / right]
    H --> I[Drive L298N inputs]
    F --> C
    J --> C
    I --> C
```

More detail is in [docs/working-principle.md](docs/working-principle.md).

## Movement decision table

| Distance state | Left IR | Right IR | Command |
|---|---|---|---|
| Invalid or over 80 cm | Any | Any | Stop |
| Under 15 cm | Any | Any | Backward |
| 15–80 cm | Detected | Clear | Turn left |
| 15–80 cm | Clear | Detected | Turn right |
| 15–80 cm | Same state | Same state | Forward |

“Detected” means `LOW` by default. Set `IR_DETECTED_LEVEL` to `HIGH` if the
installed modules use the opposite polarity.

## Installation and upload

1. Clone the repository and open `src/hfr24.ino` in Arduino IDE.
2. Install/select **Arduino AVR Boards**, then select **Arduino Uno**.
3. Select the board's serial port.
4. Disconnect or raise the robot so the wheels cannot move unexpectedly.
5. Click **Verify** and then **Upload**.
6. Open Serial Monitor at **9600 baud**.

The firmware is operational. Its initial `stopMotors()` call keeps both L298N
enable pins at zero until the first complete sensor decision.

With Arduino CLI, validation and upload will resemble:

```sh
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:uno src/hfr24.ino
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno src/hfr24.ino
```

Replace `/dev/ttyACM0` with the port reported by `arduino-cli board list`.

## Configuration and calibration

Tune the named constants near the top of the sketch:

- minimum and maximum following distances (centimetres);
- ultrasonic timeout and invalid-reading policy;
- left/right IR active levels and sensitivity;
- motor direction pin mapping and optional PWM speeds;
- turn duration or steering behavior;
- optional servo pin, centre angle, and sweep limits.

Follow the staged procedure in [docs/calibration.md](docs/calibration.md). Test
with wheels raised before floor testing.

## Usage

1. Inspect wiring, polarity, battery condition, and common ground.
2. Place the robot on blocks and power the logic circuit first.
3. Confirm believable sensor readings in Serial Monitor.
4. Confirm each motor direction independently at low speed.
5. Place the robot on a clear, level floor away from stairs and obstacles.
6. Stand within the calibrated detection range and enable motor power.
7. Be ready to disconnect power if movement differs from the decision table.

## Repository structure

```text
.
├── assets/
│   └── images/
│       ├── hfr24-assembled-robot.png  # Project hero image
│       └── hfr24-top-view.jpg         # Wiring/component reference
├── docs/
│   ├── calibration.md
│   ├── hardware.md
│   ├── troubleshooting.md
│   └── working-principle.md
├── src/
│   └── hfr24.ino      # Complete Arduino Uno firmware
├── .gitignore
├── LICENSE
└── README.md
```

## Troubleshooting

Common checks include power-ground continuity, sensor active levels, ultrasonic
echo timeouts, swapped motor polarity, L298N enable state, and battery voltage
sag. Use the systematic guide in
[docs/troubleshooting.md](docs/troubleshooting.md).

## Limitations

- Ultrasonic sensing can be affected by target angle, clothing, and soft surfaces.
- Two IR sensors provide limited directional information and may react to ambient
  light or surface reflectivity.
- The design does not inherently identify one particular person.
- No obstacle avoidance, collision protection, or stair/drop detection is stated.
- The servo is held at its centre angle; active scanning is not implemented.
- Motor control is open-loop and has no wheel-speed feedback.

## Possible future improvements

- Add a versioned circuit diagram and physical validation report.
- Replace blocking ultrasonic measurements with an asynchronous state machine.
- Add PWM speed ramping, wheel encoders, and closed-loop motor control.
- Add obstacle and drop-off sensing with an emergency-stop input.
- Add target identification or vision-based tracking.
- Add battery monitoring and protected low-voltage shutdown.
- Add a reproducible schematic, bill of materials, photos, and test logs.
- Add automated Arduino compilation and Markdown link checks in CI.

## Course information

| Field | Value |
|---|---|
| Course | CSE 316 — Peripheral & Interfacing Lab |
| Semester | Spring 2024 |
| Project | HFR24 — Human Follower Robot, 24th Revision |
| Subtitle | An Autonomous Human-Following Robot |
| Institution | University of Asia Pacific (UAP) |
| Instructor | Sadia Jahangir Safa, Lecturer, UAP |
| Project team | Shohag Faraji, Ashik Billah Walid, Pranto |

## Result

The completed HFR24 robot operated with its full intended functionality. It
detected and followed a person, corrected its direction using the two IR sensors,
maintained its configured following range, reversed when too close, and stopped
when the target moved outside the detection range.

## License and author

HFR24 was developed by the project team, **Shohag Faraji**,
**Ashik Billah Walid** and **Pranto**, under the instruction of **Sadia Jahangir Safa, Lecturer,
University of Asia Pacific**. The source code and project documentation are
freely available under the [MIT License](LICENSE).
Anyone may use, copy, modify, distribute, sublicense, or sell copies of this
project for personal, academic, or commercial purposes, provided the original
copyright and license notice are retained.
