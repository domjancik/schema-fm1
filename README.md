# Schéma Sound-1

FM-1 firmware by **domj (Dominik Jančík)**. [Product site and simulator](https://schema-sound-1.vercel.app/) · [Hardware-tested release](https://github.com/domjancik/schema-fm1/releases/tag/v0.11.1) · [MIT licence](LICENSE) · [Third-party notices](THIRD-PARTY.md)

| Patch routing | Orbit PWM · live Width | Master FX |
|:---:|:---:|:---:|
| ![Touching blocks in the FM-1 patch editor](outputs/Grid-240.png) | ![Oscillator Width driven by an LFO, with its live value and waveform](outputs/Orbit-PWM-live.png) | ![Dry and delay branches joining at the master Mix block](outputs/Master-FX-grid.png) |

For the M-VAVE FM-1 pocket synth. **Experimental hardware build.** On one physical FM-1, Schéma 0.11.1 installed from stock V15 and CHIMERA Vocal 1.1.1, and stock V15 installed over Schéma. Each firmware answered over USB after reboot. The restored bank matched all 128 backed-up slots. Physical audio remains unverified in this run. [Hardware test record](outputs/FM1-Hub-hardware-test.md)

The offline simulator includes an **Install on USB FM-1** link for Chrome or Edge. Keep the simulator and installer HTML files together. Installation replaces firmware and can erase data. No programmer, updater command, device probe or device connection is part of the build or tests. The project uses a new storage layout. Running it could overwrite stock settings or patches. A valid package checksum cannot establish hardware compatibility.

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

## Design and evidence

- [M-VAVE FM-1 product](https://www.m-vave.com/product?id=fm-1) and [manual mirror](https://manuals.plus/m/fbfd58f97d8088ec866655cbf6c4498e6c0a2455831fbcc9a476e7b039047404) describe a 27-key, six-operator FM instrument with 128 presets, 32 algorithms, up to 12 voices, effects, arpeggiator and sequencer. These are product specifications.
- [FM-1 developer wiki](https://fm1-dev.github.io/wiki/) and [hardware research](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) identify the JieLi AC791N / WL82 and 1 MiB SPI flash. [Clipper hardware notes](https://github.com/isod89/clipper-fm1) report both Puya and UC25HQ80 flash variants. None of these sources identifies the user's individual unit.
- [fm1-base at bdbd541](https://github.com/charlesvestal/fm1-base/tree/bdbd5411803d821b5ce615345f6d2c5569b68589) supplies the runtime, fonts, touch processing, USB audio both ways, USB/TRS/BLE MIDI, storage, simulator and packaging. Its include/plat.h defines the 14 buttons, seven encoders, MASTER, F3–G5 index order and LED controls. The LCD is 240 × 240. Its [Felucca BSP](https://github.com/hugelton/felucca-bsp/tree/eb01a61b0a0fb0a356aadd34838ae6f215f1654b) owns register access. The Linux JieLi pi32v2 compiler is pinned to 20260730.1. Three SDK inputs come from AC79NN_SDK_V1.2.1_2023-12-13 at d179b4484759423312073f5fbb232501aa491047. See tools/toolchain.lock and tools/fm1pkg_make.py in fm1-base. The FWSC wraps a JieLi container with product markers, a flash image and an OTA loader. FM-1_8400 is a local development ID without a vendor allocation.
- The local Schéma Sound 0.1.18 README, AudioStack.h, SchemaAudioStack.cpp and graph_test.cpp were read as design references. This standalone C11 port uses one 16-block tree, four ordered children per combiner, transactional graph edits, eight macro lanes and one global stored branch. No MPC SDK or runtime dependency. Create offers FM6, oscillator, LFO, MIDI and macro. Modify offers gain, ADSR and filter. Combine offers weighted Add and sample-wise Multiply. Graphs are validated before recall. Empty processor inputs can be filled later. Sound's sample banks, stereo panning, scope, recipes and project formats are omitted.
- Audio is mono copied to stereo, 44.1 kHz, 128 frames per interrupt. FM6 uses six sine operators. Five chain breaks define 32 custom routings with shared ratio, depth, feedback and decay. External input replaces the first feedback path. These are approximations. Stock DX7 topology, operator envelopes, patches, SysEx, editor compatibility, exact FX and arp behavior are unimplemented. There is no imported factory content. Radio pairing, USB enumeration, analog output, speaker muting, physical pressure calibration, flash revision, bootloader acceptance, power-loss recovery and worst-case audio timing require hardware validation. The screen-reader URL is intentionally inert. The repository root contains the Firmware Hub card metadata.
- Storage uses sixteen bank objects of eight patches in the platform data area starting at 0x97000. Panel and BLE retain the template locations. Global settings use 0xFC000. Do not assume stock data will survive. Platform and SDK components retain upstream terms. See fm1-base LICENSING.md, NOTICE and the BSP licences before distribution.

## Reproduce locally

From the repository root under Linux x86-64 or Ubuntu in WSL, use `make test` with a C11 compiler alone or `make sanitize` with GCC sanitizers. For the full build this workspace already has the dependencies in ignored work/. To prepare a fresh checkout with git, make, gcc, Python 3.11+, uv, curl and tar, run

```sh
git clone --no-checkout https://github.com/charlesvestal/fm1-base work/fm1-base
git -C work/fm1-base -c core.autocrlf=false checkout --detach bdbd5411803d821b5ce615345f6d2c5569b68589
git -C work/fm1-base submodule update --init
(cd work/fm1-base && bash tools/setup_toolchain.sh --only jieli,ac79-sdk,python)
make verify
```

The current local build used Python 3.12 and Pillow 13.0.0 in work/python. The Makefile also detects the upstream virtual environment. Use LF line endings for shell scripts and lockfiles. `make host` runs the simulator script panel.txt and writes LCD snapshots to work/. To test another session, copy panel.txt into work/, edit its button, turn, key, MIDI and wait commands, then run `app/build/host/schema_host work/session.txt work`. Each invocation is simulated in memory. `make target` builds app/build/schema.fwsc and checks its identity, directory, entry bounds and CRCs. app/ir.py passes LLVM IR unchanged so the pinned build captures optimized IR for its stack checker. The two recursive traversals are bounded by the 16-node tree.

## Verification · 11 December 2026

`make verify` passed optimized C11 tests, ASan/UBSan, 10,000 graph edit attempts per run, 37 simulator expectations and the target build. Simulated time was 43.59 seconds. Screens were inspected. The package checker rejected five deliberately corrupted in-memory copies. Warnings concern upstream unused variables, signedness and missing public release metadata.

| Resource | Used | Budget |
|---|---:|---:|
| Application image | 150,792 B | 581,564 B |
| RAM code | 3,752 B | 32,768 B |
| Data and BSS | 55,780 B | 98,304 B |
| Pool | 115,524 B | 344,064 B |
| Main stack, static estimate | 2,972 B | 24,320 B |
| Interrupt stack, static estimate | 2,980 B | 7,936 B |

FWSC size 616,895 bytes. SHA-256 `5a4ba94364e6904afb15a6c82d66b29291851f1afdbacbf7d51acbe895d20b89`. These checks establish a local build and simulator result only.

## Offline browser instrument

Open outputs/Schema-FM1.html in desktop Chrome or Edge. No server, MIDI, microphone or device permissions are used. Click Enable audio or play a labeled key. The display zooms on click. Drag knobs vertically, scroll them, or focus one and use arrows. Shift multiplies steps by five. The Edit routing shortcut presses EDIT. The [ key does the same. The printed keyboard shortcuts change to command names for the leftmost octave. HOME returns to play. Escape and focus loss stop the transport and release notes. SAVE uses localStorage in the browser profile for that file, subject to browser settings. Moving or renaming the HTML may change the storage location.

The browser compiles the C app and the pinned fm1-base web host to a WASI reactor. The AudioWorklet runs it at 44.1 kHz. The stack monitor mirrors the actual 240 × 240 LCD pixels. Clicking a card in the monitor selects it in routing mode. Open outputs/Schema-FM1-Grid-Demo.html for a session-only example with two sources, Add, ADSR and Osc Level selected at 76. It ignores local presets and never saves over them. The web host simulates key presses at a fixed velocity and does not emulate finger pressure, radio links, flash hardware or board timing. The panel is an enhanced SVG from fm1-base. Fonts, notices and code are embedded. No browser component loads external assets.

To rebuild after make host, put Zig with wasm32-wasi support on PATH or set ZIG to its executable. Run python sim/build.py. A UI-only rebuild can reuse work/schema.wasm via python sim/build.py --pack. To run the end-to-end checks, install Python Playwright with Chromium or point BROWSER_EXE at a Chromium executable and run python sim/test_browser.py. The checks exercise the standalone file in a fresh profile, assert nonzero samples in the audio callback, exercise the graph and preset store, and reject HTTP requests. Hardware code is unchanged.



Hold EDIT for the two-row shortcut map. Touch a left-hand key to preview its action. Release EDIT to return. The right-hand keys still play. In the simulator, hold [ while clicking a key.

GLO shows audio stats while you play. DSP % is the smoothed hardware render load. AVG/VOICE % averages the measured render time per sounding voice over a quarter second, including its share of output processing. CAP shows the current adaptive polyphony limit. Mono plays one note. HW marks hardware-only measurements in the simulator. LATE counts missed DMA deadlines since boot, with + showing new misses since opening. MIX PEAK % measures the synth mix before the limiter, effects and MASTER. CLIP BLOCKS + counts render blocks that exceeded that limiter since opening. VOICES includes release tails. The browser has no FM-1 timing measurements. Hold SEL and press GLO for mono/poly.

Press GLO to see the running Schéma Sound-1 version beside AUDIO STATS. The simulator header and offline installer also show their firmware version.
Startup uses the Schéma mark from the read-only schema-rs reference (web/favicon.ico, used as schema-logo by web/mobile.html). The mark is resampled to 96 pixels. The wordmark uses the bundled Barlow Semi Condensed Bold. The normal display and boot screen render the accented letter independently of the platform ASCII font.

## USB patch manager

Open the simulator in Chrome or Edge and expand **USB patch manager** below the instrument. The physical FM-1 needs Sound-1 v0.2.0 or later. Earlier firmware cannot export its unsaved patch. Installing firmware can lose data. No USB access is requested on page load.

1. Connect USB, then choose **Read current FM-1 patch**. This copies the live graph, macro values and FM algorithm into the clipboard without stopping notes, sending a program change or saving.
2. Choose **Load in simulator** to audition the copy, or **Export patch file** to download a portable JSON file. **Read simulator** and **Import patch** also populate the clipboard.
3. **Audition on FM-1** replaces only its live edit buffer and stops sounding notes. **Overwrite saved slot** writes the clipboard to the selected slot (1–128) without selecting it. Both require confirmation and verify the result by reading it back. Use **Read saved slot** before overwriting to make a backup. One patch file contains one preset. Global effects, sequences, calibration and the stored branch are outside the preset format.

USB SysEx v1 uses F0, then 7D 53 43 48 01, opcode, request ID, zero-based slot, optional data, a checksum that makes the body sum zero modulo 128, and F7. All fields are 7-bit. Commands 0–4 respectively identify, read live, read slot, apply live, and save slot. Replies add 32 to the opcode and insert a status byte after the slot. Status zero means success. Identify returns the current slot. A patch is 16 nodes of 22 bytes each, root, eight macro values and algorithm. Format and graph validity are checked before any mutation.

## Audio engine v0.3.0

Press GLO to see sounding voices (including release tails) / current voice limit, missed DMA deadlines and LOAD SHEDS since boot. Repeated presses of the same note on the same input/channel reuse its voice, even during release or sustain. Different channels can still play the same pitch independently. If the pool fills, released voices give way before sustained and held notes. A terminal ADSR retires its voice when the release reaches zero. A short decaying residual softens voice stealing.

On hardware, block timing targets 75% of the 128-frame budget for synthesis. Measured per-voice cost is checked before starting the next voice in that block. The full render interrupt also signals overload above 90%. Headroom restores polyphony gradually, up to 12. A single very expensive voice or time spent outside the synth can still miss a deadline. Timing uses the existing 24 MHz timer; CPU and 44.1 kHz audio clocks are unchanged. The simulator does not model the hardware clock.

The render plan caches routing, macros, oscillator tuning offsets, FM ratios and envelope coefficients. Voices share fixed 32-sample scratch lanes. Nodes run in input order at sample rate. Property-driven subtrees retain sample-by-sample modulation. Graph, algorithm and macro edits take effect at the next audio block.

### Repeatable comparison

Import outputs/Three-Osc-Multiply.json into the USB patch manager and audition it without overwriting a saved preset. Compare one held note, rapidly repeated notes and then a chord on each firmware. Use identical master, effects and feedback settings. Watch DSP %, LATE +, sounding voices / limit and LOAD SHEDS. New firmware has not been timed on the physical FM-1.

Native Linux host under WSL, same compiler (-O2, floating point contraction disabled), 3,500 x 128 samples, three runs, median CPU time, full visual feedback enabled. The timed region is the mixer, excluding output effects, USB, panel and hardware interrupts. Reproduce with make test.

    3 Osc > Multiply > ADSR | 1 voices | 34.7 ms reference | 6.8 ms block | 5.14x
    3 Osc > Multiply > ADSR | 4 voices | 129.7 ms reference | 25.7 ms block | 5.05x
    FM6 > ADSR | 1 voices | 42.8 ms reference | 27.7 ms block | 1.55x
    FM6 > ADSR | 4 voices | 173.8 ms reference | 109.4 ms block | 1.59x

## Routable effects in v0.6.0

Open **Schema-FM1-Effects.html** and hold K while switching effects. In any patch, select the block to process, turn ALGORITHM to the desired effect and press Insert. Each effect has one audio input. KNOB1 selects its property and KNOB2 edits it. Every Mix control runs from dry (0) to wet (100). Effect properties support macros and attached driver stacks.

| Block | Controls besides Mix |
|---|---|
| Saturate | Drive, Output |
| Comp | Thresh, Ratio |
| Tremolo, Phaser, Chorus, Flanger | Rate, Depth |
| Delay | Time, Feedback |
| Reverb | Decay, Damping |

Chorus, Flanger, Delay and Reverb share two buffer slots per voice. Any two instances can appear in one patch, including two of the same type. The remaining effects and Filter use ordinary block slots. Delay reaches approximately 185 ms. Reverb uses a compact mono room with two diffusion stages. Effect tails follow voice release and stealing. Inserting an effect below ADSR lets it process the envelope's decay and release. The existing master FX also processes the summed voices.

The FM-1 target uses 87,612 of 98,304 data RAM bytes, up 25,344 bytes from v0.5.1. The application image is 177,348 bytes. On the host, rendering 5.80 seconds of four-voice oscillator audio took 3.76 ms dry and 21.11 ms with Chorus and Reverb. Physical DSP load and sustainable polyphony remain unmeasured for this build.

## Map and property driver stacks in v0.7.0

Open **Schema-FM1-Drivers.html** to play a pulse oscillator with two independent connections. A muted L1 feeds Osc Level through Above (10–95%). A local LFO feeds the same oscillator's Width (15–85%). The oscillator card labels both connections, and the property tabs mark attached stacks. Hold K or a right-hand note to play.

In EDIT, choose a property with KNOB1. Map opens its attached driver stack directly. Hold SEL (] in the simulator) to preview shortcuts for the selected property. Hold Map to change its source, including inside a driver. SEL + Map is a shortcut to the same chooser. For example, open Osc Width’s LFO, select Rate, and press SEL + Map to attach another driver. SEL + PLAY returns one level to the owning property. If the property has no attached stack, Map opens the source chooser. SELECT chooses Driver stack, Macro 1–8, or Unmapped. Press Map again to apply, or EDIT to cancel. Driver stack opens the existing attachment. For a new stack, ALGORITHM chooses its first block. On the owner, SEL + KNOB3 sets the low endpoint and KNOB4 sets the high endpoint. Replacing a stack with a macro or clearing it can be undone with Undo.

Each attachment consumes nodes from the existing 16-block patch pool. The control signal is clamped to 0–1 and mapped independently to each property's range. The old two-input Drive block was retired. The loader converts ordinary Drive wrappers with a fixed target and range. Unsupported legacy routings, including dynamically selected targets or endpoints, require editing in the older version.

## Layer stacks in v0.4.0

A patch can have up to four ordered stacks. L1 is the top stack. Each has its own editable block tree and speaker mix level. The stacks share the keyboard, voices, macros and 16-block patch budget, including the Layers mixer and each Above block.

In EDIT, hold SEL and press SEQ to add a stack below the current one. The first addition keeps the original sound as L1. In Edit, the header shows MIX followed by each layer. Hold SEL and turn SELECT to move the highlight. Release SEL to edit the highlighted stack. In MIX, choose a layer level with KNOB1 and adjust it with KNOB2. At a stack root, Move left or Move right changes its order. SEL plus the Delete edit key removes the selected stack. Undo restores it. One stack must remain.

To use the nearest upper layer as a modulation source, hold Map on the receiving property. Turn SELECT one step left from Driver stack to Layer Above, then press Map. The editor opens the source layer. An existing mapping is replaced and the From/To range is preserved. Undo restores the previous mapping. Above reads the same voice's upper-layer signal before the mixer gain. Offset 0 reads the stack immediately above, 1 reads two stacks above, and a missing source gives zero. Reordering stacks changes which source an offset reaches. Drive clamps its input to 0–1 before mapping it to the range.

Open **Schema-FM1-Layers.html** for a playable example. L1 contains an LFO and its speaker mix is zero. L2 uses Above to drive Osc Level between 10 and 95, then applies ADSR. Hold a right-hand key to hear the change. The selected Above block shows FROM L1 on the device display. **Layer-Above.json** is the same patch for the patch manager. Layered patches require v0.4.0 or later. Back up patches before downgrading.

## Performance presets 14–21

Open `outputs/Schema-FM1-Presets.html` to audition eight patches, starting with Folded Brass. Use the sound picker or PRESET, play a right-hand key, and turn K1 in macro bank 1. Each patch has a playing suggestion beside the panel. The demo has its own browser storage. The complete importable set is in `outputs/FM1-Preset-Set.zip`. Extract an individual JSON for the patch manager. `outputs/FM1-Presets-14-21.wav` plays the eight additions in order.

Run `python presets/package_expansion.py` after building the simulator firmware to regenerate the patches, archive, dry audio preview and demo. The renderer verifies patch round trips, audio levels and the audible response to Macro 1 using the local WebAssembly synth.

## Refresh the landing-page preset videos

Run `make preset-videos` from the repository root with the simulator build toolchain, Node.js, Python with Pillow, FFmpeg (libx264 and AAC), and DejaVu Sans, Segoe UI or Arial. The target regenerates the factory bank and rebuilds the simulator, then records slots 4–13 and 14–21 through simulated MIDI at 25 fps. Each frame and its 44.1 kHz audio come from the same firmware instance. The renderer reads titles and macro assignments from `presets/build_set.py`. The two MP4s and their PNG posters replace the same files under `outputs/`; redeploy those files with the landing page.

The landing-page FM-1 panel is generated as `outputs/Schema-FM1-Header.html` by `sim/build.py`. Its opening performance uses the panel inputs in `sim/hero.js` and the same firmware and LCD renderer as the simulator. Include the generated header file when deploying a UI update.
