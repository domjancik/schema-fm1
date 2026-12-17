# Schéma Sound-1

**Schéma Sound-1 is alternative firmware that turns the M-VAVE FM-1 into a modular synth.** You build sounds by connecting blocks on the instrument’s screen. The right side of the keyboard stays playable while you edit.

Imagine a bright FM bell over a low bass note. Put a delay below the mixer and both sounds echo. Move it just below the bell and the bass stays tight while the bell repeats.

[Edit a two-branch patch](https://schema-sound-1.vercel.app/Schema-FM1-Branches.html) · [Explore the presets](PRESETS.md) · [Install on the FM-1](https://schema-sound-1.vercel.app/#install)

| Two branches, one envelope | A moving pulse wave | Delay on the full mix |
|:---:|:---:|:---:|
| ![FM6 and Osc touch the top of Add, with ADSR below](outputs/Grid-240.png) | ![Orbit PWM showing the oscillator’s live pulse width](outputs/Orbit-PWM-live.png) | ![Dry and delayed signals meet at Mix](outputs/Master-FX-grid.png) |

[Try a hands-on lesson](https://schema-sound-1.vercel.app/Schema-FM1.html#learn). Start with one saw, mix in a second oscillator an octave higher, then balance them by ear. On the FM-1, hold **GLO**, turn **K1**, choose a lesson with **SELECT** and press **PLAY**. Press **GLO** to leave the temporary sound and return to your patch.

The 24 exercises include [recording a loop](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-6), [reordering delay and reverb](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-7) and [using one layer’s envelope to control both volume and brightness in another](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-22). After the last prompt, the controls unlock so you can keep experimenting.

**Tap SEL on HOME** to see all eight macros. The four with a mint edge follow K1 to K4. Turn SELECT to switch groups. Turn ALGORITHM to follow a macro through its targets and press EDIT to jump to one.

**Hold GLO to open the built-in guide.** Try the second key from the left for a lesson on mixing two sounds, or press ENV to learn how to sweep a filter. Turn SELECT to browse, tap SEL for the index and press GLO to get back to your patch.

## The grid is the patch

Read the first screen from top to bottom. **Add** spans both sources because it takes both as inputs. **ADSR** controls how quickly the sound fades in and out. Here it sits below Add, so it shapes both sounds together. Follow the joins along the edges of the blocks to see where each signal goes.

[Open that patch in the simulator](https://schema-sound-1.vercel.app/Schema-FM1-Branches.html). **Osc** is already selected. Play a few notes on the right side of the keyboard, then try these two edits.

1. **Fade in just the oscillator.** Press **ENV**, then **Insert**. A second ADSR fits between Osc and Add. Turn **KNOB2** up to lengthen its attack. Play another note. FM6 sounds immediately and the oscillator swells in behind it.
2. **Turn the mixer into a ring modulator.** Turn **SELECT** until Add is highlighted. Press **Exchange**, turn **SELECT** to Multiply and press **Exchange** again. Both branches stay connected. Now the slow attack fades in the multiplied signal itself. Press **Undo** to hear the blend again.

**Insert** puts a block in the path you’re following. **Input** opens a parallel branch. **Mark** and **Move** take a whole branch to a different input, including everything feeding it. **Store** and **Recall** give you an independent copy to reshape.

On the FM-1, press **EDIT** to turn the leftmost 12 keys into editing commands. Hold **EDIT** to see the key map. The other 15 keys keep playing.

## A parameter can have its own signal chain

In [Orbit PWM](https://schema-sound-1.vercel.app/Schema-FM1-Orbit.html), press **Map** on **Width**. You’re now editing the LFO that moves the oscillator’s pulse width. The LFO’s own parameters can take stacks too. In [Bowed Wire](PRESETS.md#bowed-wire), an envelope gradually raises the LFO’s depth. Hold one note until it starts moving, then play another. The new note starts steady.

To share a signal across several parameters, put it in a layer. [Folded Brass](PRESETS.md#folded-brass) uses a silent layer to open a filter and narrow a pulse wave with the same envelope. Each key starts its own copy of that gesture.

## Seven saws, one knob

[Play Seven Saws](https://schema-sound-1.vercel.app/Schema-FM1.html#supersaw). Press **HOME** for the full keyboard and hold a note. Turn **KNOB1** down to unison, then slowly raise it. Six saws drift apart while the seventh holds the center pitch. Press **EDIT** to see how each oscillator maps the same macro to a different interval.

On **Tune**, turn **KNOB2** for semitones or hold **SEL** as you turn for cents. **KNOB3** and **KNOB4** set the two ends of a modulation range. A relative mapping keeps your tuning and adds movement around it.

## One key, three notes

[Play Ripple Triad in your browser](https://schema-sound-1.vercel.app/Schema-FM1-Ripple.html). One key plays a root, a fifth and an octave in quick succession. Drag the fifth and octave past each other to change their order. **Lag** reads earlier points on the same envelope. **Wait** starts a whole branch later, including its own oscillator and envelope. [Explore all five timing patches](PRESETS.md#timing-presets).

## Build a sound around a loop

Press **SEQ**. Set the tempo with **K1**, pick an empty pattern with **K2** and choose how to record with **K3**.

- **Step** — Press **REC**, play a low note, tap **ENV** twice for two rests, then play an octave higher. Press **PLAY** to hear the four steps repeat. **LFO** undoes the last step while recording.
- **Real** — Set **K4** to 16 for one bar. Press **REC** and play a chord. The first note starts the clock. Lift one finger at a time, leave a gap, then play again. The loop keeps your timing and starts repeating at the end of the bar.

Press **EDIT** and try moving a filter while the phrase repeats. **HOME** brings back the full keyboard. Press **PLAY** there to stop.

To play from a MIDI keyboard or sync a drum machine, press **SEQ**, then **SEL**. Choose which port and channel play the synth, then decide which instrument sets the tempo. [MIDI input and clock](outputs/Guide.md#midi-input-and-clock)

## Delay on one sound or the whole mix

A delay inside a branch repeats only that branch. A delay in the [master stack](https://schema-sound-1.vercel.app/Schema-FM1-Master.html) processes the full mix. Switching presets leaves the master effects running, so the delay can finish repeating notes from the previous preset.

[Control reference](outputs/Guide.md) · [Patch manager](https://schema-sound-1.vercel.app/Schema-FM1.html#patches) · [Firmware releases](https://github.com/domjancik/schema-fm1/releases) · [Build from source](DEVELOPMENT.md)

**Before installing**, back up your presets and settings. Schéma uses its own patch format and installing firmware can erase existing data.

Made by **domj (Dominik Jančík)** · [MIT license](LICENSE) · [Third-party notices](THIRD-PARTY.md)
