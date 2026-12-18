# Humanoid Robot — Design Study & Motor Control Simulation

I'm a B.Tech Robotics & AI student, and this repo is my design study for a
human-scale humanoid robot: a bill of materials, a draft motor-control
module in C, and a small Python simulation of a single joint's PID loop.

To be clear about what this is **not**: there is no built robot, no CAD,
no PCB schematics, and no ROS 2 code in this repo. An earlier version of
this README described all of that as if it existed — it doesn't, and I've
rewritten it to match what's actually here. The numbers below are design
targets and rough estimates, not measured results.

## What's actually in this repo

| File | What it is |
|------|------------|
| `motor_control_test.py` | Self-contained Python simulation of one joint (PID + simple inertia/friction plant) with 13 unit tests, plus a parabolic swing-foot trajectory. Standard library only. |
| `motor_control.c` / `motor_control.h` | Draft PID motor-control module aimed at an STM32H745. Not tested on hardware; only motors 0–2 have PWM output, only motor 0 has an encoder read, temperature sensing is a placeholder. Compiles on a PC in a simulated "host test" mode (see below). |
| `BOM.md` | Draft bill of materials with rough price estimates. Nothing has been purchased; several prices and part choices are unverified (notes in the file). |
| `requirements.txt` | Empty of dependencies — the Python code uses only the standard library. |
| `github_readme.md`, `gitignore` | Leftovers from the first upload: a duplicate of the old README and a `.gitignore` that was saved without the leading dot. Kept for now, to be deleted in a cleanup commit. The real `.gitignore` now exists alongside them. |

## Design targets (not built, not measured)

The concept I'm working towards:

- **Height:** ~170 cm, human-like proportions
- **Mass:** 68–75 kg including battery — this is a target, and honestly
  probably optimistic once real actuators are sized properly
- **Degrees of freedom:** 41 as a design target, broken down as
  legs 12 (6 per leg), arms 14 (7 per arm including wrist), torso 3,
  neck 2, hands 10 (one actuated DOF per finger, simplified).
  For reference, the C code currently handles 6 motors and the BOM lists
  ~42 actuators that aren't yet mapped 1:1 to these joints — closing
  that gap is open work.
- **Compute (planned):** STM32H745 for real-time joint control,
  Jetson Orin Nano for vision. Neither is integrated with anything yet.

I dropped the walking-speed and payload figures from the old README —
they were made up, and I have no basis for them until there's a leg
design with real torque numbers behind it.

## Power: a reality check on the battery

The BOM lists a 48 V, 180 Wh LiFePO4 pack. The old README claimed
4–6 hours of runtime from it, which doesn't hold up: runtime is just
180 Wh divided by average power draw.

| Average draw | Runtime from 180 Wh | What that roughly corresponds to |
|--------------|--------------------|----------------------------------|
| 45 W | 4 h | Electronics and light bench testing only |
| 180 W | 1 h | Standing / very light activity, optimistic |
| 360 W | 30 min | Walking a robot of this size, if efficient |
| 600 W | 18 min | Walking with less optimistic assumptions |

So 4–6 hours would need the whole 70 kg robot to average 30–45 W, which
is not credible for walking. A pack in the 1–2 kWh range would be needed
for multi-hour operation, with the mass penalty that brings. These are
back-of-envelope figures to size the problem, not test data.

## Running the simulation and tests

No dependencies to install — Python 3 standard library only.

```bash
python3 motor_control_test.py
```

This runs 13 tests: PID step response, settling time, overshoot,
steady-state error, current/velocity/temperature limits, and the
swing-foot trajectory. All 13 pass as of this writing. Remember the
plant is a toy model (no gravity, backlash, or joint coupling), so
passing tests mean the control logic is self-consistent, not that a real
joint will behave this way.

## Compiling the C code (host smoke test)

The firmware targets an STM32H745 and can't be built from this repo
alone — it needs the CMSIS/HAL headers, startup code, and a linker
script, which aren't included. What you can do is compile the control
logic on a PC against a simulated plant:

```bash
gcc -DHOST_TEST -Wall -Wextra -std=c11 motor_control.c -lm -o motor_control_host
./motor_control_host
```

Expected output: motor 0 reaches ~90° in simulation with no safety flags.

## Limitations

- No mechanical design exists yet — no CAD, no joint torque calculations,
  so actuator choices in the BOM are placeholders, not sized parts.
- The PID simulation models one isolated joint. A real humanoid joint
  sees gravity, varying inertia, and gearbox backlash, none of which
  are in the model.
- The C module is a sketch: motors 3–5 have no PWM output, all motors
  read motor 0's encoder, the encoder count isn't unwrapped across
  revolutions, temperature is hardcoded to 25 °C (so the thermal cutoff
  can't trigger), and the timer/ADC register setup is unverified.
- BOM prices are rough web estimates, some certainly too low (harmonic
  drives and Maxon motors especially). The line items sum to about
  $11,400 before shipping, tax, or custom parts — treat it as a floor,
  not a budget.

## Next steps

1. Pick one joint (probably a knee or elbow), do the torque maths
   properly, and size a real motor + gearbox for it.
2. Bench-test that single joint with the PID code on actual hardware
   and tune against a real encoder.
3. Only then scale up: leg prototype, balance control, and eventually
   the ROS 2 layer the old README pretended already existed.
4. Clean up the duplicate `github_readme.md` and misnamed `gitignore`.

## References I was reading

- Unitree H1 / Boston Dynamics Atlas published specs (for scale sanity checks)
- ROS 2 documentation
- STM32H745 reference manual
