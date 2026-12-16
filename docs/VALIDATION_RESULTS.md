# AjavMFX 2.0 local measured validation

The following controlled measurements were produced by the project C++ test executables on the development machine. CI reruns the validation against each build and publishes its own report.

| Test | Local result |
|---|---:|
| 4× FIR impulse peak | 36 samples |
| FIR unity/DC gain | 1.000 |
| 15 kHz folded third harmonic: tanh, 11 kHz input at 48 kHz, 4× versus no oversampling | 90.76 dB lower |
| EQ 1 kHz boost commanded +6 dB | +5.999 dB |
| Low-pass rejection, 8 kHz relative to 180 Hz | 37.67 dB |
| External Fast Cell key attenuation, controlled sine test | −26.53 dB |
| Blank rack, serial/parallel/M/S | Exact latency-aligned impulse at 288 samples |
| 236 factory programs | Every program rendered finite output; zero above 0 dBFS on the test source |
| All effects at 44.1/48/96/192 kHz | Passed |
| v1 and v2 session recall | Passed |
| Reverb decay | Long setting produced more late-tail energy than short |

Local eight-valve processing speed (one second of stereo input; adaptive oversampling; one illustrative machine):
- 48 kHz: 0.358 seconds wall time
- 96 kHz: 0.410 seconds
- 192 kHz: 0.789 seconds

These numbers are controlled software checks, not universal performance guarantees, THD+N measurements of the complete valve module, blind listening assessments, or measurements against physical gear. Timing varies by host/CPU/compiler, and the non-oversampled comparison is a single defined stimulus. Actual plugin gain can exceed unity with other inputs or deliberately raised gains.
