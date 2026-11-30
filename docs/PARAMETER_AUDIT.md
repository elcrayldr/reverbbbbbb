# CRAY LDR VOCAL SPACE — parameter audit

Audit date: 2026-11-30  
Scope: source-level wiring review of the current branch. This document does not claim subjective audio approval or completed DAW validation.

## Parameter-to-DSP map

| Parameter | Actual code path | Current assessment |
|---|---|---|
| Input Gain | APVTS -> dB-to-linear -> input gain ramp in PluginProcessor | Connected. Bypass uses the pre-input-gain dry copy, which is a deliberate full bypass path. |
| Engine | Choice index -> engineCfg() in ReverbCore | Connected, but HALL/ROOM/PLATE/CHAMBER are coefficient variations of one 8-line FDN, not independent reverb topologies. |
| Size | Changes FDN delay lengths and feedback gain calculation | Connected. Needs measured impulse-response and modal-density evaluation. |
| Decay | Recalculates FDN feedback gains | Connected. The requested value is not yet demonstrated as measured RT60 across frequency bands. |
| Pre-Delay | Reads delayed input before ER and FDN injection | Connected. 0 ms is clamped to at least one sample, so it is not mathematically zero. |
| ER Level | Scales the early-reflection contribution | Connected. |
| ER Spread | Scales the ER tap delays | Connected, but it is a simple global time multiplier rather than a room-specific reflection pattern. |
| Mod Rate | Advances the shared LFO phase | Connected. One LFO architecture only. |
| Mod Depth | Modulates FDN read positions; maximum deviation is about 1.5 ms at 48 kHz | Connected. Needs calibrated depth law and listening tests for pitch wobble/chorusing. |
| Low Cut | High-pass biquad on the wet output | Connected. Coefficients are recalculated per block without parameter smoothing. |
| High Cut | Low-pass biquad on the wet output | Connected. Coefficients are recalculated per block without parameter smoothing. |
| HF Damping | One-pole low-pass feedback damping in each FDN line | Connected. Single damping pole; no independent LF/MF/HF decay times. |
| De-Ess Amount | Wet-intensity macro (0–100%) multiplying the maximum attenuation set by Range | Connected. |
| De-Ess Frequency | Tunes independent PRE/POST band-pass detector centres | Connected. Detector bandwidth is fixed (Q 1.4). |
| De-Ess Threshold | Detector threshold in dBFS (-60 to -6 dBFS) | Connected. |
| De-Ess Range | Maximum attenuation in dB (0–18 dB), scaled by De-Ess Amount | Connected. |
| De-Ess Attack / Release | Envelope timing (0.1–20 ms / 10–500 ms) | Connected. |
| De-Ess Position | PRE (before predelay/reverb input), POST (wet return), or DUAL (half range at each stage) | Connected. |
| De-Ess Type | WIDE attenuates the full signal; SPLIT subtracts only the detected band | Connected. |
| De-Ess Audition / Stereo Link | Audition outputs the detected band; Stereo Link shares the stronger L/R detector envelope | Connected. |
| De-Ess Lookahead | Not exposed in this stage. | Not implemented; adding it requires correct plugin latency reporting and dry/wet alignment. |
| Vocal Duck | Dry-signal peak envelope controls wet gain | Connected, but basic: fixed 5 ms attack/200 ms release, no threshold, ratio, trim or external sidechain input. It is level-dependent. |
| Mix | Equal-power dry/wet blend | Connected. Default is now 100% wet for AUX returns. |
| Output Gain | dB-to-linear output gain ramp | Connected. |
| Bypass | Crossfade between processed output and stored dry input | Connected. |

## GUI / workflow status

- A vocal preset selector now contains six starting points: Modern Plate Lead, Dark Plate Lead, Tight Room Lead, Wide Hall Lead, Wide Chamber Doubles and Long Hall Adlibs.
- Presets write to actual APVTS parameters and are reflected by the controls and saved with plugin state. The selector opens on a neutral placeholder so opening the editor does not overwrite a project state.
- The De-Esser controls are now collapsible. The expanded rack panel exposes Threshold, Range, Attack, Release, PRE/POST/DUAL, WIDE/SPLIT, Audition and Stereo Link, all attached to APVTS parameters. Hiding the controls only hides their GUI components; it does not disable or reset the DSP parameters.
- The chassis already used a generated brushed-metal texture. The latest pass increases grain contrast and adds specular faceplate shading. A tactile recessed pushbutton component is used for the De-Esser disclosure.
- This remains a vector-rendered interface, not a photograph. Lighting, bevels, texture and shadows can be refined further without turning the entire GUI into a static bitmap.

## Automated checks added

The tests/ReverbCoreSmoke.cpp test checks that the current core:
- produces finite, non-silent output;
- changes output when each core-level parameter is varied;
- passes the input transparently when MIX = 0.

The Windows workflow now builds the project and runs CTest. These tests are smoke tests only: they do not prove that the reverb sounds professional, that RT60 matches the displayed Decay value, or that the plugin is stable in FL Studio/Cubase.

## Required next DSP work

1. Complete the de-esser with lookahead, a selectable Vocal/Allround detector response, adjustable detection bandwidth and explicit GUI controls. Current DSP now includes threshold/range/attack/release, WIDE/SPLIT, audition, stereo link and PRE/POST/DUAL routing.
2. Replace the level-proportional duck control with a threshold/ratio/attack/release/trim envelope compressor acting only on wet return.
3. Smooth cutoff and damping coefficient changes to avoid zipper noise.
4. Implement and measure separate PLATE, ROOM and HALL algorithms rather than configuration variants of one FDN.
5. Add frequency-dependent decay and test RT60 at low, mid and high bands using impulse-response analysis.
6. Validate mono compatibility, stereo correlation, tail continuity, denormal behaviour, CPU load and multiple independent instances in FL Studio and Cubase.
