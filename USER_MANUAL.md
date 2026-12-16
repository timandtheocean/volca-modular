# Korg volca modular — C266 mod: User Manual

![Korg volca modular](docs/KorgVolcaModular.jpg)

Welcome to the custom firmware for the **Korg volca modular** (based on stock **v1.08**, combined image `build/all/volcamodular_0108_mod.wav`).
The sequencers where originally designed for UART (Universal Algorithmic Resample Tracker an audio app under development. 

Comming soon [http://uartracker.eu]



This firmware keeps **100% of stock volca modular functionality intact** while adding:
- **Step Edit Mode**: tap any step `1–16` to select it, then turn **`LPG2`** for scale-honouring pitch and **`SPACE OUT`** for 0–100% probability or `1:2..8:8` trig conditions (Catch-protected so filter and reverb never change!)
- **16 Generative West Coast Sequencer Modes** saved per pattern
- **16-Preset Stereo Delay + Dattorro / Beads Reverb (`SPACE OUT`)**: 8 Reverb + 8 Delay/Delay→Reverb presets (`[MEM] + SPACE OUT`), tweakable Decay/Feedback (`[MEM] + TIME`), Clean (`0`) vs. Mode 4 `[TAPE]` Drive (`[MEM] + LPG2`), and CV modulation of Reverb Decay / Delay Time
- **Mode 4 — Global Inter-Volca Link / Swarm Engine & Hybrid On-Device Chord Progression Editor**: unique Device ID (`1–16`) from one firmware, **global flash-persisted Swarm config** (survives pattern switches & chaining!) with instant **`[FUNC] + [MEMORY] + [PLAY]`** ON/OFF toggle from any mode, **16 editable & flash-savable chord progressions** (pre-loaded with Ambient/West Coast, Cinematic/Neo-Soul, and Scale-Adaptive Diatonic progressions with smooth voice-leading & strict active-scale lock), **Hybrid Chord Editor** (per-step custom Note Builder in active scale + Root/Quality dial + **`TIME`** per-step chord length + live 4-Volca audition), **4-Voice Polyphonic MIDI Chord Out** (`FUNC + 14` / `CC 116`) for external polysynths/DAWs, **~59-byte live SysEx Pattern Relay**, Cross-Mod, Step Poke, Note/Turing Inject, Hocket, Pattern Sync, Ring-Safe Soft Thru, and custom **MIDI CCs 102–116**
- **Automatic Catch Mode** (`TIME`, `LPG1 CUTOFF`, `LPG2 CUTOFF` & `SPACE OUT` never alter your sound during or after editing!)
- **Pattern-Chain Recording** (record live notes, 64-step motion, and multi-pattern step sequences across chained patterns)
- **Sequencer MIDI Out** & **Knob / MIDI CC Soft Takeover**

---

## 1. Quick-Reference Cheat Sheet

### Mode Cycle (`[MEMORY] + [REC]`), Swarm / Chord Editor (`[FUNC] + [MEMORY] + [REC]`) & Swarm Toggle (`[FUNC] + [MEMORY] + [PLAY]`)
Hold **`MEMORY`** and press **`REC`** at any time (stopped or playing) to cycle between the everyday edit modes:

| Shortcut | Mode | `REC` LED | `MEMORY` LED | `FUNC` LED | Step LEDs 1–16 |
|---|---|---|---|---|---|
| *(Default)* | **Normal Mode** | Stock (off / solid Live REC) | Stock (off / solid when held) | Off | Stock keyboard / playhead |
| **`[MEMORY] + [REC]` (1st)** | **Step Edit Mode** | **Blinking** | **Off** | Off | Solid = steps with notes · Asymmetric pulse = selected step |
| **`[MEMORY] + [REC]` (2nd)** | **Mode Picker (1–16)** | **Blinking** *(in sync)* | **Blinking** *(in sync)* | Off | Blinking LED = active Sequencer Mode (1–16) |
| **`[MEMORY] + [REC]` (3rd)** | **Back to Normal** | Stock | Stock | Off | Stock |
| **`[FUNC] + [MEMORY] + [REC]` (1st)** | **Swarm Setup** | **Alternating blink** | **Alternating blink** *(MEM ↔ REC)* | **Solid ON** = Swarm Enabled · Off = Disabled | **1–8** (blinking) = RX Mode · **9–16** (solid) = TX & Routing |
| **`[FUNC] + [MEMORY] + [REC]` (2nd)** | **Chord Editor (Step View)** | **Blinking** *(in sync)* | **Off** | **Blinking** *(in sync)* | Solid = steps with chords · Asymmetric pulse = selected step |
| *(Inside Chord Editor: tap **`REC`**)* | **Chord Editor (Note Builder)** | **Solid ON** | **Off** | **Solid ON** | Solid = chord notes in active scale (`1–16`) |
| **`[FUNC] + [MEMORY] + [PLAY]`** | **Swarm Master ON / OFF** *(from ANY mode!)* | Brief flash | Brief flash | Brief flash | Brief all-ON (enabled) or all-OFF (disabled), stays in current mode! |

- **Global Swarm Freedom & Master Toggle**: Swarm configuration lives **globally in flash** (never wiped when switching or chaining patterns!). Press **`[FUNC] + [MEMORY] + [PLAY]`** from **any** mode to toggle Swarm ON or OFF without leaving your current mode or erasing your RX/TX/Target/Progression rig. While Swarm is ON, you have unrestricted access to Normal, Step Edit, Mode Picker, Pattern Switch/Chain, Scale/Tonic, Active Step, Step Rec, and Space Out FX—and **incoming synth MIDI CCs (`40–49`) are always ignored** so upstream gear never fights your knobs (custom CCs `102–116`, Clock, Notes, Link SysEx, and Thru continue working; disabling Swarm immediately restores CC `40–49`).
- **Entering & Exiting Swarm Setup / Chord Editor**: hold **`FUNC` + `MEMORY`** (in either order) and press **`REC`** to cycle `Swarm Setup → Chord Editor → Normal`. Cleanly **tap `FUNC`** from Step Edit, Mode Picker, Swarm Setup, or Chord Editor Step View to return straight to Normal Mode (tapping `FUNC` inside Note Builder steps back to Chord Editor Step View first).
- **Quick Jump**: pressing **`REC`** alone inside **Mode Picker** jumps directly to **Step Edit Mode**; inside **Swarm Setup**, tapping **`REC`** immediately pushes your current pattern via live SysEx (and **holding `REC` + tapping step `1–16`** beams directly to Device ID `1–16`); inside **Chord Editor**, tapping **`REC`** toggles between **Step View** and **Note Builder** (and **holding `REC` + tapping step `1–16`** quick-clears or pastes a chord).
- **Switch Patterns While Editing**: hold **`MEMORY`** inside any editor page to view/select patterns normally — `MEMORY` LED switches to solid while held, then restores your editor LEDs on release.

### The Three Modifiers (Zero Sound Alteration!)
All three modifiers sit along the top-right corner of the panel:
- **Live Link Macro / Target**: **`[FUNC] + LPG1 CUTOFF`** *(Normal Mode = Live Link Depth 0–100%; Link Mode = Target Device ID: Next / 1–16 / All)*
- **Modifier 1**: **`[FUNC] + LPG2 CUTOFF`** — *Pitch, Octave, Stride, Mutation, Burst Count, Progression / Voice Role*
- **Modifier 2**: **`[FUNC] + SPACE OUT`** — *Probability, `A:B` Conditions, Rotation, Curve, Grid, Balance, Slow Broadcast Rate (`16/32/64/128` steps) / Follow Style*

#### Automatic Soft Takeover / Catch Mode
Turning `LPG1 CUTOFF`, `LPG2 CUTOFF`, or `SPACE OUT` while editing **never** changes your filter cutoff or reverb level (and never sends CC 47–49):
1. **While editing** (`FUNC` held, holding a step in Step Edit, or turning directly inside Link Mode): the knob is intercepted before reaching the synth engine. Your LPG1/LPG2 cutoffs and Space Out reverb stay frozen.
2. **After releasing `FUNC` / leaving the editor**: the knob stays **locked** at its real synth sound value — even if you left `SPACE OUT` at 100% while picking a 128-step rate and accidentally nudge it later, **you will NOT get a reverb blast**.
3. **To regain normal sound control**: simply sweep the knob smoothly back across where the real sound level was (within ~1% or crossing past it) to "catch" it.

---

## 2. Step Edit Mode (`REC` blinks, `MEMORY` off)

Step Edit Mode works on top of **all 16 Sequencer Modes** and keeps stock Live `REC` and stock `FUNC + REC` (Step Record) untouched.

### Controls Inside Step Edit Mode

| Action | Result |
|---|---|
| **Tap step 1–16** | Select step for editing (stays selected until you tap another step or exit; plays a 140 ms pitch preview when stopped). |
| **Turn `LPG2 CUTOFF`** | Directly set the selected step's **pitch** in the active scale & tonic (no need to hold a step or `FUNC`; Catch-protected so filter cutoff never changes!). |
| **Turn `SPACE OUT`** | Directly set the selected step's **probability (`0–100%`)** or **`A:B` trig condition** (no need to hold a step or `FUNC`; Catch-protected so reverb never changes!). |
| **Press `REC`** | Remove note on an occupied step (remembers that step's exact note), or press `REC` again on an empty step to recover that removed note / add a note (previews note when stopped, clears 0%-prob trap & ties). Selected step uses an asymmetric cursor pulse: **mostly ON (80%) with a brief dark dip** = note present; **brief bright blip (20%)** = empty step. |
| **Press `PLAY`** | Start / stop audition loop while remaining in Step Edit Mode. |
| **Hold step 1–16 + turn `LPG2` / `SPACE OUT`** | Also selects that held step on the fly while editing pitch or probability. |

*(Step LEDs return automatically to showing recorded notes + blinking selected step ~0.9 s after you stop turning `LPG2` or `SPACE OUT`.)*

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
- **Tweak Mod 1 (`LPG2`) & Mod 2 (`SPACE OUT`)** right inside Mode Picker — just turn the knobs (no `FUNC` needed, just like Step Edit). Your sound is untouched (Catch-protected) until you exit; the step LEDs show a live meter, then return to the mode view. During Normal playback use **`[FUNC] + LPG2`** / **`[FUNC] + SPACE OUT`**.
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

## 4. Mode 4: Global Inter-Volca Link / Swarm Engine & On-Device Chord Editor

Connect multiple volca modulars via MIDI (`MIDI_TX → MIDI_RX` in a daisy chain, MIDI splitter, or a closed **4-Volca ring `V1 → V2 → V3 → V4 → V1`**)—or drive an external polysynth/DAW via **4-Voice Polyphonic MIDI Out**—to compose & save custom chord progressions on the device, harmonize in real time with smooth voice-leading, cross-modulate generative engines, or pass & mutate sequences live via compact SysEx.

### Global Persistence & Instant ON / OFF Toggle (`[FUNC] + [MEMORY] + [PLAY]`)
- All Swarm settings (`enabled`, `RX`, `TX`, `Mod 1`, `Mod 2`, `Target`, `Depth`, `Progression`, `Poly MIDI Out`) plus all **16 editable chord progressions** are stored **globally in flash** (`SVDHEAD`/`GLOB` `+0x3D10`, committed automatically on power-off).
- **Switch patterns or chain patterns freely**—Swarm stays active across all 16 patterns without losing your rig!
- Press **`[FUNC] + [MEMORY] + [PLAY]`** from **any mode** to toggle Swarm **ON** (all 16 LEDs briefly flash solid) or **OFF** (all 16 LEDs briefly clear) without leaving your current screen or erasing your settings.
- Whenever Swarm is **ON** (or Swarm Setup / Chord Editor is open), incoming synth **CCs `40–49` are ignored** so connected gear never fights your panel knobs (CCs `102–116` still work); disabling Swarm immediately restores CC `40–49`.

### Assigning Each Volca a Unique Device ID (`1–16`) — One Single Firmware!
You flash the **exact same WAV** (`build/all/volcamodular_0108_mod.wav`) onto every volca modular. This firmware **unhides** Korg's built-in power-on MIDI Channel / Device ID menu immediately (no prior MIDI byte needed):
1. Hold **`MEMORY`** while turning the volca modular **ON**.
2. Tap step **`1–16`** to set that unit's permanent **Device ID / MIDI Channel** (e.g. `1` on Volca 1, `2` on Volca 2, `3` on Volca 3, `4` on Volca 4).
3. Press **`REC`** to save to flash (`PLAY` cancels).
*(Holding **`FUNC`** at power-on also always exposes MIDI Clock RX on step 6 and MIDI Note/CC RX on step 7.)*

### Split Strip Controls Inside Swarm Setup (`[FUNC] + [MEMORY] + [REC]` 1st press)
*(`MEMORY ↔ REC` alternating blink; **`FUNC` LED solid ON = Swarm Enabled**, OFF = Disabled. Tapping any RX `2–8` or TX `9–16` step automatically enables Swarm. Press **`[FUNC] + [MEMORY] + [REC]`** again to enter the **Chord Editor**, or tap **`FUNC`** to return to Normal while Swarm keeps running.)*

| Steps | Function | LED |
|---|---|---|
| **1–8** | **RX Influence Mode** *(pick 1)* | **Blinking** LED shows active RX mode |
| **9–16** | **TX & Routing Toggles** *(multi-select)* | **Solid** LEDs show active TX / routing flags |

#### Steps 1–8 — RX Modes (How This Volca Reacts)

| Step | RX Mode | Behavior |
|---|---|---|
| **1** | **RX Off** | Standard MIDI Note / CC playback *(custom CCs 102–116 still work)*. |
| **2** | **Harmony: Triad / Chord** | Syncs **Scale & Tonic** to Conductor and voices notes to the active chord! **Mod 1 (`LPG2`)** selects Voice Role (`1` Root · `2` **3rd** · `3` **5th** · `4` **7th/6th** · `5` 3rd +1 oct · `6` 5th +1 oct · `7` 7th +1 oct · `8` Auto-Arp Triad). **Mod 2 (`SPACE`)** selects Follow Style: **Chord Lock** (1–5) · **Rhythmic Voicing** (6–10) · **Progression Transpose** (11–16). Also reacts to plain incoming MIDI Notes! |
| **3** | **Harmony: Bass** | Syncs **Scale & Tonic** to Conductor and anchors pitch in deep bass register! **Mod 1 (`LPG2`)** selects Bass Role (`1` Root `-2 oct` · `2` Root `-1 oct` · `3` Root/5th `-2 oct` alternating · `4` Root/5th `-1 oct` alternating). **Mod 2 (`SPACE`)** selects **Chord Lock** vs **Rhythmic Bass**. |
| **4** | **Pattern Relay RX** | Receives live **59-byte SysEx sequences** without ever stopping playback! **Mod 1 (`LPG2`)** sets **Arrival Mutation Depth (0–100%)** so each Volca transforms the pattern before passing it on. Receiver keeps its own global Swarm settings. |
| **5** | **Cross-Mod (Mod 1 & 2)** | Incoming MIDI Notes or upstream Pitch→Mod telemetry dynamically shift this unit's `custom_seq` Mod 1 & Mod 2 (scaled by **Mod 1** × Live Depth). |
| **6** | **Step Poke / Reverse** | Incoming MIDI Notes nudge the playhead `±1` step, flip `BOUNCE` direction, or trigger 3× ratchet bursts (selected by **Mod 1**). |
| **7** | **Note / Turing Inject** | Incoming MIDI Notes inject pitches directly into the current step and seed the Mode 3 Turing Machine shift register in scale. |
| **8** | **Hocket / Call & Response** | Answers on empty steps whenever an upstream Volca drops a note (via probability / `A:B` / Euclidean / Krell) or sends a note. |

#### Steps 9–16 — TX & Routing Toggles (Independent ON / OFF)

| Step | Toggle | Behavior |
|---|---|---|
| **9** | **TX Harmony Conductor** | Runs the selected **Chord Progression (1–16)** and broadcasts Scale, Tonic, Chord Root & exact Quality or custom 16-key mask (`F0 7D 56 01 ...`, 14 B / 17 B) on each step's custom `TIME` length or the slow Mod 2 rate — plus immediately on scale/tonic change, touch-strip play, Chord Editor audition, or MIDI note/CC! |
| **10** | **TX Pattern Relay** | Auto-sends this unit's live pattern via compact 59-byte SysEx (`F0 7D 56 02 ...`, ~19 ms) every `16 / 32 / 64 / 128` steps to the configured Target (`LPG1`). |
| **11** | **TX Bake / Mutate Engine** | Captures evolved notes from Turing / Woggle / Markov / octave engines into the outgoing Pattern Relay (plus optional outgoing mutation). |
| **12** | **TX Pitch → Mod Telemetry** | Broadcasts this unit's live melodic contour to drive downstream `RX 5 (Cross-Mod)` units. |
| **13** | **TX Hocket Drops** | Sends a trigger downstream whenever step probability / `A:B` / Euclidean drops a note (`RX 8 Hocket`). |
| **14** | **TX Pattern / Chain Sync** | Broadcasts pattern slot switches (`1–16`) so linked Volcas switch patterns in lockstep. |
| **15** | **Ring-Safe Soft Thru** | Forwards Broadcast & non-matching targeted SysEx downstream with `src_id != me` and `TTL` loop protection (essential for chains and closed 4-Volca rings!). Also blocks MIDI Clock `0xF8` ring echo back into the Conductor. |
| **16** | **Bar-Quantized Apply** | **ON**: stages incoming Relay patterns and swaps cleanly on the next bar downbeat. **OFF**: applies immediately. |

### Knobs & Instant Pattern Push Inside Mode 4
All three knobs work directly inside Mode 4 (with or without `FUNC`, **Catch-protected**; step LEDs return to the split RX/TX view 0.9 s after you stop turning):
- **`LPG1 CUTOFF`** → **Target Device ID**: blinking LED 1 = **Next Neighbor** *(ring relay default)* · solid LED `1–16` = **Specific Device ID `1–16`** · all 16 blinking = **Broadcast All**.
- **`LPG2 CUTOFF`** → **Link Mod 1**: Progression `1–16` (on Conductor) · Voice Role (on Harmony Triad/Bass) · Mutation / Influence Depth (on Relay / Cross-Mod / Poke).
- **`SPACE OUT`** → **Link Mod 2**:
  - On Conductor / TX Pattern Relay → **Slow Broadcast / Relay Rate**:
    - Far left (**1 LED**): **Manual / Note-Triggered Only**
    - Zone 2 (**2 LEDs**): **Every 16 steps** *(1 bar)*
    - Zone 3 (**4 LEDs**): **Every 32 steps** *(2 bars)*
    - Zone 4 (**8 LEDs**): **Every 64 steps** *(4 bars)*
    - Far right (**16 LEDs**): **Every 128 steps** *(8 bars)*
  - On Harmony Followers → **Follow Style**: Chord Lock (LEDs 1–5) · Rhythmic Voicing (LEDs 6–10) · Progression Transpose (LEDs 11–16).
- **Tap `REC`** (inside Mode 4) → **Push Pattern Now** via live 59-byte SysEx to the configured Target (`LPG1`).
- **Hold `REC` + tap step `1–16`** (inside Mode 4) → **Direct Beam** your current pattern straight to **Device ID `1–16`** (passes silently through intermediate Soft Thru units!).
- **Live Macro in Normal Mode**: **`[FUNC] + LPG1 CUTOFF`** *(Catch-protected)* scales **Link Depth / Mutation Intensity (`0–100%`)** live while jamming!
- **Global Persistence**: all Swarm settings (`Enabled, RX, TX, Mod 1, Mod 2, Target, Depth, Progression, Poly MIDI Out`) and all **16 custom chord progressions + per-step lengths** save globally to flash (`GLOB +0x3D10`) on power-off and survive pattern switches, chaining, and `CLEAR ALL`.

---

### Hybrid On-Device Chord Progression Editor (`[FUNC] + [MEMORY] + [REC]` 2nd press)

Create, audition, and permanently save your own **1-to-16-step chord progressions** across **all 16 editable progression slots** directly on the volca modular—with **per-step custom chord notes**, **per-step chord length**, **live 4-Volca audition**, and **4-Voice Polyphonic MIDI Out** for external polysynths and DAWs!

#### Sub-View 1: Progression Step View (`FUNC` + `REC` blinking in sync)
*Solid LEDs = steps containing a chord (empty steps are skipped automatically, so populate steps 1–4 for 4 chords, 1–6 for 6 chords, or up to all 16 steps!); asymmetric pulse = selected step.*

| Control | Action |
|---|---|
| **Tap step `1–16`** | Select chord step & **audition live** (all 3 follower Volcas immediately sound their 3rd / 5th / Bass voices for ~450 ms even when stopped & regardless of Follow Style; standalone single Volca plays a 4-note rolled arpeggio!). |
| **Tap `REC`** | Enter **Sub-View 2: Note Builder** for the selected step. |
| **Hold `REC` + tap step `1–16`** | Quick-clear an occupied step (remembers chord) or paste last chord onto an empty step. |
| **Turn `TIME`** *(Catch-protected)* | Set **per-step chord length**: Blinking LED 1 = **Auto (Global Rate)** · Solid bar `1..16` = **`4, 8, 16, 24, 32, 48, 64, 96, 128` steps** (from 1 beat to 8 bars!). |
| **Turn `LPG1 CUTOFF`** *(Catch-protected)* | Select **Progression Slot `1–16`** (blinking LED `1–16`)—immediately sets it as the active Swarm progression. |
| **Turn `LPG2 CUTOFF`** *(Catch-protected)* | Quick **Chord Root** on the selected step (scale degree in active scale `1–12`, or `C..B` in Chromatic). |
| **Turn `SPACE OUT`** *(Catch-protected)* | Quick **Chord Quality / Voicing** (12 scale-native voicings in active scale: Triad, Sus2, Sus4, 7th, Add9, 9th, 6th, Open 5th, Quartal, Spread, Sus9, Dyad; or 15 chromatic qualities in Chromatic). |
| **`[FUNC] + step 14`** | **Toggle 4-Voice Polyphonic MIDI Out ON / OFF** (flashes LEDs `1–4` = ON, auto-enables Conductor + Swarm; flashes LED `1` = OFF; hold `FUNC` to see LED `14` lit when ON). |
| **`[FUNC] + step 15`** | **Clear Progression** (blanks all 16 steps of active slot for a fresh canvas; never clears your synth sequence!). |
| **`[FUNC] + step 16`** | **Reset Slot to Factory** (restores active slot `1–16` to its built-in Factory progression; never clears your synth sequence!). |
| **`[FUNC] + [MEMORY]` + slot `1–16`** | **Save / Copy** the current progression (chords + per-step lengths) to any slot `1–16` (4× LED flash confirmation; all edits also auto-save to flash on power-off!). |
| **Tap `FUNC`** | Exit Chord Editor back to Normal Mode (pick & play your saved progression in Swarm!). |

#### Sub-View 2: Note Builder (`FUNC` + `REC` solid ON)
*Step LEDs `1–16` map **1-to-1 to the active Volca scale** (`fw_scale` & `fw_tonic`), matching the Volca Modular touch strip (`step 4 = Tonic root`). Every key always plays strictly in your active scale!*

| Control | Action |
|---|---|
| **Tap key `1–16`** | Toggle that scale note **ON / OFF** in the selected step's chord—immediately plays that scale note locally AND triggers all 3 Swarm followers + 4-Voice Poly MIDI Out live! |
| **Turn `LPG2` / `SPACE OUT`** | Pre-fill Root + Quality/Voicing and immediately display the generated notes on the 16 LEDs so you can add/remove individual notes freely. |
| **Turn `TIME`** | Adjust this step's **chord length** (`Auto / 4..128` steps). |
| **Turn `LPG1`** | Step directly across **Chord Steps `1–16`** without leaving Note Builder. |
| **`[FUNC] + step 15`** | Clear just the selected step's chord (`0x0000`). |
| **Tap `REC` or tap `FUNC`** | Return to **Sub-View 1 (Step View)** and audition the completed chord! |

#### 4-Voice Polyphonic MIDI Chord Out (`[FUNC] + step 14` in Chord Editor, or `CC 116`)
- Plug `MIDI_TX` into **any external polysynth or DAW** tuned to this Volca's MIDI channel.
- Transmits **all 4 simultaneous chord voices** during both Chord Editor audition (~450 ms auto-release) and Swarm playback (smooth legato across each step's custom `TIME` length, with guaranteed Note-Off cleanup on chord advance, STOP, Swarm OFF, or Poly OFF—zero stuck notes!).
- Suppresses mono `seq_midi_out` on that channel while active so external polysynths receive clean 4-voice chords, while your Volca Modular's own analog synth voice continues playing normally out of its audio output (and Swarm SysEx still drives connected Volcas simultaneously!).

---

### The 16 Upgraded Pre-Loaded Chord Progressions (All 16 Editable & Resettable!)

All 16 slots feature **smooth nearest-note voice-leading** (eliminating octave leaps), **grounded bass voicing**, and **strict active-scale lock**: in **Chromatic** (`Scale 1`), slots 1–10 play lush chromatic extensions (`Sus2`, `Sus4`, `Maj9`, `Min9`, `9sus4`, `Maj6/9`, `Quartal`, `Open5`); whenever any musical **Volca scale (`2–13`)** is active, **every chord across all 16 slots strictly conforms to the active scale**!

#### Ambient & West Coast Modular (`1–5`)
| # | Name | Len | Voicings (in C) |
|---|---|---|---|
| **1** | **West Coast Drift** | 4 | `Csus2 – Fmaj9 – Gsus4 – Asus2` |
| **2** | **Buchla Fifths** | 4 | `C(Open5) – Bbsus2 – F(Open5) – Gm9` |
| **3** | **Lydian Horizon** | 4 | `Cmaj9 – D6/9 – Em9 – Dsus2` *(true Lydian)* |
| **4** | **Quartal Clouds** | 4 | `C(Quartal) – F(Quartal) – Ebmaj9 – Bb9sus4` |
| **5** | **Dorian Tape Loop** | 8 | `Cm9 – F9sus4 – Ebmaj7 – Dm7 – Cm9 – Abmaj7 – Gsus4 – Gm9` |

#### Cinematic, Neo-Soul & Emotional (`6–10`)
| # | Name | Len | Voicings (in C) |
|---|---|---|---|
| **6** | **Neo-Soul Velvet** | 4 | `Cmaj9 – Am9 – Fmaj9 – G9sus4` |
| **7** | **Midnight Backdoor** | 4 | `Fm9 – Bb9sus4 – Cmaj9 – Am9` |
| **8** | **Blade Runner Noir** | 4 | `Cm9 – Abmaj9 – Fm9 – Gsus4` |
| **9** | **Bittersweet Cinema** | 8 | `Cmaj9 – Em7 – Fmaj9 – Fm6 – Cmaj9 – Am9 – Dm9 – G9sus4` |
| **10** | **Cosmic Mediant** | 4 | `Cmaj9 – Abmaj9 – Ebmaj9 – Dbmaj9` |

#### Scale-Adaptive Diatonic (`11–16` — 100% Native to All 14 Volca Scales!)
| # | Name | Len | Scale-Degree Motion |
|---|---|---|---|
| **11** | **Diatonic Drift** | 4 | `I(7th) – V(sus4) – VI(9th) – IV(7th)` |
| **12** | **Diatonic Pendulum** | 4 | `I(9th) – IV(7th) – II(7th) – V(sus4)` |
| **13** | **Diatonic Modal Sway** | 4 | `I(sus2) – VII(triad) – VI(7th) – VII(sus4)` |
| **14** | **Diatonic Wave** | 8 | `I – II – III – IV – V – IV – III – II` *(open / quartal wave)* |
| **15** | **Diatonic Circle of 5ths** | 8 | `I – IV – VII – III – VI – II – V – I` *(7th / 9th voicings)* |
| **16** | **Live Note-Driven** | Dyn | Dynamically tracks live touch-strip, sequencer, or MIDI notes *(edit in Chord Editor to turn into a 16-step custom progression!)* |

*(Tip: even during Progressions **1–15**, playing a note on the Conductor's touch keyboard jumps the chord root live, and sending a MIDI Note to the Conductor advances the progression `+1` chord!)*

---

### Quick 4-Volca Ensemble Recipes

#### Recipe A — 4-Volca Harmony Ensemble (Ring `V1 → V2 → V3 → V4 → V1` or Chain)
1. Assign Device IDs `1, 2, 3, 4` at power-on (`MEMORY` + step `1..4` + `REC`). Sync tempo with analog `SYNC OUT → SYNC IN` cables (recommended) or MIDI Clock.
2. **Volca 1 (Conductor / Lead)**: `[FUNC]+[MEMORY]+[REC]` → **TX Step `9`** *(+ `15` Soft Thru; optionally RX Step `2` Role `1` Root if you want V1 locked to chord root too)* · `LPG2` = Progression `1–16` *(try `1` West Coast Drift, `6` Neo-Soul Velvet, or `11` Diatonic Drift)* · `SPACE OUT` = `32` or `64` steps.
3. **Volca 2 (Triad 3rd)**: Mode 4 → **RX Step `2`** + **TX Step `15`** *(Soft Thru)* · `LPG2` = **Role `2` (3rd)** · `SPACE OUT` = Chord Lock or Rhythmic Voicing.
4. **Volca 3 (Triad 5th / 7th)**: Mode 4 → **RX Step `2`** + **TX Step `15`** *(Soft Thru)* · `LPG2` = **Role `3` (5th)** or **Role `4` (7th/6th)** · `SPACE OUT` = Rhythmic Voicing.
5. **Volca 4 (Bass)**: Mode 4 → **RX Step `3`** + **TX Step `15`** *(Soft Thru)* · `LPG2` = **Role `1` (`-2 oct`)** or **Role `3` (Root/5th `-2 oct`)**.
6. **Jam & Compose Live**: Tap **`FUNC`** to exit Swarm Setup while keeping Swarm active — switch patterns, edit steps, or change FX freely! Toggle Swarm ON/OFF anytime with **`[FUNC] + [MEMORY] + [PLAY]`**, or press **`[FUNC] + [MEMORY] + [REC]`** twice on Volca 1 to build your own chords with live 4-Volca audition!

#### Recipe B — 4-Volca Ring "Pass & Mutate" Pattern Relay (`V1 → V2 → V3 → V4 → V1`)
1. On **all 4 Volcas**: Mode 4 → **RX Step `4`** (Pattern Relay RX) + **TX Step `10`** (Pattern Relay TX) + **TX Step `11`** (Bake Engine) + **TX Step `15`** (Soft Thru) + **TX Step `16`** (Bar-Quantized Apply).
2. Set `LPG1` = **Next Neighbor** (blinking LED 1), `LPG2` = **Mutation Depth** (`15–40%`), `SPACE OUT` = **`32` or `64` steps**.
3. Press **`PLAY`** — each Volca plays and subtly mutates the sequence (or runs Turing/Woggle/Euclidean over it), then passes the evolved 59-byte sequence seamlessly to the next Volca on the bar downbeat!

#### Recipe C — Single Volca Modular + External Polysynth / DAW (4-Voice Poly MIDI Out)
1. Connect `MIDI_TX` to an external polysynth or DAW set to this Volca's MIDI channel.
2. Press **`[FUNC] + [MEMORY] + [REC]`** twice to open the **Chord Progression Editor**.
3. Press **`[FUNC] + step 14`** to enable **4-Voice Polyphonic MIDI Out** (auto-enables Conductor + Swarm; LEDs `1–4` flash).
4. Tap steps `1–16` to audition & build chords (tap **`REC`** for Note Builder, turn **`TIME`** for per-step length, **`[FUNC] + [MEMORY]`** to save), then press **`PLAY`** — your external polysynth plays lush 4-voice smooth voice-led chords while the Volca Modular plays its own analog melody!

### Custom MIDI CCs (`102–116`) & SysEx Spec
Send on a unit's Device ID / MIDI channel *(CCs 102–106 also listen on Ch 16 when any RX Link mode is active)*:
- **`CC 102`**: Select embedded progression (`0–15`, or full `0–127` scaled to `1–16`)
- **`CC 103`**: Jump to chord step index (`0–15`) or Live Note-Driven root (`0–11`)
- **`CC 104`**: Step progression `+1` (`val > 0`) or reset to chord 1 (`val = 0`)
- **`CC 105` / `CC 106`**: Set Scale (`0–13`) / Tonic (`0–11`) across ensemble
- **`CC 107` / `CC 108`**: Remote Link Mod 1 / Link Mod 2 (`0–127`)
- **`CC 110` / `CC 111`**: Sequencer **Mod 1 / Mod 2** of the current pattern (`0–127`)
- **`CC 112` / `CC 113`**: Space Out **Decay / Feedback** and **Drive** (`0–127`; Drive below ~3% = Clean)
- **`CC 114`**: Space Out **Preset** (`0–127` → `1–16`)
- **`CC 115`**: Space Out **CV Input Target** (`0–127` → `1–8`: Auto, Preset Scan, Dry/Wet, Decay/Feedback, Delay Time, Tape Drive, Tone/Damping, Mod Depth)
- **`CC 116`**: **4-Voice Polyphonic MIDI Chord Out** (`>= 64` = ON + auto-enables Conductor/Swarm, `< 64` = OFF + releases held chord notes)
- **`CC 109`**: Trigger live Pattern Relay Push (`0` = Next Neighbor, `1–16` = Device ID `1–16`, `127` = Broadcast All)
- **SysEx Format**: `F0 7D 56 <cmd> <src_id> <dst_id> <ttl> <7-bit payload...> F7` (`0x01` Harmony 14 B standard / 17 B custom 16-key mask `qual=15` with `LS_TRIG_AUDITION` bit · `0x02` Pattern Relay 59 B · `0x03` Telemetry/Hocket/Pattern Sync/Prog Control 11 B; `dst_id` `0..15` = Device ID, `0x7E` = Next Neighbor, `0x7F` = Broadcast All).

---

## 5. Pattern-Chain Recording

Stock 1.08 locks out recording whenever a pattern chain is active. With this firmware:
1. **Create a chain**: hold **`MEMORY`**, tap the **first** and **last** pattern (e.g. `1` and `4` for a 64-step sequence).
2. **Live & Motion Recording**: press **`REC` + `PLAY`** (or **`REC`** while playing) — notes and knob motion record continuously across **all** patterns in the chain. Motion recording spans the entire 64-step chain and auto-stops after one full cycle.
3. **Multi-Pattern Step Recording**: press **`FUNC + REC`** — enters Step Rec on the first chained pattern and automatically wraps from step 16 into step 1 of the next chained pattern (flashing that slot's LED).
4. **Mix Modes Across a Chain**: select a different Sequencer Mode (e.g., Mode 6 Euclidean on Pattern 1, Mode 10 Ratchet on Pattern 2, Mode 3 Turing on Pattern 3, Mode 9 Krell on Pattern 4) and chain Patterns 1–4!
5. **Clear Whole Chain**: press **`FUNC + step 16`** (`CLEAR ALL`) while chained to wipe all chained patterns cleanly *(preserves each pattern's selected Sequencer Mode)*.
6. **Save Whole Chain**: press **`FUNC + MEMORY`** (`WRITE`), then tap **any** step inside the chain — flashes and saves **every** pattern in the chain to flash memory (including notes, motion, step conditions, and custom modes) while keeping the chain active! Tapping a slot *outside* the chain saves just the currently playing pattern to that slot.

---

## 6. Sequencer MIDI Out & Knob / CC Soft Takeover

### Sequencer MIDI Out *(requires MIDI OUT mod wired to `MIDI_TX` pad)*
- Every sequencer step — including all **16 generative modes**, **Harmony Triad/Bass voicings**, **Turing/Woggle/Markov pitch transforms**, **octave jumps**, **skipped probability/`A:B` steps**, and **Ratchet re-triggers** — transmits matching **MIDI Note On / Note Off** messages on your configured MIDI channel.
- Legato / tied steps cleanly transmit the new Note On before releasing the old Note Off.
- **Unlocked MIDI Power-On Settings**: hold **`MEMORY`** at power-on to set the MIDI Channel / Device ID (`1–16`, `REC` saves), or hold **`FUNC`** at power-on for global MIDI RX toggles (steps 6 & 7) — unlocked out of the box!

### Knob / MIDI CC Soft Takeover (CC 40–49)
- Incoming MIDI CCs 40–49 control parameters smoothly without fighting physical knobs.
- Turning a physical knob takes priority for 500 ms (ignoring incoming CCs while you tweak); after an incoming CC takes over, the physical knob is ignored until it reaches or crosses the CC value.

### 16-Preset Stereo Delay + Dattorro / Beads Reverb (`SPACE OUT`)
- Replaces the stock 4-delay reverb with a **2,048-sample Stereo / Ping-Pong / Tape Delay + 4-stage input allpass diffuser + Figure-8 cross-coupled stereo Dattorro tank** with quadrature LFO modulation, Mode 4 `[TAPE]` harmonic saturation, passivity ceiling, **200 Hz wet highpass filter + 5 kHz 6 dB/octave wet lowpass rolloff**, C1-continuous output soft-clipping protection, and 12-tap decorrelated stereo readout.
- **`SPACE OUT` knob**: Controls **Dry/Wet mix** and stereo width *(CV also opens Dry/Wet in Auto and Dry/Wet CV modes)*.
- **`SPACE OUT` CV input**: Configurable modulation target via **`[MEMORY] + LPG1`** (or **`CC 115`**, Catch-protected on `LPG1 CUTOFF`, saved per pattern with `FUNC + MEMORY`):
  - **LED 1 — Auto *(Default)***: Dry/Wet + Reverb Decay (Presets `1–8`) or Delay Time (Presets `9–16`), zipper-free 2-pole slew.
  - **LED 2 — FX Preset Scan (`1–16`)**: CV sweeps through all 16 FX Presets starting from your selected `[MEMORY] + SPACE OUT` base preset (loads each scanned preset's Decay & Tape Drive smoothly without clearing delay lines).
  - **LED 3 — Dry / Wet Mix**: CV adds to Dry/Wet mix & stereo width only (stock behavior).
  - **LED 4 — Decay / Feedback**: CV sweeps Reverb Decay (`1–8`) and Delay Feedback (`9–16`) for dub swells.
  - **LED 5 — Delay Time / Diffusion**: CV sweeps Delay Time (`9–16`) or Tank Diffusion (`1–8`).
  - **LED 6 — Tape Drive**: CV sweeps Clean → Mode 4 `[TAPE]` saturation, warm LP & wow/flutter.
  - **LED 7 — Tone / Damping**: CV darkens the wet tail loop damping & input LP (bright → underwater dub).
  - **LED 8 — Mod Depth & Width**: CV sweeps tank LFO chorus/vibrato modulation depth & stereo width.
- **`[MEMORY] + TIME` knob**: Adjusts **Reverb Decay / Delay Feedback** (`1–16` LED bar, Catch-protected on `EG2 TIME`, saved per pattern).
- **`[MEMORY] + LPG1` knob**: Selects **`SPACE OUT` CV Input Target `1–8`** (lights **Step LED `1–8`**, Catch-protected on `LPG1 CUTOFF`, saved per pattern).
- **`[MEMORY] + LPG2` knob**: Adjusts **Clean / Mode 4 `[TAPE]` Drive** (Catch-protected on `LPG2 CUTOFF`, saved per pattern):
  - **Full CCW (`0`, all LEDs off) — Clean Mode**: No quality DSP (bypasses `tanh` saturation, input LP & extra tape warble).
  - **Turning CW (`> 0`, `1–16` LED bar) — Mode 4 `[TAPE]`**: Progressively increases tape harmonic saturation, warm tape LP roll-off, loop damping & wow/flutter modulation.
- **`[MEMORY] + SPACE OUT` knob**: Selects **Space Out Preset `1–16`** (lights **Step LED `1–16`**, loads preset default Decay & Drive, locks Catch Mode, and saves per pattern with `FUNC + MEMORY`):

| Step | Preset | Type | Default Quality | CV Target |
|---|---|---|---|---|
| **1** | **Tight Room** | Short wooden room reverb | Clean (`Drive = 0`) | Reverb Decay |
| **2** | **Studio Plate** | Crisp dense studio plate | Clean (`Drive = 0`) | Reverb Decay |
| **3** | **Warm Chamber** | Medium-long acoustic chamber | Gentle Tape | Reverb Decay |
| **4** | **Concert Hall** | Wide stereo hall | Clean (`Drive = 0`) | Reverb Decay |
| **5** | **Vintage Spring** | Punchy spring/tape bounce | Medium Tape | Reverb Decay |
| **6** | **Lush Clouds** | Deep diffuser smear & bloom | Warm Tape | Reverb Decay |
| **7** | **Cathedral** | Huge soaring hall tail | Subtle Tape | Reverb Decay |
| **8** | **Infinite Tape Cloud** | Near-infinite 95% feedback cloud | Heavy Tape | Reverb Decay |
| **9** | **Slapback Echo** | ~45 ms tight rockabilly/modular slapback | Clean (`Drive = 0`) | Delay Time |
| **10** | **Clean Stereo Delay** | ~93 ms wide stereo echo | Clean (`Drive = 0`) | Delay Time |
| **11** | **Ping-Pong Delay** | ~117 ms 1:2 L/R bouncing delay | Clean (`Drive = 0`) | Delay Time |
| **12** | **Vintage Tape Echo** | ~136 ms warm tape echo + subtle room | Medium-Heavy Tape | Delay Time |
| **13** | **Slapback + Plate** | ~50 ms slapback feeding Studio Plate | Clean (`Drive = 0`) | Delay Time |
| **14** | **Stereo Echo + Hall** | ~104 ms stereo delay feeding Concert Hall | Clean (`Drive = 0`) | Delay Time |
| **15** | **Ping-Pong + Clouds** | ~125 ms ping-pong delay into Lush Clouds | Warm Tape | Delay Time |
| **16** | **Dub Tape Space** | ~152 ms dub tape echo into deep Tape Cavern | Heavy Tape | Delay Time |

---

## 7. Power-On Button Combos & Flashing Guide

### Power-On Button Combos
| Hold at Power-On | Function |
|---|---|
| **`REC`** | Display firmware version |
| **`FUNC`** | Global settings (`REC` saves): steps 6 & 7 = MIDI Clock / Note RX · **step 9 = MIDI Clock *output* disabled** (stops `0xF8`/Start) · **step 10 = MIDI Thru enabled** (re-sends incoming channel messages and, when clock out is disabled, realtime bytes; SysEx is not forwarded. Beware of loops in ring topologies.) |
| **`MEMORY`** | MIDI Channel / **Device ID (`1–16`)** select (unlocked; `REC` saves) |
| **`MEMORY + PLAY`** | **Firmware update mode** (`MEMORY + FUNC` light solid) |
| **`PLAY + REC`** | *(Factory hardware-test routine removed to free flash.)* |
| **`FUNC + MEMORY`** | Factory reset sequences (`PLAY + REC` blink; `REC` confirms, `PLAY` cancels) |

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
