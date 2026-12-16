# Korg volca modular – C266 mod

![Korg volca modular](docs/KorgVolcaModular.jpg)

Custom firmware patches, DSP modules, and reverse-engineering tools for the **Korg volca modular** (stock firmware **1.08**, STM32F401 Cortex-M4F).

> **User Documentation:** For panel controls, Step Edit Mode, the 16 Generative Sequencer Modes, Mode 4 Inter-Volca Link / Swarm, the 16 SPACE OUT Delay & Reverb Presets, and flashing instructions, see **[USER_MANUAL.md](USER_MANUAL.md)**.

---

## How to Update the volca modular

> **Warning:** Never play firmware update `.wav` files through speakers or headphones — the full-scale FSK audio tones can damage hearing or speakers.

1. Connect your computer/interface audio output to the volca modular's **`SYNC IN`** jack using a **stereo 3.5 mm TRS cable** (not mono TS). Disable EQ, crossfade, and system notifications.
2. Hold **`MEMORY + PLAY`** while turning the volca modular **ON** (`MEMORY` + `FUNC` light up solid; `MEMORY + PLAY` bypasses the version check so you can flash custom 1.08 or revert to stock 1.08 freely).
3. Play `build/all/volcamodular_0108_mod.wav` (or any `.wav` below) from the beginning (~4 minutes) at ~70–100% clean output volume (`REC` lights up and step LEDs `1–16` fill progressively).
4. When **`PLAY + REC + MEMORY + FUNC`** all light up solid, turn **OFF**, unplug `SYNC IN`, and power back on. (To revert to factory stock 1.08 at any time, flash `volcamodular_sys_0108.wav`.)

---

## Pre-Built Firmware WAVs

All patches execute out of application flash (`0x08010000–0x0801FFFF`) while leaving the bootloader (`0x08000000–0x08007FFF`) **100% byte-identical** to stock 1.08.

| File | Modules Included | Patch Flash / PRAM `.bss` |
|---|---|---|
| `build/all/volcamodular_0108_mod.wav` | `link_swarm` + `custom_seq` + `chain_rec` + `seq_midi_out` + `cc_takeover` + `reverb` | 23,734 B / 1,116 B (+ 32,032 B DSP SRAM) |
| `build/reverb/volcamodular_0108_reverb.wav` | `reverb` (16-preset Stereo Delay + Dattorro/Beads Reverb) | 4,300 B / 0 B (+ 32,032 B DSP SRAM) |
| `build/custom_seq/volcamodular_0108_custom_seq.wav` | `custom_seq` (16 generative modes + Step Edit + Catch Mode) | 6,678 B / 104 B |
| `build/step_edit/volcamodular_0108_step_edit.wav` | `step_edit` (standalone Step Edit + probability / `A:B` conditions) | 2,228 B / 28 B |
| `build/chain_rec/volcamodular_0108_chain_rec.wav` | `chain_rec` (live, 64-step motion & step recording across chains) | 1,148 B / 4 B |
| `build/bounce_stoch/volcamodular_0108_bounce_stoch.wav` | `bounce_stoch` (simultaneous Bounce + Stochastic playback) | 872 B / 6 B |
| `build/cc_takeover/volcamodular_0108_cc_takeover.wav` | `cc_takeover` (Knob / MIDI CC 40–49 soft takeover) | 240 B / 160 B |
| `build/seq_midi_out/volcamodular_0108_seq_midi_out.wav` | `seq_midi_out` (sequencer MIDI Note On/Off TX) | 144 B / 0 B |
| `volcamodular_sys_0108.wav` | Unmodified stock 1.08 firmware image | Stock |

---

## Hardware & Memory Architecture

| Resource | Address Range | Size | Usage |
|---|---|---|---|
| **Bootloader Flash** | `0x08000000–0x08007FFF` | 32 KiB | Vectors, LED multiplexing, ADC DMA ISR, FSK WAV updater (untouched) |
| **Settings / Pattern Flash** | `0x08008000–0x0800FFFF` | 32 KiB | Double-buffered 16 KiB `SVDHEAD...FOOT` sectors (`GLOB` at `+0x3D00`) |
| **Application Flash** | `0x08010000–0x0801FFFF` | 64 KiB | Main synth/sequencer firmware (`KORG1C` header, checksum at `0x0801FFF8`) |
| **`PREVERB` Flash Slot** | `0x08015CF4–0x080167F3` | 2,816 B | In-place `.text_reverb` DSP audio loop & `.rodata.reverb` preset tables |
| **`PATCH2..4` Flash Slots** | `0x08018120–0x0801A1A3` | 8,180 B | Reclaimed factory-test regions (`.text_ext`, `.text_ext2`, `.text_ext3`; `0x08019340–0x080193CB` preserved for bootloader, `0x08019B64` stubbed with `bx lr; nop`) |
| **`PATCH5` Flash Slot** | `0x08017504–0x080176BB` | 440 B | Reclaimed factory hardware-test routine (`.text_ext4`: MIDI options / Thru) |
| **`PATCH6` Flash Slot** | `0x0801A1A4–0x0801A75B` | 1,464 B | Reclaimed dead stock-reverb double-float helpers (`.text_ext5`, `.rodata.ext5`: upgraded chord tables & scale builders) |
| **`PATCH7` Flash Slot** | `0x0801BA9C–0x0801E02F` | 9,620 B | Reclaimed factory-test `.rodata` + factory Cypress PSoC flasher image (`0x08014C74` redirected to `main`; `.text_ext6`: Chord Editor, global persistence, Poly MIDI Out) |
| **`PATCH` Flash Slot** | `0x0801E0A0–0x0801FFEF` | 8,016 B | Unused tail of app sector (`.text`, `.rodata`) |
| **Global Swarm Flash (`GLOB`)** | `SVDHEAD` `+0x3D10–0x3F9F` | 656 B | Persistent `ls_persist_t` (`"SW03"`): global Swarm rig config + 16 editable 16-step chord progressions (`512 B`) + per-step 4-bit chord lengths (`128 B`), committed on power-off |
| **DSP Lower SRAM** | `0x20000000–0x20007FFF` | 32 KiB | `vm_reverb_t` (`32,032 B`: 12 coprime Dattorro delay lines + 2,048-float Delay line + state) |
| **Pattern SRAM** | `0x20008000–0x2000AFFF` | 12 KiB | 16 × `0x300`-byte pattern slots (`PTHD`..`PTFT`); active edit buffer at `0x2000E0C4` |
| **Firmware Globals & Stack** | `0x2000B000–0x2000E4D8` | ~13.2 KiB | I2S DMA buffers (`0x2000BC20`), UI/sequencer state, active pattern buffer |
| **`PRAM` Patch `.bss`** | `0x2000E800–0x2000EDFF` | 1,536 B | Zero-initialized patch state (`1,116 B` used; stack grows down from `0x20010000`) |

### Per-Pattern Struct Extensions (`0x2000E0C4`, `0x300` B persisted to Flash)

Stock 1.08 leaves several zeroed regions inside each `0x300`-byte pattern record untouched during playback and persists the entire `0x300`-byte block on `FUNC + MEMORY`:

| Offset | Active RAM Address | Size | Field(s) |
|---|---|---|---|
| `+0x028..+0x02B` | `0x2000E0EC–0x2000E0EF` | 4 B | `fw_rvb_preset` (`0..15`), `fw_rvb_decay` (`0..255`), `fw_rvb_drive` (`0`=Clean, `1..255`=Tape), `fw_rvb_flags` (bits `0..1`=init, bits `4..6`=CV target `0..7`) |
| `+0x2E0..+0x2EF` | `0x2000E3A4–0x2000E3B3` | 16 B | `fw_step_cond[0..15]` (`0`=100%, `1..100`=`0..99%` prob, `101..114`=`1:2..8:8` `A:B`) |
| `+0x2F0..+0x2F3` | `0x2000E3B4–0x2000E3B7` | 4 B | `fw_cs_mode` (`0..15`), `fw_cs_mod1` (`0..255`), `fw_cs_mod2` (`0..255`), `fw_cs_flags` |
| `+0x2F4..+0x2FB` | `0x2000E3B8–0x2000E3BF` | 8 B | Reserved / legacy `link_swarm` slot (unused since `SW03` moved Swarm config globally to `SVDHEAD` `GLOB +0x3D10`) |

---

## Technical Overview of Patch Modules

### 1. `patches/reverb.c` & `patches/reverb.h` — Stereo Delay + Dattorro / Beads Reverb
- **Audio Path**: Invoked from `DMA1_Stream4_IRQHandler` via literal function pointer at `0x0801013C` (`16` mono 32-bit PCM samples in → `32` interleaved stereo 32-bit PCM samples out at 48 kHz).
- **2× Decimated / Interpolated Topology & Wet Filtering**:
  - Input pairs are decimated to 24 kHz through a ~5 kHz anti-aliasing lowpass filter; stereo wet outputs pass through a **200 Hz 1-pole highpass filter** (removing sub-bass mud and CV modulation thump) followed by linear 2× upsampling and a **5 kHz 6 dB/octave (1-pole) lowpass rolloff** at 48 kHz.
  - **Delay Stage (`dly[2048]`)**: 12 kHz sub-stepped circular buffer (`0x7FF` wrap) with 2-sample input averaging, 12→24 kHz linear tap interpolation, a **per-sample 2-pole ($C^1$-continuous) delay-time smoother** (eliminating 3 kHz block-rate and 375 Hz ADC-step zipper/robotic noise), L/R tap ratio table (`0.85`, `0.75`, `0.50`, `0.66`), LFO wow/flutter modulation, and configurable send into the reverb diffuser.
  - **Reverb Stage**: 4-stage Schroeder all-pass input diffuser (`ap1..ap4`: `89, 73, 179, 137` floats) feeding a cross-coupled figure-8 stereo tank (`dap1..4`, `del1..4`: `313..1039` floats) with per-sample smoothed `krt`, quadrature LFO modulation, 1-pole loop damping, DC blockers, and 12 decorrelated stereo output taps.
- **Quality DSP & Gain Staging**:
  - When `drive == 0` (`[MEM] + LPG2` full CCW): bypasses `lp_in` and `rvb_fast_tanh` Pade saturation.
  - When `drive > 0`: engages Mode 4 `[TAPE]` input LP roll-off (`0.75 -> 0.375`), loop damping (`0.625 -> 0.25`), rational Pade `tanh` harmonic saturation, and LFO excursion.
  - Feedback stability & clipping protection: `rvb_drive_and_limit()` applies saturation and a smooth passivity ceiling (`0.82 + 0.28 * tanh(...)`) *after* summing input + feedback (`d + fb * krt`). Master output uses a C1-continuous soft-knee limiter (`rvb_out_soft_clip`, linear in `[-0.75, +0.75]`, asymptotic to `±1.0`) followed by single-cycle Cortex-M4F `vcvt.s32.f32` hardware saturation.
- **Knob vs. CV Separation & Configurable CV Target**: Reads `fw_space_knob` (`0x2000D57A`) for Dry/Wet mix and `fw_space_cv` (`0x2000D57C`, with 2-LSB ADC hysteresis + per-sample smoothing) routed to one of 8 per-pattern targets via `[MEMORY] + LPG1` or `CC 115`: Auto (Decay 1–8 / Delay Time 9–16 + Dry/Wet), FX Preset Scan (1–16), Dry/Wet only, Decay/Feedback, Delay Time/Diffusion, Tape Drive, Tone/Damping, or Mod Depth & Stereo Width.

### 2. `patches/custom_seq.c` — 16-Mode Generative Sequencer, Step Edit & Catch Engine
- Hooks UI modal transitions (`0x08010C36`, `0x08010F78`, `0x080110BA`, `0x08011432`), knob scan (`0x08010828`), sequencer step advance (`0x08013860`, `0x08013992`, `0x080139BA`), sub-tick interpolation (`0x08013B14`), and pitch calculation (`0x080129C4`).
- Step Edit Mode tracks per-step removed notes (`saved_note[16]`) so `REC` removes a note and pressing `REC` again recovers or adds a note (with stopped pitch preview and 0%-prob guard), using bootloader Layer 3's asymmetric 20%/80% pulse to visually distinguish occupied vs. empty selected steps.
- Keeps all hot runtime state in the first 32 bytes of `static struct cs` so Cortex-M4 Thumb code uses 16-bit `ldrb`/`strb` encodings.
- Implements 4-channel Soft-Takeover Catch (`CS_CATCH_N = 4` covering `FW_PARAM_TIME=6`, `FW_PARAM_LPG1=7`, `FW_PARAM_LPG2=8`, `FW_PARAM_SPACE=9`) so `[MEM] + knob`, `[FUNC] + knob`, Step Edit direct knob turns, and Mode 4 Link knob turns never jump underlying synth parameters.

### 3. `patches/link_swarm.c` — Global Inter-Volca Swarm, Hybrid Chord Editor & 4-Voice Poly MIDI Out
- Global flash-persisted state (`ls_persist_t`, 656 B at `SVDHEAD` `GLOB +0x3D10`, hooked at `0x08014CCA` / `0x0801E048` / `0x0801567A`) survives pattern switches, chaining, and power cycles; instant non-destructive Swarm ON/OFF toggle via **`[FUNC] + [MEMORY] + [PLAY]`** (`0x08011042`) from any mode; synth CCs `40–49` are always ignored while Swarm is ON (CCs `102–116` remain active).
- **`[FUNC] + [MEMORY] + [REC]`** (`0x080110CA`) cycles `Normal/Edit → Swarm Setup → Chord Editor → Normal` (clean `FUNC` tap exits cleanly back to Normal).
- 16 upgraded scale-aware Factory progressions (Ambient/West Coast, Cinematic/Neo-Soul, Scale-Adaptive Diatonic) with 15 chord qualities, smooth nearest-note voice-leading, grounded bass folding, and 16 fully editable 16-step slots with per-step `TIME` lengths (`4..128` steps), live 4-Volca audition (`LS_TRIG_AUDITION`), `FUNC+MEMORY` (`0x080114BA`) save/copy, and 4-Voice Polyphonic MIDI Chord Out (`FUNC+14` / `CC 116`).
- Intercepts `fw_midi_rx_pop` (`0x08016B7A`) to parse non-commercial SysEx frames (`F0 7D 56 <cmd> <src> <dst> <ttl> <payload...> F7`, including 17-byte custom 16-key chord masks and 59-byte Pattern Relay) without disturbing stock Korg `F0 42` / `F0 7E` SysEx or interleaved `0xF8` real-time clock bytes.

### 4. `patches/chain_rec.c`, `patches/seq_midi_out.c`, `patches/cc_takeover.c`
- `chain_rec.c`: Overrides `fw_is_chained` (`0x08013DAA`) and flushes `fw_cur_pat_buf` (`0x2000E0C4`) back into `fw_pat_slots + pat * 0x300` (`0x20008000`) on step/pattern transitions, stop, and multi-pattern `WRITE`.
- `seq_midi_out.c`: Enables `send_midi=1` on sequencer `fw_set_note` calls (`0x080129C4`) and emits `fw_midi_note_off` across all 6 gate-release paths.
- `cc_takeover.c`: Tracks per-parameter ownership (`cc_owned`, `knob_time`) across `0x08010828` / `0x080109A6` (ADC knob scan) and `0x080168E0` (MIDI CC 40–49 RX).

---

## Building from Source & Running Tests

### Dependencies
- Python 3 with `numpy` and `scipy`
- ARM GNU Toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, `arm-none-eabi-objdump`, `arm-none-eabi-nm`)
- Host C compiler (`gcc` / `cc`) for unit and simulation tests

### Build Commands

```bash
# Decode stock WAV -> firmware/0108/{header,boot,app,crc,flash}.bin
python3 tools/volca_fw.py decode volcamodular_sys_0108.wav firmware/0108

# Inspect and verify a firmware WAV
python3 tools/volca_fw.py info build/all/volcamodular_0108_mod.wav

# Build combined firmware (all patches)
python3 tools/patch.py --out build/all --name volcamodular_0108_mod.wav link_swarm custom_seq chain_rec seq_midi_out cc_takeover reverb

# Build individual patches
python3 tools/patch.py --out build/reverb reverb
python3 tools/patch.py --out build/custom_seq custom_seq
python3 tools/patch.py --out build/step_edit step_edit
python3 tools/patch.py --out build/chain_rec chain_rec
python3 tools/patch.py --out build/bounce_stoch bounce_stoch
python3 tools/patch.py --out build/cc_takeover cc_takeover
python3 tools/patch.py --out build/seq_midi_out seq_midi_out
```

### Host Test Suite

```bash
cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_reverb.c patches/reverb.c -lm -o /tmp/test_reverb && /tmp/test_reverb
cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_custom_seq.c -o /tmp/test_custom_seq && /tmp/test_custom_seq
cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_step_edit.c -o /tmp/test_step_edit && /tmp/test_step_edit
cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_link_swarm.c -o /tmp/test_link_swarm && /tmp/test_link_swarm
cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_bounce_stoch.c -o /tmp/test_bounce_stoch && /tmp/test_bounce_stoch
cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_chain_rec.c -o /tmp/test_chain_rec && /tmp/test_chain_rec
cc -O2 -Wall -Wextra -Werror -Ipatches patches/test/test_cc_takeover.c -o /tmp/test_cc_takeover && /tmp/test_cc_takeover
```

---

## Repository Layout

- **[USER_MANUAL.md](USER_MANUAL.md)** – Complete player manual, control reference, presets, and flashing guide.
- **[NOTES.md](NOTES.md)** – Reverse-engineering notes, hardware registers, and firmware 1.08 memory map.
- `patches/` – Patch C/H sources (`reverb.c`, `reverb.h`, `custom_seq.c`, `link_swarm.c`, `link_swarm.h`, `chain_rec.c`, `step_edit.c`, `bounce_stoch.c`, `cc_takeover.c`, `seq_midi_out.c`), firmware symbols (`fw.h`), linker script (`link.ld`), and host test suite (`patches/test/`).
- `tools/` – FSK WAV encoder/decoder (`volca_fw.py`), binary patcher/linker (`patch.py`), Ghidra scripts (`ghidra/`), and STM32F401 SVD tables (`svd/`).
- `firmware/0108/` – Extracted stock 1.08 binaries (`header.bin`, `boot.bin`, `app.bin`, `flash.bin`) and Ghidra decompilation (`decompiled.c`).
- `build/` – Compiled ELF/map/disassembly artifacts and verified `.wav` firmware images.

