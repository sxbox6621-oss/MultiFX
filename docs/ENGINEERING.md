# Engineering notes

## Architecture
Original C++17 stereo floating-point insert processor. Legacy VST2 ABI has version 2400 and plug-in ID AjMF. No host-facing input allocations in render; delay/tank storage is reserved during sample-rate preparation. Fourteen algorithm types share a unified processor instance per slot. At 192kHz eight stereo 12-second delay buffers use significant memory (~150 MB plus tank storage). 15 ms parameter ramps, 12 ms global ramps, finite-value guards and bounded feedback mitigate common numerical failures; no guarantee of clipping-free output, especially with positive gains.

The serial rack has 8 slots, 71 normalized parameters and 12 factory chains. Atomic normalized parameter storage provides nonblocking host/UI communication. Block snapshots limit control changes to block boundaries; a multi-parameter slot replacement can interleave with an audio block. Slot swapping exchanges module parameters (not historical audio state). Fixed state chunk includes magic, version, preset index and validated normalized parameters. Tail reporting is a finite conservative 30 seconds. There is no latency compensation because delayed branches are deliberately time effects.

## DSP details and design limits
- Tape: linear-interpolated variable stereo circular delay, slowly modulated read heads, filtered crossfeed, tanh feedback drive. Not tape hysteresis or measured machine model.
- Plate: four input all-pass diffusers, eight unequal modulated delay lines with Householder feedback matrix, frequency-dependent loop damping, exponential RT60 coefficients, stereo signed taps. Not a physical plate wave solver.
- Valve: asymmetric tanh-derived curve, 4× interpolated substeps and one-pole smoothing, output EQ and DC removal. Not a measured tube circuit, not high-order polyphase oversampling; aliases remain under extreme drive.
- Fast Cell: stereo-linked peak detector, attack/release envelope, 6 dB soft knee, variable ratio, gain interpolation and mild output saturation. FET-inspired dynamics rather than transistor-level model.
- EQ: RBJ-style digital biquad low shelf, mid peak and high shelf. Coefficients update every 16 samples.
- Filter: topology-preserving trapezoidal SVF, bounded resonance, exponential cutoff and LFO.
- Chorus and Flange: fractional modulated delays with filtered input or feedback. BBD-inspired behaviour rather than clock/leakage circuit reproduction.
- Phaser: six first-order all-pass sections per channel, stereo phase offset and bipolar feedback.
- Trem and Pan: bounded shape-morphing oscillators, stereo modulation; Pan uses square-root amplitude law.
- Double and Grain: two overlapping cosine-window read heads across circular delays. Pitch by variable read position. Not a phase vocoder; transient and periodic modulation artifacts are possible.
- Digital Dust: bandlimited output smoothing after sample hold, quantisation and optional triangular dither.

Global mix crossfades dry and chained audio. Recycle passes the previous processed stereo sample through tanh and feeds it to rack input with bounded coefficient. This makes combined regeneration possible but is not an external send/return routing matrix. Nonlinear output is shaped, not mastered; adjust gain and compare level matched.

## Validation
HostSmoke opens the compiled dynamic library through its actual entry point. It verifies stereo ABI, every module at four rates, nonzero effect output and finite samples, dry in-place transparency, timed impulse delay, state roundtrip and corrupt-chunk rejection, maximum regeneration stress with eight processors, and global bypass. It does not verify every possible knob combination or every commercial DAW.

EditorCapture drives the native GDI+ editor using real Win32 input messages and captures rendered pixels. It verifies module drop, reorder, knob change, bypass and eject in addition to eight screenshots. This is not a substitute for manual DAW testing.

RenderDemo generates original dry + eight wet WAVs; any example over -0.18 dBFS is peak reduced for PCM export, never claimed as a gain-matched comparison. 
