#!/usr/bin/env python3
"""
Build a patched volca modular firmware.

    python3 tools/patch.py [--base firmware/0108] [--out build] PATCH [PATCH ...]

Each PATCH is a C file in patches/ plus an entry in PATCHES below listing the
BL call sites it redirects. All selected C files are compiled together and
placed in the free flash at 0x0801E0A0. Every hooked BL is checked against
its expected original target before it is rewritten, the app checksum word
(16-bit word sum of the app sector == 0) is fixed, and a WAV is produced and
verified by decoding it again.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import volca_fw  # noqa: E402

APP_BASE = 0x08010000
PATCH_BASE = 0x0801E0A0
CHECKSUM_OFF = 0xFFF8  # app word that makes sum16(app words) == 0
FACTORY_TEST_ENTRY = 0x08019B64
FACTORY_TEST_ORIG = b'\x00\x23\x2d\xe9'
FACTORY_TEST_STUB = b'\x70\x47\x00\xbf'  # bx lr; nop

# (section_name, vma_base, max_len, require_ff)
SECTIONS = [
    ('.text',        0x0801E0A0, 0x0801FFF0 - 0x0801E0A0, True),
    ('.text_ext',    0x08018120, 0x08019340 - 0x08018120, False),
    ('.text_ext2',   0x080193CC, 0x08019B64 - 0x080193CC, False),
    ('.text_ext3',   0x08019B68, 0x0801A1A4 - 0x08019B68, False),
    ('.text_ext4',   0x08017504, 0x080176BC - 0x08017504, False),
    ('.text_ext5',   0x0801A1A4, 0x0801A75C - 0x0801A1A4, False),
    ('.text_ext6',   0x0801BA9C, 0x0801E030 - 0x0801BA9C, False),
    ('.text_reverb', 0x08015CF4, 0x080167F4 - 0x08015CF4, False),
]

FW_LED_SET = 0x080013C8
FW_CLOSE_MODALS = 0x08010D48
FW_FUNC_STEP_BTN = 0x080111BC
FW_PRE_STEP = 0x080115E4
FW_GATE_RELEASE = 0x08011684
FW_SET_NOTE = 0x080127F0
FW_PLAY_STEP = 0x0801293C
FW_NOTE_ON_SRC = 0x080129EC
FW_VIEW_LEDS = 0x08012B80
FW_SET_BOUNCE = 0x08012DB4
FW_SET_STOCH = 0x08012DE8
FW_CLEAR_ALL = 0x08012F68
FW_ACTIVE_TAP = 0x080130C8
FW_TOGGLE_REC = 0x0801346C
FW_MS_TICK = 0x08013514
FW_STEP_REC_ENTER = 0x08013594
FW_STEP_REC_EXIT = 0x080135C4
FW_STEP_REC_ADV = 0x080135F4
FW_LOAD_PAT = 0x08013768
FW_SAVE_PAT = 0x08013D68
FW_IS_CHAINED = 0x08013DAA
FW_SET_PARAM = 0x080140D8
FW_MOTION_INTERP = 0x08014230
FW_MOTION_END = 0x080142FC
FW_MOTION_RESTORE = 0x080143B0
FW_REVERB_INIT = 0x08015DC4
FW_REVERB_PROC = 0x08016040
FW_REVERB_PARAM = 0x08016652
FW_MIDI_RX_CC = 0x080168A0
FW_MIDI_RX_NOTE_ON = 0x080168EE
FW_MIDI_RX_NOTE_OFF = 0x0801690C
FW_MIDI_RX_POP = 0x08016AAA
FW_GLOB_LOAD = 0x080176C0
FW_MIDI_USED = 0x0801786C
FW_GLOB_SAVE_PREP = 0x080178C0
FW_MIDI_TX_BYTE = 0x080169FC

# Canonical wrapper priority order (outermost -> innermost) when multiple
# patches wrap the same call site, independent of CLI argument order.
PATCH_ORDER = ['link_swarm', 'custom_seq', 'step_edit', 'bounce_stoch', 'chain_rec', 'seq_midi_out', 'cc_takeover', 'reverb']

# patch name -> list of (call site, original target, replacement symbol[, next_sym])
# call sites may be BL or B.W (tail call); the instruction kind is preserved.
# Entries with a 4th element `next_sym` are chaining wrappers: they run before
# any terminal hook at the same call site, and `next_sym` is linked to either
# the next hook in the chain or directly to `original target | 1` (Thumb).
PATCHES = {
    'cc_takeover': [
        (0x08010828, FW_SET_PARAM, 'knob_set_param'),  # knob scan, params 1..9
        (0x080109A6, FW_SET_PARAM, 'knob_set_param'),  # knob scan, param 0
        (0x080168E0, FW_SET_PARAM, 'cc_set_param'),    # CC 40-49 receive (b.w)
    ],
    'seq_midi_out': [
        (0x080129C4, FW_SET_NOTE, 'seq_note_on'),
        (0x08012976, FW_GATE_RELEASE, 'seq_gate_release'),  # step change, no tie
        (0x08013556, FW_GATE_RELEASE, 'seq_gate_release'),  # gate time elapsed
        (0x080135D4, FW_GATE_RELEASE, 'seq_gate_release'),  # sequencer stop
        (0x08013732, FW_GATE_RELEASE, 'seq_gate_release'),
        (0x08013B4E, FW_GATE_RELEASE, 'seq_gate_release'),  # step recording
        (0x08013C66, FW_GATE_RELEASE, 'seq_gate_release'),  # recording stop
    ],
    'bounce_stoch': [
        (0x08011278, FW_SET_STOCH, 'bs_keep_stoch'),        # FUNC+11 keeps STOCH
        (0x0801128C, FW_SET_BOUNCE, 'bs_keep_bounce'),      # FUNC+12 keeps BOUNCE
        (0x08013860, FW_PRE_STEP, 'bs_pre_step', 'bs_next_pre_step'),
        (0x0801390A, FW_LOAD_PAT, 'bs_chain_load_pat', 'bs_next_load_pat'),
        (0x08013992, FW_LED_SET, 'bs_post_step'),           # Bounce+Stoch step override
        (0x08010828, FW_SET_PARAM, 'bs_knob_set_param', 'bs_next_knob_set_param'),
        (0x080129C4, FW_SET_NOTE, 'bs_seq_note_on', 'bs_next_set_note'),
    ],
    'chain_rec': [
        (0x08010FDA, FW_IS_CHAINED, 'cr_allow_edit'),       # unlock FUNC+MEMORY (WRITE)
        (0x08011042, FW_IS_CHAINED, 'cr_allow_edit'),       # unlock FUNC+PLAY (ACT.STEP)
        (0x080110CA, FW_IS_CHAINED, 'cr_allow_edit'),       # unlock FUNC+REC (STEP REC)
        (0x080111C2, FW_IS_CHAINED, 'cr_allow_edit'),       # unlock FUNC+step edits
        (0x080110BA, FW_TOGGLE_REC, 'cr_toggle_rec'),       # REC button: allow & flush
        (0x08013ADE, FW_TOGGLE_REC, 'cr_stop_rec_flush'),   # motion auto-stop: flush
        (0x08013C8E, FW_MOTION_RESTORE, 'cr_seq_stop_flush'),  # STOP: flush current pat
        (0x08013B92, FW_LOAD_PAT, 'cr_play_load_pat'),      # PLAY restart: flush first
        (0x08013860, FW_PRE_STEP, 'cr_pre_step'),           # pre-step motion snapshot
        (0x0801390A, FW_LOAD_PAT, 'cr_chain_load_pat'),     # chain advance: flush & handoff
        (0x080139C6, FW_MOTION_END, 'cr_motion_step_end'),  # full-chain motion loop
        (0x08011100, FW_STEP_REC_ENTER, 'cr_step_rec_enter'),
        (0x08010D52, FW_STEP_REC_EXIT, 'cr_step_rec_exit'),
        (0x08010FFA, FW_STEP_REC_ADV, 'cr_step_rec_adv'),   # PLAY in step rec
        (0x08013682, FW_STEP_REC_ADV, 'cr_step_rec_adv'),   # key release in step rec (b.w)
        (0x0801374A, FW_STEP_REC_ADV, 'cr_step_rec_adv'),   # REC/rest in step rec (b.w)
        (0x080114BA, FW_SAVE_PAT, 'cr_save_pat'),           # WRITE saves whole chain
        (0x080112AC, FW_CLEAR_ALL, 'cr_clear_all'),         # CLEAR ALL clears whole chain
    ],
    'step_edit': [
        (0x080110BA, FW_TOGGLE_REC, 'se_toggle_rec', 'se_next_toggle_rec'),
        (0x08010F78, FW_CLOSE_MODALS, 'se_on_func_press'),  # keep Step Edit on FUNC hold
        (0x08010E52, FW_CLOSE_MODALS, 'se_on_close_modals'),  # exit cleanly on WRITE
        (0x08010EFC, FW_CLOSE_MODALS, 'se_on_close_modals'),  # exit cleanly on Scale/Tonic
        (0x0801104C, FW_CLOSE_MODALS, 'se_on_close_modals'),  # exit cleanly on Active Step
        (0x080110BE, FW_CLOSE_MODALS, 'se_on_close_modals'),  # exit cleanly on Step Rec
        (0x0801140E, FW_FUNC_STEP_BTN, 'se_on_func_step'),    # mark FUNC used on FUNC+step
        (0x08010C36, FW_VIEW_LEDS, 'se_view_led_update'),     # Step Edit LEDs & tap-FUNC exit
        (0x08011432, FW_ACTIVE_TAP, 'se_on_step_tap'),        # tap step 1-16 to select
        (0x08010828, FW_SET_PARAM, 'se_knob_set_param', 'se_next_knob_set_param'),
        (0x08013860, FW_PRE_STEP, 'se_pre_step', 'se_next_pre_step'),
        (0x0801390A, FW_LOAD_PAT, 'se_chain_load_pat', 'se_next_load_pat'),
        (0x08013992, FW_LED_SET, 'se_post_step', 'se_next_post_step'),
        (0x080139BA, FW_PLAY_STEP, 'se_play_step'),           # evaluate prob / A:B cond
        (0x08012192, FW_MS_TICK, 'se_ms_tick'),               # preview note release timer
        (0x080112AC, FW_CLEAR_ALL, 'se_clear_all', 'se_next_clear_all'),
    ],
    'custom_seq': [
        (0x08011278, FW_SET_STOCH, 'cs_keep_stoch'),          # FUNC+11 keeps STOCH
        (0x0801128C, FW_SET_BOUNCE, 'cs_keep_bounce'),        # FUNC+12 keeps BOUNCE
        (0x080110BA, FW_TOGGLE_REC, 'cs_toggle_rec', 'cs_next_toggle_rec'),
        (0x08010F78, FW_CLOSE_MODALS, 'cs_on_func_press'),    # keep Step Edit/Mode Picker on FUNC
        (0x08010E52, FW_CLOSE_MODALS, 'cs_on_close_modals'),  # exit cleanly on WRITE
        (0x08010EFC, FW_CLOSE_MODALS, 'cs_on_close_modals'),  # exit cleanly on Scale/Tonic
        (0x08011042, FW_IS_CHAINED, 'cs_on_func_play', 'cs_next_func_play'),  # FUNC+MEM+PLAY -> Swarm ON/OFF
        (0x0801104C, FW_CLOSE_MODALS, 'cs_on_close_modals'),  # exit cleanly on Active Step
        (0x080110BE, FW_CLOSE_MODALS, 'cs_on_close_modals'),  # exit cleanly on Step Rec
        (0x080110CA, FW_IS_CHAINED, 'cs_on_func_rec', 'cs_next_func_rec'),  # FUNC+MEM+REC -> Swarm/Chord
        (0x080114BA, FW_SAVE_PAT, 'cs_on_save_pat', 'cs_next_save_pat'),    # WRITE from Chord Editor saves prog
        (0x0801140E, FW_FUNC_STEP_BTN, 'cs_on_func_step'),    # mark FUNC used on FUNC+step
        (0x08010C36, FW_VIEW_LEDS, 'cs_view_led_update'),     # UI LEDs, tap-FUNC exit, meter restore
        (0x08011432, FW_ACTIVE_TAP, 'cs_on_step_tap'),        # step select / mode pick / release
        (0x08010828, FW_SET_PARAM, 'cs_knob_set_param', 'cs_next_knob_set_param'),
        (0x08013860, FW_PRE_STEP, 'cs_pre_step', 'cs_next_pre_step'),
        (0x0801390A, FW_LOAD_PAT, 'cs_chain_load_pat', 'cs_next_load_pat'),
        (0x08013992, FW_LED_SET, 'cs_post_step'),             # 16-mode step cursor engine
        (0x080139BA, FW_PLAY_STEP, 'cs_play_step'),           # step cond, Euclid, Krell, Ratchet
        (0x080129C4, FW_SET_NOTE, 'cs_seq_note_on', 'cs_next_set_note'),
        (0x08013B14, FW_MOTION_INTERP, 'cs_subtick'),         # subtick Ratchet & Krell gate
        (0x08012192, FW_MS_TICK, 'cs_ms_tick'),               # preview note release timer
        (0x080112AC, FW_CLEAR_ALL, 'cs_clear_all', 'cs_next_clear_all'),
    ],
    'link_swarm': [
        (0x08014CCA, FW_GLOB_LOAD, 'ls_glob_load'),          # boot load global Swarm + 16 custom progs
        (0x0801E048, FW_GLOB_SAVE_PREP, 'ls_glob_save_prep'), # power-off save global Swarm + 16 custom progs
        (0x0801567A, FW_GLOB_SAVE_PREP, 'ls_glob_save_prep'), # calibration save mirror
        (0x080172B6, FW_MIDI_USED, 'ls_always_true'),        # unhide power-on FUNC MIDI toggles
        (0x080173BE, FW_MIDI_USED, 'ls_always_true'),        # unhide power-on MEMORY Device ID (1-16)
        (0x08016B7A, FW_MIDI_RX_POP, 'ls_midi_rx_pop'),      # custom SysEx F0 7D 56 + clock guard
        (0x08016DAA, FW_MIDI_RX_CC, 'ls_midi_rx_cc'),        # custom CCs 102-109 -> stock CC 40-49
        (0x08016D96, FW_MIDI_RX_NOTE_ON, 'ls_midi_rx_note_on'),
        (0x08016D80, FW_MIDI_RX_NOTE_OFF, 'ls_midi_rx_note_off'),
        (0x08012CF0, FW_NOTE_ON_SRC, 'ls_kbd_note_on'),      # touch keyboard steers Harmony/Live Prog
        # stock realtime TX (clock 0xF8 x5, start 0xFA) -> gated by "MIDI clock out off" option
        (0x0801180C, FW_MIDI_TX_BYTE, 'ls_tx_rt'),
        (0x08011936, FW_MIDI_TX_BYTE, 'ls_tx_rt'),
        (0x08011C24, FW_MIDI_TX_BYTE, 'ls_tx_rt'),
        (0x0801205A, FW_MIDI_TX_BYTE, 'ls_tx_rt'),
        (0x080120A2, FW_MIDI_TX_BYTE, 'ls_tx_rt'),
        (0x08012268, FW_MIDI_TX_BYTE, 'ls_tx_rt'),
    ],
    'reverb': [
        (0x08014CF6, FW_REVERB_INIT, 'reverb_init'),        # main: init reverb state & delay lines
        (0x0801405E, FW_REVERB_PARAM, 'reverb_set_param'),  # knob/CV SPACE OUT parameter update
        (0x0801013C, FW_REVERB_PROC, 'reverb_process'),     # DMA1_Stream4_IRQHandler literal fnptr
        (0x08010828, FW_SET_PARAM, 'rvb_knob_set_param', 'rvb_next_knob_set_param'),
    ],
}

# patch name -> list of (address, expected original bytes, new bytes, description)
# Same-size in-place byte edits of stock code (verified before writing).
RAW_PATCHES = {
    'link_swarm': [
        # power-on FUNC global-settings menu: 8 -> 16 toggle steps (steps 9-16 = new MIDI options)
        (0x080172D8, b'\x08\x2d', b'\x10\x2d', 'settings menu: show 16 option LEDs'),
        (0x08017326, b'\x07\x2a', b'\x0f\x2a', 'settings menu: accept steps 9-16'),
        (0x0801737C, b'\x08\x2d', b'\x10\x2d', 'settings menu: clear 16 option LEDs'),
        # remove hardware test routine (power-on PLAY+REC, boot mode 8): frees 0x08017504..0x080176BB
        (0x08014DD8, b'\x02\xf0\x94\xfb', b'\x00\xbf\x00\xbf', 'drop call to hardware test mode 8'),
        # redirect factory Cypress PSoC flasher (boot mode 24/25) to normal main: frees 0x0801BA9C..0x0801E02F
        (0x08014C74, b'\x08\xb5\x0c\x49', b'\x00\xf0\x1c\xb8', 'redirect factory PSoC flasher to main'),
    ],
}


# ------------------------------------------------------------ Thumb-2 BL / B.W
def branch_kind(hw1, hw2, pc):
    if (hw1 & 0xF800) == 0xF000 and (hw2 & 0xD000) == 0xD000:
        return 'bl'
    if (hw1 & 0xF800) == 0xF000 and (hw2 & 0xD000) == 0x9000:
        return 'b.w'
    raise ValueError(f'not a BL/B.W at {pc:#x}: {hw1:04x} {hw2:04x}')


def decode_bl(hw1, hw2, pc):
    branch_kind(hw1, hw2, pc)
    s = (hw1 >> 10) & 1
    imm10 = hw1 & 0x3FF
    j1, j2 = (hw2 >> 13) & 1, (hw2 >> 11) & 1
    imm11 = hw2 & 0x7FF
    i1, i2 = 1 - (j1 ^ s), 1 - (j2 ^ s)
    off = (s << 24) | (i1 << 23) | (i2 << 22) | (imm10 << 12) | (imm11 << 1)
    if s:
        off -= 1 << 25
    return pc + 4 + off


def encode_bl(pc, target, kind='bl'):
    off = target - (pc + 4)
    if not -(1 << 24) <= off < (1 << 24) or off & 1:
        raise ValueError(f'BL out of range {pc:#x} -> {target:#x}')
    off &= (1 << 25) - 1
    s = (off >> 24) & 1
    i1, i2 = (off >> 23) & 1, (off >> 22) & 1
    j1, j2 = 1 - (i1 ^ s), 1 - (i2 ^ s)
    hw1 = 0xF000 | (s << 10) | ((off >> 12) & 0x3FF)
    hw2 = (0xD000 if kind == 'bl' else 0x9000) | (j1 << 13) | (j2 << 11) | ((off >> 1) & 0x7FF)
    return hw1, hw2


# ------------------------------------------------------------ build
def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        sys.exit(f'command failed: {" ".join(cmd)}\n{r.stdout}{r.stderr}')
    return r.stdout


def resolve_hooks(names):
    """Group hooks by call site and chain wrapper hooks before terminal hooks.

    Returns:
      sites  : list of (site, orig, head_sym, chain_desc)
      undefs : list of symbol names to keep live with --undefined
      defsyms: list of (next_sym, target_expr) for -Wl,--defsym
    """
    ordered = sorted(names, key=lambda n: PATCH_ORDER.index(n) if n in PATCH_ORDER else len(PATCH_ORDER))
    by_site = {}
    for name in ordered:
        for entry in PATCHES[name]:
            site, orig, sym = entry[:3]
            next_sym = entry[3] if len(entry) > 3 else None
            if site in by_site and by_site[site][0] != orig:
                sys.exit(f'conflicting orig targets at {site:#x}')
            by_site.setdefault(site, [orig, [], []])
            if next_sym is None:
                by_site[site][2].append((name, sym))
            else:
                by_site[site][1].append((name, sym, next_sym))

    sites, undefs, defsyms = [], [], []
    for site, (orig, wrappers, terminals) in by_site.items():
        if len(terminals) > 1:
            who = ', '.join(f'{n}:{s}' for n, s in terminals)
            sys.exit(f'multiple terminal hooks at {site:#x}: {who}')
        chain = [(s, ns) for _, s, ns in wrappers] + [(s, None) for _, s in terminals]
        for idx, (sym, next_sym) in enumerate(chain):
            undefs.append(sym)
            if next_sym is not None:
                if idx + 1 < len(chain):
                    defsyms.append((next_sym, chain[idx + 1][0]))
                else:
                    defsyms.append((next_sym, f'{orig | 1:#x}'))
        desc = ' -> '.join(s for s, _ in chain)
        sites.append((site, orig, chain[0][0], desc))
    return sites, undefs, defsyms


def compile_patches(names, outdir, undefs, defsyms):
    pdir = os.path.join(ROOT, 'patches')
    elf = os.path.join(outdir, 'patch.elf')
    has_link = 'link_swarm' in names
    cflags = ['-mcpu=cortex-m4', '-mthumb', '-mfloat-abi=hard',
              '-mfpu=fpv4-sp-d16', '-Os', '-ffreestanding', '-nostdlib',
              '-ffunction-sections', '-fno-common', '-Wall', '-Wextra', '-Werror',
              '-I', pdir]
    if has_link:
        cflags.append('-DWITH_LINK_SWARM')

    with tempfile.TemporaryDirectory() as td:
        objs = []
        for n in names:
            src = os.path.join(pdir, n + '.c')
            obj = os.path.join(td, n + '.o')
            extra = ['-DCHAIN_REC_EXT2'] if (has_link and n == 'chain_rec') else []
            run(['arm-none-eabi-gcc', *cflags, *extra, '-c', src, '-o', obj])
            objs.append(obj)

        ld_script = os.path.join(pdir, 'link.ld')
        if has_link and 'chain_rec' in names:
            ld_script = os.path.join(td, 'link_gen.ld')
            txt = open(os.path.join(pdir, 'link.ld')).read()
            txt = txt.replace(
                '*link_swarm.o(.rodata*)',
                '*link_swarm.o(.rodata*)\n    *chain_rec.o(.text* .rodata*)',
            )
            open(ld_script, 'w').write(txt)

        run(['arm-none-eabi-gcc', '-mcpu=cortex-m4', '-mthumb', '-mfloat-abi=hard',
             '-mfpu=fpv4-sp-d16', '-nostdlib', '-T', ld_script,
             '-Wl,--gc-sections', '-Wl,-Map=' + os.path.join(outdir, 'patch.map'),
             *[f'-Wl,--undefined={s}' for s in dict.fromkeys(undefs)],
             *[f'-Wl,--defsym={ns}={tgt}' for ns, tgt in defsyms],
             '-o', elf, *objs])

        blobs = {}
        for sec, _, _, _ in SECTIONS:
            binf = os.path.join(td, 'patch' + sec.replace('.', '_') + '.bin')
            run(['arm-none-eabi-objcopy', '-O', 'binary', '-j', sec, elf, binf])
            data = open(binf, 'rb').read()
            if data:
                blobs[sec] = data
        if '.text' in blobs:
            open(os.path.join(outdir, 'patch.bin'), 'wb').write(blobs['.text'])

    syms = {}
    for line in run(['arm-none-eabi-nm', elf]).splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in 'Tt':
            syms[parts[2]] = int(parts[0], 16) & ~1
    with open(os.path.join(outdir, 'patch.lst'), 'w') as f:
        f.write(run(['arm-none-eabi-objdump', '-d', elf]))
    return blobs, syms


def fix_checksum(app):
    app[CHECKSUM_OFF:CHECKSUM_OFF + 2] = b'\0\0'
    s = sum(struct.unpack('<%dH' % (len(app) // 2), app)) & 0xFFFF
    struct.pack_into('<H', app, CHECKSUM_OFF, (-s) & 0xFFFF)
    assert sum(struct.unpack('<%dH' % (len(app) // 2), app)) & 0xFFFF == 0


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('patches', nargs='+', choices=sorted(PATCHES))
    ap.add_argument('--base', default=os.path.join(ROOT, 'firmware', '0108'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'build'))
    ap.add_argument('--name', default=None, help='output WAV name')
    args = ap.parse_args()
    names = list(dict.fromkeys(args.patches))

    os.makedirs(args.out, exist_ok=True)
    rd = lambda n: open(os.path.join(args.base, n), 'rb').read()
    header, boot, app = rd('header.bin'), rd('boot.bin'), bytearray(rd('app.bin'))

    sites, undefs, defsyms = resolve_hooks(names)
    blobs, syms = compile_patches(names, args.out, undefs, defsyms)
    used_ext = False
    total_code = 0
    for sec, base, max_len, require_ff in SECTIONS:
        blob = blobs.get(sec, b'')
        if not blob:
            continue
        off = base - APP_BASE
        if len(blob) > max_len:
            sys.exit(f'{sec} too big: {len(blob)} > {max_len}')
        if require_ff and app[off:off + len(blob)] != b'\xFF' * len(blob):
            sys.exit(f'{sec} area not empty at {base:#x}')
        if not require_ff:
            used_ext = True
        if sec == '.text_ext5' and 'reverb' not in names:
            sys.exit('.text_ext5 reclaims stock reverb double helpers and requires reverb patch')
        app[off:off + len(blob)] = blob
        total_code += len(blob)
        print(f'patch {sec:10s}: {len(blob):4d} / {max_len:4d} B at {base:#x}')
    if used_ext:
        fo = FACTORY_TEST_ENTRY - APP_BASE
        if bytes(app[fo:fo + 4]) != FACTORY_TEST_ORIG:
            sys.exit(f'unexpected bytes at factory test entry {FACTORY_TEST_ENTRY:#x}')
        app[fo:fo + 4] = FACTORY_TEST_STUB
        print(f'  {FACTORY_TEST_ENTRY:#010x}: stubbed factory test entry (bx lr; nop)')
    print(f'total patch code: {total_code} bytes')

    for name in names:
        for addr, old, new, desc in RAW_PATCHES.get(name, []):
            o = addr - APP_BASE
            if bytes(app[o:o + len(old)]) != old:
                sys.exit(f'{desc}: unexpected bytes at {addr:#x}')
            app[o:o + len(new)] = new
            print(f'  {addr:#010x}: raw {desc}')

    for site, orig, sym, desc in sites:
        o = site - APP_BASE
        hw1, hw2 = struct.unpack_from('<HH', app, o)
        w32 = (hw2 << 16) | hw1
        if w32 == (orig | 1):
            kind = 'fnptr'
            struct.pack_into('<I', app, o, syms[sym] | 1)
        else:
            kind = branch_kind(hw1, hw2, site)
            tgt = decode_bl(hw1, hw2, site)
            if tgt != orig:
                sys.exit(f'{desc}: {site:#x} calls {tgt:#x}, expected {orig:#x}')
            struct.pack_into('<HH', app, o, *encode_bl(site, syms[sym], kind))
        print(f'  {site:#010x}: {kind} {orig:#010x} -> {desc} @ {syms[sym]:#010x}')

    fix_checksum(app)
    app = bytes(app)
    for n, b in (('header.bin', header), ('boot.bin', boot), ('app.bin', app)):
        open(os.path.join(args.out, n), 'wb').write(b)
    open(os.path.join(args.out, 'flash.bin'), 'wb').write(
        boot + b'\xFF' * (0x8000) + app)

    wav = os.path.join(args.out, args.name or ('volcamodular_0108_' + '_'.join(names) + '.wav'))
    volca_fw.encode(header, boot, app, wav)
    h2, b2, a2, _, _, errors = volca_fw.decode(wav, strict=False)
    if errors or (h2, b2, a2) != (header, boot, app):
        sys.exit(f'verification of {wav} failed: {errors}')
    if b2 != rd('boot.bin'):
        sys.exit('bootloader changed!')
    print(f'wrote {wav} (verified, bootloader unchanged)')


if __name__ == '__main__':
    main()
