# AjavMFX 2.0 engineering and quality validation

## Architecture
Original C++17 float stereo processor with optional stereo auxiliary detector pins (VST2 4 in / 2 out); legacy ID AjMF unchanged, ABI 2400. Fixed, preallocated delay storage; no callback allocations. Atomic normalized controls are read per block; 12–15 ms parameter smoothing. Processor/route swaps may interrupt tails; multi-parameter edits can interleave at block boundaries.

### Latency and routing
Slot latency is 36 samples. Every slot aligns its dry, wet, bypass and empty path; serial eight slots = 288 samples. The parallel banks each use four slots (144 samples), followed by 144 samples of common padding. M/S encodes L+R and L−R with 0.5 factors, processes each mono bank, and reconstructs at equal balance. Delaylines and time effects retain their intended musical delays in addition to the aligned common latency. Dry global blend and bypass are compensated. Host receives fixed `initialDelay=288`. This is 6.53 ms at 44.1kHz, 6.00 ms at 48kHz, 3.00 ms at 96kHz, and 1.50 ms at 192kHz. Regeneration adds prior processed samples; bounded by tanh and global coefficient ≤0.88.

External sidechain uses stereo key pin labels and a finite delay history matching each slot's path offset. Key signal drives Fast Cell detector only, not mixer. Host routing support is not guaranteed in every VST2 DAW. Session v1 preserves original parameter indices; v2 appends controls, validates magic/version/size/finite ranges and migrates old chunks.

### Nonlinearity, interpolation and antialiasing
- Valve Stage: behavioral triode grid conduction, asymmetry, self-bias, supply sag and plate smoothing, transformer magnetic-memory model, low-cut and output DC block. Samples are processed at 4× for rates ≤50 kHz, 2× through 100 kHz and native above. Two cascaded 49-tap Blackman-windowed linear-phase half-band FIR stages. Symmetric FIR sums and mirrored buffers reduce callback overhead. 2× and native paths have additional fixed padding so latency is constant. This mitigates aliasing but does not guarantee alias-free distortion at arbitrary frequencies/gains. 
- Tape: bounded phenomenological magnetization memory, modulated stereo cubic-fractional delay, spectral roll-off, limited crossfeed/feedback. Not a measured tape hysteresis or transport model.
- Fast Cell: linked peak/RMS key detector with 20–300 Hz high pass, attack, program-dependent release, soft knee/variable ratio, smoothed gain and makeup. Not transistor-level FET modeling.
- Console EQ: RBJ-style digital biquads, update every 16 samples, optional soft console memory.
- Resonant Cell: TPT state-variable filter, bounded resonance, cutoff modulation and adjustable soft input drive.
- Plate: four input all-pass diffusers, eight unequal modulated delays, Householder matrix, frequency-dependent loop damping and exponential decay coefficients. Not a physical wave solver.
- Chorus/flanger: cubic fractional read, bandwidth/charge compression and feedback coloration. BBD behavior is an approximation, not discrete clock/charge/leakage circuit modeling.
- Phaser: selectable two/four/six all-pass stages per channel.
- Trem/pan: shape-morph oscillators with optical-style lag / width control. 
- Double/grain: two overlapping cosine-window variable-delay heads, optional drift/smear; not a phase vocoder. Digital Dust deliberately introduces quantization and sampling coloration.

Delayline read validity includes the oldest available sample. This correction prevents dropping the first impulse of a freshly initialized delay. All signals remain finite under tested configurations; positive gains can still exceed unity. Use trims and compare level matched. At 192kHz the largest preallocated stereo delay lines consume substantial memory (~150 MB for eight slots).

## Objective checks
`HostSmoke` loads the compiled binary and tests actual entry point, 14×4 effect renders, impulse alignment for all routing modes, in-place buffers, tape timing, external sidechain attenuation, v1→v2 migration, v2 chunk restore and corrupt-state rejection, all factory programs, bounded eight-slot regeneration and bypass.

`DSPValidation` tests:
- FIR unity DC gain and 36-sample impulse peak at 4×. The 11 kHz high-drive tanh test compares one specific folded third harmonic at 15 kHz to the non-oversampled reference; this is not a universal distortion metric or measured full valve THD+N specification.
- +6 dB parametric EQ at 1 kHz and LP rejection between 180 Hz and 8 kHz.
- Longer versus shorter late FDN plate tail energy.
- All 236 programs on an identical dynamic synthetic multitone/noise source, checking finite bounded output and reporting peak above unity. Gain staging is not guaranteed for arbitrary material.
- Timing/CPU depends on machine/sample rate. Adaptive oversampling and symmetric FIR optimization reduce worst-case cost; no claim that every machine supports 8 heavy modules at 192kHz.

`EditorCapture` tests actual native child window, library drag, reorder, rotary, mini trim and character, individual and global bypass, eject, bank switch, route buttons and key control. Captures twelve views covering every processor and all routing modes. Windows installer automation checks the installed file SHA-256 and removal.

## Outstanding commercial validation
This is a major working engineering revision, not a certified commercial release. Still requires hands-on tests in real DAWs, professional level-matched blind listening, hardware circuit fitting/measurement and wider extreme-parameter/long-duration automation testing. Native VST3/AU/AAX/macOS/Linux editor, signed installer and per-effect standalone binaries remain unimplemented.
