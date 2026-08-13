# Calibration guide

Perform calibration in stages. Keep the wheels off the floor until sensor states
and motor directions are independently verified.

## 1. Record the configuration

Begin with the documented pin map. Verify IR active levels, distance thresholds,
motor polarity, PWM values, and servo settings. Adjust the named constants near
the top of the sketch and keep the README synchronized.

## 2. Verify distance sensing

1. Temporarily disable motor commands.
2. Print raw echo duration and computed distance to Serial Monitor.
3. Place a flat target at several measured distances within the intended range.
4. Record repeated readings, invalid readings, and the target material.
5. Choose a finite echo timeout so a missing echo cannot block control forever.
6. Select thresholds only from observed data, leaving margin for noise.

| Reference distance | Samples | Typical reading | Spread | Notes |
|---:|---:|---:|---:|---|
| — | — | — | — | Record additional measurements here |

## 3. Verify IR sensing

1. Print both raw digital states with motors disabled.
2. Observe each module with and without a target under representative lighting.
3. Record whether detection is active-high or active-low.
4. Adjust onboard sensitivity, if available, in small increments.
5. Re-test against clothing colors and nearby reflective surfaces.

| Condition | Left raw state | Right raw state | Expected interpretation |
|---|---:|---:|---|
| No target | — | — | Record if recalibrating |
| Target left | — | — | Record if recalibrating |
| Target centered | — | — | Record if recalibrating |
| Target right | — | — | Record if recalibrating |

## 4. Verify motor directions

Command one motor at a time using a short, low-speed test. Label the physical
wires and record the input states. Correct pin definitions or wiring explicitly;
do not compensate with undocumented swaps.

## 5. Tune following behavior

Start at low speed in a large, clear area. Tune distance bounds first, steering
second, and speed last. Add hysteresis between start/stop thresholds if readings
near a boundary cause rapid oscillation. Record every tested configuration.

## 6. Validate safely

Test stop behavior for missing echo, target loss, reset, disconnected sensors,
low battery, and lifted wheels. A person should remain within reach of the power
disconnect during every floor test.
