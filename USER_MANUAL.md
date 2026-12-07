# Korg volca modular — Custom Firmware 1.08 User Manual

![Korg volca modular](docs/KorgVolcaModular.jpg)

Welcome to the custom firmware for the **Korg volca modular** (based on stock **v1.08**, combined image `build/all/volcamodular_0108_mod.wav`).

This firmware keeps **100% of stock volca modular functionality intact** while adding:
- **Step Edit Mode** with Elektron-style hold-step p-locks, scale-honouring pitch, 0–100% probability, and `1:2..8:8` trig conditions
- **16 Generative West Coast Sequencer Modes** saved per pattern
- **Dual Modifiers with Automatic Catch Mode** (`LPG2 CUTOFF` & `SPACE OUT` never alter your sound during or after editing!)
- **Pattern-Chain Recording** (record live notes, 64-step motion, and multi-pattern step sequences across chained patterns)
- **Sequencer MIDI Out** & **Knob / MIDI CC Soft Takeover**

---

## 1. Quick-Reference Cheat Sheet

### Mode Cycle (`[MEMORY] + [REC]`)
Hold **`MEMORY`** and press **`REC`** at any time (stopped or playing) to cycle through the three UI modes:

| Press `[MEMORY] + [REC]` | Mode | `REC` LED | `MEMORY` LED | Step LEDs 1–16 |
|---|---|---|---|---|
| *(Default)* | **Normal Mode** | Stock (off / solid Live REC) | Stock (off / solid when held) | Stock keyboard / playhead |
| **1st press** | **Step Edit Mode** | **Blinking** | **Off** | Solid = steps with notes · Blinking = selected step |
| **2nd press** | **Mode Picker (1–16)** | **Blinking** | **Blinking** | Blinking LED = active Sequencer Mode (1–16) |
| **3rd press** | **Back to Normal** | Stock | Stock | Stock |

- **Instant Exit**: cleanly **tap `FUNC`** (press and release without turning a knob or pressing `FUNC + step`) from either Step Edit or Mode Picker to return straight to Normal Mode.
- **Quick Jump**: pressing **`REC`** alone inside **Mode Picker** jumps directly to **Step Edit Mode**.
- **Switch Patterns While Editing**: hold **`MEMORY`** inside Step Edit or Mode Picker to view/select patterns normally — `MEMORY` LED switches to solid while held, then restores your editor LEDs on release.

### The Two Modifiers (Zero Sound Alteration!)
Both modifiers live side-by-side at the top-right corner of the panel:
- **Modifier 1**: **`[FUNC] + LPG2 CUTOFF`** — *Pitch, Octave, Stride, Mutation, Burst Count, Depth*
- **Modifier 2**: **`[FUNC] + SPACE OUT`** — *Probability, `A:B` Conditions, Rotation, Curve, Grid, Balance*

#### Automatic Soft Takeover / Catch Mode
Turning `LPG2 CUTOFF` or `SPACE OUT` while editing **never** changes your filter cutoff or reverb level (and never sends CC 48/49):
1. **While editing** (`FUNC` held, or holding a step in Step Edit): the knob is intercepted before reaching the synth engine. Your LPG2 cutoff and Space Out reverb stay frozen.
2. **After releasing `FUNC` / the step**: the knob stays **locked** at its real synth sound value — even if you left `SPACE OUT` at 100% while picking a high trig condition and accidentally nudge it later, **you will NOT get a reverb blast**.
3. **To regain normal sound control**: simply sweep the knob smoothly back across where the real sound level was (within ~1% or crossing past it) to "catch" it.

---

## 2. Step Edit Mode (`REC` blinks, `MEMORY` off)

Step Edit Mode works on top of **all 16 Sequencer Modes** and keeps stock Live `REC` and stock `FUNC + REC` (Step Record) untouched.

### Controls Inside Step Edit Mode

| Action | Result |
|---|---|
| **Tap step 1–16** | Select step for editing (plays a 140 ms pitch preview when stopped). |
| **Press `REC`** | Toggle note **ON / Rest** on the selected step (remembers last edited note; clears ties on that step). |
| **Press `PLAY`** | Start / stop audition loop while remaining in Step Edit Mode. |
| **Hold step 1–16 + turn `LPG2 CUTOFF`** | **Elektron-style p-lock**: set that step's pitch in the active scale & tonic (no `FUNC` needed!). |
| **Hold step 1–16 + turn `SPACE OUT`** | **Elektron-style p-lock**: set that step's probability (`0–100%`) or `A:B` trig condition (no `FUNC` needed!). |
| **Tap step, then `[FUNC] + LPG2 CUTOFF`** | One-handed pitch editing for the selected step. |
| **Tap step, then `[FUNC] + SPACE OUT`** | One-handed probability / `A:B` editing for the selected step. |

*(Releasing your finger after a hold-step p-lock immediately snaps the step strip back to showing all recorded notes.)*

### Reading the Step Pitch LEDs (`LPG2 CUTOFF`)
Pitch sweeps monotonically across **3 full octaves (`-1, 0, +1`)** strictly locked to the pattern's active **Scale & Tonic** (all 14 stock scales including Pentatonic, Pelog, Major/Minor, and Chromatic Reverse):
- **Solid LED 1, 2, or 3** = Octave (`LED 1 = -1`, `LED 2 = 0`, `LED 3 = +1`)
- **Blinking LED 4–15** = Scale degree (`LED 4` = tonic root up through the scale's length)
- When stopped, each new note bucket triggers a 140 ms audio (+ MIDI Out) preview.

### Reading the Probability & `A:B` Condition LEDs (`SPACE OUT`)
The `SPACE OUT` dial is split cleanly at **12 o'clock**:

#### Left Half (7 o'clock → 12 o'clock): Trigger Probability (`0% → 100%`)
- **Full CCW**: **0%** (muted / never plays; all step LEDs off)
- **7 o'clock → 11:30**: **1% → 99%** probability (solid LEDs **1–16** fill up like a level bar — 8 LEDs = 50%)
- **12 o'clock detent**: snaps cleanly to **100% (Always)** (all 16 LEDs lit solid; stored as `0`, 100% compatible with stock patterns)

#### Right Half (12 o'clock → 5 o'clock): Elektron-Style `A:B` Trig Conditions
Triggers only on loop **`A`** out of every **`B`** loops (counted per pattern, or per full cycle when playing a pattern chain):

`1:2`, `2:2`, `1:4`, `2:4`, `3:4`, `4:4`, `1:8`, `2:8`, `3:8`, `4:8`, `5:8`, `6:8`, `7:8`, `8:8`

- **LEDs 1–8 (one blinking LED)** = **`A`** (which loop triggers: LED 1 = 1st, LED 4 = 4th, LED 8 = 8th)
- **LEDs 9–16 (solid bar)** = **`B`** (cycle length):
  - **LEDs 9–10 solid** (2 LEDs) = **`:2`** (every 2 loops)
  - **LEDs 9–12 solid** (4 LEDs) = **`:4`** (every 4 loops)
  - **LEDs 9–16 solid** (8 LEDs) = **`:8`** (every 8 loops)

*Example*: Blinking **LED 3** + solid **LEDs 9–12** = **`3:4`** (triggers on loop 3 of every 4 loops).

---

## 3. The 16 Generative Sequencer Modes (`MEMORY` + `REC` both blink)

Enter **Mode Picker** by pressing **`[MEMORY] + [REC]` twice** from Normal Mode (both **`MEMORY`** and **`REC`** blink).
- **Tap step 1–16** to select the current pattern's engine (each mode loads musical sweet-spot defaults for Mod 1 & Mod 2 when selected).
- **Tweak Mod 1 (`[FUNC] + LPG2`) & Mod 2 (`[FUNC] + SPACE OUT`)** right inside Mode Picker **or** at any time during Normal playback — step LEDs show a live visual meter while `FUNC` is held, then snap back on release.
- **Per-pattern saving**: Each pattern saves its **Mode, Mod 1, Mod 2, and all 16 step conditions** inside pattern memory (`FUNC + MEMORY`). When you **chain patterns**, the volca modular automatically switches engines per bar!
- **Per-step conditions apply everywhere**: Every probability and `A:B` condition set in Step Edit is honoured across all 16 modes.

### Complete Mode Reference

| Step | Mode | Description | Mod 1 (`FUNC + LPG2`) | Mod 2 (`FUNC + SPACE OUT`) |
|---|---|---|---|---|
| **1** | **Normal** *(Stock + Step Cond)* | Standard forward playback (or stock Bounce / Stoch via `FUNC+11/12`). Turning both stock `BOUNCE` + `STOCH` on here automatically engages Mode 2. | **Global Random Octave**: off at 0 → increasing prob & range up to full 6-oct range. | **Global Gate Dropout**: `0` = 100% play → clockwise adds sparse random dropouts (down to ~10%). |
| **2** | **Bounce + Stoch** | Stochastic moves (+1, +2 skip, repeat, -1 back) reflected smoothly off the first & last Active Step walls. | **Random Octave Depth**: off → ±1 oct → ±1–2 oct → full playable range at max. | **Stochastic Chaos**: `0` = pure smooth bounce · 12 o'clock = balanced stochastic · max = wild leaps, repeats & reversals. |
| **3** | **Turing Machine** | In-scale shift register seeded from your pattern's notes. Loops over `L` steps and mutates scale degrees over time. | **Mutation / Lock**: `0` = **0% Locked Loop** · 7–11 o'clock = subtle evolving · **12 o'clock = Double-Length Flip** (alternating inverted loops!) · 1–5 o'clock = heavy evolution → 100% random. | **Loop Length `L`**: selects **`2, 3, 4, 6, 8, 12, 16`** steps *(shown on LEDs 1..`L`)*. |
| **4** | **Brownian / Drunk Walk** | Smooth random walk along active steps with reflective wall bounces. | **Leap & Octave Drift**: left half = smooth ±1 step walk · right half = ±2/±3 hops + octave drift. | **Direction Bias**: left = backward drift · 12 o'clock = symmetric drunk walk · right = forward drift. |
| **5** | **Pendulum + Fold & Prob** | Deterministic ping-pong (`1 → 16 → 1`) across active steps. | **Bipolar Octave Fold**: **12 o'clock = off** · turn **left** for downward `-1/-2 oct` fold · turn **right** for upward `+1/+2 oct` fold. | **Gate Dropout Probability**: `0` = 100% play → clockwise introduces sparse generative rests. |
| **6** | **Euclidean Trigger Mask** | Plays your melody gated by exact Bjorklund Euclidean rhythms `E(k, N)` over `N` active steps. | **Pulse Count `k`**: `1..N` hits *(live LEDs display the actual Euclidean beat pattern!)*. | **Rotation / Phase**: shifts the beat mask `0..N-1` steps *(blinking LED shows beat 1!)*. |
| **7** | **Polyrhythmic Stride** | Jumps forward by fixed stride `k` modulo active steps — instant polymetric arpeggios & shifting accents. | **Stride `k`**: selects **`1, 2, 3, 4, 5, 6, 7, 9`** steps/tick *(LEDs 1..`k`)*. | **Wrap Downbeat Lift**: probability (`0–100%`) of lifting `+1` octave whenever the stride wraps past step 1. |
| **8** | **Woggle (Buchla 266)** | Buchla *Source of Uncertainty*: morphs each step's recorded pitch toward a correlated stepped/smooth random walk in scale. | **Morph**: `0` = pure stored pattern · 12 o'clock = musical intervals · max = full chaotic Buchla leaps. | **Slew / Correlation**: `0` = slow drifting melodic contour · max = uncorrelated white S&H jumps. |
| **9** | **Krell (Self-Clocking)** | Classic Todd Barton Krell patch: each note's pitch dynamically modulates the time until the next trigger (works on internal clock, MIDI clock & Sync In!). | **Time Depth & Polarity**: **12 o'clock = steady clock** · turn **right** = high pitch faster / low pitch slower (up to 3× faster or 3× slower!) · turn **left** = inverted (low fast / high slow). | **Pitch-Coupled Gate & Rests**: scales gate length (`8..56` sub-ticks) and gentle dropouts with pitch. |
| **10** | **Ratchet / Bouncing Ball** | Tempo-synced sub-tick re-trigger burst engine (`72` ticks/step) — great for pinging the Dual LPG (also re-triggers MIDI Out!). | **Burst Count & Prob**: `0` = off → sweeps probability and **`2x..8x`** bursts *(shown on LEDs 1..8)*. | **Timing Curve**: left = **Decelerating (Bouncing Ball)** · center = **Even** · right = **Accelerating** rush into next step. |
| **11** | **Call & Response** | Plays the first phrase forward ("Call"), then mirrors/inverts/octave-shifts the second phrase ("Response"). | **Response Transform Prob**: increases likelihood of retrograde step mirror, pitch inversion around tonic, and octave flips. | **Phrase Form**: left = `4+12` split · center = `8+8` split · right = **`A-A-A-B` 4-bar form** (3 straight bars, 4th bar transformed!). |
| **12** | **Gravity Wells** | Anchor steps act as magnetic attractors pulling the wandering playhead back to rhythmic downbeats. | **Pull Strength**: `0` = free traversal · 12 o'clock = elastic tension & release · max = snapped tightly to anchors. | **Anchor Grid** *(shown on LEDs)*: **4/4** (`1,5,9,13`) · **3/4** (`1,4,7,10,13`) · **5/8** (`1,6,11,16`) · **Notes-Only** (recorded notes act as wells). |
| **13** | **Pitch-Sort Arpeggiator** | Automatically sorts all active steps containing notes by pitch and arpeggiates them. | **Order & Span**: 4 quadrants (**Up · Down · Up-Down · Random**); upper half of each quadrant adds **+1 octave** cycling! | **Repeat / Stutter Prob**: `0` = strict arp → clockwise adds rhythmic note repeats and stutters. |
| **14** | **Micro-Loop / Stutter** | Locks playback into a short sliding slice window (granular beat-repeat / glitch). | **Slice Length `W`**: selects **`1, 2, 3, 4, 6, 8, 12, 16`** steps *(LEDs 1..`W`)*. | **Jump Probability**: `0` = locked stutter · 12 o'clock = periodic slice jumps · max = continuous granular jumping. |
| **15** | **Markov / Interval Echo** | Treats your recorded melody as relative scale intervals (`Δdegree`) applied cumulatively — self-transposing canons! | **Interval Drift**: `0` = strict recorded intervals · clockwise mirrors/perturbs intervals in scale. | **Home Pull / Reset**: `0` = free infinite drift · mid = periodic return to original melody · max = resets every bar (tight canon). |
| **16** | **Dual Cursor (Poly-Step)** | Runs two independent step cursors (`A` forward, `B` counter-stride/reverse) simultaneously for hocketed counterpoint. | **Cursor B Stride**: selects **`-1 (rev), +2, +3, +4, +5, +7, -2, Random`**. | **A / B Balance**: left = mostly A · **12 o'clock = strict 50/50 alternating hocket** · right = mostly B + **`+1 oct` separation** on Cursor B! |

---

## 4. Pattern-Chain Recording

Stock 1.08 locks out recording whenever a pattern chain is active. With this firmware:
1. **Create a chain**: hold **`MEMORY`**, tap the **first** and **last** pattern (e.g. `1` and `4` for a 64-step sequence).
2. **Live & Motion Recording**: press **`REC` + `PLAY`** (or **`REC`** while playing) — notes and knob motion record continuously across **all** patterns in the chain. Motion recording spans the entire 64-step chain and auto-stops after one full cycle.
3. **Multi-Pattern Step Recording**: press **`FUNC + REC`** — enters Step Rec on the first chained pattern and automatically wraps from step 16 into step 1 of the next chained pattern (flashing that slot's LED).
4. **Mix Modes Across a Chain**: select a different Sequencer Mode (e.g., Mode 6 Euclidean on Pattern 1, Mode 10 Ratchet on Pattern 2, Mode 3 Turing on Pattern 3, Mode 9 Krell on Pattern 4) and chain Patterns 1–4!
5. **Clear Whole Chain**: press **`FUNC + step 16`** (`CLEAR ALL`) while chained to wipe all chained patterns cleanly *(preserves each pattern's selected Sequencer Mode)*.
6. **Save Whole Chain**: press **`FUNC + MEMORY`** (`WRITE`), then tap **any** step inside the chain — flashes and saves **every** pattern in the chain to flash memory (including notes, motion, step conditions, and custom modes) while keeping the chain active! Tapping a slot *outside* the chain saves just the currently playing pattern to that slot.

---

## 5. Sequencer MIDI Out & Knob / CC Soft Takeover

### Sequencer MIDI Out *(requires MIDI OUT mod wired to `MIDI_TX` pad)*
- Every sequencer step — including all **16 generative modes**, **Turing/Woggle/Markov pitch transforms**, **octave jumps**, **skipped probability/`A:B` steps**, and **Ratchet re-triggers** — transmits matching **MIDI Note On / Note Off** messages on your configured MIDI channel.
- Legato / tied steps cleanly transmit the new Note On before releasing the old Note Off.
- **Hidden Stock MIDI Settings**: once your volca modular has received at least one MIDI byte, hold **`MEMORY`** at power-on to set the MIDI channel (`REC` saves), or hold **`FUNC`** at power-on for global MIDI RX toggles (steps 6 & 7).

### Knob / MIDI CC Soft Takeover (CC 40–49)
- Incoming MIDI CCs 40–49 control parameters smoothly without fighting physical knobs.
- Turning a physical knob takes priority for 500 ms (ignoring incoming CCs while you tweak); after an incoming CC takes over, the physical knob is ignored until it reaches or crosses the CC value.

---

## 6. Flashing & Recovery Guide

> **Warning:** Never play firmware update `.wav` files through speakers or headphones — the full-scale FSK audio tones can damage hearing or speakers.

### Flashing Steps
1. Connect your playback device to **`SYNC IN`** with a **stereo 3.5 mm TRS cable** (not mono TS). Disable EQ, crossfade, and notification sounds.
2. Turn the volca modular **ON** while holding **`MEMORY + PLAY`**.
   - **`MEMORY` + `FUNC`** light up **solid** (update mode with version check bypassed).
   - *(Do **not** hold `MEMORY + FUNC` — that is factory reset confirmation; do **not** hold `FUNC + PLAY` — that rejects 1.08 with blinking `REC`.)*
3. Play `build/all/volcamodular_0108_mod.wav` from the beginning (~4 minutes) at ~70–100% clean output volume.
   - `REC` lights up and step LEDs **1–16** fill progressively.
4. When all four buttons (**`PLAY + REC + MEMORY + FUNC`**) light up solid, turn **OFF**, unplug `SYNC IN`, and power back on.

To revert to factory stock 1.08 at any time, flash `volcamodular_sys_0108.wav` using the exact same steps (the bootloader is never modified).

### Bootloader Error Codes (4-bit binary on transport LEDs)
`FUNC = 1`, `MEMORY = 2`, `REC = 4`, `PLAY = 8`:
- **`REC` blinking (4)**: held `FUNC + PLAY` instead of **`MEMORY + PLAY`**.
- **`REC + FUNC` blinking (5)**: audio level / pulse timing glitch — check TRS cable, adjust volume, play uncompressed WAV at 44.1 kHz.
- **`REC + MEMORY` (6)** / **`REC + MEMORY + FUNC` (7)**: signal dropout or checksum error — disable OS notifications and retry.
- **`PLAY` blinking (8)**: final CRC check failed — retry transfer.
