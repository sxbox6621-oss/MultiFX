# AjavMFX — modular studio effects rack

**Version 2.0 · Windows x64 VST2 · Original Ajav audio software**

AjavMFX is an independently engineered modular audio effects processor. Stack up to eight of fourteen built-in processors in serial, parallel A/B, or mid/side routing. Automate controls, save custom rack state, and start from 236 factory programs. The native editor has original photographic-style metal textures, three new physical knob styles, distinct control sizes, dedicated instruments, real-time meters, per-module gain trims and character controls. Graphics are embedded in the DLL.

![AjavMFX native editor](docs/screenshots/01-vocal-space.png)

[Native screenshot gallery](docs/screenshots/) · [Controls and workflow](docs/USER_GUIDE.md) · [DSP and validation](docs/ENGINEERING.md) · [Installation](installer/README.md)

## Effect modules

| Module | Processing |
| --- | --- |
| Magnetic Echo | Fractional stereo tape delay, wow/flutter, phenomenological magnetic memory, filtered regeneration |
| Steel Plate | Modulated eight-line damped feedback delay network, four all-pass diffusers, predelay, decay and width |
| Valve Stage | Behavioral asymmetric triode/grid conduction, cathode bias, sag, transformer memory, adaptive FIR oversampling, low cut, DC block and tone |
| Fast Cell | Linked envelope dynamics, peak/RMS blend, program-dependent recovery, soft knee, detector HPF and optional external key |
| Console EQ | Low and high shelves and sweepable parametric mid, optional console coloration |
| Resonant Cell | Topology-preserving state-variable multimode filter with LFO and adjustable input nonlinearity |
| Bucket Chorus | Dual fractional-delay lines, BBD-inspired compression and bandwidth loss |
| Jet Flanger | Short regenerative comb, bipolar feedback and adjustable loop coloration |
| Phase Array | Selectable 2/4/6-stage all-pass networks, LFO and regeneration |
| Optical Trem | LFO waveform shaping and optical-lag approximation |
| Studio Double | Dual-window micro-pitch shift, drift and stereo doubling |
| Digital Dust | Sample/hold, quantisation, triangular dither, jitter and tone |
| Orbit Pan | Stereo motion, width and adjustable centre |
| Grain Memory | Dual-window pitch-shifted delay, window smear and cross-channel regeneration |

Every module has nine adjustable controls: six primary parameters including mix, in/out trims and processor-specific character. Slots have bypass, move and eject controls. Master gain, blend, feedback, clock, routing, A/B or M/S balance and internal/external detector key are accessible from the front panel.

## Download and install

Open the latest successful [Build AjavMFX workflow](https://github.com/sxbox6621-oss/MultiFX/actions/workflows/build.yml) and download **AjavMFX-Windows-Installer-Package**. Extract the archive, close your DAW, run `AjavMFXInstaller.exe` and choose the DAW's configured 64-bit VST2 folder. The package also includes `AjavMFX.dll` for manual installation. Rescan your VST2 directory. The installer is unsigned, does not self-elevate, and does not change DAW or registry settings. External-key routing requires a host that exposes VST2 auxiliary input pins.

Linux x64 builds as a headless processor with host parameters, not a Linux graphical editor. macOS / VST3 / AU / AAX aren't implemented.

## Factory library

236 named programs: twelve original Essentials plus 56 distinct curated recipes × four deliberate Soft, Core, Bold and Color variations, grouped into Vocals, Drums, Bass, Guitars, Keys, Mastering and Sound Design. Settings are reproducibly generated from [the recipe source](tools/generate_presets.py). All programs are rendered by the objective validation harness; they are not represented as independently auditioned or mastered by a professional mixing engineer.

## Build

CMake 3.16+, C++17, and Windows SDK (native GDI+ and Win32 editor). No external audio dependencies or network runtime. No Soundtoys code/artwork or VST SDK source is included.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Linux: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build` and `ctest --test-dir build --output-on-failure`.

## Validation

- HostSmoke: VST2 entry point, 14 modules at 44.1/48/96/192 kHz, exact 288-sample fixed latency for all three empty-rack routing modes, in-place operation, impulse timing, external key, malformed state rejection, legacy v1 migration, new v2 state recall, eight-slot regeneration and global bypass.
- DSPValidation: FIR impulse/DC, controlled nonlinear alias fold, measured EQ center gain and filter rejection, reverb decay response, finite output of every factory program. Report downloadable from the build workflow.
- EditorCapture: real Windows DLL screenshots and actual drag/drop, reorder, knob, trim, character, bypass, eject, bank, routing and key controls.
- Windows installation test: install into temporary directory, compare SHA-256 with built DLL, then remove and verify removal.
- RenderDemo: original dry signal and wet WAV examples, with optional peak-reduction for PCM export. Listen level matched; this is not a hardware or commercial plugin shootout.

## Design lineage and limits

The public [Soundtoys Effect Rack](https://www.soundtoys.com/product/effect-rack/) and [manual](https://store.soundtoys.com/wp-content/uploads/Soundtoys-Effect-Rack-Manual.pdf) were studied for modular workflow and controls. AjavMFX has original names, DSP, layout and graphics, no affiliation or proprietary assets. Analog simulations are behavioral approximations, not measured component-level circuit replicas of a particular named device. Full DAW compatibility, human listening, measurement against real equipment, higher-order modeling of individual circuits and commercial release certification remain to be validated.
