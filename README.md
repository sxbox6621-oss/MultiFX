# AjavMFX — modular studio effects rack

**Version 1.0 · Windows x64 VST2 stereo insert · Original Ajav audio software**

AjavMFX is an independently engineered modular effects processor. Stack up to eight of fourteen built-in processors in any serial order, automate controls, and create presets. The native editor uses original high-resolution photographic-style metal faceplate textures, real-looking machined rotary components, engraved scales, rack rails, hardware switches, moving-coil style gain-reduction/peak gauges, live modulation displays, response graphs and numeric timing displays. All graphics are embedded in the DLL.

![AjavMFX native Windows editor — Vocal Space](docs/screenshots/01-vocal-space.png)

[All screenshots](docs/screenshots/) · [Controls and workflow](docs/USER_GUIDE.md) · [DSP and validation](docs/ENGINEERING.md)

## Effect modules

| Module | Processing |
| --- | --- |
| Magnetic Echo | Stereo variable tape-style delay, wow, feedback, saturation, tone |
| Steel Plate | Eight-line damped feedback delay network, four all-pass diffusers, predelay, adjustable decay and width |
| Valve Stage | Bias-adjustable nonlinear drive, 4× interpolated processing, DC/low-cut and tone |
| Fast Cell | Stereo-linked peak envelope and soft-knee variable-ratio dynamics |
| Console EQ | Low and high shelves and sweepable parametric mid |
| Resonant Cell | Topology-preserving state-variable multimode filter with LFO |
| Bucket Chorus | Dual modulated delay lines with stereo phase and tone |
| Jet Flanger | Short regenerative comb delay with bipolar feedback |
| Phase Array | Six-stage all-pass phase networks, LFO and regeneration |
| Optical Trem | LFO amplitude shaping with stereo phase and waveform blend |
| Studio Double | Dual-window micro-pitch shift and stereo doubling |
| Digital Dust | Sample-and-hold, quantisation, dither and tone |
| Orbit Pan | Stereo modulation and adjustable centre |
| Grain Memory | Dual-window pitch-shifted delay and cross-channel regeneration |

Every module has six controls, a wet/dry mix, bypass, move and eject controls. Master gain staging, output gain, global blend, bounded regeneration, live meters, tap tempo and DAW tempo sync sit above the rack. Twelve factory chains, host session chunks and standalone `.ajavmfx` preset files are included.

## Download and install

On the [Build AjavMFX workflow](https://github.com/sxbox6621-oss/MultiFX/actions/workflows/build.yml), open the latest successful run and download **AjavMFX-Windows-x64**. Inside the ZIP is `AjavMFX.dll`. Extract it into your DAW's configured 64-bit VST2 directory, rescan and insert AjavMFX on a stereo audio track or bus.

The Linux x64 shared library builds as a headless processor with host parameters, but no native Linux editor. macOS / VST3 / AAX / AU are not included.

## Build

CMake 3.16+, a C++17 compiler and Windows SDK (Windows editor uses GDI+ and Win32). No external dependencies, network runtime, copied Soundtoys artwork or VST SDK source included.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Linux: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build` and `ctest --test-dir build --output-on-failure`. Windows source uses an independently declared legacy VST2-compatible ABI; compatibility across all DAWs is not yet verified.

## Tests and audio demonstrations

The automated host harness exercises every effect at 44.1, 48, 96 and 192 kHz, transparent empty-rack processing, in-place buffers, timed impulse delay, serialized session restoration, malformed state rejection, eight-slot feedback stress and global bypass. A separate Windows screenshot harness exercises library drag/drop, rack reorder, rotary changes, bypass and eject against the actual plug-in editor.

The build workflow also renders a dry stereo reference and eight wet example WAVs from the actual DSP engine; the dry source is an original generated music-pattern test signal, not a commercial recording. Demo gain is lowered when needed to avoid PCM clipping. Listen to assess the effect character; no claim of measured equivalence to proprietary products or specific hardware.

## Design lineage and limits

The public Soundtoys Effect Rack documentation was studied for modular workflow, global gain/blend/feedback, clocking and preset behavior. AjavMFX uses its own names, faceplates, layout and DSP. It is not affiliated with Soundtoys; no proprietary code, artwork or exact circuit models are used. The analogue processing is inspired by general hardware principles and is **not** a component-by-component measured model of a named device. Further listening, profiling, host compatibility and anti-aliasing validation are needed before commercial release.

Reference: [Soundtoys Effect Rack](https://www.soundtoys.com/product/effect-rack/) and [Effect Rack manual](https://store.soundtoys.com/wp-content/uploads/Soundtoys-Effect-Rack-Manual.pdf).
