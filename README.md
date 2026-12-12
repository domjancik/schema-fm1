# Schéma Sound-1

Schéma Sound-1 turns the **M-VAVE FM-1** into a modular pocket synth. Build a patch on the instrument’s screen, from a single six-operator FM voice to layers of oscillators with independent envelopes and effects.

[Play the presets](https://schema-sound-1.vercel.app/Schema-FM1-Presets.html) · [Open the simulator](https://schema-sound-1.vercel.app/Schema-FM1.html) · [Install on your FM-1](https://schema-sound-1.vercel.app/#install)

| Patch routing | Pulse width modulation | Master effects |
|:---:|:---:|:---:|
| ![FM6 and Osc feeding Add and ADSR](outputs/Grid-240.png) | ![Orbit PWM showing the current pulse width and waveform](outputs/Orbit-PWM-live.png) | ![Dry and delayed signals joining at Mix](outputs/Master-FX-grid.png) |

## Try Orbit PWM

[Open Orbit PWM in your browser](https://schema-sound-1.vercel.app/Schema-FM1-Orbit.html) and hold **K** to play a note. An LFO sweeps the oscillator’s pulse width. Watch **Width** change on the oscillator and listen to the tone shift as the pulse narrows.

Press **Map** to open the LFO attached to Width. Select **Rate** with KNOB1, then turn KNOB2 to speed up or slow down the sweep. Press **SEL + PLAY** to return to the oscillator.

## Build a patch

Read the grid from top to bottom. Each block takes its inputs from the blocks touching its upper edge. In the first screenshot, **Add** mixes FM6 and Osc, then **ADSR** shapes the volume of each note.

- **Create** a signal with an oscillator, FM6 or an LFO.
- **Modify** it with an envelope, filter, distortion, chorus or delay.
- **Combine** branches with Add or Multiply, or use one layer to modulate another.

Press **EDIT** to turn the leftmost 12 keys into editing shortcuts. Hold **EDIT** to see the shortcuts on the display. The remaining keys stay playable while you work.

## Perform and save

Assign up to eight macros to a patch or give a parameter its own stack of blocks. Each note can have its own modulation, so a new note can open its filter while an earlier one fades.

Record a phrase of up to 16 steps and switch presets as it loops. The master effects stay in place, so the last note’s reverb can ring over the next sound.

Use the **USB patch manager** in the simulator to back up presets, edit a copy in the browser and audition it on the FM-1 before saving.

## Install

Schéma Sound-1 is independent firmware for the M-VAVE FM-1. **Back up your presets and settings before installing.** Replacing the firmware can erase them. Schéma uses its own patch format.

[Installation guide](https://schema-sound-1.vercel.app/#install) · [Firmware releases](https://github.com/domjancik/schema-fm1/releases) · [Controls and patching](outputs/Guide.md) · [Build from source](DEVELOPMENT.md)

Made by **domj (Dominik Jančík)** · [MIT license](LICENSE) · [Third-party notices](THIRD-PARTY.md)
