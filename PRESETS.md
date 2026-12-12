# Schéma Sound-1 presets

[Play the presets](https://schema-sound-1.vercel.app/Schema-FM1-Presets.html) · [Download all 18 patches](outputs/FM1-Preset-Set.zip) · [Back to Schéma Sound-1](README.md)

The preset player opens on Folded Brass. Choose a sound, hold a few notes and turn **KNOB1** in the first macro bank. Press **EDIT** to inspect the patch. The slot numbers below identify the supplied set. Your own bank may contain different sounds.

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

## Sound index

Each name links to the individual patch file. The last column shows what Macro 1 changes in the patch.

| Slot | Sound | Macro 1 |
|---:|---|---|
| 4 | [Pocket Sub](outputs/FM1-Preset-Set/004-Pocket-Sub.json) | Filter cutoff on the two oscillators |
| 5 | [Tine Keys](outputs/FM1-Preset-Set/005-Tine-Keys.json) | FM index over the sine tone |
| 6 | [Hollow Reed](outputs/FM1-Preset-Set/006-Hollow-Reed.json) | Pulse width of the lead oscillator |
| 7 | [Slow Brass](outputs/FM1-Preset-Set/007-Slow-Brass.json) | Filter cutoff across all three saws |
| 8 | [Glass Mallet](outputs/FM1-Preset-Set/008-Glass-Mallet.json) | FM index during the mallet strike |
| 9 | [Drawbar Trio](outputs/FM1-Preset-Set/009-Drawbar-Trio.json) | Level of the highest oscillator |
| 10 | [Copper String](outputs/FM1-Preset-Set/010-Copper-String.json) | Filter cutoff on the pluck |
| 11 | [Orbit PWM](outputs/FM1-Preset-Set/011-Orbit-PWM.json) | Rate of the LFO driving Width |
| 12 | [Sideband Bell](outputs/FM1-Preset-Set/012-Sideband-Bell.json) | Level of the clean sine, decreasing as you turn up |
| 13 | [Echo Fifth](outputs/FM1-Preset-Set/013-Echo-Fifth.json) | Delay mix after the envelope |
| 14 | [Folded Brass](outputs/FM1-Preset-Set/014-Folded-Brass.json) | Attack of the shared filter and width envelope |
| 15 | [Felt and Hammer](outputs/FM1-Preset-Set/015-Felt-and-Hammer.json) | Decay of the FM hammer |
| 16 | [Bowed Wire](outputs/FM1-Preset-Set/016-Bowed-Wire.json) | Time before the width modulation reaches full depth |
| 17 | [Latchkey Organ](outputs/FM1-Preset-Set/017-Latchkey-Organ.json) | Level of the short upper note |
| 18 | [Pendulum Choir](outputs/FM1-Preset-Set/018-Pendulum-Choir.json) | Rate of the crossfade between layers |
| 19 | [Falling Porcelain](outputs/FM1-Preset-Set/019-Falling-Porcelain.json) | Decay of the envelope driving FM index |
| 20 | [Velvet Steps](outputs/FM1-Preset-Set/020-Velvet-Steps.json) | Pulse width while velocity sets the stepping rate |
| 21 | [Reed and Rust](outputs/FM1-Preset-Set/021-Reed-and-Rust.json) | Level of the multiplied branch |

## Try a patch on the FM-1

Open the [USB patch manager](https://schema-sound-1.vercel.app/Schema-FM1.html) in Chrome or Edge. Choose **Import patch** and select a JSON file from the extracted set. **Load in simulator** lets you edit a copy in the browser.

On an FM-1 running Schéma, save any edits you want to keep first. **Audition on FM-1** replaces the current sound without writing a preset slot. To keep it, use **Overwrite saved slot** after backing up that slot. Each file contains a single sound. Sequences and master effects stay on the instrument.
