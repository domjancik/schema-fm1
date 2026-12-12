# Schéma Sound-1 control reference

## Play and edit

All 27 keys play at startup. MASTER sets output. OCT− and OCT+ shift by octaves within −4…+4. A key releases the note it actually started. GLO opens or closes audio stats without interrupting notes. Hold SEL and press GLO to silence voices and toggle mono/12-voice poly. MIDI notes are tracked by input port and channel. The oldest sounding voice gives way after free and releasing voices. Local keys transmit notes and poly pressure over USB and BLE. The MIDI control source uses the last pressure value.

- PRESET selects 1–128. ALGORITHM selects 1–32. SAVE stores the current patch bank and global settings in separate journal objects. Save before switching patches. Two writes are individually journaled, not atomic as a pair. A failed write is reported on screen. On a fresh 0.11.2 installation, slots 4–21 contain the 18 curated sounds, including Orbit PWM in slot 11. Other slots start as FM6 variations. An existing valid eight-slot bank takes precedence over the built-in sounds.
- SELECT switches macro banks 1–4 and 5–8. K1–4 adjust the four shown lanes. MIDI CC16–23 address those lanes. MIDI program change is zero based. CC64 sustains incoming notes. CC120/123 silence all voices. Pitch bend and channel pressure are shared. TRS is input only.
- In play mode FX opens the master grid. All voices feed one ordered chain of up to four stages. On the master grid, follow Track Mix downward to Master Out. The selected effect opens into dry and processed branches above their Mix block. In the simulator, click a stage on the enlarged live LCD to inspect it while the sequence plays. SELECT chooses a stage, ENV inserts, LFO deletes (deleting the last stage leaves it dry), and K4 moves it. K1 sets mix, K2 changes type, and K3 edits Time, Rate, Gain, Cutoff or Decay according to effect. With ARP active K3 selects the arp style. SAVE on the FX page stores global settings including the chain without writing a sound bank. PRESET and MIDI program changes release the old sound while the sequence clock, step position and master tails continue. Delay, Chorus and Reverb each claim one 8 KiB line, with two lines shared across the master. GLO shows reserved data/BSS and pool sizes, patch blocks, per-voice time FX slots, and master lines in use. The master grid shows its stage and delay-memory limits directly. ARP toggles held-key arpeggiation. K3 selects up, down, bounce, reverse bounce, outside in, inside out or random.
- SEQ toggles sequence editing. K1 sets 40–240 BPM, K2 selects one of 16 sequences. REC starts a new sequence, replacing its current contents in RAM. Enter up to 16 single notes, then REC again to stop. PLAY toggles looping. SAVE persists all sequences. Timing uses six MIDI clocks per step or the internal sixteenth-note clock. Start and Stop are supported. Losing external clock for 600 ms stops playback.

Master Delay covers 1.5–92.9 ms at full rate. Long Delay averages eight input samples per stored sample and interpolates the repeats, extending the same 8 KiB line to 11.6–743.0 ms. Its repeats have less high-frequency detail. The per-voice Delay block has a nominal tap of 0.4–185.0 ms. Each delay shows its tap time; interpolation adds a fraction of a millisecond. The master simulator example starts near 500 ms. These delays run in milliseconds independently of the transport.

In play mode press SEQ and turn K1 for the global internal tempo (40–240 BPM). K2 selects the sequence. The sequence page shows the internal BPM and whether internal or MIDI clock currently drives playback. SAVE persists tempo. Delay times, oscillator transpose and modulation rates display in ms, semitones and Hz. ADSR Attack and Release show the nominal full-scale ramp time; Decay shows the approximate exponential time constant toward Sustain.

Mapped blocks show one live value on the grid in play and edit. Selecting a mapped property gives it priority on that card. The edit footer shows the resolved value and mint ruler fill alongside the amber stored-value tick. A voice-local driver reads Idle between voices. Macro mappings remain readable at rest. The simulator's Orbit PWM example opens preset 11 at Osc Width. Hold K to hear and see the LFO sweep.

**Press EDIT** to enter routing. Press EDIT again or HOME to return. Transitions stop transport and release local notes, including outgoing note-offs. A held key must come up before it can trigger again. Incoming MIDI remains playable. In routing the bottom 12 chromatic keys are commands, the other 15 play. Index 0 is the leftmost F. The keyboard command labels are shown on the simulator keys. The LCD keeps the touching-card grid visible in both modes. In edit mode REC selects the child at the current input seam, PLAY the parent, and ARP / SEQ the previous / next sibling. A mint outline tracks selection. A three-column, four-row viewport follows it on larger patches. The bottom strip shows the selected property and its value.

| Key | Operation | Key | Operation |
|---|---|---|---|
| 0 | Insert below selection | 6 | Store branch |
| 1 | Add input at seam | 7 | Recall independent copy |
| 2 | Exchange, retaining compatible inputs | 8 / 9 | Move left / right |
| 3 / 4 | Mark branch / move to selected destination | 10 | Map selected property to a macro or driver stack |
| 5 | Delete leaf or promote only input | 11 | Undo or redo last structural edit or mapping assignment |

Turn SELECT clockwise to follow inputs from left to right, finishing each branch before its parent. At the output it wraps to the first source. Counterclockwise retraces the path. ALGORITHM chooses a block type. ENV and LFO shortcut those choices. K1 chooses a property, K2 edits its base value, K3 chooses an input position from zero through the input count. Hold SEL and turn K3 for the macro low endpoint. K4 sets the high endpoint. Values use a 0–100 scale. Reverse the endpoints for inverted control. Choose the macro lane with command 10, then reselect the field if needed. HOME returns to macro performance.

**Example** On the initial FM6 selection choose Add and press key 0. Choose Osc and press 1. The oscillator becomes the second input. Select Add and change A or B to balance them. Reordering carries the corresponding levels and mapping endpoints. To modulate a property, select it with KNOB1, press Map, turn SELECT to the source and press Map again.

## Motion on the LCD

Patches, note events and the numeric property readout update immediately. A 155 ms ease moves the ruler toward a new value. A 180 ms ease moves the viewport and briefly brightens the selected outline. Successive edits start the next ease from the current visual position. The 10 Hz signal capture is independent of the motion clock. Scope and icon strokes distribute coverage across adjacent RGB565 pixels.

Open outputs/Schema-FM1-Motion.html for a four-branch, five-row patch. Press SEQ three times to cross the horizontal viewport, then PLAY to navigate down. Turn KNOB2 while watching the numeric value and ruler. This demo is session-only. The regular simulator uses the same renderer. The WebAssembly frame tests run with node sim/test_motion.js after building the simulator.

## Live signal feedback

Amber bars on the cards show each block's peak absolute output across sounding voices, before the final voice gain and effects. The selected block's trace follows the first sounding voice. Audio uses 64 averaged points over about 10 ms, aligned to a rising zero crossing when available. LFO, MIDI and Macro show about 800 ms of unipolar history. FX in routing mode cycles full feedback, meters only and off. It keeps its effects function in play mode. Feedback defaults to full on boot.

Capture uses fixed-size buffers. The display checks for changes at 10 Hz and updates only changed meter strips and the scope between ordinary screen redraws. The host test compared 8,192 output samples exactly with feedback on and off. The browser test checked moving scope pixels, active meters and the two reduced-display modes. Real-time CPU and LCD transfer margins on hardware have not been measured.

## Routable effects

Open **Schema-FM1-Effects.html** and hold K while switching effects. In any patch, select the block to process, turn ALGORITHM to the desired effect and press Insert. Each effect has one audio input. KNOB1 selects its property and KNOB2 edits it. Every Mix control runs from dry (0) to wet (100). Effect properties support macros and attached driver stacks.

| Block | Controls besides Mix |
|---|---|
| Saturate | Drive, Output |
| Comp | Thresh, Ratio |
| Tremolo, Phaser, Chorus, Flanger | Rate, Depth |
| Delay | Time, Feedback |
| Reverb | Decay, Damping |

Chorus, Flanger, Delay and Reverb share two buffer slots per voice. Any two instances can appear in one patch, including two of the same type. The remaining effects and Filter use ordinary block slots. Delay reaches approximately 185 ms. Reverb uses a compact mono room with two diffusion stages. Effect tails follow voice release and stealing. Inserting an effect below ADSR lets it process the envelope's decay and release. The existing master FX also processes the summed voices.

## Map and property driver stacks

Open **Schema-FM1-Drivers.html** to play a pulse oscillator with two independent connections. A muted L1 feeds Osc Level through Above (10–95%). A local LFO feeds the same oscillator's Width (15–85%). The oscillator card labels both connections, and the property tabs mark attached stacks. Hold K or a right-hand note to play.

In EDIT, choose a property with KNOB1. Map opens its attached driver stack directly. Hold SEL (] in the simulator) to preview shortcuts for the selected property. Hold Map to change its source, including inside a driver. SEL + Map is a shortcut to the same chooser. For example, open Osc Width’s LFO, select Rate, and press SEL + Map to attach another driver. SEL + PLAY returns one level to the owning property. If the property has no attached stack, Map opens the source chooser. SELECT chooses Driver stack, Macro 1–8, or Unmapped. Press Map again to apply, or EDIT to cancel. Driver stack opens the existing attachment. For a new stack, ALGORITHM chooses its first block. On the owner, SEL + KNOB3 sets the low endpoint and KNOB4 sets the high endpoint. Replacing a stack with a macro or clearing it can be undone with Undo.

Each attachment consumes nodes from the existing 16-block patch pool. The control signal is clamped to 0–1 and mapped independently to each property's range. The old two-input Drive block was retired. The loader converts ordinary Drive wrappers with a fixed target and range. Unsupported legacy routings, including dynamically selected targets or endpoints, require editing in the older version.

## Layer stacks

A patch can have up to four ordered stacks. L1 is the top stack. Each has its own editable block tree and speaker mix level. The stacks share the keyboard, voices, macros and 16-block patch budget, including the Layers mixer and each Above block.

In EDIT, hold SEL and press SEQ to add a stack below the current one. The first addition keeps the original sound as L1. In Edit, the header shows MIX followed by each layer. Hold SEL and turn SELECT to move the highlight. Release SEL to edit the highlighted stack. In MIX, choose a layer level with KNOB1 and adjust it with KNOB2. At a stack root, Move left or Move right changes its order. SEL plus the Delete edit key removes the selected stack. Undo restores it. One stack must remain.

To use the nearest upper layer as a modulation source, hold Map on the receiving property. Turn SELECT one step left from Driver stack to Layer Above, then press Map. The editor opens the source layer. An existing mapping is replaced and the From/To range is preserved. Undo restores the previous mapping. Above reads the same voice's upper-layer signal before the mixer gain. Offset 0 reads the stack immediately above, 1 reads two stacks above, and a missing source gives zero. Reordering stacks changes which source an offset reaches. Drive clamps its input to 0–1 before mapping it to the range.

Open **Schema-FM1-Layers.html** for a playable example. L1 contains an LFO and its speaker mix is zero. L2 uses Above to drive Osc Level between 10 and 95, then applies ADSR. Hold a right-hand key to hear the change. The selected Above block shows FROM L1 on the device display. **Layer-Above.json** is the same patch for the patch manager. Layered patches require v0.4.0 or later. Back up patches before downgrading.

## Performance presets 14–21

Open `outputs/Schema-FM1-Presets.html` to audition eight patches, starting with Folded Brass. Use the sound picker or PRESET, play a right-hand key, and turn K1 in macro bank 1. Each patch has a playing suggestion beside the panel. The demo has its own browser storage. The complete importable set is in `outputs/FM1-Preset-Set.zip`. Extract an individual JSON for the patch manager. `outputs/FM1-Presets-14-21.wav` plays the eight additions in order.

## Offline browser instrument

Open outputs/Schema-FM1.html in desktop Chrome or Edge. No server, MIDI, microphone or device permissions are used. Click Enable audio or play a labeled key. The display zooms on click. Drag knobs vertically, scroll them, or focus one and use arrows. Shift multiplies steps by five. The Edit routing shortcut presses EDIT. The [ key does the same. The printed keyboard shortcuts change to command names for the leftmost octave. HOME returns to play. Escape and focus loss stop the transport and release notes. SAVE uses localStorage in the browser profile for that file, subject to browser settings. Moving or renaming the HTML may change the storage location.

The browser compiles the C app and the pinned fm1-base web host to a WASI reactor. The AudioWorklet runs it at 44.1 kHz. The stack monitor mirrors the actual 240 × 240 LCD pixels. Clicking a card in the monitor selects it in routing mode. Open outputs/Schema-FM1-Grid-Demo.html for a session-only example with two sources, Add, ADSR and Osc Level selected at 76. It ignores local presets and never saves over them. The web host simulates key presses at a fixed velocity and does not emulate finger pressure, radio links, flash hardware or board timing. The panel is an enhanced SVG from fm1-base. Fonts, notices and code are embedded. No browser component loads external assets.

To rebuild after make host, put Zig with wasm32-wasi support on PATH or set ZIG to its executable. Run python sim/build.py. A UI-only rebuild can reuse work/schema.wasm via python sim/build.py --pack. To run the end-to-end checks, install Python Playwright with Chromium or point BROWSER_EXE at a Chromium executable and run python sim/test_browser.py. The checks exercise the standalone file in a fresh profile, assert nonzero samples in the audio callback, exercise the graph and preset store, and reject HTTP requests. Hardware code is unchanged.

Hold EDIT for the two-row shortcut map. Touch a left-hand key to preview its action. Release EDIT to return. The right-hand keys still play. In the simulator, hold [ while clicking a key.

GLO shows audio stats while you play. DSP % is the smoothed hardware render load. AVG/VOICE % averages the measured render time per sounding voice over a quarter second, including its share of output processing. CAP shows the current adaptive polyphony limit. Mono plays one note. HW marks hardware-only measurements in the simulator. LATE counts missed DMA deadlines since boot, with + showing new misses since opening. MIX PEAK % measures the synth mix before the limiter, effects and MASTER. CLIP BLOCKS + counts render blocks that exceeded that limiter since opening. VOICES includes release tails. The browser has no FM-1 timing measurements. Hold SEL and press GLO for mono/poly.

Press GLO to see the running Schéma Sound-1 version beside AUDIO STATS. The simulator header and offline installer also show their firmware version.

## USB patch manager

Open the simulator in Chrome or Edge and expand **USB patch manager** below the instrument. The physical FM-1 needs Sound-1 v0.2.0 or later. Earlier firmware cannot export its unsaved patch. Installing firmware can lose data. No USB access is requested on page load.

1. Connect USB, then choose **Read current FM-1 patch**. This copies the live graph, macro values and FM algorithm into the clipboard without stopping notes, sending a program change or saving.
2. Choose **Load in simulator** to audition the copy, or **Export patch file** to download a portable JSON file. **Read simulator** and **Import patch** also populate the clipboard.
3. **Audition on FM-1** replaces only its live edit buffer and stops sounding notes. **Overwrite saved slot** writes the clipboard to the selected slot (1–128) without selecting it. Both require confirmation and verify the result by reading it back. Use **Read saved slot** before overwriting to make a backup. One patch file contains one preset. Global effects, sequences, calibration and the stored branch are outside the preset format.

USB SysEx v1 uses F0, then 7D 53 43 48 01, opcode, request ID, zero-based slot, optional data, a checksum that makes the body sum zero modulo 128, and F7. All fields are 7-bit. Commands 0–4 respectively identify, read live, read slot, apply live, and save slot. Replies add 32 to the opcode and insert a status byte after the slot. Status zero means success. Identify returns the current slot. A patch is 16 nodes of 22 bytes each, root, eight macro values and algorithm. Format and graph validity are checked before any mutation.
