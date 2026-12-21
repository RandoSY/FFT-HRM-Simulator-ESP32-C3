# FFT 0.7.2 bench qualification using the ESP32-C3 HRM emulator

**Protocol revision:** 1.1 · 20 December 2026  
**Device under test:** FFT Android 0.7.2-preview (version code 11), package `com.fairfit.fft.preview.profile`  
**Signal source:** FFT ESP32-C3 HR Simulator v1.0.0

This procedure exercises Bluetooth interoperability, the shared participant setup and its persistence, the power-derived Step-Up cadence, preflight gating, prompt timing, stop behavior, accessible marching modes, recovery calculations and the optional Body Composition Correction (BCC) research calculator. It is a **software bench qualification**, not a human fitness test. No person wears the emulator or performs exercise. Keep simulated values and real measurements separate.

**Status:** Expected results are derived from the published firmware and FFT 0.7.2 source. The Android JVM suite (22 tests), signed APK checks, Swift profile/cadence/BCC/March/Demo checks and unsigned iOS Simulator compilation passed in [run 50715165285](https://github.com/RandoSY/measured-human-performance/actions/runs/50715165285); hardware behavior is still an acceptance test, not a reported outcome. Record actual results before marking any test as passed. The emulator hardware and real-phone integration were not independently qualified when this procedure was written.

## 1. Equipment and software

- Windows PC with VS Code and PlatformIO Core; a USB data cable.
- ESP32-C3 board running the firmware in this repository (`espressif32@6.10.0`, Arduino framework, NimBLE-Arduino 2.3.2).
- Android 8 or newer smartphone with compatible Bluetooth Low Energy, an accelerometer and, where present, step detector. Allow required nearby-device/location and activity-recognition permissions.
- [FFT 0.7.2 APK](https://github.com/RandoSY/measured-human-performance/releases/download/fft-v0.7.2-preview/FFT_0.7.2_preview.apk), an independently installed debug preview, not a Play Store release.
- [APK checksum](https://github.com/RandoSY/measured-human-performance/releases/download/fft-v0.7.2-preview/FFT_0.7.2_preview.apk.sha256) and [release verification](https://github.com/RandoSY/measured-human-performance/tree/main/fft/mobile/v0.7.2/evidence/).
- Optional nRF Connect for Mobile for independent GATT discovery, stopwatch and local screen captures.

Power the ESP32-C3 from USB. The Windows PC sends serial test commands; the ESP32-C3 sends a standard BLE Heart Rate Measurement notification approximately once per second to FFT. FFT's cadence prompts and phone motion detections are independent of those notifications. The simulator's cadence input is not transmitted to FFT.

## 2. Install and start the serial terminal

If the board is already programmed, do not rebuild or reflash it. Close Arduino Serial Monitor or any process that has the COM port open. In a PowerShell or PlatformIO terminal, identify the device:

```powershell
pio device list
```

Replace COM7 below with the actual ESP32-C3 port. To start the interactive session:

```powershell
pio device monitor --port COM7 --baud 115200 --echo --eol LF
```

If using an ordinary Windows PowerShell where `pio` is not on PATH, try the standard PlatformIO IDE installation path:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device list
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device monitor --port COM7 --baud 115200 --echo --eol LF
```

**Recommended evidence collection:** close the first monitor and run the following from the emulator project directory instead. This adds timestamps and writes the session in the project `logs/` directory:

```powershell
pio device monitor --port COM7 --baud 115200 --echo --eol LF -f default -f time -f log2file
```

Press Enter after each firmware command, and Ctrl+C to exit the PlatformIO monitor. See the [PlatformIO device monitor reference](https://docs.platformio.org/en/latest/core/userguide/device/cmd_monitor.html).

If firmware installation is needed, open the cloned repository or extracted project (containing `platformio.ini`) and run:

```powershell
pio run
pio run -t upload --upload-port COM7
pio device monitor -p COM7 -b 115200 --echo --eol LF
```

The default project uses native USB CDC for ESP32-C3 DevKitM-1. A board using a USB-to-UART bridge may require a different board configuration and removal of the USB CDC flag; consult its board documentation. Do not reflash unrelated connected devices.

### Emulator command reference

Commands are entered in the **open serial monitor**, not at the PowerShell prompt.

| Command | Expected behavior |
|---|---|
| `help` | Print commands |
| `status` | Print current mode, HR, cadence, resting value and mute state |
| `manual 76` | Set manual mode and fixed 76 BPM (valid range 20–240) |
| `manual 120` | Set fixed 120 BPM |
| `exercise` | Select illustrative standing exercise model |
| `seated` | Select illustrative lower-load seated model |
| `cadence 90` | Set model input to 90 steps/min (range 0–200) |
| `cadence 0` | Return model toward resting HR when in exercise/seated mode |
| `rest 76` | Change model baseline (range 40–120 BPM) |
| `mute` | Suppress BLE notifications, while local simulation continues |
| `resume` | Resume BLE notifications |
| `drop` | Disconnect clients; advertising restarts |

Reset the test instrument before each independent run:

```text
resume
rest 76
cadence 0
manual 76
status
```

Expected command status and periodic output while disconnected (actual serial formatting from `src/main.cpp`):

```text
mode=0 HR=76.0 cadence=0 rest=76 mute=0
HR=76 bpm cadence=0 steps/min connected=0
```

Manual mode is the preferred initial setting: the 76 BPM signal is stable and independent of app settings or phone motion. This is the control condition for Test P and Tests A–C.

After a successful BLE connection, the number of connected clients should become 1. If another collector is connected, disconnect it before testing FFT.

## 2A. Test P — Shared participant setup (new in 0.7.2)

Install the 0.7.2 preview alongside 0.7.1; do not uninstall the prior preview just to test this release. Its separate Android package does not import old data. For iPhone, use the 0.7.2 Xcode project on the Mac, signed for the phone; same-bundle updates retain preferences, unlike a new bundle ID. The guide's page 8 describes the new flow.

Use a fictional profile; the phone stays stationary throughout.

| Field on first screen | Synthetic value |
|---|---|
| Name / ID | BENCH-01 |
| Age | 70 |
| Sex | Unspecified (optional) |
| Body height | 175 cm |
| Weight / mass | 90 kg |

1. **P1 — Launch:** the Participant setup screen comes before the exercise chooser. All five fields are visible or reachable by scrolling; blank optional fields can be used for a demo. Save and choose exercise. The chooser shows the shared profile and Edit participant setup.
2. **P2 — Persistence:** close and reopen the app; previously saved fields reappear. Save again. Enter Step-Up → Live → Setup. The same 90 kg, height, age, sex and ID are prefilled, not a second independent profile.
3. **P3 — Workload linkage:** set 15 cm rise, 30 W, 1.0 min and a synthetic HR ceiling of 120 BPM, save, and return Home. Expected: 54.4 SPM, cadence valid. Return to Setup, change mass to 180 kg, and save. Expected: 27.2 SPM, cadence blocked. The change to mass must not change prescribed watts or step height.
4. **P4 — Shared context:** return Home → Change mode. The chooser displays 180 kg. Open each March Live posture and confirm its participant context shows 180 kg. Its cadence and HR limit remain independently editable; they must not be automatically derived from body mass. Exit without exercising.
5. **P5 — Edit from chooser:** choose Edit participant setup, restore 90 kg and save; return to Step-Up Setup. Verify the saved 30 W and 15 cm workload remain unchanged and target returns to 54.4 SPM. Enter an invalid nonblank mass (19 kg), confirm Save is disabled; restore 90 kg.
6. **P6 — Simulation isolation:** use a blank or fictional profile and open Demo and BCC research; the recorded participant values must not affect their scripted/synthetic numerical results. Do not save fabricated data as a real participant session.

If profile data appears unexpectedly reset after entering or leaving an exercise, or an invalid profile can be saved, record the screen and exact sequence. Use an alias, not real personal details. Saved March history is posture-specific; when explicitly saved, a new record contains the participant snapshot. Clear synthetic histories after testing.

**Pass:** the shared profile persists across app launches and mode changes; both routes for editing it remain in sync; exercise-specific settings and the mathematical gate are retained; anonymous simulation remains independent.

## 3. Test A — BLE transport and data fidelity

**A1 — GATT inspection (optional).** Scan for `FFT HR Simulator` using nRF Connect. Verify service 180D and notification characteristic 2A37. Subscribe to notifications. With `manual 76` the expected two bytes are hexadecimal `06 4C`; with `manual 100`, `06 64`. The flags specify an 8-bit HR and the simulated sensor-contact status; no RR intervals are sent. Disconnect nRF Connect.

**A2 — FFT connection.** Open FFT 0.7.2 Preview, complete the **Participant setup → SAVE & CHOOSE EXERCISE** screen (see Test P), select **Step-Up → Live • BLE**, open Sensors, grant required permissions, scan, select `FFT HR Simulator`. No pairing should normally be necessary.

Send each command separately; wait for a notification before recording FFT's display.

| Test | Serial command | Expected FFT HR |
|---|---|---:|
| A2a | `manual 76` | 76 BPM |
| A2b | `manual 90` | 90 BPM |
| A2c | `manual 100` | 100 BPM |
| A2d | `manual 76` | 76 BPM |

**Pass:** correct values in FFT, normally within 1–2 seconds of each command, with the emulator showing an active connection. On failure, check scan permissions, BLE availability, competing collectors, actual firmware version and serial port.

## 4. Test B — Power-to-cadence calculation and preflight

All numbers here are **fictional software test inputs, not recommended exercise intensity or HR limits**. No one exercises.

After Test P, restore the fictional 90 kg profile. In Step-Up Live → Setup confirm the shared values and use the following base configuration, then select SAVE SETUP and return Home. The `manual 76` emulator setting is held constant for this matrix.

| Field | Bench value |
|---|---|
| Name / ID | BENCH-01 |
| Age | 70 (fictional profile) |
| Sex | Unspecified (optional) |
| Body height | 175 cm |
| Weight / mass | 90 kg |
| Step height | 15 cm |
| Target power | 30 W |
| Duration | 1.0 min |
| HR hard-stop ceiling | 120 BPM |
| Audible cadence prompts | On |
| Vibration | Off |

For one ascent per four-footfall cycle (up, up, down, down), positive gravitational work per ascent is `m × g × h`. With mass in kg, rise in metres, g = 9.80665 m/s² and P in watts:

```text
cycles/min = 60 P / (m g h)
cadence (SPM) = 240 P / (m g h)
```

Expected base case: 13.6 cycles/min and 54.4 SPM in Setup and Home. Test each row independently, restoring the synthetic baseline HR of 76 BPM and saving changes before assessing Home and Start. The expected target is read-only.

| Test | Mass kg | Rise cm | W | Expected SPM | Cadence gate |
|---|---:|---:|---:|---:|---|
| B1 | 90 | 15 | 10 | 18.1 | Blocked below 40 |
| B2 | 90 | 15 | 30 | 54.4 | Valid |
| B3 | 90 | 15 | 60 | 108.8 | Valid |
| B4 | 90 | 15 | 200 | 362.6 | Blocked above 240 |
| B5 | 60 | 15 | 30 | 81.6 | Valid |
| B6 | 180 | 15 | 30 | 27.2 | Blocked below 40 |
| B7 | 90 | 30 | 30 | 27.2 | Blocked below 40 |

The gate uses the unrounded model and inclusive 40–240 SPM software interval. These are **software limits, not physiological safety limits**. Other prerequisites (valid settings, configured HR limit, connection, fresh HR below limit, motion hardware and required permissions) must also pass.

**B8 — Boundary rounding:** use fictional mass 100 kg and rise 20 cm. These powers exercise opposite sides of a boundary although the display rounds to the same one-decimal cadence.

| Watts | Display SPM | Expected |
|---:|---:|---|
| 32.688 | 40.0 | Blocked, less than 40 before rounding |
| 32.689 | 40.0 | Valid |
| 196.132 | 240.0 | Valid |
| 196.134 | 240.0 | Blocked, greater than 240 before rounding |

**B9 — Missing/invalid entries:** clear mass, then separately enter 19 kg mass or 51 cm rise or 501 W. Expect missing/invalid calculation or setup validation, not a runnable prescription. In 0.7.2 a nonblank invalid participant value disables SAVE SETUP; invalid workload values may be cleared or rejected by the existing preflight. Also test a missing HR limit.

**Pass:** all expected cadences and gate decisions match; no clamping, silent power change, use of height instead of step rise, or manual target-cadence override in Step-Up Live.

## 5. Test C — Pacing, motion evidence and completion

Restore B2 and send `manual 76`. Turn up media volume. Leave the phone stationary on the bench; do not climb a step.

| Test | Action | Expected result |
|---|---|---|
| C1 | Start B2 for 60 seconds | Approximately 54–55 audio prompts, one per intended footfall. HR 76 BPM throughout. |
| C2 | Let the timer finish | TEST COMPLETE, elapsed about 60 s, average and peak HR 76 BPM. |
| C3 | Inspect motion summary | Near-zero detected footfalls and poor compliance after sufficient prompts, not a claim that work was performed. |
| C4 | Repeat with 60 W and otherwise identical settings | About 109 prompts in one minute, approximately twice the B2 cadence. |
| C5 | Repeat B2 and press STOP TEST before timer finish | TEST STOPPED; prompts and recording stop and operator reason is shown. |

The timer/metronome begins with a prompt at time zero; scheduler and stopwatch resolution can cause a one-prompt difference. Count over a full test interval. The physical phone may produce step-detector artifacts; record rather than assume exactly zero. A bench run does not verify actual ascent mechanics or measured power. If the phone lacks the required motion hardware, mark these tests not run.

### C6 — Dynamic 54 SPM exercise model (after the fixed-HR control)

Restore B2 (90 kg, 15 cm, 30 W, 60 s, synthetic ceiling 120 BPM). FFT's exact calculated cadence is about 54.384865 SPM, displayed as 54.4. Use 54 SPM as the separate reproducible emulator input. In the serial monitor prepare the resting model:

```text
resume
rest 76
cadence 0
manual 76
exercise
status
```

Expected: mode 1, HR 76.0, cadence 0, rest 76, mute 0. Wait for FFT to display 76 BPM and check the other preflight requirements. Start the stationary bench run and enter the next command at or as close as possible to its start (record the timing offset).

```text
cadence 54
```

The ESP32-C3 firmware uses target HR = min(190, 76 + 0.65 × 54) = 111.1 BPM and first-order rise time constant 45 s. The BLE measurement is rounded to the nearest integer BPM and sent roughly once per second. At the end of the 60-second test, record the app result and send:

```text
cadence 0
```

The target returns to 76 BPM with a 65 s recovery time constant. The Step-Up protocol ends at its duration; inspect the still-connected live HR display or Sensors screen, not a nonexistent Step-Up recovery score. For a measured one-minute recovery metric use March Live in Test E.

| Time from cadence 54 command | Phase / input | Expected BLE HR (approx.) |
|---:|---|---:|
| 0 s | Exercise / 54 SPM | 76 BPM |
| 15 s | Exercise / 54 SPM | 86 BPM |
| 30 s | Exercise / 54 SPM | 93 BPM |
| 45 s | Exercise / 54 SPM | 98 BPM |
| 60 s | Exercise / 54 SPM | 102 BPM |
| 75 s | Recovery / 0 SPM | 97 BPM |
| 90 s | Recovery / 0 SPM | 92 BPM |
| 105 s | Recovery / 0 SPM | 89 BPM |
| 120 s | Recovery / 0 SPM | 86 BPM |

Predictions use H(t) = 76 + 35.1 × (1 − exp(−t/45)) during the input, followed by H(60 + r) = 76 + (H(60) − 76) × exp(−r/65). Allow approximately ±2 BPM when command/sample timing is within about two seconds; explain larger differences using the recorded timestamp offset, prior model state or firmware version. FFT should show a smooth rise without reaching the synthetic 120 BPM stop threshold, terminate at the prescribed test duration, and show a gradual decline after the command. A stationary phone should still report little/no actual movement, not the emulator's 54 SPM. An HR/cadence trace does not demonstrate physiological validity.

**Optional lower-load comparison:** reset to 76, use `seated` then `cadence 54` with the same timing; the illustrative target is 93.28 BPM, approximately 89 BPM at 60 seconds. Use the correct March posture for a real comparison; this calculation tests only the emulator's response modes.

**Pass:** both fixed-signal and dynamic runs match their expected behavior; receiver cadence is independent of the emulator setting. Restore `resume`, `cadence 0`, `manual 76` before the next independent test.

## 6. Test D — Stop logic and stale HR preflight

For each independent run restore B2 and `resume`, `manual 76`. Reconnect if required. The 120 BPM threshold is a software test setting only.

| Test | Action after Start | Expected |
|---|---|---|
| D1 | `manual 119` | Below ceiling, remains active until stopped or timer expires |
| D2 | `manual 120` | TEST STOPPED; HR reached 120 BPM |
| D3 | `manual 125` | TEST STOPPED; HR above configured limit |
| D4 | `mute` | Stop after roughly eight seconds without accepted updates (Step-Up checks >8 s on a ~250 ms tick) |
| D5 | `drop` | Stop when BLE disconnect callback arrives; reconnect possible after advertising resumes |
| D6 | Press Android Home during run | Stop because FFT left foreground |
| D7 | Set `manual 120` before Start | Start refused; current resting/simulated HR at ceiling |
| D8 | `mute` before Start, wait at least six seconds | Underlying preflight refuses stale HR (five-second freshness requirement) |

For D8, the Android Home screen may not automatically refresh its readiness display when no new BLE callback arrives. Record any stale enabled indicator as a UI defect even if pressing Start correctly refuses the run. Record the actual stop reason, delay and whether prompts stopped. Send `resume` and `manual 76` before the next test.

**Pass:** the software stops or prevents the run under its defined conditions. This is not clinical safety verification and the app cannot stop a person's movement.

## 7. Test E — Seated and Standing March (accessible alternatives)

Use **Seated March → Live • BLE** then repeat in **Standing March → Live • BLE**. Reconnect the emulator if required. Use fictional settings 60 SPM, 60 s duration, and 160 BPM stop limit; do not exercise. March cadence is manually selected, not calculated from watts.

### E1 — Controlled recovery

1. Send `manual 76`; wait for FFT to display 76 BPM.
2. Start marching in the app (leave phone and participant stationary).
3. Send `manual 100`; wait for FFT to display 100 BPM.
4. Select Stop and recover before the 60 s active timer ends.
5. Once recovery begins and the end reading is recorded, send `manual 76`.
6. Continue streaming for the full one-minute recovery. The app accepts the first reading in the 60–63 second recovery window.

Expected: starting HR 76 BPM, peak HR 100 BPM, ending HR 100 BPM, one-minute reading 76 BPM, recovery drop 24 BPM. A missing reading should stay unavailable, not be synthesized in Live.

### E2 — Pausing, cadence changes and manual observed count

While running, use Faster/Slower. The app's selected cadence changes in 5 SPM steps (20–160 SPM limits); the emulator's manually commanded HR must not change in response. Pause and resume; check that active time excludes the pause. Stop and recover. Optional manual footfall count is distinct from cue count. If checking the count formula, label the count as fictional; 20 simulated counted steps in precisely 30 active seconds would be 40 SPM. Leave optional count empty for an actual no-movement bench run, and verify that prompts are not reported as observed steps. Check that history is posture-specific; delete synthetic saved records once verified.

### E3 — Dynamic exercise and recovery model

Set the test limit sufficiently above the emulator targets for this fictional software test (e.g. 160 BPM). To start a clean seated model:

```text
resume
manual 76
rest 76
cadence 0
seated
cadence 90
```

Watch the received HR climb gradually; send `cadence 0` to see recovery. Reset with `manual 76` and repeat using `exercise` instead of `seated`. A test may be extended to observe a full model transient using the app duration control, or observed in the BLE readout without starting a run.

| Time at model input 90 SPM | Seated HR approx. | Exercise HR approx. |
|---:|---:|---:|
| Start | 76 | 76 |
| 30 s | 90 | 104 |
| 60 s | 97 | 119 |
| 90 s | 101 | 127 |
| 120 s | 103 | 130 |
| Long-time modeled target | 105 | 135 |

The firmware uses an illustrative first-order rise time constant of 45 s and recovery time constant of 65 s, with HR targets resting + 0.32 × SPM (seated) or resting + 0.65 × SPM (exercise), capped at 190 BPM. Sample timing, rounding and command scheduling cause minor differences. The model is **not clinical physiology**. The FFT cadence prompt setting and emulator cadence input are independent; manual terminal input changes the latter only.

**E4 — Regression stop tests:** in each March posture verify ceiling, signal loss, disconnect and backgrounding; inspect the reason and end state. If interrupted during recovery, do not expect a valid recovery value.

## 8. Test F — Optional Body Composition Correction (BCC)

Return to the exercise selection and choose **Step-Up · BCC research**. This is a separate synthetic calculator in both Android and iPhone, **not a Live HR or pacing mode**. It does not need the ESP32-C3 connection, collect participant measurements or directly estimate body-fat percentage. Set Model baseline to 30 W and Step rise to 15 cm.

The independently assumed lean mass L and actual total mass m determine the optional candidate factor:

```text
WHtR = waist / standing height  (matching units; independent screening context)
C = min(1, (L / m) / 0.8)
P_corrected = C × P_baseline
SPM_standard = 240 × P_baseline / (m × g × h)
SPM_corrected = 240 × P_corrected / (m × g × h)
```

Actual total mass remains in the mechanical work denominator. The 0.8 reference is arbitrary, reduction-only, not a physiological prescription or validated fairness correction.

### F1 — Verify all fictional cases

| Value | A | B | C |
|---|---:|---:|---:|
| Total mass (kg) | 90 | 90 | 60 |
| Assumed lean mass (kg) | 72 | 54 | 36 |
| Height (cm) | 175 | 175 | 160 |
| Waist (cm) | 82 | 110 | 85 |
| WHtR | 0.469 | 0.629 | 0.531 |
| Factor | 1.000 | 0.750 | 0.750 |
| Standard watts | 30.0 | 30.0 | 30.0 |
| Corrected watts | 30.0 | 22.5 | 22.5 |
| Standard SPM | 54.4 | 54.4 | 81.6 |
| Corrected SPM | 54.4 | 40.8 | 61.2 |

### F2–F8 — Exercise the calculator

| Test | Action | Expected |
|---|---|---|
| F2 | Select A; toggle Apply BCC | No reduction; both selected cadences 54.4 SPM |
| F3 | Select B; BCC off | Both results remain visible; selected model 54.4 SPM |
| F4 | Select B; BCC on | Both results remain visible; selected model 40.8 SPM |
| F5 | With B, increase baseline 30 to 60 W | Standard 60 W / 108.8 SPM; corrected 45 W / 81.6 SPM |
| F6 | With B, restore 30 W and increase rise 15 to 30 cm | Standard 27.2 SPM, corrected 20.4 SPM; neither is a Live prescription |
| F7 | Restore 15 cm and select Share synthetic CSV for case B | Both workload/cadence values, WHtR, factor and selected model are exported |
| F8 | Return to exercise selection; Step-Up Live; restore B2; reconnect BLE | Standard 30 W / 54.4 SPM remains unchanged by BCC switch and case choice |

Inspect CSV locally; do not send it to an unintended recipient. Expected fields include `synthetic_case,mass_kg,height_cm,waist_cm,lean_kg,whtr,rise_cm,method,correction_factor,baseline_w,adjusted_w,baseline_spm,adjusted_spm,selected_model`. The case B CSV uses about 0.628571 WHtR, 0.750000 factor and both cadences (54.384865, 40.788649 SPM to six decimals); toggle changes `selected_model` between `standard` and `bcc`, not the computed columns.

**Pass:** all displayed values match to display precision, exported values match independently calculated results, and no effect on Live test settings, audio, sensor or the newly shared participant profile is observed. Equal physiological strain and improved fairness are research hypotheses, not demonstrated by this arithmetic.

## 9. Acceptance record

Record this sheet alongside the UART log. Blank status means not yet verified. For reproducibility, note the exact APK version/package, firmware commit, date/time and timezone, board model, COM port, Android model/OS, permission state, and any changes to firmware. If used, retain screenshots, CSV, audio count and elapsed-time observations. Keep records synthetic and private.

| ID | Check | Actual result / observation | Pass / Fail / Not run |
|---|---|---|---|
| P1–P6 | Launch, persistence, shared profile, mass linkage, edit and simulation isolation | | |
| A1 | Optional GATT discovery / packets | | |
| A2 | Manual HR commands; BLE connection | | |
| B1–B7 | Power/mass/rise matrix | | |
| B8 | Rounding boundaries | | |
| B9 | Missing/invalid inputs | | |
| C1–C5 | Fixed-HR prompt cadence, motion/compliance, timer and manual stop | | |
| C6 | 54 SPM exercise response and recovery trace; timestamps and observed HR | | |
| D1–D3 | HR threshold below/equal/above | | |
| D4–D6 | Mute, drop, foreground exit | | |
| D7–D8 | Preflight ceiling and stale signal | | |
| E1–E4 | Seated March and recovery | | |
| E1–E4 | Standing March and recovery | | |
| F1–F6 | BCC model, switch and proportionality | | |
| F7 | Exported CSV | | |
| F8 | BCC isolation from Live | | |

Re-run a failed test after recording the original result and any changed conditions. Treat blocked or untested functionality as not run, not passed. A passed bench matrix verifies the implemented software behavior, not real-world gait, exercise safety, physiological response or the validity of a body-composition correction.

## Related resources

- [Emulator firmware and operating instructions](README.md)
- [Previous 0.7.1 bench procedure (archive)](FFT_0.7.1_Bench_Test_Procedure.md)
- [FFT 0.7.2 Android and iPhone source](https://github.com/RandoSY/measured-human-performance/tree/main/fft/mobile/v0.7.2/)
- [FFT User and Programmer's Guide (PDF)](https://github.com/RandoSY/measured-human-performance/blob/main/fft/mobile/v0.7.2/downloads/FFT_User_and_Programmers_Guide_v0.7.2.pdf)
- [Verified Android preview release](https://github.com/RandoSY/measured-human-performance/releases/tag/fft-v0.7.2-preview)
- [FFT 0.7.2 build records](https://github.com/RandoSY/measured-human-performance/actions/runs/50715165285)
- [ATLAS FFT exhibit: design evolution and fairness](https://randosy.github.io/project-atlas/atlas/fair-fitness-testing/#fft-evolution)
