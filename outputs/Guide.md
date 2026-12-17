# Schéma Sound-1 control reference

## Learn on the FM-1

Hold **GLO** and turn **K1** to open Practice. Choose one of 24 exercises with **SELECT** or jump four at a time with **ALGORITHM**. Press **PLAY** to begin. The prompt above the grid and the lit controls show what to do next. Stop playback, ARP or recording and close any picker or Map preview before starting.

Each exercise has its own temporary sound, patterns, tempo and master FX. When the prompts end, keep playing and editing freely. **HOME** gives you the full keyboard. **EDIT** returns to the grid. Saving is disabled. The preset dial is available in *Switch over a loop*. You can rehearse clock settings without sending or following MIDI clock.

Press **GLO** at any time to discard the exercise and return to your original patch, including unsaved edits, patterns and settings.

#### Pick something to try

- [Step sequencer](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-5) builds a riff with rests. Change its tempo, then retune the oscillator as the riff loops. In [Real-time recording](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-6), your first chord starts a three-beat take.
- [Build master FX](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-7) starts with a dry loop. Add delay and reverb, swap their order and stop the notes to hear the difference. [Free an FX buffer](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-9) shows how to bring an inactive effect back. [Switch over a loop](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-24) changes the sound while the delay keeps playing.
- [Drive from L1](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-8) turns the first layer into a silent LFO. Map it to the second oscillator’s level and set the range. [Share an envelope](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-22) uses one ADSR to open a filter and fade in an oscillator together.
- Try [mapping vibrato speed](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-13), [moving a branch](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-20), [playing with velocity](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-21) or [routing MIDI and clock](https://schema-sound-1.vercel.app/Schema-FM1.html#learn-19).

#### First sounds

Hold a right-hand note while you turn the highlighted knob. The lesson waits for the target and stops there even if you turn quickly.

- **Mix two oscillators** and **Play two layers** put the second oscillator an octave higher. Bring B or L2 down from 100 to 40 so the higher pitch sits under the first.
- **Sweep a filter** starts with Cutoff at 24. Set the envelope to 203 ms Attack and 20 Sustain. With a range of 10 to 90, the filter opens and settles at 26.
- **Map a macro** sets the cutoff range to 15–80. Turn Macro 1 from 30 to 85 to hear the saw brighten.

[Open Practice in the simulator](https://schema-sound-1.vercel.app/Schema-FM1.html#learn)

## Play and edit

All 27 keys play at startup. MASTER sets output. OCT− and OCT+ shift by octaves within −4…+4. A key releases the note it actually started. GLO opens or closes audio stats without interrupting notes. Hold SEL and press GLO to silence voices and toggle mono/12-voice poly. MIDI notes are tracked by input port and channel. The oldest sounding voice gives way after free and releasing voices. Local keys transmit notes and poly pressure over USB and BLE. The MIDI control source uses the last pressure value.

- PRESET selects 1–128. ALGORITHM selects 1–32. SAVE stores the current patch bank and global settings in separate journal objects. Save before switching patches. Two writes are individually journaled, not atomic as a pair. A failed write is reported on screen. On a fresh bank, slots 4–26 contain the 23 curated sounds, including Orbit PWM in slot 11. Other slots start as FM6 variations. An existing valid eight-slot bank takes precedence over the built-in sounds.
- Tap **SEL** on HOME for all eight macros on one screen. Turn K1 to K4 to play, SELECT to change banks and ALGORITHM to browse targets. An amber arrow shows an inverted range. EDIT jumps to the selected property. Tap SEL to close. SAVE here writes the patch. In this view K3 controls the macro even when ARP is on.
- SELECT switches macro banks 1–4 and 5–8. K1–4 adjust the four shown lanes. MIDI CC16–23 address those lanes. MIDI program change is zero based. CC64 sustains incoming notes. CC120 cuts sound and CC123 releases notes on the sending port and channel. Pitch bend and channel pressure are shared. TRS is input only.
- In play mode FX opens the master grid. All voices feed one ordered chain of up to four stages. On the master grid, follow Track Mix downward to Master Out. The selected effect opens into dry and processed branches above their Mix block. The line under the effect follows K3. The bar beside Mix follows K1. Audio and numeric values change immediately as the cards move. In the simulator, click a stage on the enlarged live LCD to inspect it while the sequence plays. SELECT chooses a stage, ENV inserts, LFO deletes (deleting the last stage leaves it dry), and K4 moves it. K1 sets mix, K2 changes type, and K3 edits Time, Rate, Gain, Cutoff or Decay according to effect. With ARP active K3 selects the arp style. SAVE on the FX page stores global settings including the chain without writing a sound bank. PRESET and MIDI program changes release the old sound while the sequence clock, step position and master tails continue. Delay, Long Delay, Chorus and Reverb share two 8 KiB buffers. If both are in use, K2 still selects the effect. Amber OFF means it passes dry audio and remembers your settings. Set an active time effect to 0% mix, replace it or delete it to activate the first waiting stage in grid order. GLO shows reserved data/BSS and pool sizes, patch blocks, per-voice time FX slots, and master lines in use. The master grid shows its stage and delay-memory limits directly. ARP toggles held-key arpeggiation. K3 selects up, down, bounce, reverse bounce, outside in, inside out or random.
- **SEQ** opens the 16-step grid. Each row is one beat. **KNOB1** sets global tempo (40–240 BPM) and **KNOB2** chooses a pattern (1–16). Pick an empty slot before recording to keep your current loop.
- **K3** chooses how to record the next take. Changing modes leaves existing patterns intact.
- **Step** — **REC** replaces the pattern. Each key adds a sixteenth. **ENV** inserts a rest, including before the first note or after the last one. **LFO** removes the last note or rest. The plus marks the next step. Press **REC** to finish or **PLAY** to loop. Entry ends after 16 steps.
- **Real** — **K4** sets the loop length from 1 to 16 sixteenths. Choose 8 for two beats or 16 for a bar of 4/4. Press **REC** to arm. Play to start, or press **ENV** to start with silence. With external MIDI clock the next clock pulse starts the take. Recording replaces the pattern when the clock starts. Tap **REC** again before the start to cancel.
- Play up to **32 notes** per real-time pattern, including chords. The grid labels the first attack in each cell. Mint lines show when notes start and how long they last. The counter shows notes used. At 32 you can finish held notes but new attacks are ignored. The loop repeats automatically at its end. **REC** stops early and **PLAY** restarts from the beginning. Either way the length stays fixed and the remaining time is silent. Notes held across the end are cut at the loop boundary.
- Press **SAVE** on SEQ after recording to store all 16 patterns, tempo, recording mode and length without overwriting the sound.
- **PLAY** starts or stops a loop in play mode. **EDIT** and **HOME** keep the loop running. In EDIT, PLAY still navigates to the parent block. Press HOME then PLAY to stop. In Auto, MIDI clock takes over tempo at six pulses per step. The screen shows the incoming BPM. MIDI Stop or 600 ms without external clock stops playback.

Master Delay covers 1.5–92.9 ms at full rate. Long Delay averages eight input samples per stored sample and interpolates the repeats, extending the same 8 KiB line to 11.6–743.0 ms. Its repeats have less high-frequency detail. The per-voice Delay block has a nominal tap of 0.4–185.0 ms. Each delay shows its tap time; interpolation adds a fraction of a millisecond. The master simulator example starts near 500 ms. These delays run in milliseconds independently of the transport.

In play mode press SEQ and turn K1 for the global internal tempo (40–240 BPM). K2 selects the sequence. The sequence page shows the active BPM and whether internal or MIDI clock currently drives playback. SAVE persists tempo. Delay times, oscillator transpose and modulation rates display in ms, semitones and Hz. ADSR Attack and Release show the nominal full-scale ramp time; Decay shows the approximate exponential time constant toward Sustain.

Mapped blocks show one live value on the grid in play and edit. Selecting a mapped property gives it priority on that card. The edit footer shows the resolved value and mint ruler fill alongside the amber stored-value tick. A voice-local driver reads Idle between voices. Macro mappings remain readable at rest. The simulator's Orbit PWM example opens preset 11 at Osc Width. Hold K to hear and see the LFO sweep.

**Press EDIT** to enter routing. Press EDIT again or HOME to return. Changing modes releases local notes and ends recording or arpeggiation. Sequence playback continues. A held key must come up before it can trigger again. Incoming MIDI remains playable. In routing the bottom 12 chromatic keys are commands, the other 15 play. Index 0 is the leftmost F. The keyboard command labels are shown on the simulator keys. The LCD keeps the touching-card grid visible in both modes. In edit mode REC selects the child at the current input seam, PLAY the parent, and ARP / SEQ the previous / next sibling. A mint outline tracks selection. A three-column, four-row viewport follows it on larger patches. The bottom strip shows the selected property and its value.

In EDIT, Insert, Input, Exchange and Map glow at medium brightness. Supporting commands are dim. Pressed keys light fully. Mark stays bright while a branch is marked and Move rises to medium. In a picker, only the confirmation key stays bright. Hold SEL to isolate Map and Delete. Returning to play clears all command lights.

| Key | Operation | Key | Operation |
|---|---|---|---|
| 0 | Insert below selection | 6 | Store branch |
| 1 | Add input at seam | 7 | Recall independent copy |
| 2 | Exchange, retaining compatible inputs | 8 / 9 | Move left / right |
| 3 / 4 | Mark branch / move to selected destination | 10 | Map selected property to a macro or driver stack |
| 5 | Delete leaf or promote only input | 11 | Undo or redo last structural edit or mapping assignment |

Turn SELECT clockwise to follow inputs from left to right, finishing each branch before its parent. At the output it wraps to the first source. Counterclockwise retraces the path.

Press Insert, Input or Exchange to preview a block in the grid. SELECT scrolls through compatible blocks. ALGORITHM jumps between Create, Modify and Combine. KNOB1 jumps between groups, including Tone, Modulation and Space under Modify. Play the right keys to audition. Press the same command again to apply, or EDIT to cancel. Outside the picker, ALGORITHM moves the insertion point. ENV and LFO still offer quick choices.

K1 chooses a property, K2 edits its base value, ALGORITHM alternates between gaps and the bases of existing input branches. At a gap, Input adds a sibling. Under an existing branch, Input or Insert wraps that branch just above its parent, preserving its mix level and drivers. In the simulator, clicking a join on the selected block also targets that branch. The picker previews the connection. Press the same key to apply or EDIT to cancel. Full parents skip the gaps. Turn past either end to return to Insert below the selected parent. Move and Recall use gaps. On a mapped property, K3 sets From and K4 sets To. Hold SEL for cents on Osc Tune. Reverse the endpoints for inverted control. Choose the macro lane with command 10, then reselect the field if needed. HOME returns to macro performance.

**Example** On the initial FM6 selection choose Add and press key 0. Choose Osc and press 1. The oscillator becomes the second input. Select Add and change A or B to balance them. Reordering carries the corresponding levels and mapping endpoints. To modulate a property, select it with KNOB1, press Map, turn SELECT to the source and press Map again.

## MIDI input and clock

Press **SEQ**, then tap **SEL**. Tap **SEL** again to return to the pattern. Press **SAVE** on either page to remember your settings.

| Control | Setting | Choices |
| --- | --- | --- |
| KNOB1 | Input port | All, USB, BLE, TRS, Off |
| KNOB2 | Input channel | Omni or 1–16 |
| KNOB3 | Clock source | Auto, Internal, USB, BLE, TRS |
| KNOB4 | Clock output | Off, USB, BLE, USB + BLE |

**Play from another keyboard.** Choose its input and channel. Omni accepts all 16 channels. Step records incoming pitches in order. Real records note timing, key releases and velocity. CC, pitch bend, sustain, aftertouch and program changes work live and are not recorded. Pressure and pitch bend are shared across voices. Changing input or channel clears held MIDI notes. Input Off still lets an external clock run your pattern.

**Follow a drum machine.** Select its clock port with KNOB3. Auto follows the first active clock and uses internal tempo when no external clock is present. A fixed external source waits for that port. Start begins at step one on the next clock. Continue resumes the saved position. Song Position Pointer counts sixteenths from zero. Stop or a clock gap over 600 ms stops playback. One beat takes 24 pulses.

**Lead from the FM-1.** Choose a destination with KNOB4. This sets the source to Internal. Set tempo on SEQ with KNOB1 and press PLAY to send Start and clock. Press PLAY again to send Stop. An empty pattern sends clock alone. ARP can also lead. Selecting Auto or an external source turns clock output off. Changing clock routes stops the running transport. The FM-1 sends its own clock while running and never echoes incoming clock. TRS is input only.

**In the simulator**, open **MIDI input & clock**, connect and select your browser ports. They appear as USB to the simulated FM-1. The browser sends only transport and clock to the selected output. Switch to the simulator tab before starting playback. Leaving the window stops local playback.

## Motion on the LCD

Patches, note events and the numeric property readout update immediately. A 155 ms ease moves the ruler toward a new value. A 180 ms ease moves the viewport and briefly brightens the selected outline. Successive edits start the next ease from the current visual position. The 10 Hz signal capture is independent of the motion clock. Scope and icon strokes distribute coverage across adjacent RGB565 pixels.

Open outputs/Schema-FM1-Motion.html for a four-branch, five-row patch. Press SEQ three times to cross the horizontal viewport, then PLAY to navigate down. Turn KNOB2 while watching the numeric value and ruler. This demo is session-only. The regular simulator uses the same renderer. The WebAssembly frame tests run with node sim/test_motion.js after building the simulator.

## Live signal feedback

Amber bars on the cards show each block's peak absolute output across sounding voices, before the final voice gain and effects. The selected block's trace follows the first sounding voice. Audio uses 64 averaged points over about 10 ms, aligned to a rising zero crossing when available. LFO, MIDI and Macro show about 800 ms of unipolar history. FX in routing mode cycles full feedback, meters only and off. It keeps its effects function in play mode. Feedback defaults to full on boot.

Capture uses fixed-size buffers. The display checks for changes at 10 Hz and updates only changed meter strips and the scope between ordinary screen redraws. The host test compared 8,192 output samples exactly with feedback on and off. The browser test checked moving scope pixels, active meters and the two reduced-display modes. Real-time CPU and LCD transfer margins on hardware have not been measured.

## Routable effects

Open **Schema-FM1-Effects.html** and hold K while switching effects. In any patch, select the block to process, press Insert, use KNOB1 to choose a group and SELECT to preview an effect. Press Insert again to apply. Each effect has one audio input. KNOB1 selects its property and KNOB2 edits it. Every Mix control runs from dry (0) to wet (100). Effect properties support macros and attached driver stacks.

| Block | Controls besides Mix |
|---|---|
| Saturate | Drive, Output |
| Comp | Thresh, Ratio |
| Tremolo, Phaser, Chorus, Flanger | Rate, Depth |
| Delay | Time, Feedback |
| Reverb | Decay, Damping |

Chorus, Flanger, Delay and Reverb share two buffer slots per voice. Any two instances can appear in one patch, including two of the same type. The remaining effects and Filter use ordinary block slots. Delay reaches approximately 185 ms. Reverb uses a compact mono room with two diffusion stages. Effect tails follow voice release and stealing. Inserting an effect below ADSR lets it process the envelope's decay and release. The existing master FX also processes the summed voices.

## Fine tuning and relative modulation

[Seven Saws](https://schema-sound-1.vercel.app/Schema-FM1.html#supersaw) opens on a detuned saw. HOME gives you M1 spread, M2 filter cutoff, M3 attack and M4 release. The example stays in its own browser session.

In EDIT, select Osc and choose **Tune** with K1. **K2** moves the base pitch in semitones across four octaves either way. Hold **SEL** (the right bracket key in the simulator) to move in cents. **K3** and **K4** change the mapping endpoints in the same units. To set a range of −250 to +250 cents, set From and To to −2.50 and 2.50 st.

Press **Map** on a macro mapping or hold it on a driver. Turn **SELECT** for the source. **K1** chooses Absolute or Relative. Absolute replaces the manual value. Relative adds a signed offset around it. Switching modes starts a new range. On Tune, Relative starts at ±12 cents. Other properties start at ±25 on their 0–100 scale. The result stays within the property limits.

For Tune, **K2** in Map chooses Continuous, Semitone or Octave. Quantization applies to the offset in Relative mode, so a detuned base stays detuned. Turn **K3** and **K4** for From and To. **Map** applies and **EDIT** cancels. For a subtle vibrato, select Driver stack, choose Relative and Continuous, and use an LFO. The amber line marks the base pitch and mint follows the result.

Earlier patches retain their original pitch rounding. Fine tuning and relative mappings require firmware 0.16.0 or newer. Back up before downgrading. Older firmware may reject a bank containing these mappings.

## Map and property driver stacks

**[Try an ADSR on Filter Cutoff](https://schema-sound-1.vercel.app/Schema-FM1.html#cutoff).** Hold a right-hand key. The saw brightens as Cutoff climbs from 9 to 89, then settles near 28. Press Map to edit the envelope. To build this on an unmapped Cutoff, select Cutoff in EDIT, tap ENV, press Map, choose Driver stack and press Map again. Leave the ADSR input empty to generate an envelope per note. Connecting an input makes ADSR multiply that signal by the envelope. Press Map to return to Cutoff and use K3 and K4 to set the range.

Open **Schema-FM1-Drivers.html** to play a pulse oscillator with two independent connections. A muted L1 feeds Osc Level through Above (10–95%). A local LFO feeds the same oscillator's Width (15–85%). The oscillator card labels both connections, and the property tabs mark attached stacks. Hold K or a right-hand note to play.

In EDIT, choose a property with KNOB1. Map opens its attached driver stack directly. Hold SEL (] in the simulator) to preview shortcuts for the selected property. Hold Map to change its source, including inside a driver. SEL + Map is a shortcut to the same chooser. For example, open Osc Width’s LFO, select Rate, and press SEL + Map to attach another driver. SEL + PLAY returns one level to the owning property. If the property has no attached stack, Map opens the source chooser. SELECT chooses Driver stack, Macro 1–8, or Unmapped. Press Map again to apply, or EDIT to cancel. Driver stack opens the existing attachment. Use Exchange to change the source block inside a stack. On the owner, KNOB3 sets From and KNOB4 sets To. Replacing a stack with a macro or clearing it can be undone with Undo.

Each attachment consumes nodes from the existing 16-block patch pool. The control signal is clamped to 0–1 and mapped independently to each property's range. The old two-input Drive block was retired. The loader converts ordinary Drive wrappers with a fixed target and range. Unsupported legacy routings, including dynamically selected targets or endpoints, require editing in the older version.

## Layer stacks

A patch can have up to four ordered stacks. L1 is the top stack. Each has its own editable block tree and speaker mix level. The stacks share the keyboard, voices, macros and 16-block patch budget, including the Layers mixer and each Above block.

In EDIT, hold SEL and press SEQ to add a stack below the current one. The first addition keeps the original sound as L1. In Edit, the header shows MIX followed by each layer. Hold SEL and turn SELECT to move the highlight. Release SEL to edit the highlighted stack. In MIX, choose a layer level with KNOB1 and adjust it with KNOB2. At a stack root, Move left or Move right changes its order. SEL plus the Delete edit key removes the selected stack. Undo restores it. One stack must remain.

To use the nearest upper layer as a modulation source, hold Map on the receiving property. Turn SELECT one step left from Driver stack to Layer Above, then press Map. The editor opens the source layer. An existing mapping is replaced and the From/To range is preserved. Undo restores the previous mapping. Above reads the same voice's upper-layer signal before the mixer gain. Offset 0 reads the stack immediately above, 1 reads two stacks above, and a missing source gives zero. Reordering stacks changes which source an offset reaches. Drive clamps its input to 0–1 before mapping it to the range.

Open **Schema-FM1-Layers.html** for a playable example. L1 contains an LFO and its speaker mix is zero. L2 uses Above to drive Osc Level between 10 and 95, then applies ADSR. Hold a right-hand key to hear the change. The selected Above block shows FROM L1 on the device display. **Layer-Above.json** is the same patch for the patch manager. Layered patches require v0.4.0 or later. Back up patches before downgrading.

## Timing

Press Insert and choose **Modify → Timing**. SELECT switches between **Lag**, **Wait** and **Glide**. Press Insert again to apply. The ordinary audio **Delay** lives under Space.

- **Lag** stores a control signal in the range 0–100%. Feed it a layer with Above, an envelope, MIDI, a macro or another control stack. Time slides the read position. Feed returns some of the delayed signal to the input. Mix blends the current and delayed values. Use audio Delay for audio waveforms.
- **Glide** slides the Osc and FM6 blocks in its input from the previous note to the new pitch. Place it below one oscillator to slide just that oscillator, or below Add for the whole group. Amount sets the fraction of the interval. Time and Sync are sampled at the start of each slide. Each MIDI port and channel, the keyboard and the sequencer have separate note histories. The first note plays directly. Put Wait below Glide to delay the slide too. [Try two oscillators](Schema-FM1.html#glide).
- **Wait** starts the input stack later. Put Wait below an oscillator and its ADSR to delay both the attack and key release. Put it below an LFO to start its motion later. Repeat sets zero to four extra starts at the same spacing. Decay reduces each successive start. Repeats restart the branch and never overlap on one voice. Intervals under 128 audio frames (about 3 ms) disable repeats.
- **Time** covers 0–1000 ms in Free mode. **Sync** replaces Time with a 32nd, 16th, eighth or dotted eighth at the SEQ tempo. Incoming MIDI clock updates the tempo estimate every half beat. Wait takes its timing when the note starts. Lag follows changes live.
- Up to four Lag blocks fit in a patch. Above taps reading the same layer share one history per voice when Feed is zero and unmapped. A feedback tap needs a private history. Each history stores 256 eight-bit samples at about 172 Hz and interpolates between samples. Very short changes can fall between samples. Four lines for each of 12 voices reserve 12 KiB in the buffer pool. Wait and Glide use no waveform buffer. None of these blocks consumes an audio Delay slot.
- Retriggering a note replaces its previous voice. A stolen voice loses its pending starts and echoes. The output envelope and voice release still limit audible tails.

## Presets

[Explore the 23 patches, their macro assignments and example signal chains](../PRESETS.md).

## Offline browser instrument

Open outputs/Schema-FM1.html in desktop Chrome or Edge. No server, MIDI, microphone or device permissions are used. Click Enable audio or play a labeled key. The display zooms on click. Drag knobs vertically, scroll them, or focus one and use arrows. Shift multiplies steps by five. The Edit routing shortcut presses EDIT. The [ key does the same. The printed keyboard shortcuts change to command names for the leftmost octave. HOME returns to play. Escape and focus loss stop the transport and release notes. SAVE uses localStorage in the browser profile for that file, subject to browser settings. Moving or renaming the HTML may change the storage location.

The browser compiles the C app and the pinned fm1-base web host to a WASI reactor. The AudioWorklet runs it at 44.1 kHz. The stack monitor mirrors the actual 240 × 240 LCD pixels. Clicking a card in the monitor selects it in routing mode. Open outputs/Schema-FM1-Grid-Demo.html for a session-only example with two sources, Add, ADSR and Osc Level selected at 76. It ignores local presets and never saves over them. The web host simulates key presses at a fixed velocity and does not emulate finger pressure, radio links, flash hardware or board timing. The panel is an enhanced SVG from fm1-base. Fonts, notices and code are embedded. No browser component loads external assets.

To rebuild after make host, put Zig with wasm32-wasi support on PATH or set ZIG to its executable. Run make release to build both targets. A UI-only rebuild can reuse work/schema.wasm via python sim/build.py --pack. To run the end-to-end checks, install Python Playwright with Chromium or point BROWSER_EXE at a Chromium executable and run python sim/test_browser.py. The checks exercise the standalone file in a fresh profile, assert nonzero samples in the audio callback, exercise the graph and preset store, and reject HTTP requests. Hardware code is unchanged.

Hold EDIT for the two-row shortcut map. Touch a left-hand key to preview its action. Release EDIT to return. The right-hand keys still play. In the simulator, hold [ while clicking a key.

GLO shows audio stats while you play. DSP % is the smoothed hardware render load. AVG/VOICE % averages the measured render time per sounding voice over a quarter second, including its share of output processing. CAP shows the current adaptive polyphony limit. Mono plays one note. HW marks hardware-only measurements in the simulator. LATE counts missed DMA deadlines since boot, with + showing new misses since opening. MIX PEAK % measures the synth mix before the limiter, effects and MASTER. CLIP BLOCKS + counts render blocks that exceeded that limiter since opening. VOICES includes release tails. The browser has no FM-1 timing measurements. Hold SEL and press GLO for mono/poly.

Press GLO to see the running Schéma Sound-1 version beside AUDIO STATS. The simulator header and offline installer also show their firmware version.

## USB patch manager

Open [Patches](Schema-FM1.html#patches) in Chrome or Edge. Search the factory sounds by slot, name or block. Click a row to see the stack and eight macro positions. **Play** renders a short phrase locally without touching the live patch or requesting USB access.

**Back up a bank.** Choose **Connect USB** with one Schéma FM-1 connected. Choose **FM-1 → Read bank**, clear the search field, then **Select visible → Export bank**. Check that the count is 128. The JSON stores the saved patches and their slot numbers. Use **Read current FM-1 patch → Export patch** separately to keep unsaved edits. A patch contains the graph, macros and FM algorithm. Sequences, master effects, calibration and stored branches stay on the device.

**Copy or restore sounds.** Choose Factory, Simulator, FM-1 or **Import JSON**. Import accepts a bank or multiple individual patch files. Check rows to select sounds, or Shift-click a second checkbox to select a range. Filtering keeps earlier selections. Choose the destination and keep the original slots or copy consecutively from a start number. **Review transfer** shows which sounds will change. Download the originals, then confirm the write. Each changed slot is read back before the next write. Stopping leaves completed slots in place. To undo, import the originals and choose **Same slots**.

**Try one sound.** Load in simulator or Audition on FM-1 replaces the live sound after confirmation. Saved slots stay intact. Overwrite saved slot writes just the inspected sound to the numbered FM-1 slot. The USB protocol requires Schéma v0.2.0 or newer. Use matching firmware for newer blocks.

USB SysEx v1 uses F0, then 7D 53 43 48 01, opcode, request ID, zero-based slot, optional data, a checksum that makes the body sum zero modulo 128, and F7. All fields are 7-bit. Commands 0–4 respectively identify, read live, read slot, apply live, and save slot. Replies add 32 to the opcode and insert a status byte after the slot. Status zero means success. Identify returns the current slot. A patch is 16 nodes of 22 bytes each, root, eight macro values and algorithm. Format and graph validity are checked before any mutation.
