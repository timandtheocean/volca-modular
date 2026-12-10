# Korg volca modular – Custom Firmware & Reverse Engineering

![Korg volca modular](docs/KorgVolcaModular.jpg)

Custom firmware patches, reverse-engineering tools, and full **User Manual** for the **Korg volca modular** (based on stock firmware **1.08**, STM32F401).

All patches live inside application flash (`0x0801E0A0–0x0801FFEF` = 8,016 B, plus reclaimed factory-test app flash `0x08018120–0x0801933F`, `0x080193CC–0x08019B63`, `0x08019B68–0x0801A1A3` = 8,180 B when `link_swarm` is included, 16,196 B total) with the bootloader (`0x08000000–0x08007FFF`) left **100% byte-identical** to stock 1.08 — so you can revert to `volcamodular_sys_0108.wav` at any time.

---

## Pre-Built Firmware WAVs

| File | Contents | Flash / RAM |
|---|---|---|
| `build/all/volcamodular_0108_mod.wav` | **Recommended (All Features):** `seq_midi_out` + `cc_takeover` + `chain_rec` + `custom_seq` (16 modes + Step Edit + Catch Mode) + **`link_swarm` (Mode 4 Inter-Volca Harmony / Pattern Relay / 16 Progressions)** | 14,886 B / 400 B |
| `build/custom_seq/volcamodular_0108_custom_seq.wav` | `custom_seq` only (16 generative modes + Step Edit + hold-step p-locks + Catch Mode) | 6,390 B / 76 B |
| `build/chain_rec/volcamodular_0108_chain_rec.wav` | `chain_rec` only (live/motion/step recording across chained patterns) | 1,148 B / 4 B |
| `build/step_edit/volcamodular_0108_step_edit.wav` | Standalone `step_edit` only | 2,032 B / 20 B |
| `build/bounce_stoch/volcamodular_0108_bounce_stoch.wav` | Standalone `bounce_stoch` only *(verified on hardware)* | 872 B / 6 B |
| `build/cc_takeover/volcamodular_0108_cc_takeover.wav` | `cc_takeover` only (Knob / MIDI CC 40–49 soft takeover) | 240 B / 160 B |
| `build/seq_midi_out/volcamodular_0108_seq_midi_out.wav` | `seq_midi_out` only *(verified on hardware)* | 144 B / 0 B |
| `volcamodular_sys_0108.wav` | Original stock 1.08 firmware (to revert) | Stock |

*(Also available as a standalone printable file in [USER_MANUAL.md](USER_MANUAL.md).)*

---

# User Manual

This firmware keeps **100% of stock volca modular functionality intact** (normal Live `REC`, stock `FUNC + REC` Step Record, Active Step, Scale/Tonic/Microtune, Motion Seq) while adding Step Edit Mode, 16 West Coast generative engines, **Mode 4 Inter-Volca Link / Swarm (16 Blues/Jazz/Modal/Neo-Soul chord progressions + live 59-byte SysEx Pattern Relay)**, automatic Catch Mode on all three modifier knobs, Pattern-Chain Recording, Sequencer MIDI Out, and Knob/CC Soft Takeover.

---

## 1. Quick-Reference Cheat Sheet

### Mode Cycle (`[MEMORY] + [REC]`)
Hold **`MEMORY`** and press **`REC`** at any time (stopped or playing) to cycle between modes:

| Press `[MEMORY] + [REC]` | UI Mode | `REC` LED | `MEMORY` LED | Step LEDs 1–16 |
|---|---|---|---|---|
| *(Default)* | **Normal Mode** | Stock (off / solid Live REC) | Stock (off / solid when held) | Stock keyboard / playhead |
| **1st press** | **Step Edit Mode** | **Blinking** | **Off** | Solid = steps with notes · Blinking = selected step |
| **2nd press** | **Mode Picker (1–16)** | **Blinking** *(in sync)* | **Blinking** *(in sync)* | Blinking LED = active Sequencer Mode (1–16) |
| **3rd press** | **Link / Swarm Mode** | **Alternating blink** | **Alternating blink** *(sequential `MEM ↔ REC`)* | **1–8** (blinking) = RX Mode · **9–16** (solid) = TX & Routing |
| **4th press** | **Back to Normal** | Stock | Stock | Stock |

- **Instant Exit**: cleanly **tap `FUNC`** (press and release without turning a knob or pressing `FUNC + step`) from Step Edit, Mode Picker, or Link / Swarm Mode to return straight to Normal Mode.
- **Quick Jump / Push**: pressing **`REC`** alone inside **Mode Picker** jumps to **Step Edit Mode**; inside **Link / Swarm Mode**, tapping **`REC`** pushes your current pattern via live SysEx (and **holding `REC` + tapping step `1–16`** beams directly to Device ID `1–16`).
- **Switch Patterns While Editing**: hold **`MEMORY`** inside any editor page to view/select patterns normally — `MEMORY` switches to solid while held, then restores your editor LEDs on release.

### Triple Modifiers & Automatic Catch Mode (Zero Sound Alteration!)
All three modifiers sit along the top-right corner of the panel:
- **Live Link Macro / Target**: **`[FUNC] + LPG1 CUTOFF`** *(Normal Mode = Live Link Depth 0–100%; Link Mode = Target Device ID: Next / 1–16 / All)*
- **Modifier 1**: **`[FUNC] + LPG2 CUTOFF`** — *Pitch, Octave, Stride, Mutation, Burst Count, Progression / Voice Role*
- **Modifier 2**: **`[FUNC] + SPACE OUT`** — *Probability, `A:B` Conditions, Rotation, Curve, Grid, Balance, Slow Rate (`16/32/64/128` steps) / Follow Style*

Turning `LPG1 CUTOFF`, `LPG2 CUTOFF`, or `SPACE OUT` as a modifier **never** changes your filter cutoffs or reverb level (and never sends CC 47–49):
1. **While editing** (`FUNC` held, holding a step in Step Edit, or turning directly in Link Mode): the knob is intercepted before reaching the synth engine — LPG1/LPG2 cutoffs and Space Out reverb stay frozen.
2. **After releasing `FUNC` / leaving the editor**: the knob stays **locked** at its real synth sound value — even if you cranked `SPACE OUT` to 100% while picking a 128-step rate or `A:B` trig condition and later nudge it, **there is zero reverb jump**.
3. **To regain normal sound control**: sweep the knob smoothly back across its real sound value (within ~1% or crossing past it) to "catch" it.

---

## 2. Step Edit Mode (`REC` blinks, `MEMORY` off)

Step Edit Mode works on top of **all 16 Sequencer Modes**.

| Action | Result |
|---|---|
| **Tap step 1–16** | Select step for editing (plays a 140 ms pitch preview when stopped). |
| **Press `REC`** | Toggle note **ON / Rest** on the selected step (remembers last edited note; clears ties on that step). |
| **Press `PLAY`** | Start / stop audition loop while remaining in Step Edit Mode. |
| **Hold step 1–16 + turn `LPG2 CUTOFF`** | **Elektron-style p-lock**: set that step's pitch in the active scale & tonic (no `FUNC` needed!). |
| **Hold step 1–16 + turn `SPACE OUT`** | **Elektron-style p-lock**: set that step's probability (`0–100%`) or `A:B` trig condition (no `FUNC` needed!). |
| **Tap step, then `[FUNC] + LPG2 CUTOFF`** | One-handed pitch editing for the selected step. |
| **Tap step, then `[FUNC] + SPACE OUT`** | One-handed probability / `A:B` editing for the selected step. |

*(Lifting your finger after a hold-step p-lock snaps the step strip straight back to showing all recorded notes.)*

### Reading Step Pitch LEDs (`LPG2 CUTOFF`)
Sweeps monotonically across **3 octaves (`-1, 0, +1`)** strictly honouring the active **Scale & Tonic** (all 14 stock scales, including Pentatonic, Pelog, Major/Minor, and Chromatic Reverse):
- **Solid LED 1, 2, or 3** = Octave (`LED 1 = -1`, `LED 2 = 0`, `LED 3 = +1`)
- **Blinking LED 4–15** = Scale degree (`LED 4` = tonic root up through the active scale's length)
- Previews each new note for 140 ms (audio + MIDI Out) when stopped.

### Reading Probability & `A:B` Condition LEDs (`SPACE OUT`)
The `SPACE OUT` dial splits cleanly at **12 o'clock**:

- **Left Half (7 o'clock → 12 o'clock) — Trigger Probability (`0% → 100%`)**:
  - **Full CCW**: **0%** (muted / never plays; all step LEDs off)
  - **7 o'clock → 11:30**: **1% → 99%** probability (solid LEDs **1–16** fill up as a meter — 8 LEDs = 50%)
  - **12 o'clock detent**: snaps to **100% Always** (all 16 LEDs solid; stored as `0`, 100% compatible with stock patterns)
- **Right Half (12 o'clock → 5 o'clock) — Elektron-Style `A:B` Trig Conditions**:
  - `1:2`, `2:2`, `1:4`, `2:4`, `3:4`, `4:4`, `1:8`, `2:8`, `3:8`, `4:8`, `5:8`, `6:8`, `7:8`, `8:8`
  - **LEDs 1–8 (one blinking LED)** = **`A`** (which loop triggers: LED 1 = 1st, LED 4 = 4th, LED 8 = 8th)
  - **LEDs 9–16 (solid bar)** = **`B`** (cycle length: **9–10 = `:2`**, **9–12 = `:4`**, **9–16 = `:8`**)
  - *Example*: blinking **LED 3** + solid **LEDs 9–12** = **`3:4`** (fires on loop 3 of every 4 loops).

---

## 3. The 16 Generative Sequencer Modes (`MEMORY` + `REC` both blink)

Enter **Mode Picker** by pressing **`[MEMORY] + [REC]` twice** from Normal Mode (both **`MEMORY`** and **`REC`** blink).
- **Tap step 1–16** to choose the current pattern's engine (each mode loads musical sweet-spot defaults for Mod 1 & Mod 2).
- **Tweak Mod 1 (`[FUNC] + LPG2`) & Mod 2 (`[FUNC] + SPACE OUT`)** inside Mode Picker **or** live during Normal playback (step LEDs display a live meter while `FUNC` is held, then snap back on release).
- **Saved per pattern**: Each pattern stores its **Mode, Mod 1, Mod 2, and all 16 step conditions** in unused pattern bytes (`+0x2E0..+0x2F3`, saved with `FUNC + MEMORY`). Chaining patterns switches generative engines automatically per bar!
- **Per-step probability & `A:B` conditions** from Step Edit are honoured in **all 16 modes**.

| Step | Mode | Description | Mod 1 (`FUNC + LPG2`) | Mod 2 (`FUNC + SPACE OUT`) |
|---|---|---|---|---|
| **1** | **Normal** *(Stock + Step Cond)* | Standard forward playback (or stock Bounce / Stoch via `FUNC+11/12`). Enabling both stock `BOUNCE` + `STOCH` here auto-engages Mode 2. | **Global Random Octave**: off at 0 → increasing prob & range up to full 6-oct range. | **Global Gate Dropout**: `0` = 100% play → clockwise adds sparse random dropouts (down to ~10%). |
| **2** | **Bounce + Stoch** *(verified on hardware)* | Stochastic moves (+1, +2 skip, repeat, -1 back) reflected smoothly off the first & last Active Step walls. | **Random Octave Depth**: off → ±1 oct → ±1–2 oct → full playable range at max. | **Stochastic Chaos**: `0` = pure smooth bounce · 12 o'clock = balanced stochastic · max = wild leaps, repeats & reversals. |
| **3** | **Turing Machine** | In-scale shift register seeded from your pattern's notes. Loops over `L` steps and mutates scale degrees over time. | **Mutation / Lock**: `0` = **0% Locked Loop** · 7–11 o'clock = subtle evolving · **12 o'clock = Double-Length Flip** (alternating inverted loops!) · 1–5 o'clock = heavy evolution → 100% random. | **Loop Length `L`**: selects **`2, 3, 4, 6, 8, 12, 16`** steps *(shown on LEDs 1..`L`)*. |
| **4** | **Brownian / Drunk Walk** | Smooth random walk along active steps with reflective wall bounces. | **Leap & Octave Drift**: left half = smooth ±1 step walk · right half = ±2/±3 hops + octave drift. | **Direction Bias**: left = backward drift · 12 o'clock = symmetric drunk walk · right = forward drift. |
| **5** | **Pendulum + Fold & Prob** | Deterministic ping-pong (`1 → 16 → 1`) across active steps. | **Bipolar Octave Fold**: **12 o'clock = off** · turn **left** for downward `-1/-2 oct` fold · turn **right** for upward `+1/+2 oct` fold. | **Gate Dropout Probability**: `0` = 100% play → clockwise introduces sparse generative rests. |
| **6** | **Euclidean Trigger Mask** | Plays your melody gated by exact Bjorklund Euclidean rhythms `E(k, N)` over `N` active steps. | **Pulse Count `k`**: `1..N` hits *(live LEDs display the actual Euclidean beat pattern!)*. | **Rotation / Phase**: shifts the beat mask `0..N-1` steps *(blinking LED shows beat 1!)*. |
| **7** | **Polyrhythmic Stride** | Jumps forward by fixed stride `k` modulo active steps — instant polymetric arpeggios & shifting accents. | **Stride `k`**: selects **`1, 2, 3, 4, 5, 6, 7, 9`** steps/tick *(LEDs 1..`k`)*. | **Wrap Downbeat Lift**: probability (`0–100%`) of lifting `+1` octave whenever the stride wraps past step 1. |
| **8** | **Woggle (Buchla 266)** | Buchla *Source of Uncertainty*: morphs each step's recorded pitch toward a correlated stepped/smooth random walk in scale. | **Morph**: `0` = pure stored pattern · 12 o'clock = musical intervals · max = full chaotic Buchla leaps. | **Slew / Correlation**: `0` = slow drifting melodic contour · max = uncorrelated white S&H jumps. |
| **9** | **Krell (Self-Clocking)** | Classic Todd Barton Krell patch: each note's pitch dynamically modulates time until the next trigger (works on internal clock, MIDI clock & Sync In!). | **Time Depth & Polarity**: **12 o'clock = steady clock** · turn **right** = high pitch faster / low slower (up to 3× faster/slower!) · turn **left** = inverted (low fast / high slow). | **Pitch-Coupled Gate & Rests**: scales gate length (`8..56` sub-ticks) and gentle dropouts with pitch. |
| **10** | **Ratchet / Bouncing Ball** | Tempo-synced sub-tick re-trigger burst engine (`72` ticks/step) — great for pinging the Dual LPG (also re-triggers MIDI Out!). | **Burst Count & Prob**: `0` = off → sweeps probability and **`2x..8x`** bursts *(shown on LEDs 1..8)*. | **Timing Curve**: left = **Decelerating (Bouncing Ball)** · center = **Even** · right = **Accelerating** rush into next step. |
| **11** | **Call & Response** | Plays the first phrase forward ("Call"), then mirrors/inverts/octave-shifts the second phrase ("Response"). | **Response Transform Prob**: increases likelihood of retrograde step mirror, pitch inversion around tonic, and octave flips. | **Phrase Form**: left = `4+12` split · center = `8+8` split · right = **`A-A-A-B` 4-bar form** (3 straight bars, 4th bar transformed!). |
| **12** | **Gravity Wells** | Anchor steps act as magnetic attractors pulling the wandering playhead back to rhythmic downbeats. | **Pull Strength**: `0` = free traversal · 12 o'clock = elastic tension & release · max = snapped tightly to anchors. | **Anchor Grid** *(shown on LEDs)*: **4/4** (`1,5,9,13`) · **3/4** (`1,4,7,10,13`) · **5/8** (`1,6,11,16`) · **Notes-Only** (recorded notes act as wells). |
| **13** | **Pitch-Sort Arpeggiator** | Automatically sorts all active steps containing notes by pitch and arpeggiates them. | **Order & Span**: 4 quadrants (**Up · Down · Up-Down · Random**); upper half of each quadrant adds **+1 octave** cycling! | **Repeat / Stutter Prob**: `0` = strict arp → clockwise adds rhythmic note repeats and stutters. |
| **14** | **Micro-Loop / Stutter** | Locks playback into a short sliding slice window (granular beat-repeat / glitch). | **Slice Length `W`**: selects **`1, 2, 3, 4, 6, 8, 12, 16`** steps *(LEDs 1..`W`)*. | **Jump Probability**: `0` = locked stutter · 12 o'clock = periodic slice jumps · max = continuous granular jumping. |
| **15** | **Markov / Interval Echo** | Treats your recorded melody as relative scale intervals (`Δdegree`) applied cumulatively — self-transposing canons! | **Interval Drift**: `0` = strict recorded intervals · clockwise mirrors/perturbs intervals in scale. | **Home Pull / Reset**: `0` = free infinite drift · mid = periodic return to original melody · max = resets every bar (tight canon). |
| **16** | **Dual Cursor (Poly-Step)** | Runs two independent step cursors (`A` forward, `B` counter-stride/reverse) simultaneously for hocketed counterpoint. | **Cursor B Stride**: selects **`-1 (rev), +2, +3, +4, +5, +7, -2, Random`**. | **A / B Balance**: left = mostly A · **12 o'clock = strict 50/50 alternating hocket** · right = mostly B + **`+1 oct` separation** on Cursor B! |

---

## 4. Mode 4: Inter-Volca Link / Swarm Engine (`patches/link_swarm.c`)

Press **`[MEMORY] + [REC]` three times** to enter **Link / Swarm Mode** (`MEMORY` and `REC` blink **sequentially / out-of-phase**). Flash the **same single WAV** onto all your volca modulars, then hold **`MEMORY` at power-on** (now unlocked out of the box!) to assign each unit a unique persistent **Device ID `1–16`** (`REC` saves).

### Split Strip (`1–8` RX Mode blinking · `9–16` TX & Routing toggles solid)
- **Steps 1–8 (RX Mode)**: `1` Off · `2` **Harmony Triad** (`Root / 3rd / 5th / 7th(6th) / +8va / Auto-Arp`, Lock / Rhythmic / Transpose) · `3` **Harmony Bass** (`-2/-1 oct`, Root or Root/5th) · `4` **Pattern Relay RX** (live 59 B SysEx + arrival mutation) · `5` **Cross-Mod** (modulates `custom_seq` Mod 1/2) · `6` **Step Poke** (step nudge / bounce flip / 3× ratchet) · `7` **Note / Turing Inject** · `8` **Hocket / Call & Response**.
- **Steps 9–16 (TX & Routing Toggles)**: `9` **TX Harmony Conductor** · `10` **TX Pattern Relay** · `11` **TX Bake / Mutate Engine** · `12` **TX Pitch → Mod Telemetry** · `13` **TX Hocket Drops** · `14` **TX Pattern / Chain Sync** · `15` **Ring-Safe Soft Thru** (`src != me` + TTL + `0xF8` clock loop guard) · `16` **Bar-Quantized Apply**.
- **Knobs & Push**: Inside Mode 4, `LPG1` = **Target** (`Next Neighbor` / `ID 1–16` / `Broadcast All`), `LPG2` = **Link Mod 1** (Progression `1–16` / Voice Role / Mutation Depth), `SPACE OUT` = **Link Mod 2** (**Manual / 16 / 32 / 64 / 128 steps** slow broadcast/relay rate, or Harmony Follow Style). Tap **`REC`** to push your pattern immediately; **hold `REC` + tap step `1–16`** to beam directly to Device ID `1–16`. In Normal Mode, **`[FUNC] + LPG1`** is a Catch-protected live **Link Depth** macro. Saved per pattern in `+0x2F4..+0x2FB`.

### The 16 Embedded Chord Progressions (Conductor `LPG2` or `CC 102`)
- **Blues & Jazz Foundations**: **1.** `I7 – IV7 – I7 – V7` *(Quick-Change Blues)* · **2.** `I7 – VI7 – ii7 – V7` *(Jazz-Blues Turnaround)* · **3.** `i – VI – III – VII` *(Anthemic Minor)* · **4.** `i7 – iv7 – bVI7 – V7` *(Minor Blues)* · **5.** `Imaj7 – vi7 – ii7 – V7` *(Rhythm Changes)* · **6.** `ii7 – V7 – Imaj7 – vi7` *(Classic Jazz Turnaround)* · **7.** `i – VII – VI – V7` *(Andalusian Cadence)* · **8.** `iiø7 – V7alt – i6 – V7alt` *(Smoky Minor ii–V–i)*
- **Modal & Soulful Grooves**: **9.** `I – II – IV – I` *(Lydian)* · **10.** `i7 – III – VII – IV7` *(Dorian Soul-Jazz)* · **11.** `i – VI – iv – VII` *(Emotional Minor)* · **12.** `Imaj7 – #Idim7 – ii7 – V7` *(Diminished Walk-Up)* · **13.** `i7 – IV7 – bVIImaj7 – Imaj7` *(Neo-Soul Backdoor)* · **14.** `i – iv – VII – III` *(Open Minor Fifths)*
- **Sequence & Interactive**: **15.** `Circle of 5ths (8 chords)` *(diatonic across all 14 Volca scales)* · **16.** `Live Note-Driven` *(tracks touch-keyboard, sequencer, or incoming MIDI notes)*
- **Custom MIDI CCs (`102–109`) & SysEx**: `CC 102` Select Progression · `CC 103` Jump Chord/Root · `CC 104` Step `+1` / Reset · `CC 105/106` Scale / Tonic · `CC 107/108` Link Mod 1/2 · `CC 109` Pattern Push (`0`=Next, `1–16`=ID, `127`=All). Compact SysEx: `F0 7D 56 <cmd> <src> <dst> <ttl> ... F7` (`0x01` Harmony 14 B, `0x02` Pattern Relay 59 B, `0x03` Telemetry/Hocket/Sync/Control 11 B).

*(Full 4-Volca Harmony & Ring Relay setup recipes in [USER_MANUAL.md](USER_MANUAL.md).)*

---

## 5. Pattern-Chain Recording (`patches/chain_rec.c`)

Stock 1.08 locks out recording and editing whenever a pattern chain is active. With this firmware:
- **Create a chain**: hold **`MEMORY`** and tap the **first** and **last** slot (e.g. `1` and `4` for a 64-step sequence).
- **Live & motion recording across the chain**: press **`REC` + `PLAY`** (or **`REC`** while playing) to record notes and knob motion continuously across every chained pattern. Motion recording spans the entire chain (e.g. 64 steps) and auto-stops after one full cycle.
- **Multi-pattern step recording (`FUNC + REC`)**: starts on the first chained pattern and automatically wraps from step 16 into step 1 of the next chained pattern (flashing that pattern's LED).
- **Chained edits unlocked**: Active Step (`FUNC + PLAY`), Randomize, Scale/Tonic, Bounce/Stoch, and Step Edit all work while chained and stay in RAM across chain loops.
- **Whole-chain clear (`FUNC + step 16`)**: clears all patterns in the active chain into a blank multi-bar canvas (preserves each pattern's selected Sequencer Mode).
- **Whole-chain save (`FUNC + MEMORY` → tap any step in the chain)**: flushes and marks **all** chained slots for flash persistence (blinking every saved slot LED) while keeping the chain active. Tapping a slot *outside* the chain saves just the current pattern there.

---

## 6. Sequencer MIDI Out & Knob / CC Soft Takeover

### Sequencer MIDI Out (`patches/seq_midi_out.c`) — *verified on hardware*
*(Requires a MIDI OUT hardware mod wired to the PCB's `MIDI_TX` pad.)*
- Sends **MIDI Note On / Note Off** for every sequencer step — including all 16 generative modes, Harmony Triad/Bass voicings, Turing/Woggle/Markov pitch transforms, octave jumps, skipped probability/`A:B` steps, and Ratchet re-triggers.
- Handles **ties / legato** cleanly by transmitting the new Note On before the previous Note Off.
- **Unlocked MIDI Settings**: hold **`MEMORY`** at power-on to set the MIDI Channel / Device ID (`1–16`, `REC` saves), or hold **`FUNC`** at power-on for global MIDI RX toggles (steps 6 & 7) — unlocked immediately out of the box.

### Knob / MIDI CC Soft Takeover (`patches/cc_takeover.c`)
In stock 1.08, panel knobs and incoming MIDI CC 40–49 write the same PWM control voltage, causing glitching when both move and allowing a CC stream to "lock" panel controls. (Patch-cable CV is summed in analog after the PWM stage and is unaffected.)
- Incoming CCs take over a parameter smoothly; afterwards the physical knob is ignored until it reaches or crosses the CC value (pickup threshold ±8 on the 10-bit scale).
- While actively turning a knob (and for 500 ms after movement stops, ignoring ADC jitter `< 3`), incoming CCs for that parameter are ignored.

---

## 7. How to Flash the volca modular

> **Warning:** Do **not** play firmware update `.wav` files through speakers or headphones — the full-scale 2.2/4.4 kHz square-ish tones can damage hearing or audio equipment.

### What You Need
- A **stereo 3.5 mm TRS** audio cable (do **not** use a mono TS cable from a stereo headphone output — the TS sleeve shorts the Right output to ground and can attenuate/distort the signal).
- Power from the **9V AC adapter (KA-350)** or **fresh / fully charged AA batteries** (low batteries prevent entering update mode).
- Uncompressed 44.1 kHz WAV playback with **all EQ, DSP, crossfade, and system notification sounds disabled**.

### Flashing Steps
1. Connect your playback device's audio output to **`SYNC IN`** using a stereo 3.5 mm TRS cable.
2. Turn the volca modular **ON** while holding **`MEMORY + PLAY`**.
   - **`MEMORY` and `FUNC` light up solid** (not blinking) to confirm update mode.
   - *Note:* `MEMORY + PLAY` bypasses the bootloader's version check, so you can flash modded 1.08 over 1.08 or revert to stock 1.08 freely.
   - *Watch out:*
     - **`MEMORY + FUNC`** enters **factory reset confirmation** (`PLAY + REC` blinking). Do **not** press `REC` unless you want to wipe saved sequences — press `PLAY` or power off instead.
     - **`FUNC + PLAY`** enters update mode **with** a version check that always rejects 1.08 (blinks `REC`).
3. Play the `.wav` file from the **very beginning** (~4 minutes) at a clean output level (~70–100%, avoiding distortion/clipping).
   - Once locked onto the 4410 Hz leader (~0.5 s), **`REC`** lights up and **step LEDs 1–16** fill progressively.
4. When finished, all four buttons (**`PLAY` + `REC` + `MEMORY` + `FUNC`**) light up solid.
5. Turn **OFF**, unplug `SYNC IN`, and power back on normally.

To restore stock firmware at any time, repeat the exact same steps with `volcamodular_sys_0108.wav`.

### Troubleshooting & Bootloader LED Error Codes
If flashing fails, the bootloader halts and blinks a 4-bit binary error code on the transport buttons (`FUNC=1`, `MEMORY=2`, `REC=4`, `PLAY=8`):

| LED Behavior | Code | Cause & Fix |
|---|---|---|
| **`MEMORY + FUNC` stay solid**, `REC` never lights | — | Leader not detected on `SYNC IN`. Check for a **stereo TRS cable**, raise output volume, or use a stronger line-out / audio interface. |
| **`REC`** blinking | 4 | Version check failed — you held `FUNC + PLAY` instead of **`MEMORY + PLAY`**. |
| **`REC + FUNC`** blinking | 5 | Audio timing / pulse-width / dropout error. Adjust volume, disable EQ/resampling/notifications, play with `aplay` / VLC at 44.1 kHz. |
| **`REC + MEMORY`** blinking | 6 | Signal glitch during inter-block gap sync. Retry with clean playback. |
| **`REC + MEMORY + FUNC`** blinking | 7 | Block checksum mismatch (audio glitch or notification sound). |
| **`PLAY`** blinking | 8 | Final CRC16 verification failed after step 16. Retry from step 1. |

---

## 8. Power-On Button Combos (Stock 1.08 + Unlocked MIDI)

| Hold at Power-On | Function |
|---|---|
| `REC` | Display firmware version |
| `FUNC` | Global parameter settings (steps 6 & 7 MIDI RX unlocked; `REC` saves) |
| `MEMORY` | MIDI Channel / **SysEx Device ID (`1–16`)** select (unlocked; `REC` saves) |
| `MEMORY + PLAY` | **Firmware update mode** (`MEMORY + FUNC` light solid) |
| `FUNC + MEMORY` | Factory reset sequences (`PLAY + REC` blink; `REC` confirms, `PLAY` cancels) |

---

## 9. Building from Source & Testing

### Dependencies
- Python 3 with `numpy` and `scipy`
- ARM GNU Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, `arm-none-eabi-objdump`, `arm-none-eabi-nm`)
- Optional (host tests): `gcc`

### Commands

```bash
# Decode stock WAV -> firmware/0108/{header,boot,app,crc,flash}.bin
python3 tools/volca_fw.py decode volcamodular_sys_0108.wav firmware/0108

# Verify any firmware WAV
python3 tools/volca_fw.py info build/all/volcamodular_0108_mod.wav

# Build combined firmware (recommended: all features including Mode 4 Link / Swarm & Beads Reverb)
python3 tools/patch.py --out build/all --name volcamodular_0108_mod.wav seq_midi_out cc_takeover chain_rec custom_seq link_swarm reverb

# Build individual patches
python3 tools/patch.py --out build/reverb reverb
python3 tools/patch.py --out build/custom_seq custom_seq
python3 tools/patch.py --out build/chain_rec chain_rec
python3 tools/patch.py --out build/step_edit step_edit
python3 tools/patch.py --out build/bounce_stoch bounce_stoch
python3 tools/patch.py --out build/cc_takeover cc_takeover
python3 tools/patch.py --out build/seq_midi_out seq_midi_out

# Run all 7 host-side simulations (including 4-Volca ring, 16-progression harmony & Beads reverb tests)
gcc -O1 -Wall -o /tmp/test_cc_takeover patches/test/test_cc_takeover.c && /tmp/test_cc_takeover
gcc -O1 -Wall -Wextra -Werror -o /tmp/test_bounce_stoch patches/test/test_bounce_stoch.c && /tmp/test_bounce_stoch
gcc -O1 -Wall -Wextra -Werror -o /tmp/test_chain_rec patches/test/test_chain_rec.c && /tmp/test_chain_rec
gcc -O1 -Wall -Wextra -Werror -o /tmp/test_step_edit patches/test/test_step_edit.c && /tmp/test_step_edit
gcc -O1 -Wall -Wextra -Werror -o /tmp/test_custom_seq patches/test/test_custom_seq.c && /tmp/test_custom_seq
gcc -O1 -Wall -Wextra -Werror -I patches -o /tmp/test_link_swarm patches/test/test_link_swarm.c && /tmp/test_link_swarm
gcc -O2 -Wall -Wextra -Werror -I patches patches/test/test_reverb.c patches/reverb.c -lm -o /tmp/test_reverb && /tmp/test_reverb
```

---

## Repository Layout

- `README.md` / `USER_MANUAL.md` – Project overview, flashing guide, and complete player manual.
- `patches/` – C patch sources (`seq_midi_out.c`, `cc_takeover.c`, `bounce_stoch.c`, `chain_rec.c`, `step_edit.c`, `custom_seq.c`, `link_swarm.c`, `link_swarm.h`), firmware symbol header (`fw.h`), linker script (`link.ld`), and host tests (`test/`).
- `tools/` – WAV encoder/decoder (`volca_fw.py`), patch builder (`patch.py`), Ghidra analysis scripts (`ghidra/`), and STM32F401 SVD helpers (`svd/`).
- `firmware/0108/` – Extracted stock 1.08 binaries and Ghidra decompilation (`decompiled.c`).
- `build/` – Compiled patch artifacts and verified ready-to-flash `.wav` images.
- `NOTES.md` – Detailed STM32F401 memory map and reverse-engineering notes.
- `TODO.md` – Project status and planned features.
