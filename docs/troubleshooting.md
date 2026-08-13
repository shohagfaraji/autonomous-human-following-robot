# Troubleshooting

Disconnect motor power before changing wiring. Re-test on blocks after every
change.

| Symptom | Likely checks | Safe next step |
|---|---|---|
| No Serial output | Port, board, cable, baud rate | Upload the sketch and use 9600 baud |
| Startup message only | Sensor loop is not progressing | Check power, reset, serial log, and uploaded sketch |
| No ultrasonic reading | Supply, ground, TRIG/ECHO mapping, timeout | Print raw echo duration with motors disabled |
| Erratic distance | Target angle/material, crosstalk, motor noise, supply | Test motors off; inspect power and filtering |
| IR state never changes | Pin map, active level, sensitivity, lighting | Log raw states and test each module alone |
| Motors do not move | Battery, common ground, enable pins, L298N supplies | Measure supplies and test one channel on blocks |
| One motor is reversed | Motor polarity or direction mapping | Record polarity, then correct wiring/configuration |
| Arduino resets on motion | Voltage sag, noise, grounding, regulator | Disconnect motors and inspect power architecture |
| Robot turns the wrong way | Left/right mapping or motor polarity | Verify one sensor and one motor at a time |
| Robot oscillates near target | Noisy threshold or no hysteresis | Measure data before tuning thresholds/filtering |
| L298N becomes hot | Stall/overcurrent, wiring fault, voltage drop | Power off immediately; check motor current ratings |
| Servo jitters or causes resets | Power capacity/noise, unsupported wiring | Disconnect servo until source and supply are verified |

## Diagnostic order

1. Visually inspect polarity, shorts, loose wires, and component orientation.
2. Verify regulated logic voltage and battery voltage with motor power isolated.
3. Verify Serial output and controller stability.
4. Verify each sensor independently using raw readings.
5. Verify each motor independently with the chassis raised.
6. Verify the decision table at low speed.
7. Only then perform floor tests.

If the observed circuit differs from the documentation, stop and update the pin
map, schematic, and configuration together before continuing.
