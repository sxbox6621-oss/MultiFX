# AjavMFX 2.0 user guide

## Rack
- Click an effect in the left library to fill the selected empty slot or first empty slot. Drag directly onto a slot to replace it. Eight slots in two banks (1-4 and 5-8).
- Click the module name area to select; drag it onto another slot to swap. UP/DOWN swaps across banks; EJECT removes the module. ON bypasses/enables.
- Drag any knob or mini trim vertically, or use the mouse wheel. Shift gives fine drag adjustment; double-click restores the default. The six large controls include wet/dry mix. The mini controls are input trim, output trim (±18 dB), and the effect's character control.
- Preset button opens the categorized factory menu. Previous and next step through all 236 programs. Save/load complete state as `.ajavmfx` files or use the DAW's session recall. Version 1 chunks migrate to version 2 with new controls at their defaults.

## Routing and sidechain
| Mode | Flow |
|---|---|
| Serial | Slots 1–8 in sequence |
| A/B parallel | Bank A slots 1–4 and B slots 5–8 process the same stereo input, combined by the balance readout |
| M/S | Bank A processes mono mid, bank B processes mono side; stereo reconstructed after the paths. Balance changes mid/side gain. |
| INT KEY / EXT KEY | Fast Cell detector follows its own program signal or auxiliary stereo input pins 3–4, where the host exposes them. The key is not transferred to main audio. |

The rack declares 288 samples of latency at every sample rate, to align wet/dry, serial, parallel, M/S and bypass paths. The DAW should compensate. Changing routing or module type during playback can interrupt tails. Bank B should contain appropriate effects rather than a mono-only source when working in M/S. Do not use width/pan-heavy stereo effects expecting full stereo separation inside mono M/S branches.

## Master controls
- Input / Output: ±24 dB trims.
- Dry/Wet: crossfade aligned trimmed dry audio and full rack.
- Recycle: bounded output feedback coefficient up to 0.88, before soft bounding.
- Clock: manual 40–240 BPM, drag display or +/- 1 BPM; tap twice or more; Sync follows host timing if supplied.
- Routing buttons select serial, A/B or M/S; balance display adjusts A/B or mid/side ratio. Internal/external key chooses detector source.
- Global bypass fades to the latency-aligned unprocessed source; Clear selects blank rack.
- Master and module meters show sample peak, not true-peak or loudness certification. Analog-style compressor meter displays actual gain reduction; response and modulation displays derive from settings and engine state.

## Processor controls
| Module | Main knobs | Character |
|---|---|---|
| Magnetic Echo | Time, feedback, wow, tone, drive, mix | Magnetization memory |
| Steel Plate | Decay, predelay, damp, diffusion, width, mix | Tank modulation |
| Valve Stage | Drive, bias, tone, low cut, output, mix | Circuit/sag/transformer character |
| Fast Cell | Threshold, ratio, attack, release, makeup, mix | Key high-pass 20–300 Hz |
| Console EQ | Low, mid, mid freq, high, Q, mix | Console coloration |
| Resonant Cell | Cutoff, resonance, rate, mod depth, mode, mix | Input drive |
| Bucket Chorus | Rate, depth, delay, tone, width, mix | BBD-inspired clock/charge character |
| Jet Flanger | Rate, depth, manual, regeneration, tone, mix | Loop coloration |
| Phase Array | Rate, depth, centre, regeneration, width, mix | 2/4/6 stages |
| Optical Trem | Rate, depth, shape, skew, stereo, mix | Optical-style lag |
| Studio Double | Detune, delay, width, tone, focus, mix | Pitch drift |
| Digital Dust | Bits, rate, dither, tone, drive, mix | Sample clock jitter |
| Orbit Pan | Rate, depth, shape, phase, centre, mix | Stereo width |
| Grain Memory | Time, shift, grain, feedback, tone, mix | Window smear |

## Automation and compatibility
98 normalized parameters: original 71 indices are unchanged, followed by route, balance, external key and 3 extra parameters per slot. Slot assignments are positional. Topology changes are not recommended via live automation. The external key needs host-specific routing to input pins 3 and 4; channels 1 and 2 carry main stereo audio. All programs are internal modules, not third-party plugin hosting and not separate effect DLLs.
