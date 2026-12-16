# AjavMFX user guide

## Rack
- Click an effect in the left-side library to fill the selected empty slot (or the first empty slot if the selected one is occupied). Drag directly onto any visible slot to replace it.
- Click a slot faceplate to select it. Drag its name area onto another slot to exchange processing positions; UP/DOWN swaps across banks too. EJECT removes the module, ON bypasses or enables its processing. Banks 1–4 and 5–8 reveal eight slots. Slots process top-to-bottom.
- Drag knobs vertically or use the mouse wheel; holding Shift provides fine drag adjustment. Double-click restores each default. The numerical displays show units/values.
- Bypass fades rather than abruptly switching audio. Replacing or reordering modules resets their algorithm state where the processor type changes; delay tails may stop.

## Master
| Control | Action |
| --- | --- |
| Input / Output | ±24 dB input trim and output gain |
| Dry / Wet | Crossfade between trimmed dry audio and processed chain |
| Recycle | Bounded feedback from rack output back to input, maximum coefficient 0.88 before secondary soft bound |
| Clock | Manual 40–240 BPM, drag or wheel; +/- adjusts by 1 BPM |
| Tap | Two or more taps set internal BPM |
| Sync | Follows host tempo when provided, otherwise manual BPM. Delays and rhythmic modulation select beat divisions including triplets and dotted divisions. |
| Bypass | Smooth transition to unprocessed source |
| Preset | Select one of twelve factory chains or step with adjacent buttons |
| Save / Load | Write/read complete `.ajavmfx` state files; hosts recall the same state in projects |
| Clear | Blank rack and reset global gain/blend/feedback |

Signal meters show decaying sample peak, not loudness or true-peak measurements. Dedicated instruments show measured gain reduction, sample-peak output, live timing or resolution, EQ response, approximate filter response and modulation phase. Use the output trim to maintain headroom. Module mix is the sixth knob.

## Parameter and automation map
71 normalized host parameters: 7 globals plus 8 slots × 8. Globals: Input, Output, Mix, Recycle, Tempo, Sync, Bypass. Each slot provides type, on/off and P1–P6. Type is intentionally not advertised as automatable; other parameters are automatable. Slots are positional, so automation remains assigned to the slot after swapping.

## Processor controls

| Module | Six controls in order |
| --- | --- |
| Magnetic Echo | Time, Feedback, Wow, Tone, Drive, Mix |
| Steel Plate | Decay, Predelay, Damp, Diffusion, Width, Mix |
| Valve Stage | Drive, Bias, Tone, Low Cut, Output, Mix |
| Fast Cell | Threshold, Ratio, Attack, Release, Makeup, Mix |
| Console EQ | Low shelf, Mid gain, Mid freq, High shelf, Q, Mix |
| Resonant Cell | Cutoff, Resonance, Rate, Mod Depth, Mode, Mix |
| Bucket Chorus | Rate, Depth, Delay, Tone, Width, Mix |
| Jet Flanger | Rate, Depth, Manual, Regeneration, Tone, Mix |
| Phase Array | Rate, Depth, Centre, Regeneration, Width, Mix |
| Optical Trem | Rate, Depth, Shape, Skew, Stereo, Mix |
| Studio Double | Detune, Delay, Width, Tone, Focus, Mix |
| Digital Dust | Bits, Rate, Dither, Tone, Drive, Mix |
| Orbit Pan | Rate, Depth, Shape, Phase, Centre, Mix |
| Grain Memory | Time, Shift, Grain size, Feedback, Tone, Mix |

All processors are internal modules, not third-party VST hosting or standalone DLLs. To use just one, clear the rack and load that effect. 
