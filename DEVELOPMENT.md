# Building Schéma Sound-1

## Repository

Work in this checkout. The `main` branch tracks [domjancik/schema-fm1](https://github.com/domjancik/schema-fm1) directly. Commit here and run `git push` to publish. Create release tags on the pushed commit and attach the matching FWSC from `outputs/`. Keep the Hub manifest at the repository root.

The simulator, installer and versioned firmware are checked in so deployments can read a single Git revision. Keep private saves and tools in `work/`. Only `work/schema.wasm` is tracked there. When adding a new distribution asset, check the allowlists in `.gitignore` and `sim/deploy_site.py`.

## Publish a matching firmware and simulator

When the firmware or simulator engine changes, increment `SCHEMA_VERSION` in `app/version.h`. With the toolchain below and Zig on PATH (or set `ZIG`), run `make release`. It builds and checks the FM-1 package, compiles the same sources for the browser and updates the installer, demos and download link. Commit the generated files including `outputs/release.json` and `work/schema.wasm` together.

For browser layout changes alone, use `python sim/build.py --pack`. It checks the source and binary hashes before reusing a build. `python sim/deploy_site.py --check` validates the committed snapshot without publishing. The local main branch deployment hook runs those checks before uploading.

## Reproduce locally

From the repository root under Linux x86-64 or Ubuntu in WSL, use `make test` with a C11 compiler alone or `make sanitize` with GCC sanitizers. To prepare a fresh checkout with git, make, gcc, Python 3.11+, uv, curl and tar, run

```sh
git clone --no-checkout https://github.com/charlesvestal/fm1-base work/fm1-base
git -C work/fm1-base -c core.autocrlf=false checkout --detach bdbd5411803d821b5ce615345f6d2c5569b68589
git -C work/fm1-base submodule update --init
(cd work/fm1-base && bash tools/setup_toolchain.sh --only jieli,ac79-sdk,python)
make verify
```

The current local build used Python 3.12 and Pillow 13.0.0 in work/python. The Makefile also detects the upstream virtual environment. Use LF line endings for shell scripts and lockfiles. `make host` runs the simulator script panel.txt and writes LCD snapshots to work/. To test another session, copy panel.txt into work/, edit its button, turn, key, MIDI and wait commands, then run `app/build/host/schema_host work/session.txt work`. Each invocation is simulated in memory. `make target` builds app/build/schema.fwsc and checks its identity, directory, entry bounds and CRCs. app/ir.py passes LLVM IR unchanged so the pinned build captures optimized IR for its stack checker. The two recursive traversals are bounded by the 16-node tree.

## Design and evidence

- [M-VAVE FM-1 product](https://www.m-vave.com/product?id=fm-1) and [manual mirror](https://manuals.plus/m/fbfd58f97d8088ec866655cbf6c4498e6c0a2455831fbcc9a476e7b039047404) describe a 27-key, six-operator FM instrument with 128 presets, 32 algorithms, up to 12 voices, effects, arpeggiator and sequencer. These are product specifications.
- [FM-1 developer wiki](https://fm1-dev.github.io/wiki/) and [hardware research](https://github.com/aroum/fm1-custom-fw/blob/main/REVERSE_ENGINEERING.md) identify the JieLi AC791N / WL82 and 1 MiB SPI flash. [Clipper hardware notes](https://github.com/isod89/clipper-fm1) report both Puya and UC25HQ80 flash variants.
- [fm1-base at bdbd541](https://github.com/charlesvestal/fm1-base/tree/bdbd5411803d821b5ce615345f6d2c5569b68589) supplies the runtime, fonts, touch processing, USB audio both ways, USB/TRS/BLE MIDI, storage, simulator and packaging. Its include/plat.h defines the 14 buttons, seven encoders, MASTER, F3–G5 index order and LED controls. The LCD is 240 × 240. Its [Felucca BSP](https://github.com/hugelton/felucca-bsp/tree/eb01a61b0a0fb0a356aadd34838ae6f215f1654b) owns register access. The Linux JieLi pi32v2 compiler is pinned to 20260730.1. Three SDK inputs come from AC79NN_SDK_V1.2.1_2023-12-13 at d179b4484759423312073f5fbb232501aa491047. See tools/toolchain.lock and tools/fm1pkg_make.py in fm1-base. The FWSC wraps a JieLi container with product markers, a flash image and an OTA loader. FM-1_8400 is a local development ID without a vendor allocation.
- The local Schéma Sound 0.1.18 README, AudioStack.h, SchemaAudioStack.cpp and graph_test.cpp were read as design references. This standalone C11 port uses one 16-block tree, four ordered children per combiner, transactional graph edits, eight macro lanes and one global stored branch. No MPC SDK or runtime dependency. Create offers FM6, oscillator, LFO, MIDI and macro. Modify offers gain, ADSR and filter. Combine offers weighted Add and sample-wise Multiply. Graphs are validated before recall. Empty processor inputs can be filled later. Sound's sample banks, stereo panning, scope, recipes and project formats are omitted.
- Audio is mono copied to stereo, 44.1 kHz, 128 frames per interrupt. FM6 uses six sine operators. Five chain breaks define 32 custom routings with shared ratio, depth, feedback and decay. External input replaces the first feedback path. These are approximations. Stock DX7 topology, operator envelopes, patches, SysEx, editor compatibility, exact FX and arp behavior are unimplemented. There is no imported factory content.
- Storage uses sixteen bank objects of eight patches in the platform data area starting at 0x97000. Panel and BLE retain the template locations. Global settings use 0xFC000. Do not assume stock data will survive. Platform and SDK components retain upstream terms. See fm1-base LICENSING.md, NOTICE and the BSP licences before distribution.

## Audio engine v0.3.0

Press GLO to see sounding voices (including release tails) / current voice limit, missed DMA deadlines and LOAD SHEDS since boot. Repeated presses of the same note on the same input/channel reuse its voice, even during release or sustain. Different channels can still play the same pitch independently. If the pool fills, released voices give way before sustained and held notes. A terminal ADSR retires its voice when the release reaches zero. A short decaying residual softens voice stealing.

On hardware, block timing targets 75% of the 128-frame budget for synthesis. Measured per-voice cost is checked before starting the next voice in that block. The full render interrupt also signals overload above 90%. Headroom restores polyphony gradually, up to 12. A single very expensive voice or time spent outside the synth can still miss a deadline. Timing uses the existing 24 MHz timer; CPU and 44.1 kHz audio clocks are unchanged. The simulator does not model the hardware clock.

The render plan caches routing, macros, oscillator tuning offsets, FM ratios and envelope coefficients. Voices share fixed 32-sample scratch lanes. Nodes run in input order at sample rate. Property-driven subtrees retain sample-by-sample modulation. Graph, algorithm and macro edits take effect at the next audio block.

### Repeatable comparison

Import outputs/Three-Osc-Multiply.json into the USB patch manager and audition it without overwriting a saved preset. Compare one held note, rapidly repeated notes and then a chord on each firmware. Use identical master, effects and feedback settings. Watch DSP %, LATE +, sounding voices / limit and LOAD SHEDS.

Native Linux host under WSL, same compiler (-O2, floating point contraction disabled), 3,500 x 128 samples, three runs, median CPU time, full visual feedback enabled. The timed region is the mixer, excluding output effects, USB, panel and hardware interrupts. Reproduce with make test.

    3 Osc > Multiply > ADSR | 1 voices | 34.7 ms reference | 6.8 ms block | 5.14x
    3 Osc > Multiply > ADSR | 4 voices | 129.7 ms reference | 25.7 ms block | 5.05x
    FM6 > ADSR | 1 voices | 42.8 ms reference | 27.7 ms block | 1.55x
    FM6 > ADSR | 4 voices | 173.8 ms reference | 109.4 ms block | 1.59x

## Refresh the landing-page preset videos

Run `make preset-videos` from the repository root with the simulator build toolchain, Node.js, Python with Pillow, FFmpeg (libx264 and AAC), and DejaVu Sans, Segoe UI or Arial. The target regenerates the factory bank and rebuilds the simulator, then records slots 4–13 and 14–21 through simulated MIDI at 25 fps. Each frame and its 44.1 kHz audio come from the same firmware instance. The renderer reads titles and macro assignments from `presets/build_set.py`. The two MP4s and their PNG posters replace the same files under `outputs/`; redeploy those files with the landing page.

The landing-page FM-1 panel is generated as `outputs/Schema-FM1-Header.html` by `sim/build.py`. Its opening performance uses the panel inputs in `sim/hero.js` and the same firmware and LCD renderer as the simulator. Include the generated header file when deploying a UI update.

## Historical build measurements · 11 December 2026

`make verify` passed optimized C11 tests, ASan/UBSan, 10,000 graph edit attempts per run, 37 simulator expectations and the target build. Simulated time was 43.59 seconds. Screens were inspected. The package checker rejected five deliberately corrupted in-memory copies. Warnings concern upstream unused variables, signedness and missing public release metadata.

| Resource | Used | Budget |
|---|---:|---:|
| Application image | 150,792 B | 581,564 B |
| RAM code | 3,752 B | 32,768 B |
| Data and BSS | 55,780 B | 98,304 B |
| Pool | 115,524 B | 344,064 B |
| Main stack, static estimate | 2,972 B | 24,320 B |
| Interrupt stack, static estimate | 2,980 B | 7,936 B |

These figures describe an earlier development build. See [release.json](outputs/release.json) for the current firmware and simulator checksums.

## Vercel deployment

After each tested change on main, commit the rebuilt offline pages and other changed assets. This workspace uses a local Git post-commit hook to run `python -X utf8 sim/deploy_site.py --production`. It deploys the committed website to [Schéma Sound-1](https://schema-sound-1.vercel.app/) and compares live assets to the staged copies. A failed hook leaves the commit intact. Check its output and retry the same command if necessary.

Use `python -X utf8 sim/deploy_site.py --check` to verify the committed site offline. Deployment reads the project link from `work/.vercel/project.json`. The firmware, installer and simulator all come from the same committed snapshot. Publish the matching FWSC as a separate GitHub release.
