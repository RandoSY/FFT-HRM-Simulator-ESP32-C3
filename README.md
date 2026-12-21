<p align="center">
  <img src="assets/fft-hrm-logo.webp" alt="FFT HRM ESP32-C3 logo — heart, pulse waveform, microcontroller and radio signal" width="220">
</p>

# FFT ESP32-C3 HR Simulator v1.0.0 (untested source)
Synthetic BLE heart rate peripheral for software testing only. Not a medical device.

## FFT 0.7.2 bench qualification

**[Detailed FFT 0.7.2 bench testing procedure](FFT_0.7.2_Bench_Test_Procedure.md)** — Windows PlatformIO CLI commands, serial logging, shared participant setup and persistence, BLE connection and notification checks, fixed 76 BPM control and dynamic 54 SPM response/recovery, power-to-cadence and boundary tests, stop conditions, seated/standing marching, recovery, synthetic Body Composition Correction (BCC) cases and a printable acceptance record. Also includes expected numerical results and links to the verified APK and source. No human exercise required. [Previous 0.7.1 procedure (archive)](FFT_0.7.1_Bench_Test_Procedure.md).

Recommended first run: `resume`, `rest 76`, `cadence 0`, `manual 76`, `status`. After fixed-HR verification, use `exercise` and `cadence 54` for a 60-second synthetic response, then `cadence 0` for recovery. See the procedure for the exact sequence and predicted results.

## Build and upload
Install VS Code and PlatformIO. Open this directory, connect an ESP32-C3 DevKitM-1, run `pio run`, then `pio run -t upload`, then `pio device monitor`. The default uses native USB CDC; for boards with a USB-UART bridge remove the USB CDC build flag and select the appropriate board/port.

## Use
Start FFT on Android, grant Bluetooth permissions, scan for FFT HR Simulator, connect and check that 76 bpm appears. No pairing should be required. Use the serial monitor at 115200 baud, with newline termination.

| Command | Effect |
|---|---|
| manual 100 | Fixed 100 bpm (20–240) |
| exercise | Standing exercise model |
| seated | Lower-load seated model |
| cadence 90 | Synthetic steps/min (0–200); not sent to FFT |
| rest 76 | Model baseline (40–120 bpm) |
| cadence 0 | Recovery in exercise/seated mode |
| mute / resume | Suppress / restore notifications |
| drop | Disconnect clients; advertising restarts |
| status / help | Settings / commands |

## Protocol
Advertises Heart Rate Service 180D. Measurement 2A37 uses notifications, standard automatic CCCD, flags 06 and one unsigned BPM byte. Body Sensor Location 2A38 is chest; Battery Service 180F exposes 100% simulated battery via 2A19. No RR intervals, energy expenditure or proprietary Polar services. Cadence is a simulation input, not a Bluetooth cadence measurement. The model is illustrative, not validated physiology.

## Acceptance test
1. Build and upload successfully.
2. In nRF Connect for Mobile, discover 180D and subscribe to 2A37. Expect hex 06 4C at startup, then 06 64 after manual 100.
3. Disconnect nRF Connect before connecting FFT. Confirm both rates in FFT.
4. Send exercise, cadence 90; confirm gradual increase toward 135 bpm (baseline 76). Send cadence 0; confirm gradual recovery.
5. Repeat in seated mode; target about 105 bpm at cadence 90.
6. Mute for 15 seconds and resume; check stale-data handling. Drop connection and verify rediscovery/reconnection.
7. Record app version, board, build log and results.

## Status
Source prepared but not compiled or hardware-tested in the authoring environment. The bench expectations are derived from inspection of the firmware and FFT app sources; live interoperability remains unverified. Standard GATT interoperability is the design target, not a verified claim.
