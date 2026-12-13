# Schéma Sound-1 presets

[Play the presets](https://schema-sound-1.vercel.app/Schema-FM1-Presets.html) · [Download all 23 patches](outputs/FM1-Preset-Set.zip) · [Back to Schéma Sound-1](README.md)

The preset player opens on Folded Brass. Choose a sound, hold a few notes and press **HOME** and turn **KNOB1–4** with M1–4 selected. Each knob shows its assignment as you turn it on v0.13.1. Press **EDIT** to inspect the patch. The slot numbers below identify the supplied set. Your own bank may contain different sounds.

## Four patches to take apart

### Folded Brass

**14 · One envelope, two destinations.** Hold **SEL** and turn **SELECT** to inspect L1, L2 and MIX. L1 has its mix level at zero. Its envelope still reaches the filter and oscillator in L2 through **Above**, which reads the layer before its mix level.

The envelope opens Cutoff from 29 to 77 while narrowing Width from 48 to 19. The two ranges run in opposite directions. Turn Macro 1 up to slow the attack, then hold a low note and add short high notes. Each new note gets its own sweep.

### Bowed Wire

**16 · Modulating a modulator.** Select Osc Width and press **Map** to open its LFO. Select Depth and press **Map** again. The ADSR here controls how much the pulse width moves. Macro 1 sets the attack of that envelope.

Turn Macro 1 up and stagger the notes of a chord. Listen for the oldest note to start moving first. **SEL + PLAY** returns to the parameter that owns the current stack.

### Pendulum Choir

**18 · Crossfading two layers.** A silent LFO in L1 raises the pulse oscillator’s level in L2 while lowering the filtered saw in L3. L3 reaches past L2 by setting Above’s Offset to 1. Try a chord all at once, then roll the same chord slowly. The crossfades start together in the first chord and at different times in the second.

### Reed and Rust

**21 · Mixing ring modulation with a clean signal.** Follow the two inputs of Add. One is a single oscillator. The other is a Multiply block fed by two oscillators. Turn Macro 1 all the way down to isolate the clean branch, then bring the multiplied branch back in. Only the second input’s level changes.

## Timing presets

[Open the timing simulator](outputs/Schema-FM1-Ripple.html) or [listen to all five sounds in order](outputs/FM1-Presets-22-26.wav). Download the HTML and open it locally in Chrome or Edge. Slots 22–26 require Schéma 0.12 or later on the FM-1.

### Ripple Triad

Hold **K**. The root sounds first, the fifth follows 144 ms later and the octave follows at 292 ms. The three meters follow one sounding voice. Drag the octave ahead of the fifth, then play again.

L1 contains an ADSR fed by a constant signal. Its mix level is zero. L2 contains three oscillators feeding Add. Each oscillator has its own Level stack, with **Above** feeding **Lag**. The three taps read the same envelope history, including the release. The oscillators themselves start together.

In play mode use **M2** for the root, **M3** for the fifth and **M4** for the octave. Each covers 0–1000 ms. Start with all three at zero, then raise M2 past M4 to put the root last. To inspect the routing in EDIT, select an oscillator’s Level and press **Map**. **SEL + PLAY** returns to Level. To change all three contours together, hold SEL and turn SELECT to L1, then edit the ADSR. In play mode Macro 1 controls its decay.

### Open Strings

A root, major third, fifth and octave each have a pluck envelope. The last three branches pass through Wait. Turn Macro 1 up before the next note to slow down the strum. A short tap still plays all four attacks. M2 changes all four pluck decays together. M3 brings out the octave. M4 lets short taps ring longer.

### Clockwork Reply

An FM strike gets four answers from a plucked fifth. Wait restarts that branch every eighth note. Turn Macro 1 up to make each answer quieter than the last. M2 moves between sixteenths, eighths and dotted eighths. M3 sets two to four repeats after the first reply. M4 sets reply level. Wait takes the new spacing on the next note.

### Late Bloom

Wait starts an LFO inside the filter’s Cutoff stack. Turn Macro 1 up, hold a note and add a harmony after the first filter starts moving. Each note gets a separate countdown. M2 controls the LFO rate once it starts.

### Glass Trail

The low tone follows L1 directly. The octave follows the same envelope through Lag with sixteenth-note feedback. Turn Macro 1 up to hear the envelope return several times. M2 switches between 32nds, sixteenths and eighths. M3 widens the pulses. Turn M4 down to isolate the echoes.

## Sound index

Each name links to the individual patch file. The columns follow the four knobs from left to right.

| Slot | Sound | M1 | M2 | M3 | M4 |
|---:|---|---|---|---|---|
| 4 | [Pocket Sub](outputs/FM1-Preset-Set/004-Pocket-Sub.json) | Filter cutoff on the two oscillators | Pulse width | Sub level | Release |
| 5 | [Tine Keys](outputs/FM1-Preset-Set/005-Tine-Keys.json) | FM index over the sine tone | Feedback | Sine body | Release |
| 6 | [Hollow Reed](outputs/FM1-Preset-Set/006-Hollow-Reed.json) | Pulse width of the lead oscillator | Cutoff | Octave | Attack |
| 7 | [Slow Brass](outputs/FM1-Preset-Set/007-Slow-Brass.json) | Filter cutoff across all three saws | Attack | Fifth | Release |
| 8 | [Glass Mallet](outputs/FM1-Preset-Set/008-Glass-Mallet.json) | FM index during the mallet strike | Feedback | Ring length | Release |
| 9 | [Drawbar Trio](outputs/FM1-Preset-Set/009-Drawbar-Trio.json) | Level of the highest oscillator | Octave | Fundamental | Release |
| 10 | [Copper String](outputs/FM1-Preset-Set/010-Copper-String.json) | Filter cutoff on the pluck | Resonance | Pluck length | Release |
| 11 | [Orbit PWM](outputs/FM1-Preset-Set/011-Orbit-PWM.json) | Rate of the LFO driving Width | Cutoff | Attack | Release |
| 12 | [Sideband Bell](outputs/FM1-Preset-Set/012-Sideband-Bell.json) | Level of the clean sine, decreasing as you turn up | Metal level | Ring length | Release |
| 13 | [Echo Fifth](outputs/FM1-Preset-Set/013-Echo-Fifth.json) | Delay mix after the envelope | Echo time | Feedback | Fifth |
| 14 | [Folded Brass](outputs/FM1-Preset-Set/014-Folded-Brass.json) | Attack of the shared filter and width envelope | Flare decay | Resonance | Release |
| 15 | [Felt and Hammer](outputs/FM1-Preset-Set/015-Felt-and-Hammer.json) | Decay of the FM hammer | Hammer bite | Felt sustain | Release |
| 16 | [Bowed Wire](outputs/FM1-Preset-Set/016-Bowed-Wire.json) | Time before the width modulation reaches full depth | Shimmer rate | Cutoff | Release |
| 17 | [Latchkey Organ](outputs/FM1-Preset-Set/017-Latchkey-Organ.json) | Level of the short upper note | Click length | Drawbar | Release |
| 18 | [Pendulum Choir](outputs/FM1-Preset-Set/018-Pendulum-Choir.json) | Rate of the crossfade between layers | Pulse width | Saw cutoff | Both tails |
| 19 | [Falling Porcelain](outputs/FM1-Preset-Set/019-Falling-Porcelain.json) | Decay of the envelope driving FM index | Feedback | Body decay | Release |
| 20 | [Velvet Steps](outputs/FM1-Preset-Set/020-Velvet-Steps.json) | Pulse width while velocity sets the stepping rate | Cutoff | Resonance | Release |
| 21 | [Reed and Rust](outputs/FM1-Preset-Set/021-Reed-and-Rust.json) | Level of the multiplied branch | Clean level | Attack | Release |
| 22 | [Ripple Triad](outputs/FM1-Preset-Set/022-Ripple-Triad.json) | Shared envelope decay | Root delay | Fifth delay | Octave delay |
| 23 | [Open Strings](outputs/FM1-Preset-Set/023-Open-Strings.json) | Strum spacing | Pluck length | Octave | All tails |
| 24 | [Clockwork Reply](outputs/FM1-Preset-Set/024-Clockwork-Reply.json) | Repeat decay | Reply division | Repeat count | Reply level |
| 25 | [Late Bloom](outputs/FM1-Preset-Set/025-Late-Bloom.json) | LFO start time | LFO rate | Resonance | Release |
| 26 | [Glass Trail](outputs/FM1-Preset-Set/026-Glass-Trail.json) | Envelope feedback | Echo division | Pulse length | Dry mix |

## Try a patch on the FM-1

Existing slots stay as saved when you update firmware. For the four-knob versions, select sounds under **Factory** in the patch manager. Choose FM-1 and **Same slots** or pick a free range with **Starting at**. Review the destinations and download the originals before writing. Reselect the saved preset to hear it.

Open the [USB patch manager](https://schema-sound-1.vercel.app/Schema-FM1.html#patches) in Chrome or Edge. Choose a factory sound or use **Import JSON** to open your own patches. **Load in simulator** lets you edit a copy in the browser.

On an FM-1 running Schéma, save any edits you want to keep first. **Audition on FM-1** replaces the current sound without writing a preset slot. To keep it, use **Overwrite saved slot** after backing up that slot. Each file contains a single sound. Sequences and master effects stay on the instrument.
