# Working principle

## Sensing and control loop

HFR24 is described as a reactive differential-drive robot. The HC-SR04 provides
a range estimate, while two IR modules provide coarse left/right direction cues.
The Arduino combines those observations into an L298N motor command.

An ultrasonic reading normally involves a short trigger pulse and timing the echo
pulse. Distance is inferred from sound travel time. The firmware takes three
readings, selects their median, and treats a timeout or value under 2 cm as
invalid. Each echo waits at most 12 ms.

IR detection is active-low by default and can be changed with
`IR_DETECTED_LEVEL`. Matching IR states mean the ultrasonic target is centred.

## Intended program flow

```mermaid
stateDiagram-v2
    [*] --> Initialize
    Initialize --> SampleSensors
    SampleSensors --> ValidateRange
    ValidateRange --> Stopped: invalid or over 80 cm
    ValidateRange --> DriveBackward: under 15 cm
    ValidateRange --> DecideDirection: 15 to 80 cm
    DecideDirection --> DriveForward: IR states match
    DecideDirection --> TurnLeft: left only detected
    DecideDirection --> TurnRight: right only detected
    DriveForward --> SampleSensors
    TurnLeft --> SampleSensors
    TurnRight --> SampleSensors
    DriveBackward --> SampleSensors
    Stopped --> SampleSensors
```

## Motor-control verification

For each motor group, document which L298N input pair produces forward rotation,
reverse rotation, braking, and coasting. Then verify the combined commands with
the chassis lifted. The labels “left” and “right” should be defined while looking
in the robot's forward direction.

## Decision table worksheet

| Range band | Left IR level | Right IR level | Left motor | Right motor | Observed action |
|---|---|---|---|---|---|
| Invalid or >80 cm | Any | Any | Stop | Stop | Stop |
| <15 cm | Any | Any | Reverse | Reverse | Backward |
| 15–80 cm | Detected | Clear | Slow forward | Fast forward | Turn left |
| 15–80 cm | Clear | Detected | Fast forward | Slow forward | Turn right |
| 15–80 cm | Matching | Matching | Forward | Forward | Forward |

If a motor runs backward, swap its leads or change its `*_MOTOR_REVERSED`
constant. Do not silently change the decision table.
