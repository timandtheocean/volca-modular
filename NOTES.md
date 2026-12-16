# volca modular firmware 1.08 – reverse engineering notes

Addresses refer to `firmware/0108/flash.bin` loaded at 0x08000000
(Ghidra project `ghidra_project/volca_modular.gpr`, C in `firmware/0108/decompiled.c`).
Function names are Ghidra defaults (`FUN_xxxxxxxx`) until renamed.

## Hardware / memory map
| Item | Value |
|---|---|
| MCU | STM32F401 (Cortex-M4F, 64 KiB SRAM, 128 KiB flash) |
| Bootloader | 0x08000000-0x08007FFF (sectors 0-1), shares vector table with app |
| Settings | 0x08008000-0x0800FFFF (sectors 2-3), 16 KiB blocks `SVDHEAD ... FOOT`, `GLOB` record at +0x3D00 |
| App | 0x08010000-0x0801FFFF (sector 4), header `KORG1C`, code from 0x08010010 |
| Audio | SPI2 in I2S mode + DMA1 Stream4; `DMA1_Stream4_IRQHandler` @ 0x08010010 = audio render |
| Knobs/CV | ADC1 injected channels, `ADC_IRQHandler` @ 0x080008a0 (bootloader!) |
| MIDI | USART1, 31250 baud (BRR 0xA5E), RX + TX, PCB pads MIDI_RX / MIDI_TX (no jack) |

## MIDI
| Function | What |
|---|---|
| `USART1_IRQHandler` 0x080169dc | RX byte -> ring buffer 0x2000d63a (1 KiB), head 0x2000d638 |
| `FUN_08016b78` | MIDI RX parser (running status, SysEx, realtime). Calls `FUN_08017858` first -> sets "MIDI used" flag (persisted) |
| `FUN_080169fc` | TX: push byte to ring buffer 0x2000da3e (256 B); drained by main loop (`USART1_DR` write near 0x08017040) |
| `FUN_08016978(rx_clock, rx_notes, tx)` | USART init; flags 0x2000d631 (clock RX), 0x2000d632 (note/CC RX), 0x2000d633 (TX enable) |
| `FUN_08017838` / `FUN_08017844` | get / set MIDI channel (0x2000de65, stored in GLOB record) |
| `FUN_080168a0` (Ghidra shows it empty - wrong, see disasm) | CC RX: if ch matches, CC 40-49 -> param id via table 0x0801b6d8, 7->10 bit, tail-calls `FUN_080140d8(id, val, 0)` |
| `FUN_080168ee` / `FUN_0801690c` | note on / note off RX (channel filtered) -> 0x08012d04 / 0x080136ac |
| `FUN_08016810(id, val)` | CC TX when a param changes (CC 40-49) |
| `FUN_08016860(note)` / `FUN_08016880(note)` | note on (vel 7F) / note off TX |
| realtime | RX F8/FA/FB/FC handled if clock-RX flag; TX F8 clock, FA start, FE active sensing every 500 ticks |
| SysEx | Korg identity reply (F0 7E ch 06 02 42 ...), Korg 42 50 ... dumps (data dump code at `FUN_08016a60` etc.) |

### CC -> param table (0x0801b6d8: CC, param id)
CC40→0 (RATIO), CC41→2 (FOLD), CC42→1 (MOD), CC43→3 (EG1 ATTACK), CC44→4 (EG1 RELEASE), CC45→5 (EG2 SHAPE), CC46→6 (EG2 TIME), CC47→7 (LPG1 CUTOFF), CC48→8 (LPG2 CUTOFF), CC49→9 (SPACE OUT)

### Existing hidden MIDI settings (stock 1.08!)
* `main` = `FUN_08014cb0`. Power-on button combo -> boot mode `DAT_2000e3c8` (read by `FUN_08001178` in bootloader):
  1 = version display (`FUN_0801717c`), 2 = global option bits (`FUN_080172ac`),
  3 = **MIDI channel select** (`FUN_080173bc`), 4 = `FUN_08017498`, 8 = `FUN_08017504`.
* Modes 3 and the MIDI option bits (5 = clock RX, 6 = note RX) are only available once the
  unit has received any MIDI byte (`FUN_08017858` sets flag 0x2000de64, saved to flash).
  -> MIDI channel select is already in the firmware but hidden.

## Parameters / knobs
* `FUN_080107a8` – knob scan (main loop): ADC value 0x2000d0ca[i] -> 12 bit, compare with last, table 0x0801a7c2 maps knob -> param id, then `FUN_080140d8(id, val10, 1)`.
* `FUN_080140d8(id, val, send_cc)` – set param: optional CC TX, motion-sequence recording, stores value in param struct 0x2000d40c + id*0x24 (value at +4), then `FUN_08014078`.
* `FUN_08014078(id, val)` – apply param: table 0x0801acc4 maps id -> output channel for `FUN_08010764(ch, val)` (control-voltage generator), id 0 = pitch, id 9 = special.
* Notes: `FUN_080127f0(oct, key, send_midi)` computes pitch, outputs via `FUN_08010764(0xC, ...)` and sends note on.

## Power-on button combos (bootloader table 0x08002134: mode, button bits)
Button bits: 0x80 = FUNC, 0x40 = MEMORY, 0x20 = REC, 0x10 = PLAY (confirmed on hardware).
| bits | mode | what |
|---|---|---|
| 0x20 | 1 | version display |
| 0x80 | 2 | global settings (FUNC) – steps 6/7 hidden until MIDI was received |
| 0x40 | 3 | MIDI channel select (only once MIDI was received) |
| 0xC0 | 4 | yes/no confirm -> `FUN_08013dc4(1)` (probably factory init – don't) |
| 0x30 | 8 | `FUN_08017504` (calibration/test?) |
| 0x90 / 0x50 | 16 / 17 | bootloader `FUN_08001c9c` = audio firmware update receiver |
| 0xA0/0x60, 0xB0/0x70, 0xF0 | 24/25, 32/33, 7 | factory/test modes |

## Analog architecture
(Manual, `docs/manual_EN.txt`: "analog modular synthesizer ... 2VCO, 2EG, 2LPG, digital effect". SPACE OUT is the only
digital audio module -> that is the SPI2/I2S + DMA1 Stream4 audio path. CV IN jack: tip = CV ±5 V scaled to ±3.3 V,
ring = 1 V/oct pitch offset 0..+6 V.)
* SPACE OUT amount (param 9) is computed in software: knob (0x2000d57a, `FUN_08014078`) + amount CV via ADC
  (0x2000d57c, `FUN_0801443c`) -> `FUN_08016652` recomputes the reverb coefficients (float, unsmoothed, written from the
  main loop while the audio ISR uses them).
* Params 1-8 are output as 10-bit PWM control voltages: `FUN_08010764(ch, val)` writes timer CCRs via table 0x0801a770
  (TIM2_CCR3, TIM3_CCR4, TIM4_CCR1, TIM4_CCR2, TIM3_CCR2, TIM3_CCR3, TIM4_CCR4, TIM4_CCR3, TIM2_CCR4, TIM5_CCR2, TIM3_CCR1, TIM2_CCR1, TIM2_CCR2, TIM9_CCR1, TIM1_CCR4).
  Param -> channel table 0x0801acc4: [-1, 5, 4, 6, 7, 8, 9, 10, 11, -1].
* These voltages are summed with patch-cable CV in the analog domain and read back by ADC1 through an 8-way mux
  (`ADC_IRQHandler`, 48 values at 0x2000df24) for the DSP engine (I2S out).
* So a knob and an incoming CC both write the same PWM register -> while the knob moves and CCs arrive the value
  alternates between the two -> zipper/glitch (the reported issue).

## Note sources (`FUN_080129ec(oct, key, src)`)
* src 0x11 = touch keyboard -> `FUN_080127f0(..., send_midi=1)` -> note on TX; note off TX in `FUN_08013648(0x11)`.
* src 0x10 = MIDI RX notes (no echo).
* Sequencer playback calls `FUN_080127f0(..., send_midi=0)` at 0x080129b0 -> **sequencer never sends MIDI**.
  Patch target for sequencer MIDI out: set send flag there + send note off at gate end.

## Sequencer modes (`DAT_2000e0fc`)
* Pattern flags at `0x2000e0fc` (persisted per pattern): bit 9 (`0x0200`) = GATE, bit 10 (`0x0400`) = BOUNCE, bit 11 (`0x0800`) = STOCH, bit 12 (`0x1000`) = MOTION.
* `FUN_080111bc` (`0x08011270..0x08011296`) enforces mutual exclusion between BOUNCE and STOCH in stock 1.08.
* `FUN_080137e8` advances steps: `DAT_2000d363` = current step, `DAT_2000d366` = bounce reverse flag, `DAT_2000e0f4` = active step mask, `DAT_2000d3ba..bc` = rolled STOCH thresholds (via `FUN_08012de8`), `FUN_08014504` = xorshift128 PRNG.
* `DAT_2000d20c` bit 7 (`0x80`) = `FUNC` button held (`FUN_08011570`).

## Pattern memory & chaining
* 16 patterns live in SRAM at `0x20008000` (`16 x 0x300 = 12 KiB`, header `"PTHD"`, footer `"PTFT"` at `+0x2FC`). Active editing buffer: `0x2000e0c4` (`0x300` B).
* Unused tail `+0x2E0..+0x2FB` (`0x2000e3a4..0x2000e3bf`): `+0x2E0..+0x2EF` = `fw_step_cond[0..15]` (per-step prob / `A:B` cond, `0` = 100% always); `+0x2F0..+0x2F3` (`0x2000e3b4..0x2000e3b7`) = `custom_seq` mode (`0..15`), `mod1`, `mod2`, `flags`; `+0x2F4..+0x2FB` (`0x2000e3b8..0x2000e3bf`) = legacy/unused (Swarm config + 16 custom chord progressions now live globally in `SVDHEAD` `GLOB +0x3D10`, 656 B `"SW03"`).
* Sub-step clock (`FUN_080137e8`): `0x2000d3b0` counts sub-ticks `0..fw_step_len-1` (`0x2000d400`, stock `72`), calling `FUN_08014230` at `0x08013b14` on every sub-tick (hooked by `custom_seq.c` for Ratchet / Bouncing Ball & Krell early gate). Live held step-strip touch mask is `*(uint16_t*)0x2000d222`.
* `DAT_2000d372` = 16-bit chain mask (`0` = single pattern), `DAT_2000d401` = first slot in chain, `DAT_2000d374` = currently loaded slot, `DAT_2000d375` = pending slot (`0xFF` = none).
* `DAT_2000d404` = dirty-pattern bitmask; persisted from `0x20008000` to flash sectors 2–3 at power-off by `FUN_0801e030`.
* Stock blocks recording/editing while chained via `DAT_2000d372 == 0` in `FUN_0801346c` and `FUN_08013daa`.

## UI modal stack (`0x2000d20c`)
* `0x2000d20c`: held button mask (`0x80` FUNC, `0x40` MEMORY); `0x2000d20d`: active UI view (`0` normal, `0x13` FUNC, `0x14` MEMORY, `0x24` WRITE, `0x26` Active Step, `0x28` Step Rec, `0x29..0x2B` Scale/Tonic/Microtune).
* Two stacks: stack 1 (`0x2000d20e/0x2000d20f..`) holds momentary overlays (`0x13`, `0x14`, `0x27`); stack 2 (`0x2000d213/0x2000d214..`) holds modal views (`0x26`, `0x28..0x2B`).
* `FUN_08010bfc` writes the new view to `0x2000d20d` before calling `FUN_08012b80` (`0x08010c36`), but passes stack 2's top in `r0` when `0x2000d20d == 0x13`.
* `FUN_08001414(layer, unused, mask16)` sets the 16 step LEDs on layer `0` (solid), `1` (playhead), `2` (blink), `3` (alt). `FUN_080013c8(layer, led, on)` sets individual LEDs (including `0x24` PLAY, `0x25` REC, `0x26` MEMORY, `0x27` FUNC).

## Open questions
* Which physical button is 0x40 / 0x20 / 0x10.
* App header fields (`KORG1C 00 FF 00 00 02 00 01 08 49 1F`) and how the bootloader validates/launches the app.

## Patching
* `tools/patch.py` compiles `patches/*.c` (arm-none-eabi-gcc, `patches/link.ld`) into the unused app tail
  `0x0801E0A0-0x0801FFEF` (8,016 B) — and when `link_swarm` / `reverb` are included, also uses the reclaimed
  factory-test / dead-code regions `PATCH2` (`0x08018120-0x0801933F`, 4,640 B), `PATCH3` (`0x080193CC-0x08019B63`,
  1,944 B), `PATCH4` (`0x08019B68-0x0801A1A3`, 1,596 B), `PATCH5` (`0x08017504-0x080176BB`, 440 B),
  `PATCH6` (`0x0801A1A4-0x0801A75B`, 1,464 B, dead stock-reverb double-float helpers), and `PATCH7`
  (`0x0801BA9C-0x0801E02F`, 9,620 B, factory-test `.rodata` + factory Cypress PSoC flasher image with `0x08014C74`
  redirected via `b.w 0x08014CB0` to normal `main`), with `bx lr; nop` stubbed at `0x08019B64` (keeping
  `0x08019340-0x080193CB` intact for bootloader `FUN_08001518` and keeping `boot.bin` 100% byte-identical).
  Rewrites listed BL call sites (checking the original target first), fixes the app checksum and writes `build/`
  (bins + WAV, decoded again for verification).
* Hardware LED mixer (`FUN_08001350`): layer 0 (solid) and layer 2 (blink) are XORed (`L0 ^ (phase & L2)`),
  allowing zero-CPU sequential anti-phase blinking (`MEMORY` L0=1/L2=1 vs `REC` L0=0/L2=1) in Mode 4.
* Live debounced hardware button bitmask: `0x2000d16e` (`0x10` PLAY, `0x20` REC, `0x40` MEM, `0x80` FUNC).
* App checksum: 16-bit little-endian word sum over the whole 64 KiB app == 0; word at app+0xFFF8 is the
  adjuster. App trailer: `<cksum> 01 08 "M2ED"`. App version (REC power-on display) = bytes at 0x0801000C.
* Power-on buttons: 0x80 FUNC, 0x40 MEMORY, 0x20 REC, 0x10 PLAY.

## MIDI options (settings word 0x2000de62)
- Bits 8/9 (menu steps 9/10, FUNC at power-on): clock-out disabled / MIDI Thru enabled. Stock uses bits 0-7; menu loops patched 8->16 via RAW_PATCHES.
- Stock 0xF8/0xFA TX sites are hooked to `ls_tx_rt` (drops them when clock-out is off). Thru runs in `ls_midi_rx_pop`.
- CC 110-114 (`mo_cc`): Mod1, Mod2, FX decay, FX drive, FX preset.
- Boot mode 8 (PLAY+REC, ADC test routine FUN_08017504) was removed; its 440 B form region PATCH5 (.text_ext4).
- Stock reverb double-float helpers (`0x0801A1A4..0x0801A75B`, 1,464 B, only called by replaced `FUN_08016652`) form PATCH6 (`.text_ext5`).
- Dead factory-test `.rodata` + factory Cypress PSoC ISSP flasher image (`0x0801BA9C..0x0801E02F`, 9,620 B; boot mode 24/25 `0x08014C74` redirected to `main` via `b.w 0x08014CB0`) form PATCH7 (`.text_ext6`).
- Global Swarm state + 16 editable 16-step chord progressions + per-step 4-bit durations (`ls_persist_t`, `"SW03"`, 656 B) persist in `SVDHEAD` `GLOB` sector at `+0x3D10..+0x3F9F` (hooks `0x08014CCA` -> `ls_glob_load`, `0x0801E048` & `0x0801567A` -> `ls_glob_save_prep`; committed on power-off whenever `fw_glob_dirty` `0x2000DE6A != 0`).
- Mode Picker: LPG2/SPACE OUT edit Mod1/Mod2 directly without FUNC (like Step Edit); Chord Editor (`[FUNC]+[MEM]+[REC]` 2nd press) uses all 4 Catch-protected knobs (`TIME`/`LPG1`/`LPG2`/`SPACE OUT`) and `CC 116` toggles 4-Voice Poly MIDI Out.
