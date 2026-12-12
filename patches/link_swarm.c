/*
 * Inter-Volca Link / Swarm Engine (Mode 4 — entered/exited via [FUNC] + [MEMORY] + [REC],
 * or exited via [MEMORY] + [REC]; ignores incoming MIDI CCs while open).
 *
 * Placed in reclaimed factory-test app flash (PATCH2 / PATCH3 — boot.bin stays
 * 100% byte-identical to stock 1.08).
 *
 * Features:
 *  - Unhides stock power-on MEMORY Device ID (1..16) and FUNC MIDI RX toggles
 *    so a single firmware WAV gives every Volca Modular a unique persistent ID.
 *  - Mode 4 UI (MEMORY <-> REC sequential alternating blink) with split strip:
 *      Steps  1..8  : RX Influence Mode (blinking LED)
 *      Steps  9..16 : TX & Routing Toggles (solid LEDs)
 *      LPG1 CUTOFF  : Target Device (Next Neighbor / Device 1..16 / Broadcast All)
 *      LPG2 CUTOFF  : Link Mod 1 (Progression 1..16 / Voice Role / Mutation Depth)
 *      SPACE OUT    : Link Mod 2 (Slow Rate: Manual, 16, 32, 64, 128 steps / Follow Style)
 *      REC tap      : Instant live SysEx Pattern Push to configured Target
 *      REC+step 1-16: Instant live SysEx Pattern Beam directly to Device ID 1..16
 *      [FUNC]+LPG1  : Live Link Depth macro in Normal Mode (Catch-protected)
 *  - 16 embedded Jazz/Blues/Modal/Neo-Soul/Circle-of-5ths/Live chord progressions
 *    with exact chromatic & diatonic voicings (Conductor + Triad 3rd/5th/7th + Bass).
 *  - ~59-byte live compact SysEx Pattern Relay (F0 7D 56 ...) — never stops playback,
 *    optional bar-quantized swap, arrival & bake mutation, ring-safe Soft Thru.
 *  - Custom MIDI CCs 102..109 for external/inter-unit progression & relay control.
 */
#include "fw.h"
#include "link_swarm.h"

#define NOINLINE __attribute__((noinline))
#ifdef __arm__
#define LS_SEC2  __attribute__((section(".text.ext2")))
#define LS_SEC3  __attribute__((section(".text.ext3")))
#define LS_SEC4  __attribute__((section(".text.ext4")))
#else
#define LS_SEC2
#define LS_SEC3
#define LS_SEC4
#endif
#define CH(r, q) ((uint8_t)((((uint32_t)(q) & 0x0Fu) << 4) | ((uint32_t)(r) & 0x0Fu)))

#define LS_PAT_RAW_LEN  44u
#define LS_PAT_PKT_LEN  51u  /* 6*8 + 1 + 2 = 51 7-bit bytes */
#define LS_SYX_MAX      64u
#define LS_LOCK_GATE_MS 220u

/* ---- Chord Quality Semitone Tables (4 voices: Root, 3rd, 5th, 7th/6th) ---- */
static const uint8_t ls_qual_semi[9][4] = {
    { 0, 4, 7, 12 }, /* LS_Q_MAJ   */
    { 0, 3, 7, 12 }, /* LS_Q_MIN   */
    { 0, 4, 7, 10 }, /* LS_Q_DOM7  */
    { 0, 3, 7, 10 }, /* LS_Q_MIN7  */
    { 0, 4, 7, 11 }, /* LS_Q_MAJ7  */
    { 0, 3, 6, 10 }, /* LS_Q_HDIM7 (iiø7) */
    { 0, 3, 6,  9 }, /* LS_Q_DIM7  (#Idim7) */
    { 0, 4, 8, 10 }, /* LS_Q_ALT7  (V7alt: M3, #5/b13, b7) */
    { 0, 3, 7,  9 }, /* LS_Q_MIN6  (i6) */
};

/* ---- 14 Four-Chord Blues, Jazz, Modal & Neo-Soul Progressions ---- */
static const uint8_t ls_prog4[14][4] = {
    /*  1. I7 - IV7 - I7 - V7 (Quick-Change Blues) */
    { CH(0, LS_Q_DOM7),  CH(5, LS_Q_DOM7),  CH(0, LS_Q_DOM7),  CH(7, LS_Q_DOM7)  },
    /*  2. I7 - VI7 - ii7 - V7 (Jazz-Blues Turnaround) */
    { CH(0, LS_Q_DOM7),  CH(9, LS_Q_DOM7),  CH(2, LS_Q_MIN7),  CH(7, LS_Q_DOM7)  },
    /*  3. i - VI - III - VII (Anthemic Minor) */
    { CH(0, LS_Q_MIN),   CH(8, LS_Q_MAJ),   CH(3, LS_Q_MAJ),   CH(10, LS_Q_MAJ)  },
    /*  4. i7 - iv7 - bVI7 - V7 (Minor Blues) */
    { CH(0, LS_Q_MIN7),  CH(5, LS_Q_MIN7),  CH(8, LS_Q_DOM7),  CH(7, LS_Q_DOM7)  },
    /*  5. Imaj7 - vi7 - ii7 - V7 (Rhythm Changes) */
    { CH(0, LS_Q_MAJ7),  CH(9, LS_Q_MIN7),  CH(2, LS_Q_MIN7),  CH(7, LS_Q_DOM7)  },
    /*  6. ii7 - V7 - Imaj7 - vi7 (Classic Jazz Turnaround) */
    { CH(2, LS_Q_MIN7),  CH(7, LS_Q_DOM7),  CH(0, LS_Q_MAJ7),  CH(9, LS_Q_MIN7)  },
    /*  7. i - VII - VI - V7 (Andalusian Cadence) */
    { CH(0, LS_Q_MIN),   CH(10, LS_Q_MAJ),  CH(8, LS_Q_MAJ),   CH(7, LS_Q_DOM7)  },
    /*  8. iiø7 - V7alt - i6 - V7alt (Smoky Minor ii-V-i) */
    { CH(2, LS_Q_HDIM7), CH(7, LS_Q_ALT7),  CH(0, LS_Q_MIN6),  CH(7, LS_Q_ALT7)  },
    /*  9. I - II - IV - I (Lydian) */
    { CH(0, LS_Q_MAJ),   CH(2, LS_Q_MAJ),   CH(5, LS_Q_MAJ),   CH(0, LS_Q_MAJ)   },
    /* 10. i7 - III - VII - IV7 (Dorian Soul-Jazz) */
    { CH(0, LS_Q_MIN7),  CH(3, LS_Q_MAJ),   CH(10, LS_Q_MAJ),  CH(5, LS_Q_DOM7)  },
    /* 11. i - VI - iv - VII (Emotional Minor) */
    { CH(0, LS_Q_MIN),   CH(8, LS_Q_MAJ),   CH(5, LS_Q_MIN),   CH(10, LS_Q_MAJ)  },
    /* 12. Imaj7 - #Idim7 - ii7 - V7 (Diminished Walk-Up) */
    { CH(0, LS_Q_MAJ7),  CH(1, LS_Q_DIM7),  CH(2, LS_Q_MIN7),  CH(7, LS_Q_DOM7)  },
    /* 13. i7 - IV7 - bVIImaj7 - Imaj7 (Neo-Soul Backdoor) */
    { CH(0, LS_Q_MIN7),  CH(5, LS_Q_DOM7),  CH(10, LS_Q_MAJ7), CH(0, LS_Q_MAJ7)  },
    /* 14. i - iv - VII - III (Open Minor Fifths) */
    { CH(0, LS_Q_MIN),   CH(5, LS_Q_MIN),   CH(10, LS_Q_MAJ),  CH(3, LS_Q_MAJ)   },
};

/* 15. Circle of 5ths (8 diatonic scale degrees, adapts to all 14 Volca scales) */
static const uint8_t ls_prog_c5[8] = {
    CH(0, LS_Q_DIAT), CH(3, LS_Q_DIAT), CH(6, LS_Q_DIAT), CH(2, LS_Q_DIAT),
    CH(5, LS_Q_DIAT), CH(1, LS_Q_DIAT), CH(4, LS_Q_DIAT), CH(0, LS_Q_DIAT),
};

/* Slow broadcast/relay step counts (Manual, 16, 32, 64, 128) */
static const uint8_t ls_rate_tbl[5] = { 0, 16, 32, 64, 128 };

/* ---- Runtime state (.bss in PRAM) ---- */
static struct {
    /* Hot scalar state */
    uint8_t syx_state;      /* 0=idle, 1=saw F0, 2=saw 7D, 3=receiving payload */
    uint8_t syx_len;
    uint8_t harm_valid;     /* !=0 once harmony state is active */
    uint8_t harm_root;      /* root semitone (0..11) or scale degree (Q_DIAT) */
    uint8_t harm_qual;      /* LS_Q_* (0..9) */
    uint8_t harm_prog;      /* active progression index (0..15) */
    uint8_t harm_idx;       /* chord index inside progression (0..7) */
    uint8_t harm_sent_init; /* !=0 once conductor broadcast initial chord */
    uint8_t harm_step_cnt;  /* steps since last conductor chord advance */
    uint8_t relay_step_cnt; /* steps since last auto pattern relay TX */
    uint8_t arp_idx;        /* Triad auto-arp / Bass root-5th toggle */
    uint8_t bass_alt;       /* Bass Root / 5th alternator */
    uint8_t xmod_active;    /* !=0 when Cross-Mod has fresh value */
    uint8_t xmod_m1;        /* incoming cross-mod 1 (0..255) */
    uint8_t xmod_m2;        /* incoming cross-mod 2 (0..255) */
    uint8_t poke_step;      /* pending step poke (0=none, 1=+1, 2=-1, 3=flip) */
    uint8_t poke_ratchet;   /* pending ratchet trigger */
    uint8_t hocket_pend;    /* !=0 when Hocket answer note is armed */
    uint8_t hocket_note;    /* packed pattern note for Hocket answer */
    uint8_t rx_pat_pending; /* !=0 when bar-quantized Relay pattern is staged */
    uint8_t ui_active;      /* !=0 while Mode 4 Link/Swarm UI is open (blocks incoming CCs) */
    uint8_t rec_held;       /* Mode 4 REC hold-for-beam state */
    uint8_t rec_beamed;     /* !=0 if step tapped while holding REC in Mode 4 */
    uint8_t watch_init;
    uint8_t last_scale;
    uint8_t last_tonic;
    uint8_t last_pat;
    uint8_t last_playing;
    uint8_t lock_gate_ms;   /* auto-release timer for stopped Chord-Lock trigger */
    uint16_t knob_led_ms;   /* auto-restore Mode 4 split-strip LEDs after direct knob turn */
    /* Buffers */
    uint8_t syx_buf[LS_SYX_MAX];
    uint8_t rx_pat_buf[LS_PAT_RAW_LEN];
    uint8_t evolved_notes[16]; /* baked generative notes for TX_BAKE_MUT */
    uint8_t evolved_mask[2];   /* 16-bit bitmask of steps captured into evolved_notes */
} ls;

/* ---- Forward declarations ---- */
static void ls_send_harmony(int trigger, uint8_t dst);
static void ls_send_pattern(uint8_t dst);
static void ls_apply_pattern(const uint8_t raw[LS_PAT_RAW_LEN]);

/* ---- Compact helpers ---- */
static NOINLINE uint8_t ls_my_id(void)
{
    return (uint8_t)(fw_midi_ch_get() & 0x0Fu);
}

static NOINLINE uint8_t ls_depth_scale(void)
{
    /* 0 = stock-compatible 100% default; 1..255 = live [FUNC]+LPG1 (0..254) */
    return (fw_ls_depth == 0u) ? 255u : (uint8_t)(fw_ls_depth - 1u);
}

#ifdef WITH_LINK_SWARM
#define ls_scale_len()          ((uint8_t)cs_scale_len())
#define ls_clamp(v,l,h)         cs_clamp((v), (l), (h))
#define cs_link_flush_pat()     cs_flush_if_chained()
#define cs_link_reset_runtime() cs_reset_runtime()
#define cs_link_show_bar(c)     cs_show_bar(c)
#else
static NOINLINE uint8_t ls_scale_len(void)
{
    uint32_t sc = fw_scale;
    uint32_t sl = (sc < 14u) ? fw_scale_lens[sc] : 12u;
    return (uint8_t)((sl == 0u || sl > 12u) ? 12u : sl);
}

static NOINLINE int ls_clamp(int v, int lo, int hi)
{
    return (v < lo) ? lo : (v > hi ? hi : v);
}
#endif

static NOINLINE uint8_t ls_rate_zone(uint8_t mod2)
{
    if (mod2 < 32u)  return 0u; /* Manual / Note-only */
    if (mod2 < 96u)  return 1u; /* 16 steps */
    if (mod2 < 160u) return 2u; /* 32 steps */
    if (mod2 < 216u) return 3u; /* 64 steps */
    return 4u;                  /* 128 steps */
}

static NOINLINE uint8_t ls_get_prog(void)
{
    if (fw_ls_flags & 1u) return fw_ls_prog & 0x0Fu;
    uint8_t rx = fw_ls_rx & 7u;
    if ((fw_ls_tx & LS_TX_HARMONY) && rx != LS_RX_HARM_TRIAD && rx != LS_RX_HARM_BASS)
        return (uint8_t)(fw_ls_mod1 >> 4);
    return fw_ls_prog & 0x0Fu;
}

static NOINLINE uint8_t ls_target_dst(void)
{
    uint8_t t = fw_ls_target;
    if (t == 0u)  return LS_DST_NEXT;
    if (t <= 16u) return (uint8_t)(t - 1u);
    return LS_DST_ALL;
}

static NOINLINE uint8_t ls_prog_len(uint8_t prog)
{
    if (prog < 14u)  return 4u;
    if (prog == 14u) return 8u;
    return 1u;
}

static NOINLINE uint8_t ls_prog_chord(uint8_t prog, uint8_t idx)
{
    if (prog < 14u)  return ls_prog4[prog][idx & 3u];
    if (prog == 14u) return ls_prog_c5[idx & 7u];
    return CH(ls.harm_root, LS_Q_DIAT);
}

static NOINLINE int ls_floor_div(int a, int b)
{
    int q = a / b;
    int r = a - q * b;
    if (r < 0) q--;
    return q;
}

#ifdef WITH_LINK_SWARM
#define ls_deg_to_oct_key(d,s,o,k) cs_from_deg((d),(s),(o),(k))
#define ls_oct_key_to_deg(o,k,s)   cs_to_deg((o),(k),(s))
#else
static NOINLINE void ls_deg_to_oct_key(int deg, int slen, int *oct_out, int *key_out)
{
    deg = ls_clamp(deg, -2 * slen, 3 * slen - 1);
    int oct = 0;
    while (deg < 0)     { deg += slen; oct--; }
    while (deg >= slen) { deg -= slen; oct++; }
    *oct_out = oct;
    *key_out = 3 + deg;
}

static NOINLINE int ls_oct_key_to_deg(int oct, int key, int slen)
{
    if (key <= 2) { key += slen; oct -= 1; }
    int rel = key - 3;
    int q   = rel / slen;
    return (oct + q) * slen + (rel - q * slen);
}
#endif

static NOINLINE int ls_midi_to_deg(int midi_note, int *oct_out)
{
    uint32_t sc = fw_scale;
    int rel = midi_note - (int)fw_tonic - 60;
    if (sc == 13u) { rel = -rel; sc = 0u; }
    int slen = (int)ls_scale_len();
    uint8_t off = (sc < 14u) ? fw_scale_offs[sc] : 0u;
    int oct = ls_floor_div(rel, 12);
    int rem = rel - oct * 12;
    int best = 0;
    for (int i = 0; i < slen; i++) {
        int s = (int)fw_scale_notes[off + (uint32_t)i];
        if (s <= rem) best = i;
        else break;
    }
    if (oct_out) *oct_out = ls_clamp(oct, -2, 3);
    return best;
}

static NOINLINE uint8_t ls_midi_to_pat_note(int midi_note)
{
    int oct = 0;
    int deg = ls_midi_to_deg(midi_note, &oct);
    oct = ls_clamp(oct, -2, 2);
    int key = 3 + deg;
    if (key > 15) key = 15;
    return (uint8_t)(0x80u | ((uint32_t)(oct + 4) << 4) | ((uint32_t)key & 0x0Fu));
}

static NOINLINE int ls_oct_key_to_semi(int oct, int key)
{
    uint32_t sc = fw_scale;
    int slen = (int)ls_scale_len();
    int deg  = ls_oct_key_to_deg(oct, key, slen);
    int o    = ls_floor_div(deg, slen);
    int d    = deg - o * slen;
    if (sc == 13u) { o = -o; sc = 0u; }
    uint8_t off = (sc < 14u) ? fw_scale_offs[sc] : 0u;
    return o * 12 + (int)fw_scale_notes[off + (uint32_t)d];
}

/* Output an exact chromatic semitone offset relative to fw_tonic without altering fw_scale */
static NOINLINE void ls_output_chromatic(int total_semi, int send_midi, uint32_t r3)
{
    int oct = ls_floor_div(total_semi, 12);
    int rem = total_semi - oct * 12;
    oct = ls_clamp(oct, -2, 3);
    uint8_t saved = fw_scale;
    fw_scale = 0u; /* Stock Scale 0 = Chromatic (0..11) */
    cs_link_output_note(oct, 3 + rem, send_midi, r3);
    fw_scale = saved;
}

static NOINLINE int ls_diatonic_voice_deg(int voice, int slen)
{
    if (voice == 0) return 0;
    if (slen == 12) {
        static const uint8_t c_map[4] = { 0, 4, 7, 10 };
        return (int)c_map[voice & 3];
    }
    if (slen <= 5) {
        static const uint8_t p_map[4] = { 0, 1, 3, 4 };
        return (int)p_map[voice & 3];
    }
    if (slen == 6) {
        static const uint8_t w_map[4] = { 0, 2, 4, 5 };
        return (int)w_map[voice & 3];
    }
    return voice * 2; /* 7-note diatonic scales: 0, +2 (3rd), +4 (5th), +6 (7th) */
}

/* Compute and output harmony-voiced note for Triad or Bass follower */
static NOINLINE int ls_voice_harmony(int *oct, int *key, int send_midi, uint32_t r3, int direct_trig)
{
    uint8_t rx = fw_ls_rx & 7u;
    if (!ls.harm_valid) return 0;
    if (rx != LS_RX_HARM_TRIAD && rx != LS_RX_HARM_BASS) return 0;

    int qual = (int)ls.harm_qual;
    int root = (int)ls.harm_root;
    int slen = (int)ls_scale_len();
    int in_oct = oct ? *oct : 0;
    int in_key = key ? *key : 3;

    if (rx == LS_RX_HARM_BASS) {
        uint8_t brole = (uint8_t)(fw_ls_mod1 >> 6); /* 0:R-2, 1:R-1, 2:R/5-2, 3:R/5-1 */
        int base_oct  = (brole & 1u) ? -1 : -2;
        int use_fifth = ((brole & 2u) != 0u) && ((ls.bass_alt++ & 1u) != 0u);
        if (qual < LS_Q_DIAT) {
            int semi = root + (use_fifth ? (int)ls_qual_semi[qual][2] : 0) + base_oct * 12;
            ls_output_chromatic(semi, send_midi, r3);
            return 1;
        }
        int deg = root + (use_fifth ? ls_diatonic_voice_deg(2, slen) : 0) + base_oct * slen;
        int o, k;
        ls_deg_to_oct_key(deg, slen, &o, &k);
        if (direct_trig) {
            cs_link_output_note(o, k, send_midi, r3);
            return 1;
        }
        *oct = o;
        *key = k;
        return 0;
    }

    /* LS_RX_HARM_TRIAD */
    uint8_t role  = (uint8_t)(fw_ls_mod1 >> 5); /* 0..7 */
    uint8_t style = (fw_ls_mod2 < 85u) ? 0u : (fw_ls_mod2 < 171u ? 1u : 2u);
    int voice, oct_off = 0;
    if (role < 4u) {
        voice = (int)role;
    } else if (role < 7u) {
        voice = (int)(role - 3u); /* 3rd+8va, 5th+8va, 7th+8va */
        oct_off = 1;
    } else {
        voice = (int)(ls.arp_idx++ & 3u); /* Auto-Arp Root->3rd->5th->7th */
    }

    if (qual < LS_Q_DIAT) {
        int semi;
        if (style == 2u && !direct_trig) {
            /* Progression Transpose: shift follower's own melody by chord root */
            semi = ls_oct_key_to_semi(in_oct, in_key) + root;
        } else {
            int seq_oct = (style == 1u && !direct_trig) ? ls_clamp(in_oct, -1, 1) : 0;
            semi = root + (int)ls_qual_semi[qual][voice] + (oct_off + seq_oct) * 12;
        }
        ls_output_chromatic(semi, send_midi, r3);
        return 1;
    }

    /* Diatonic (Circle of 5ths / Live Note-Driven) */
    int deg;
    if (style == 2u && !direct_trig) {
        deg = ls_oct_key_to_deg(in_oct, in_key, slen) + root;
    } else {
        int seq_oct = (style == 1u && !direct_trig) ? ls_clamp(in_oct, -1, 1) : 0;
        deg = root + ls_diatonic_voice_deg(voice, slen) + (oct_off + seq_oct) * slen;
    }
    int o, k;
    ls_deg_to_oct_key(deg, slen, &o, &k);
    if (direct_trig) {
        cs_link_output_note(o, k, send_midi, r3);
        return 1;
    }
    *oct = o;
    *key = k;
    return 0;
}

/* ---- Raw SysEx TX helpers ---- */
static NOINLINE void ls_syx_header(uint8_t cmd, uint8_t src, uint8_t dst, uint8_t ttl)
{
    fw_midi_tx_byte(0xF0u);
    fw_midi_tx_byte(LS_SYX_ID);
    fw_midi_tx_byte(LS_SYX_MAGIC);
    fw_midi_tx_byte(cmd & 0x7Fu);
    fw_midi_tx_byte(src & 0x0Fu);
    fw_midi_tx_byte(dst & 0x7Fu);
    fw_midi_tx_byte(ttl & 0x7Fu);
}

static NOINLINE void ls_send_ctrl(uint8_t sub, uint8_t v1, uint8_t v2, uint8_t dst)
{
    if (!fw_midi_tx_enable) return;
    ls_syx_header(LS_CMD_CTRL, ls_my_id(), dst, LS_TTL_INIT);
    fw_midi_tx_byte(sub & 0x7Fu);
    fw_midi_tx_byte(v1 & 0x7Fu);
    fw_midi_tx_byte(v2 & 0x7Fu);
    fw_midi_tx_byte(0xF7u);
}

static NOINLINE void ls_send_harmony(int trigger, uint8_t dst)
{
    if (!fw_midi_tx_enable) return;
    uint8_t meta = (uint8_t)((ls.harm_prog & 0x0Fu) | ((ls.harm_idx & 0x07u) << 4));
    uint8_t trig = (uint8_t)(trigger ? 1u : 0u);
    ls_syx_header(LS_CMD_HARMONY, ls_my_id(), dst, LS_TTL_INIT);
    fw_midi_tx_byte(fw_scale & 0x0Fu);
    fw_midi_tx_byte(fw_tonic & 0x0Fu);
    fw_midi_tx_byte(ls.harm_root & 0x0Fu);
    fw_midi_tx_byte(ls.harm_qual & 0x0Fu);
    fw_midi_tx_byte(meta & 0x7Fu);
    fw_midi_tx_byte(trig & 0x7Fu);
    fw_midi_tx_byte(0xF7u);
}

static NOINLINE void ls_conductor_load_chord(int broadcast, int trigger)
{
    uint8_t prog = ls_get_prog();
    ls.harm_prog = prog;
    if (prog < 15u) {
        uint8_t len = ls_prog_len(prog);
        if (ls.harm_idx >= len) ls.harm_idx = 0u;
        uint8_t ch = ls_prog_chord(prog, ls.harm_idx);
        ls.harm_root  = ch & 0x0Fu;
        ls.harm_qual  = (uint8_t)(ch >> 4);
        ls.harm_valid = 1u;
    } else {
        ls.harm_qual  = LS_Q_DIAT;
        ls.harm_valid = 1u;
    }
    if (broadcast) {
        ls.harm_sent_init = 1u;
        ls_send_harmony(trigger, LS_DST_ALL);
    }
}

static NOINLINE void ls_conductor_step(int reset, int broadcast)
{
    uint8_t prog = ls_get_prog();
    uint8_t len  = ls_prog_len(prog);
    if (reset) ls.harm_idx = 0u;
    else       ls.harm_idx = (uint8_t)((ls.harm_idx + 1u) % len);
    ls_conductor_load_chord(broadcast, 1);
}

/* ---- Live ~59-byte SysEx Pattern Relay TX & RX ---- */
static NOINLINE void ls_mutate_notes(uint8_t notes[16], uint8_t cond[16], uint8_t depth)
{
    if (depth < 8u) return;
    int slen = (int)ls_scale_len();
    for (uint32_t i = 0; i < 16u; i++) {
        if ((fw_rand(0u) & 0xFFu) >= depth) continue;
        uint8_t n = notes[i];
        if (n & 0x80u) {
            if (depth >= 180u && (fw_rand(0u) & 7u) == 0u) {
                notes[i] = 0u; /* occasional rest mutation at high depth */
                continue;
            }
            int deg = ls_oct_key_to_deg((int)((n & 0x7Fu) >> 4) - 4, (int)(n & 0x0Fu), slen);
            int delta = 1 + (int)fw_rand((depth >= 140u) ? 4u : 2u);
            deg += fw_rand(2u) ? delta : -delta;
            int o, k;
            ls_deg_to_oct_key(deg, slen, &o, &k);
            o = ls_clamp(o, -2, 2);
            notes[i] = (uint8_t)(0x80u | ((uint32_t)(o + 4) << 4) | ((uint32_t)k & 0x0Fu));
            if (depth >= 110u && (fw_rand(0u) & 3u) == 0u) {
                cond[i] = (uint8_t)(51u + fw_rand(50u)); /* subtle probability drift */
            }
        } else if (depth >= 150u && (fw_rand(0u) & 7u) == 0u) {
            int o, k;
            ls_deg_to_oct_key((int)fw_rand((uint32_t)slen), slen, &o, &k);
            notes[i] = (uint8_t)(0x80u | ((uint32_t)(o + 4) << 4) | ((uint32_t)k & 0x0Fu));
        }
    }
}

static NOINLINE void ls_send_pattern(uint8_t dst)
{
    if (!fw_midi_tx_enable) return;
    uint8_t raw[LS_PAT_RAW_LEN];
    uint16_t emask = (uint16_t)ls.evolved_mask[0] | ((uint16_t)ls.evolved_mask[1] << 8);
    int bake = (fw_ls_tx & LS_TX_BAKE_MUT) != 0u;

    for (uint32_t i = 0; i < 16u; i++) {
        raw[i] = (bake && ((emask >> i) & 1u)) ? ls.evolved_notes[i] : fw_pat_notes[i];
        raw[16u + i] = fw_step_cond[i];
    }
    if (bake) {
        uint8_t md = (uint8_t)(((uint32_t)fw_ls_mod1 * (uint32_t)ls_depth_scale()) >> 8);
        if (fw_ls_rx != LS_RX_HARM_TRIAD && fw_ls_rx != LS_RX_HARM_BASS && !(fw_ls_tx & LS_TX_HARMONY))
            ls_mutate_notes(raw, raw + 16u, md);
    }

    uint16_t act = fw_active_steps;
    uint16_t tf  = fw_ties_fwd;
    uint16_t tr  = fw_ties_rev;
    raw[32] = (uint8_t)(act & 0xFFu);  raw[33] = (uint8_t)(act >> 8);
    raw[34] = (uint8_t)(tf & 0xFFu);   raw[35] = (uint8_t)(tf >> 8);
    raw[36] = (uint8_t)(tr & 0xFFu);   raw[37] = (uint8_t)(tr >> 8);
    raw[38] = fw_scale;
    raw[39] = fw_tonic;
    raw[40] = fw_cs_mode;
    raw[41] = fw_cs_mod1;
    raw[42] = fw_cs_mod2;
    raw[43] = fw_cs_flags;

    ls_syx_header(LS_CMD_PATTERN, ls_my_id(), dst, LS_TTL_INIT);
    for (uint32_t i = 0; i < LS_PAT_RAW_LEN; i += 7u) {
        uint32_t n = LS_PAT_RAW_LEN - i;
        if (n > 7u) n = 7u;
        uint8_t msb = 0u;
        for (uint32_t k = 0; k < n; k++) {
            if (raw[i + k] & 0x80u) msb |= (uint8_t)(1u << k);
        }
        fw_midi_tx_byte(msb);
        for (uint32_t k = 0; k < n; k++) {
            fw_midi_tx_byte(raw[i + k] & 0x7Fu);
        }
    }
    fw_midi_tx_byte(0xF7u);
}

static NOINLINE void ls_apply_pattern(const uint8_t raw[LS_PAT_RAW_LEN])
{
    uint8_t notes[16];
    uint8_t cond[16];
    for (uint32_t i = 0; i < 16u; i++) {
        notes[i] = raw[i];
        cond[i]  = raw[16u + i];
    }

    /* Apply arrival mutation according to Link Mod 1 * Live Depth */
    uint8_t md = (uint8_t)(((uint32_t)fw_ls_mod1 * (uint32_t)ls_depth_scale()) >> 8);
    ls_mutate_notes(notes, cond, md);

    /* Never touch +0x2F4..+0x2FB (receiver keeps its own Link/Swarm settings!) */
    for (uint32_t i = 0; i < 16u; i++) {
        fw_pat_notes[i] = notes[i];
        fw_step_cond[i] = cond[i];
    }
    fw_active_steps = (uint16_t)raw[32] | ((uint16_t)raw[33] << 8);
    fw_ties_fwd     = (uint16_t)raw[34] | ((uint16_t)raw[35] << 8);
    fw_ties_rev     = (uint16_t)raw[36] | ((uint16_t)raw[37] << 8);
    if (raw[38] < 14u) fw_scale = raw[38];
    if (raw[39] < 12u) fw_tonic = raw[39];
    /* Keep receiver's generative mode if user explicitly picked one; adopt if normal */
    if (fw_cs_mode == 0u && raw[40] < 16u) {
        fw_cs_mode  = raw[40];
        fw_cs_mod1  = raw[41];
        fw_cs_mod2  = raw[42];
        fw_cs_flags = raw[43];
    }

    ls.evolved_mask[0] = ls.evolved_mask[1] = 0u;
    ls.relay_step_cnt  = 0u;
    ls.last_scale      = fw_scale;
    ls.last_tonic      = fw_tonic;
    cs_link_flush_pat();
    cs_link_reset_runtime();
}

static NOINLINE int ls_pattern_is_empty(void)
{
    for (uint32_t i = 0; i < 16u; i++) {
        if (fw_pat_notes[i] & 0x80u) return 0;
    }
    return 1;
}

/* ---- SysEx Packet Dispatch & Ring-Safe Soft Thru ---- */
static NOINLINE void ls_handle_sysex(void)
{
    if (ls.syx_len < 4u) return;
    uint8_t cmd = ls.syx_buf[0];
    uint8_t src = ls.syx_buf[1] & 0x0Fu;
    uint8_t dst = ls.syx_buf[2];
    uint8_t ttl = ls.syx_buf[3];
    uint8_t me  = ls_my_id();

    /* Ring loop guard: drop packets that originated from this very Volca */
    if (src == me) return;

    int for_me = (dst == LS_DST_ALL) || (dst == LS_DST_NEXT) || (dst == me);
    int fwd    = ((fw_ls_tx & LS_TX_SOFT_THRU) != 0u) && (ttl > 1u) &&
                 ((dst == LS_DST_ALL) || (dst < 16u && dst != me));

    /* Forward downstream FIRST for lowest multi-hop latency */
    if (fwd && fw_midi_tx_enable) {
        ls_syx_header(cmd, src, dst, (uint8_t)(ttl - 1u));
        for (uint32_t i = 4u; i < ls.syx_len; i++) {
            fw_midi_tx_byte(ls.syx_buf[i] & 0x7Fu);
        }
        fw_midi_tx_byte(0xF7u);
    }

    if (!for_me) return;

    if (cmd == LS_CMD_HARMONY && ls.syx_len >= 10u) {
        uint8_t sc   = ls.syx_buf[4];
        uint8_t ton  = ls.syx_buf[5];
        uint8_t root = ls.syx_buf[6];
        uint8_t qual = ls.syx_buf[7];
        uint8_t meta = ls.syx_buf[8];
        uint8_t trig = ls.syx_buf[9];
        uint8_t rx   = fw_ls_rx & 7u;

        ls.harm_root  = root & 0x0Fu;
        ls.harm_qual  = qual & 0x0Fu;
        ls.harm_prog  = meta & 0x0Fu;
        ls.harm_idx   = (uint8_t)((meta >> 4) & 0x07u);
        ls.harm_valid = 1u;

        if (rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) {
            if (sc < 14u)  { fw_scale = sc;  ls.last_scale = sc;  }
            if (ton < 12u) { fw_tonic = ton; ls.last_tonic = ton; }
            /* Chord Lock auto-trigger when stopped or running a blank pattern */
            int is_lock = (rx == LS_RX_HARM_BASS) ? (fw_ls_mod2 < 128u) : (fw_ls_mod2 < 85u);
            if ((trig & 1u) && is_lock && (fw_playing == 0u || ls_pattern_is_empty())) {
                int o = 0, k = 3;
                ls_voice_harmony(&o, &k, 1, 0u, 1);
                fw_gate_trigger();
                ls.lock_gate_ms = LS_LOCK_GATE_MS;
            }
        }
        return;
    }

    if (cmd == LS_CMD_PATTERN && ls.syx_len >= (4u + LS_PAT_PKT_LEN)) {
        if ((fw_ls_rx & 7u) != LS_RX_PAT_RELAY && dst != me) return;
        uint8_t raw[LS_PAT_RAW_LEN];
        uint32_t pi = 4u, ri = 0u;
        while (ri < LS_PAT_RAW_LEN && pi < ls.syx_len) {
            uint8_t msb = ls.syx_buf[pi++];
            for (uint32_t k = 0; k < 7u && ri < LS_PAT_RAW_LEN && pi < ls.syx_len; k++) {
                uint8_t b = ls.syx_buf[pi++] & 0x7Fu;
                if ((msb >> k) & 1u) b |= 0x80u;
                raw[ri++] = b;
            }
        }
        if (ri == LS_PAT_RAW_LEN) {
            if ((fw_ls_tx & LS_TX_BAR_QUANT) && fw_playing != 0u) {
                for (uint32_t i = 0; i < LS_PAT_RAW_LEN; i++) ls.rx_pat_buf[i] = raw[i];
                ls.rx_pat_pending = 1u;
            } else {
                ls_apply_pattern(raw);
            }
        }
        return;
    }

    if (cmd == LS_CMD_CTRL && ls.syx_len >= 7u) {
        uint8_t sub = ls.syx_buf[4];
        uint8_t v1  = ls.syx_buf[5];
        uint8_t v2  = ls.syx_buf[6];
        uint8_t rx  = fw_ls_rx & 7u;

        if (sub == LS_SUB_TELEM && rx == LS_RX_CROSS_MOD) {
            ls.xmod_m1     = (uint8_t)(v1 << 1);
            ls.xmod_m2     = (uint8_t)(v2 << 1);
            ls.xmod_active = 1u;
        } else if (sub == LS_SUB_HOCKET && rx == LS_RX_HOCKET) {
            ls.hocket_note = ls_midi_to_pat_note((int)v1);
            ls.hocket_pend = 1u;
        } else if (sub == LS_SUB_PAT_SYNC && (rx != LS_RX_OFF || (fw_ls_tx & LS_TX_SOFT_THRU))) {
            uint8_t pat = v1 & 0x0Fu;
            if (pat != fw_cur_pat) {
                ls.last_pat = pat;
                if (fw_playing != 0u) fw_pending_pat = pat;
                else                  fw_load_pattern(pat);
            }
        } else if (sub == LS_SUB_PROG_CMD) {
            if (v1 == 0u) {
                fw_ls_prog  = v2 & 0x0Fu;
                fw_ls_flags |= 1u;
                ls.harm_idx = 0u;
                ls_conductor_load_chord((fw_ls_tx & LS_TX_HARMONY) != 0u, 1);
            } else if (v1 == 1u) {
                ls_conductor_step(0, (fw_ls_tx & LS_TX_HARMONY) != 0u);
            } else if (v1 == 2u) {
                ls_conductor_step(1, (fw_ls_tx & LS_TX_HARMONY) != 0u);
            } else if (v1 == 3u) {
                ls.harm_idx = v2 & 0x07u;
                ls_conductor_load_chord((fw_ls_tx & LS_TX_HARMONY) != 0u, 1);
            }
        }
    }
}

/* ---- Hook 1: Unhide power-on MEMORY Device ID (1-16) & FUNC MIDI toggles ---- */
uint32_t ls_always_true(void)
{
    return 1u;
}

/* ---- Power-on [FUNC] MIDI options (settings word 0x2000de62, steps 9..16 = bits 8..15) ---- */
#define MO_CLK_OUT_OFF 0x0100u /* step 9:  no MIDI clock/start out */
#define MO_THRU        0x0200u /* step 10: echo received channel messages to MIDI out */

/* Stock realtime TX (clock 0xF8, start 0xFA) */
LS_SEC2 void ls_tx_rt(uint32_t b)
{
    if (!(fw_opts & MO_CLK_OUT_OFF)) fw_midi_tx_byte(b);
}

/* MIDI Thru: complete channel messages are re-sent atomically so they never interleave
 * with sequencer notes; SysEx is skipped (Link has its own ring-safe Soft Thru). */
static struct { uint8_t st, n, d1, sx; } mo_th;

static LS_SEC4 NOINLINE void mo_thru(uint32_t b)
{
    if (b >= 0xF8u) {
        if (b < 0xFDu && (fw_opts & MO_CLK_OUT_OFF)) fw_midi_tx_byte(b);
        return;
    }
    if (b >= 0x80u) {
        mo_th.sx = (b == 0xF0u);
        mo_th.st = (b < 0xF0u) ? (uint8_t)b : 0u;
        mo_th.n  = 0u;
        return;
    }
    if (mo_th.sx || mo_th.st == 0u) return;
    if (mo_th.st >= 0xC0u && mo_th.st < 0xE0u) {
        fw_midi_tx_byte(mo_th.st);
        fw_midi_tx_byte(b);
    } else if (mo_th.n == 0u) {
        mo_th.d1 = (uint8_t)b;
        mo_th.n  = 1u;
    } else {
        mo_th.n = 0u;
        fw_midi_tx_byte(mo_th.st);
        fw_midi_tx_byte(mo_th.d1);
        fw_midi_tx_byte(b);
    }
}

/* CC 110..115: Mod 1, Mod 2, FX decay/feedback, FX drive, FX preset, FX CV target.
 * Mod 1/2 and decay/drive are adjacent bytes in RAM, so they are indexed by CC number. */
static LS_SEC4 NOINLINE void mo_cc(uint32_t cc, uint32_t val)
{
    uint8_t v8 = (uint8_t)(val << 1);
    if (cc < 112u) {
        (&fw_cs_mod1)[cc - 110u] = v8;
    } else if (cc < 114u) {
        if (cc == 113u && v8 < 4u) v8 = 0u;
        (&fw_rvb_decay)[cc - 112u] = v8;
        fw_rvb_flags |= (uint8_t)(1u << (cc - 112u));
    } else {
        uint8_t fl = fw_rvb_flags;
        if (cc == 114u) {
            fw_rvb_preset = (uint8_t)(val >> 3);
            fl &= 0xF0u;
        } else {
            fl = (uint8_t)((fl & 0x0Fu) | (val & 0x70u));
        }
        fw_rvb_flags = fl;
    }
}

/* ---- Hook 2: MIDI RX byte stream (SysEx F0 7D 56 interceptor + clock loop guard) ---- */
LS_SEC4 uint32_t ls_midi_rx_pop(void)
{
    for (;;) {
        uint32_t b = fw_midi_rx_pop();
        if (b == 0xFFu) return 0xFFu;
        if (fw_opts & MO_THRU) mo_thru(b);

        /* Real-time messages (0xF8..0xFE) may appear inside SysEx: never break SysEx state */
        if (b >= 0xF8u) {
            /* Ring clock loop guard: master conductor ignores echoed 0xF8 when Soft Thru is active */
            if (b == 0xF8u && (fw_ls_tx & LS_TX_SOFT_THRU) &&
                (fw_ls_tx & (LS_TX_HARMONY | LS_TX_PAT_RELAY)) && fw_clk_state == 0u) {
                continue;
            }
            return b;
        }

        if (b == 0xF0u) {
            ls.syx_state = 1u;
            ls.syx_len   = 0u;
            return b; /* let stock see F0 so Korg F0 42 / F0 7E still work */
        }
        if (b == 0xF7u) {
            if (ls.syx_state == 3u) {
                ls.syx_state = 0u;
                ls_handle_sysex();
                return 0xF7u; /* stock already ignored 7D so F7 resets stock cleanly */
            }
            ls.syx_state = 0u;
            return b;
        }
        if (b >= 0x80u) {
            ls.syx_state = 0u;
            return b;
        }

        if (ls.syx_state == 1u) {
            if (b == LS_SYX_ID) { ls.syx_state = 2u; }
            else                { ls.syx_state = 0u; }
            return b; /* stock rejects 7D cleanly and ignores until F7 */
        }
        if (ls.syx_state == 2u) {
            if (b == LS_SYX_MAGIC) { ls.syx_state = 3u; ls.syx_len = 0u; continue; }
            ls.syx_state = 0u;
            return b;
        }
        if (ls.syx_state == 3u) {
            if (ls.syx_len < LS_SYX_MAX) ls.syx_buf[ls.syx_len++] = (uint8_t)b;
            continue; /* consumed by custom parser */
        }
        return b;
    }
}

/* ---- Hook 3: Custom MIDI CCs 102..109 (chains cleanly to stock CC 40..49) ---- */
LS_SEC3 void ls_midi_rx_cc(int ch, uint32_t cc, uint32_t val)
{
    if (ls.ui_active) return;
    if (cc >= 102u && cc <= 109u) {
        uint8_t me = ls_my_id();
        if (ch == (int)me || (ch == 15 && fw_ls_rx != LS_RX_OFF)) {
            int is_cond = (fw_ls_tx & LS_TX_HARMONY) != 0u;
            switch (cc) {
            case 102u: /* Select embedded progression 0..15 */
                fw_ls_prog  = (val < 16u) ? (uint8_t)val : (uint8_t)(val >> 3);
                fw_ls_flags |= 1u;
                ls.harm_idx = 0u;
                ls_conductor_load_chord(is_cond, 1);
                return;
            case 103u: /* Jump chord step (0..7) or Live root (0..11) */
                if (ls_get_prog() == 15u) {
                    ls.harm_root  = (uint8_t)(val % 12u);
                    ls.harm_qual  = LS_Q_DIAT;
                    ls.harm_valid = 1u;
                    if (is_cond) ls_send_harmony(1, LS_DST_ALL);
                } else {
                    ls.harm_idx = (uint8_t)(val & 7u);
                    ls_conductor_load_chord(is_cond, 1);
                }
                return;
            case 104u: /* Step progression forward (+1) or reset (0) */
                ls_conductor_step(val == 0u, is_cond);
                return;
            case 105u: /* Set scale 0..13 */
                fw_scale = (uint8_t)(val % 14u);
                ls.last_scale = fw_scale;
                if (is_cond) ls_send_harmony(0, LS_DST_ALL);
                return;
            case 106u: /* Set tonic 0..11 */
                fw_tonic = (uint8_t)(val % 12u);
                ls.last_tonic = fw_tonic;
                if (is_cond) ls_send_harmony(0, LS_DST_ALL);
                return;
            case 107u: /* Link Mod 1 */
                fw_ls_mod1 = (uint8_t)(val << 1);
                return;
            case 108u: /* Link Mod 2 */
                fw_ls_mod2 = (uint8_t)(val << 1);
                return;
            case 109u: /* Push live Pattern Relay now (0=Next, 1..16=ID, 127=All) */
                if (val == 0u)        ls_send_pattern(LS_DST_NEXT);
                else if (val <= 16u)  ls_send_pattern((uint8_t)(val - 1u));
                else                  ls_send_pattern(LS_DST_ALL);
                return;
            }
        }
        return;
    }
    if (cc >= 110u && cc <= 115u) {
        if (ch == (int)ls_my_id()) mo_cc(cc, val);
        return;
    }
    fw_midi_rx_cc(ch, cc, val);
}

/* ---- Hook 4: Incoming MIDI Notes (drive Progressions / Influence Modes) ---- */
LS_SEC2 void ls_midi_rx_note_on(int ch, int note, uint32_t vel)
{
    uint8_t me = ls_my_id();
    if (ch == (int)me) {
        uint8_t rx = fw_ls_rx & 7u;

        /* Conductor: incoming MIDI notes steer Live Note-Driven or advance progression */
        if (fw_ls_tx & LS_TX_HARMONY) {
            uint8_t prog = ls_get_prog();
            if (prog == 15u) {
                ls.harm_root  = (uint8_t)ls_midi_to_deg(note, 0);
                ls.harm_qual  = LS_Q_DIAT;
                ls.harm_prog  = 15u;
                ls.harm_valid = 1u;
                ls_send_harmony(1, LS_DST_ALL);
            } else {
                ls_conductor_step(0, 1);
            }
        }

        if (rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) {
            /* Plain MIDI note from any synth/Volca also acts as live harmony root */
            ls.harm_root  = (uint8_t)ls_midi_to_deg(note, 0);
            ls.harm_qual  = LS_Q_DIAT;
            ls.harm_valid = 1u;
            int is_lock = (rx == LS_RX_HARM_BASS) ? (fw_ls_mod2 < 128u) : (fw_ls_mod2 < 85u);
            if (is_lock && (fw_playing == 0u || ls_pattern_is_empty())) {
                int o = 0, k = 3;
                ls_voice_harmony(&o, &k, 1, 0u, 1);
                fw_gate_trigger();
                ls.lock_gate_ms = LS_LOCK_GATE_MS;
            }
            return; /* don't double-trigger stock voice */
        }

        if (rx == LS_RX_CROSS_MOD) {
            int norm = ls_clamp((note - 36) * 4, 0, 255);
            ls.xmod_m1     = (uint8_t)norm;
            ls.xmod_m2     = (uint8_t)(vel << 1);
            ls.xmod_active = 1u;
            return;
        }

        if (rx == LS_RX_STEP_POKE) {
            uint8_t depth = (uint8_t)(((uint32_t)fw_ls_mod1 * (uint32_t)ls_depth_scale()) >> 8);
            if (depth >= 160u && (note & 1)) {
                ls.poke_ratchet = 1u;
            } else if (depth >= 80u) {
                ls.poke_step = 3u; /* flip bounce direction */
            } else {
                ls.poke_step = (note & 1) ? 1u : 2u; /* +1 / -1 step nudge */
            }
            return;
        }

        if (rx == LS_RX_NOTE_INJECT) {
            uint8_t pn = ls_midi_to_pat_note(note);
            uint32_t s = fw_cur_step & 0x0Fu;
            fw_pat_notes[s] = pn;
            int o = 0;
            int deg = ls_midi_to_deg(note, &o);
            cs_link_inject_turing(o * (int)ls_scale_len() + deg);
            return;
        }

        if (rx == LS_RX_HOCKET) {
            ls.hocket_note = ls_midi_to_pat_note(note);
            ls.hocket_pend = 1u;
            return;
        }
    }
    fw_midi_rx_note_on(ch, note, vel);
}

LS_SEC2 void ls_midi_rx_note_off(int ch, uint32_t note)
{
    uint8_t rx = fw_ls_rx & 7u;
    if (ch == (int)ls_my_id() && rx != LS_RX_OFF && rx != LS_RX_PAT_RELAY) {
        return; /* note was consumed by Link influence mode */
    }
    fw_midi_rx_note_off(ch, note);
}

/* ---- Hook 5: Touch Keyboard Note-On (Conductor steers chord root live!) ---- */
LS_SEC2 void ls_kbd_note_on(int oct, int key, uint32_t src)
{
    if (fw_ls_tx & LS_TX_HARMONY) {
        int slen = (int)ls_scale_len();
        int deg  = ls_oct_key_to_deg(oct, key, slen);
        int rem  = deg - ls_floor_div(deg, slen) * slen;
        uint8_t prog = ls_get_prog();
        if (prog == 15u) {
            ls.harm_root  = (uint8_t)rem;
            ls.harm_qual  = LS_Q_DIAT;
        } else {
            /* Live touch-strip override: jump chord root to played pitch class */
            int semi = ls_oct_key_to_semi(oct, key);
            semi -= ls_floor_div(semi, 12) * 12;
            ls.harm_root = (uint8_t)semi;
        }
        ls.harm_valid = 1u;
        ls_send_harmony(1, LS_DST_ALL);
    }
    fw_note_on_src(oct, key, src);
}

/* ---- Sequencer Callbacks from custom_seq.c ---- */
void ls_on_pre_step(int pat_wrapped)
{
    /* Apply staged bar-quantized Pattern Relay cleanly on bar downbeat */
    if (ls.rx_pat_pending && (pat_wrapped || fw_cur_step == 0u)) {
        ls.rx_pat_pending = 0u;
        ls_apply_pattern(ls.rx_pat_buf);
    }

    /* Conductor slow progression timer (16 / 32 / 64 / 128 steps) */
    if (fw_ls_tx & LS_TX_HARMONY) {
        uint8_t rate = ls_rate_tbl[ls_rate_zone(fw_ls_mod2)];
        if (!ls.harm_sent_init) {
            ls.harm_step_cnt = 0u;
            ls_conductor_load_chord(1, 1);
        } else if (rate > 0u) {
            ls.harm_step_cnt++;
            if (ls.harm_step_cnt >= rate) {
                ls.harm_step_cnt = 0u;
                ls_conductor_step(0, 1);
            }
        }
    }

    /* Auto Pattern Relay TX timer (16 / 32 / 64 / 128 steps) */
    if (fw_ls_tx & LS_TX_PAT_RELAY) {
        uint8_t rate = ls_rate_tbl[ls_rate_zone(fw_ls_mod2)];
        if (rate > 0u) {
            ls.relay_step_cnt++;
            if (ls.relay_step_cnt >= rate) {
                ls.relay_step_cnt = 0u;
                ls_send_pattern(ls_target_dst());
            }
        }
    }
}

void ls_on_step_drop(uint32_t step, uint8_t note)
{
    if (!(fw_ls_tx & LS_TX_HOCKET)) return;
    int oct = (int)((note & 0x7Fu) >> 4) - 4;
    int key = (int)(note & 0x0Fu);
    int midi = ls_clamp(60 + (int)fw_tonic + ls_oct_key_to_semi(oct, key), 0, 127);
    ls_send_ctrl(LS_SUB_HOCKET, (uint8_t)midi, (uint8_t)(step & 0x0Fu), ls_target_dst());
}

int ls_should_force_play(uint32_t step, uint8_t *out_note)
{
    (void)step;
    if ((fw_ls_rx & 7u) == LS_RX_HOCKET && ls.hocket_pend) {
        ls.hocket_pend = 0u;
        *out_note = (ls.hocket_note & 0x80u) ? ls.hocket_note : (0x80u | (4u << 4) | 3u);
        return 1;
    }
    return 0;
}

int ls_transform_note(int *oct, int *key, int send_midi, uint32_t r3)
{
    /* Record evolved generative output for TX_BAKE_MUT Pattern Relay */
    if (fw_ls_tx & LS_TX_BAKE_MUT) {
        uint32_t s = fw_cur_step & 0x0Fu;
        int o = ls_clamp(*oct, -2, 2);
        int k = ls_clamp(*key, 0, 15);
        ls.evolved_notes[s] = (uint8_t)(0x80u | ((uint32_t)(o + 4) << 4) | ((uint32_t)k & 0x0Fu));
        ls.evolved_mask[s >> 3] |= (uint8_t)(1u << (s & 7u));
    }

    /* Conductor in Live Note-Driven (Prog 16) tracks its own sequencer notes too */
    if ((fw_ls_tx & LS_TX_HARMONY) && ls_get_prog() == 15u) {
        uint8_t rate = ls_rate_tbl[ls_rate_zone(fw_ls_mod2)];
        if (rate == 0u || ls.harm_step_cnt == 0u) {
            int slen = (int)ls_scale_len();
            int deg  = ls_oct_key_to_deg(*oct, *key, slen);
            int rem  = deg - ls_floor_div(deg, slen) * slen;
            if (!ls.harm_valid || ls.harm_root != (uint8_t)rem) {
                ls.harm_root  = (uint8_t)rem;
                ls.harm_qual  = LS_Q_DIAT;
                ls.harm_valid = 1u;
                ls_send_harmony(1, LS_DST_ALL);
            }
        }
    }

    /* TX Pitch -> Mod Telemetry */
    if (fw_ls_tx & LS_TX_TELEM) {
        int semi = ls_oct_key_to_semi(*oct, *key);
        int v1   = ls_clamp((semi + 24) * 2, 0, 127);
        int v2   = (int)((fw_cur_step * 8u) & 0x7Fu);
        ls_send_ctrl(LS_SUB_TELEM, (uint8_t)v1, (uint8_t)v2, ls_target_dst());
    }

    /* Harmony Triad / Bass voice transformation */
    uint8_t rx = fw_ls_rx & 7u;
    if (rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) {
        return ls_voice_harmony(oct, key, send_midi, r3, 0);
    }
    return 0;
}

uint8_t ls_eff_mod1(uint8_t base)
{
    if ((fw_ls_rx & 7u) != LS_RX_CROSS_MOD || !ls.xmod_active) return base;
    uint32_t d = ((uint32_t)fw_ls_mod1 * (uint32_t)ls_depth_scale()) >> 8;
    int diff = (int)ls.xmod_m1 - (int)base;
    return (uint8_t)ls_clamp((int)base + ((diff * (int)d) >> 8), 0, 255);
}

uint8_t ls_eff_mod2(uint8_t base)
{
    if ((fw_ls_rx & 7u) != LS_RX_CROSS_MOD || !ls.xmod_active) return base;
    uint32_t d = ((uint32_t)fw_ls_mod1 * (uint32_t)ls_depth_scale()) >> 8;
    int diff = (int)ls.xmod_m2 - (int)base;
    return (uint8_t)ls_clamp((int)base + ((diff * (int)d) >> 8), 0, 255);
}

int ls_consume_poke_ratchet(void)
{
    if (!ls.poke_ratchet) return 0;
    ls.poke_ratchet = 0u;
    return 1;
}

int ls_consume_poke_step(int *delta_out)
{
    uint8_t p = ls.poke_step;
    if (!p) return 0;
    ls.poke_step = 0u;
    if (p == 3u) {
        fw_bounce_dir ^= 1u;
        *delta_out = 0;
    } else {
        *delta_out = (p == 1u) ? 1 : -1;
    }
    return 1;
}

LS_SEC3 void ls_on_ms_tick(void)
{
    /* Auto-release Chord-Lock direct trigger gate */
    if (ls.lock_gate_ms != 0u && --ls.lock_gate_ms == 0u) {
        fw_gate_release();
        if (fw_last_midi_note != 0xFFu) {
            fw_midi_note_off(fw_last_midi_note);
            fw_last_midi_note = 0xFFu;
        }
    }

    /* Auto-restore Mode 4 split-strip LEDs ~0.9s after direct knob tweak */
    if (ls.knob_led_ms != 0u && --ls.knob_led_ms == 0u) {
        if ((fw_btn_held & FW_BTN_FUNC) == 0u && (fw_btn_held & FW_BTN_MEM) == 0u)
            cs_link_redraw_ui();
    }

    /* Mode 4 REC release: if no step was beamed while holding REC, push to configured Target */
    if (ls.rec_held && ((fw_hw_btns & FW_BTN_REC) == 0u)) {
        ls.rec_held = 0u;
        if (!ls.rec_beamed) {
            ls_send_pattern(ls_target_dst());
            fw_led_flash(0x25u, 2);
        }
        ls.rec_beamed = 0u;
    }

    /* Watch Scale, Tonic, Pattern & Transport transitions */
    if (!ls.watch_init) {
        ls.watch_init   = 1u;
        ls.last_scale   = fw_scale;
        ls.last_tonic   = fw_tonic;
        ls.last_pat     = fw_cur_pat;
        ls.last_playing = fw_playing;
        return;
    }

    if (fw_playing != 0u && ls.last_playing == 0u) {
        /* Fresh PLAY start: reset slow counters so chord 1 broadcasts immediately */
        ls.harm_step_cnt  = 0u;
        ls.relay_step_cnt = 0u;
        ls.harm_idx       = 0u;
        ls.harm_sent_init = 0u;
    }
    ls.last_playing = fw_playing;

    if (fw_scale != ls.last_scale || fw_tonic != ls.last_tonic) {
        ls.last_scale = fw_scale;
        ls.last_tonic = fw_tonic;
        if (fw_ls_tx & LS_TX_HARMONY) {
            ls_conductor_load_chord(1, 0);
        }
    }

    if (fw_cur_pat != ls.last_pat) {
        ls.last_pat        = fw_cur_pat;
        ls.evolved_mask[0] = ls.evolved_mask[1] = 0u;
        if (fw_ls_tx & LS_TX_PAT_SYNC) {
            ls_send_ctrl(LS_SUB_PAT_SYNC, fw_cur_pat & 0x0Fu, 0u, LS_DST_ALL);
        }
    }
}

/* ---- Mode 4 UI Callbacks (MEMORY <-> REC Sequential Blink + Split Strip) ---- */
LS_SEC3 void ls_ui_draw_leds(void)
{
    ls.ui_active = 1u;
    uint16_t solid = (uint16_t)((uint32_t)fw_ls_tx << 8);      /* Steps 9..16: TX toggles */
    uint16_t blink = (uint16_t)(1u << (fw_ls_rx & 7u));        /* Steps 1..8 : active RX  */
    fw_led_set_mask(0, 0, solid);
    fw_led_set_mask(2, 0, blink);

    /* Sequential alternating blink via hardware XOR of layer 0 and layer 2:
     *   REC    (L0=0, L2=1) -> ON on phase 1, OFF on phase 0
     *   MEMORY (L0=1, L2=1) -> OFF on phase 1, ON on phase 0 */
    fw_led_set(0, 0x25u, 0);
    fw_led_set(2, 0x25u, 1);
    fw_led_set(0, 0x26u, 1);
    fw_led_set(2, 0x26u, 1);

    if (fw_playing != 0u && fw_cur_step < 16u)
        fw_led_set(1, fw_cur_step, 1);
}

LS_SEC2 void ls_ui_on_exit(void)
{
    ls.ui_active   = 0u;
    ls.rec_held    = 0u;
    ls.rec_beamed  = 0u;
    ls.knob_led_ms = 0u;
    fw_led_set(0, 0x26u, 0);
    fw_led_set(2, 0x26u, 0);
}

LS_SEC2 void ls_ui_on_rec_press(void)
{
    ls.rec_held   = 1u;
    ls.rec_beamed = 0u;
}

LS_SEC3 void ls_ui_on_step_tap(uint32_t mask)
{
    ls.knob_led_ms = 0u;
    for (uint32_t s = 0; s < 16u; s++) {
        if (!((mask >> s) & 1u)) continue;

        /* Hold REC + tap step 1..16 -> instant beam directly to Device ID 1..16 */
        if (ls.rec_held) {
            ls.rec_beamed = 1u;
            ls_send_pattern((uint8_t)s);
            fw_led_flash(s, 3);
            return;
        }

        if (s < 8u) {
            /* Steps 1..8: select RX Influence Mode */
            fw_ls_rx = (uint8_t)s;
            if (s == LS_RX_HARM_TRIAD && fw_ls_mod1 == 0u) fw_ls_mod1 = 48u; /* default 3rd */
            if (s == LS_RX_HARM_TRIAD || s == LS_RX_HARM_BASS) {
                if (fw_ls_mod2 == 0u) fw_ls_mod2 = 128u; /* default Rhythmic Voicing */
            }
        } else {
            /* Steps 9..16: toggle TX & Routing flag */
            uint8_t bit = (uint8_t)(1u << (s - 8u));
            fw_ls_tx ^= bit;
            if ((bit == LS_TX_HARMONY) && (fw_ls_tx & LS_TX_HARMONY)) {
                if (fw_ls_mod2 == 0u) fw_ls_mod2 = 128u; /* default 32 steps (2 bars) */
                ls.harm_step_cnt = 0u;
                ls_conductor_load_chord(1, 1);
            }
            if ((bit == LS_TX_PAT_RELAY) && (fw_ls_tx & LS_TX_PAT_RELAY)) {
                if (fw_ls_mod2 == 0u) fw_ls_mod2 = 128u; /* default 32 steps (2 bars) */
                ls.relay_step_cnt = 0u;
            }
        }
        cs_link_flush_pat();
        cs_link_redraw_ui();
        return;
    }
}

LS_SEC3 void ls_ui_on_knob(int id, uint32_t val)
{
    uint8_t v8 = (uint8_t)(val >> 2);
    uint8_t rx = fw_ls_rx & 7u;
    ls.knob_led_ms = ((fw_btn_held & FW_BTN_FUNC) == 0u) ? 900u : 0u;

    if (id == FW_PARAM_LPG1) {
        /* Target Device ID: 0=Next Neighbor, 1..16=Device 1..16, 17=Broadcast All */
        uint32_t idx = (val * 18u) >> 10;
        if (idx > 17u) idx = 17u;
        fw_ls_target = (uint8_t)idx;
        if (idx == 0u) {
            fw_led_set_mask(0, 0, 0u);
            fw_led_set_mask(2, 0, 1u);          /* blinking LED 1 = Next Neighbor */
        } else if (idx <= 16u) {
            fw_led_set_mask(0, 0, (uint16_t)(1u << (idx - 1u))); /* solid LED 1..16 */
            fw_led_set_mask(2, 0, 0u);
        } else {
            fw_led_set_mask(0, 0, 0u);
            fw_led_set_mask(2, 0, 0xFFFFu);     /* all 16 blinking = Broadcast All */
        }
        return;
    }

    if (id == FW_PARAM_LPG2) {
        fw_ls_mod1 = v8;
        if ((fw_ls_tx & LS_TX_HARMONY) && rx != LS_RX_HARM_TRIAD && rx != LS_RX_HARM_BASS) {
            /* Progression 1..16 */
            uint8_t p = (uint8_t)(v8 >> 4);
            fw_ls_prog  = p;
            fw_ls_flags &= (uint8_t)~1u;
            ls.harm_idx = 0u;
            ls_conductor_load_chord(1, 0);
            fw_led_set_mask(0, 0, 0u);
            fw_led_set_mask(2, 0, (uint16_t)(1u << p));
        } else if (rx == LS_RX_HARM_TRIAD) {
            uint8_t role = (uint8_t)(v8 >> 5); /* 0..7 */
            fw_led_set_mask(0, 0, 0u);
            fw_led_set_mask(2, 0, (uint16_t)(1u << role));
        } else if (rx == LS_RX_HARM_BASS) {
            uint8_t brole = (uint8_t)(v8 >> 6); /* 0..3 */
            fw_led_set_mask(0, 0, 0u);
            fw_led_set_mask(2, 0, (uint16_t)(1u << brole));
        } else {
            cs_link_show_bar((v8 * 16u + 128u) >> 8);
        }
        return;
    }

    if (id == FW_PARAM_SPACE) {
        fw_ls_mod2 = v8;
        if (fw_ls_tx & (LS_TX_HARMONY | LS_TX_PAT_RELAY)) {
            /* Slow Broadcast / Relay Rate: Manual, 16, 32, 64, 128 steps */
            static const uint8_t bar_map[5] = { 1, 2, 4, 8, 16 };
            cs_link_show_bar(bar_map[ls_rate_zone(v8)]);
        } else if (rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) {
            /* Follow Style: Lock (1-5), Rhythmic (6-10), Transpose (11-16) */
            uint16_t m = (v8 < 85u) ? 0x001Fu : (v8 < 171u ? 0x03E0u : 0xFC00u);
            fw_led_set_mask(0, 0, m);
            fw_led_set_mask(2, 0, 0u);
        } else {
            cs_link_show_bar((v8 * 16u + 128u) >> 8);
        }
    }
}

LS_SEC3 void ls_ui_on_live_depth(uint32_t val)
{
    uint8_t v8 = (uint8_t)(val >> 2);
    fw_ls_depth = (v8 == 0u) ? 1u : v8; /* 1=0% solo, 255=100% full swarm */
    cs_link_show_bar((v8 * 16u + 128u) >> 8);
}
