/*
 * Inter-Volca Link / Swarm Engine + On-Device Hybrid Chord Progression Editor
 * + 4-Voice Polyphonic MIDI Out.
 *
 * Placed in reclaimed factory-test & dead double-float app flash
 * (PATCH2..PATCH7 — boot.bin stays 100% byte-identical).
 */
#include "fw.h"
#include "link_swarm.h"

#define NOINLINE __attribute__((noinline))
#ifdef __arm__
#define LS_SEC2  __attribute__((section(".text.ext2")))
#define LS_SEC3  __attribute__((section(".text.ext3")))
#define LS_SEC4  __attribute__((section(".text.ext4")))
#define LS_SEC5  __attribute__((section(".text.ext5")))
#define LS_SEC6  __attribute__((section(".text.ext6")))
#define LS_RO5   __attribute__((section(".rodata.ext5")))
#define LS_RO6   __attribute__((section(".rodata.ext6")))
#else
#define LS_SEC2
#define LS_SEC3
#define LS_SEC4
#define LS_SEC5
#define LS_SEC6
#define LS_RO5
#define LS_RO6
#endif

#define CH(r, q) ((uint8_t)((((uint32_t)(q) & 0x0Fu) << 4) | ((uint32_t)(r) & 0x0Fu)))

#define LS_PERSIST_MAGIC 0x33305753u  /* "SW03" */
#define LS_GLOB_OFF      0x3D10u
#ifndef LS_FLASH_SECTOR_PTR
#define LS_FLASH_SECTOR_PTR() ((const uint8_t *)(0x08000000u + fw_sector_tbl[(uint32_t)fw_glob_sector * 2u]))
#endif

#define LS_PAT_RAW_LEN   44u
#define LS_PAT_PKT_LEN   51u
#define LS_SYX_MAX       64u
#define LS_LOCK_GATE_MS  220u
#define LS_AUD_GATE_MS   450u
#define LS_ARP_STEP_MS   85u

/* ---- Persistent Global Swarm Config + 16 Editable Chord Progressions (656 B) ---- */
typedef struct {
    uint32_t magic;            /* +0x000 */
    uint8_t  enabled;          /* +0x004: 0=OFF, 1=ON */
    uint8_t  rx;               /* +0x005: LS_RX_* (0..7) */
    uint8_t  tx;               /* +0x006: LS_TX_* bitmask */
    uint8_t  mod1;             /* +0x007: Link Mod 1 */
    uint8_t  mod2;             /* +0x008: Link Mod 2 */
    uint8_t  target;           /* +0x009: 0=Next, 1..16=ID, 17=All */
    uint8_t  depth;            /* +0x00A: 0=100%, 1..255=0..100% */
    uint8_t  prog;             /* +0x00B: Active Progression Slot 0..15 */
    uint8_t  flags;            /* +0x00C: bit0=PROG_LOCK, bit1=POLY_MIDI */
    uint8_t  rsv;              /* +0x00D */
    uint16_t user_dirty_mask;  /* +0x00E: bit p=1 -> slot p uses progs[p][] */
    uint16_t progs[16][16];    /* +0x010: 16 slots x 16 steps x 16-key mask (512 B) */
    uint8_t  prog_lens[16][8]; /* +0x210: 16 slots x 16 steps x 4-bit dur code (128 B) */
} ls_persist_t;

/* ---- 15 Chromatic Chord Qualities ---- */
static const uint8_t LS_RO5 ls_qual_semi[15][4] = {
    { 0, 4,  7, 12 }, /*  0: Maj     */
    { 0, 3,  7, 12 }, /*  1: Min     */
    { 0, 2,  7, 14 }, /*  2: Sus2    */
    { 0, 5,  7, 12 }, /*  3: Sus4    */
    { 0, 4,  7, 11 }, /*  4: Maj7    */
    { 0, 3,  7, 10 }, /*  5: Min7    */
    { 0, 4,  7, 10 }, /*  6: Dom7    */
    { 0, 4, 11, 14 }, /*  7: Maj9    */
    { 0, 3, 10, 14 }, /*  8: Min9    */
    { 0, 5, 10, 14 }, /*  9: 9sus4   */
    { 0, 3,  7,  9 }, /* 10: Min6    */
    { 0, 4,  9, 14 }, /* 11: Maj6/9  */
    { 0, 3,  6, 10 }, /* 12: m7b5    */
    { 0, 5, 10, 15 }, /* 13: Quartal */
    { 0, 7, 12, 19 }, /* 14: Open5   */
};

/* ---- 12 Scale-Native Voicings (degree offsets for 7-note scales, scaled for 5/6-note) ---- */
static const uint8_t LS_RO5 ls_scale_v7[12][4] = {
    { 0, 2, 4,  7 }, { 0, 1, 4,  7 }, { 0, 3, 4,  7 }, { 0, 2, 4,  6 },
    { 0, 1, 2,  4 }, { 0, 2, 6,  8 }, { 0, 2, 4,  5 }, { 0, 4, 7, 11 },
    { 0, 3, 6,  9 }, { 0, 4, 9, 11 }, { 0, 3, 4,  8 }, { 0, 2, 7,  9 },
};

/* ---- 16 Upgraded Factory Progressions (76 chords) ---- */
static const uint8_t LS_RO5 ls_fact_chords[76] = {
    /*  1. West Coast Drift */
    CH(0, LS_Q_SUS2), CH(5, LS_Q_MAJ9), CH(7, LS_Q_SUS4), CH(9, LS_Q_SUS2),
    /*  2. Buchla Fifths */
    CH(0, LS_Q_OPEN5), CH(10, LS_Q_SUS2), CH(5, LS_Q_OPEN5), CH(7, LS_Q_MIN9),
    /*  3. Lydian Horizon */
    CH(0, LS_Q_MAJ9), CH(2, LS_Q_MAJ69), CH(4, LS_Q_MIN9), CH(2, LS_Q_SUS2),
    /*  4. Quartal Clouds */
    CH(0, LS_Q_QUARTAL), CH(5, LS_Q_QUARTAL), CH(3, LS_Q_MAJ9), CH(10, LS_Q_9SUS4),
    /*  5. Dorian Tape Loop (8) */
    CH(0, LS_Q_MIN9), CH(5, LS_Q_9SUS4), CH(3, LS_Q_MAJ7), CH(2, LS_Q_MIN7),
    CH(0, LS_Q_MIN9), CH(8, LS_Q_MAJ7),  CH(7, LS_Q_SUS4), CH(7, LS_Q_MIN9),
    /*  6. Neo-Soul Velvet */
    CH(0, LS_Q_MAJ9), CH(9, LS_Q_MIN9), CH(5, LS_Q_MAJ9), CH(7, LS_Q_9SUS4),
    /*  7. Midnight Backdoor */
    CH(5, LS_Q_MIN9), CH(10, LS_Q_9SUS4), CH(0, LS_Q_MAJ9), CH(9, LS_Q_MIN9),
    /*  8. Blade Runner Noir */
    CH(0, LS_Q_MIN9), CH(8, LS_Q_MAJ9), CH(5, LS_Q_MIN9), CH(7, LS_Q_SUS4),
    /*  9. Bittersweet Cinema (8) */
    CH(0, LS_Q_MAJ9), CH(4, LS_Q_MIN7), CH(5, LS_Q_MAJ9), CH(5, LS_Q_MIN6),
    CH(0, LS_Q_MAJ9), CH(9, LS_Q_MIN9), CH(2, LS_Q_MIN9), CH(7, LS_Q_9SUS4),
    /* 10. Cosmic Mediant */
    CH(0, LS_Q_MAJ9), CH(8, LS_Q_MAJ9), CH(3, LS_Q_MAJ9), CH(1, LS_Q_MAJ9),
    /* 11. Diatonic Drift (scale-native) */
    CH(0, 3), CH(4, 2), CH(5, 5), CH(3, 3),
    /* 12. Diatonic Pendulum (scale-native) */
    CH(0, 5), CH(3, 3), CH(1, 3), CH(4, 2),
    /* 13. Diatonic Modal Sway (scale-native) */
    CH(0, 1), CH(6, 0), CH(5, 3), CH(6, 2),
    /* 14. Diatonic Wave (8, scale-native) */
    CH(0, 7), CH(1, 1), CH(2, 3), CH(3, 8), CH(4, 2), CH(3, 5), CH(2, 3), CH(1, 1),
    /* 15. Diatonic Circle of 5ths (8, scale-native) */
    CH(0, 3), CH(3, 3), CH(6, 3), CH(2, 3), CH(5, 3), CH(1, 3), CH(4, 2), CH(0, 5),
};

static const uint8_t LS_RO5 ls_fact_off[16] = {
    0, 4, 8, 12, 16, 24, 28, 32, 36, 44, 48, 52, 56, 60, 68, 76
};
static const uint8_t LS_RO5 ls_fact_len[16] = {
    4, 4, 4, 4, 8, 4, 4, 4, 8, 4, 4, 4, 4, 8, 8, 0
};
static const uint8_t LS_RO5 ls_rate_tbl[5] = { 0, 16, 32, 64, 128 };
static const uint8_t LS_RO5 ls_dur_tbl[10] = { 0, 4, 8, 16, 24, 32, 48, 64, 96, 128 };
static const uint8_t LS_RO5 ls_dur_leds[10] = { 0, 1, 2, 4, 6, 8, 10, 12, 14, 16 };

/* ---- Single unified .bss struct in PRAM (hot scalars + persistent ls.p at one base!) ---- */
static struct {
    /* Hot scalars (offset 0..47 -> compact base-relative addressing!) */
    uint8_t  syx_state;
    uint8_t  syx_len;
    uint8_t  harm_valid;
    uint8_t  harm_root;
    uint8_t  harm_qual;
    uint8_t  harm_prog;
    uint8_t  harm_idx;
    uint8_t  harm_phys;
    uint8_t  harm_sent_init;
    uint8_t  harm_step_cnt;
    uint8_t  relay_step_cnt;
    uint8_t  arp_idx;
    uint8_t  bass_alt;
    uint8_t  has_prev_semi;
    int8_t   prev_semi;
    uint8_t  xmod_active;
    uint8_t  xmod_m1;
    uint8_t  xmod_m2;
    uint8_t  poke_step;
    uint8_t  poke_ratchet;
    uint8_t  hocket_pend;
    uint8_t  hocket_note;
    uint8_t  rx_pat_pending;
    uint8_t  ui_active;
    uint8_t  ce_active;
    uint8_t  ce_sub;
    uint8_t  ce_step;
    uint8_t  ce_root;
    uint8_t  ce_qual;
    uint8_t  rec_held;
    uint8_t  rec_acted;
    uint8_t  watch_init;
    uint8_t  last_scale;
    uint8_t  last_tonic;
    uint8_t  last_pat;
    uint8_t  last_playing;
    uint8_t  poly_init;
    uint8_t  poly_notes[4];
    uint8_t  arp_prev_cnt;
    uint8_t  arp_prev_pos;
    uint8_t  arp_prev_keys[4];
    uint8_t  pad0;
    uint16_t harm_mask;
    uint16_t ce_saved_mask;
    uint16_t lock_gate_ms;
    uint16_t poly_gate_ms;
    uint16_t arp_prev_ms;
    uint16_t knob_led_ms;
    /* Persistent global block (656 B, single base pointer!) */
    ls_persist_t p;
    /* Cold buffers */
    uint8_t  syx_buf[LS_SYX_MAX];
    uint8_t  rx_pat_buf[LS_PAT_RAW_LEN];
    uint8_t  evolved_notes[16];
    uint8_t  evolved_mask[2];
} ls;

#define ls_p (ls.p)

/* ---- Forward declarations ---- */
static void ls_send_harmony(uint8_t trig, uint8_t dst);
static void ls_send_pattern(uint8_t dst);
static void ls_apply_pattern(const uint8_t raw[LS_PAT_RAW_LEN]);
static void ls_poly_all_off(void);
static void ls_poly_send_chord(uint16_t gate_ms);

/* ---- Compact multi-caller veneers (eliminates ~50 repeated 32-bit literal pools!) ---- */
static NOINLINE void ls_tx(uint32_t b)                 { fw_midi_tx_byte(b); }
static NOINLINE void ls_flash(uint32_t led, int cnt)   { fw_led_flash(led, cnt); }
static NOINLINE uint8_t ls_my_id(void)                 { return (uint8_t)(fw_midi_ch_get() & 0x0Fu); }
static NOINLINE void ls_mark_dirty(void)               { ls_p.magic = LS_PERSIST_MAGIC; fw_glob_dirty = 1u; }
static NOINLINE uint8_t ls_depth_scale(void)           { return (ls_p.depth == 0u) ? 255u : (uint8_t)(ls_p.depth - 1u); }

static NOINLINE void ls_trig_local(int oct, int key, uint16_t gate_ms)
{
    fw_set_note(oct, key, 0, 0);
    fw_update_vco2(0);
    fw_gate_trigger();
    ls.lock_gate_ms = gate_ms;
}

#ifdef WITH_LINK_SWARM
#define ls_scale_len()             ((uint8_t)cs_scale_len())
#define ls_clamp(v,l,h)            cs_clamp((v), (l), (h))
#define ls_led(l,i,o)              cs_led((l), (i), (o))
#define ls_led_mask(l,m)           cs_led_mask((l), (m))
#define ls_set_leds(m0,m2)         cs_set_leds((m0), (m2))
#define cs_link_flush_pat()        cs_flush_if_chained()
#define cs_link_reset_runtime()    cs_reset_runtime()
#define cs_link_show_bar(c)        cs_show_bar(c)
#define ls_deg_to_oct_key(d,s,o,k) cs_from_deg((d),(s),(o),(k))
#define ls_oct_key_to_deg(o,k,s)   cs_to_deg((o),(k),(s))
#else
static NOINLINE uint8_t ls_scale_len(void)
{
    uint32_t sc = fw_scale;
    uint32_t sl = (sc < 14u) ? fw_scale_lens[sc] : 12u;
    return (uint8_t)((sl == 0u || sl > 12u) ? 12u : sl);
}
static NOINLINE int ls_clamp(int v, int lo, int hi) { return (v < lo) ? lo : (v > hi ? hi : v); }
static NOINLINE void ls_led(int l, uint32_t i, int o) { fw_led_set(l, i, o); }
static NOINLINE void ls_led_mask(int l, uint16_t m) { fw_led_set_mask(l, 0, m); }
static NOINLINE void ls_set_leds(uint16_t m0, uint16_t m2) { ls_led_mask(0, m0); ls_led_mask(2, m2); }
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

static NOINLINE int ls_floor_div(int a, int b)
{
    int q = a / b;
    if (a - q * b < 0) q--;
    return q;
}

static inline int ls_is_scale_active(void) { uint32_t sc = fw_scale; return (sc >= 1u && sc <= 12u); }
static inline uint8_t ls_rate_zone(uint8_t mod2)
{
    return (mod2 < 32u) ? 0u : (mod2 < 96u ? 1u : (mod2 < 160u ? 2u : (mod2 < 216u ? 3u : 4u)));
}

static NOINLINE uint8_t ls_get_prog(void)
{
    uint8_t rx = ls_p.rx & 7u;
    if (!(ls_p.flags & LS_FLAG_PROG_LOCK) && (ls_p.tx & LS_TX_HARMONY) &&
        rx != LS_RX_HARM_TRIAD && rx != LS_RX_HARM_BASS)
        return (uint8_t)(ls_p.mod1 >> 4);
    return ls_p.prog & 0x0Fu;
}

static NOINLINE uint8_t ls_target_dst(void)
{
    uint8_t t = ls_p.target;
    return (t == 0u) ? LS_DST_NEXT : (t <= 16u ? (uint8_t)(t - 1u) : LS_DST_ALL);
}

static inline uint8_t ls_get_step_len_code(uint8_t prog, uint8_t step)
{
    uint8_t b = ls_p.prog_lens[prog & 0x0Fu][(step & 0x0Fu) >> 1];
    uint8_t c = (step & 1u) ? (uint8_t)(b >> 4) : (uint8_t)(b & 0x0Fu);
    return (c < 10u) ? c : 0u;
}

static inline int ls_poly_owns_midi(void)
{
    return ((ls_p.flags & LS_FLAG_POLY_MIDI) != 0u) &&
           (ls.ce_active || (ls_p.enabled && (ls_p.tx & LS_TX_HARMONY)));
}

/* ---- Global Flash Persistence Hooks (SVDHEAD GLOB +0x3D10) ---- */
LS_SEC6 void ls_glob_load(void)
{
    fw_glob_load();
    if (fw_glob_valid) {
        const uint8_t *base = LS_FLASH_SECTOR_PTR() + LS_GLOB_OFF;
        uint32_t mg = 0u;
        fw_memcpy(&mg, base, 4u);
        if (mg == LS_PERSIST_MAGIC) {
            fw_memcpy(&ls_p, base, sizeof(ls_p));
            return;
        }
    }
    ls_p.magic = LS_PERSIST_MAGIC;
    ls_p.mod2  = 128u;
}

LS_SEC6 void ls_glob_save_prep(void *buf)
{
    fw_glob_save_prep(buf);
    ls_p.magic = LS_PERSIST_MAGIC;
    fw_memcpy((uint8_t *)buf + LS_GLOB_OFF, &ls_p, sizeof(ls_p));
}

LS_SEC6 int ls_is_enabled(void) { return ls_p.enabled != 0u; }

LS_SEC6 void ls_toggle_enabled(void)
{
    ls_p.enabled ^= 1u;
    ls_mark_dirty();
    ls.harm_step_cnt = ls.relay_step_cnt = ls.harm_sent_init = ls.has_prev_semi = 0u;
    if (!ls_p.enabled) {
        ls_poly_all_off();
        ls_set_leds(0u, 0u);
        ls_flash(0x24u, 2);
        ls.knob_led_ms = 350u;
    } else {
        ls_set_leds(0xFFFFu, 0u);
        ls_flash(0x25u, 2);
        ls.knob_led_ms = 550u;
    }
}

/* ---- Scale / Pitch Math ---- */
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
        if ((int)fw_scale_notes[off + (uint32_t)i] <= rem) best = i;
        else break;
    }
    if (oct_out) *oct_out = ls_clamp(oct, -2, 3);
    return best;
}

static NOINLINE uint8_t ls_midi_to_pat_note(int midi_note)
{
    int oct = 0;
    int key = 3 + ls_midi_to_deg(midi_note, &oct);
    return (uint8_t)(0x80u | ((uint32_t)(ls_clamp(oct, -2, 2) + 4) << 4) | ((uint32_t)ls_clamp(key, 0, 15)));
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

static NOINLINE int ls_key_to_midi(int oct, int key)
{
    return ls_clamp(60 + (int)fw_tonic + ls_oct_key_to_semi(oct, key), 0, 127);
}

static LS_SEC5 NOINLINE int ls_semi_to_nearest_deg(int semi)
{
    uint32_t sc = fw_scale;
    int slen = (int)ls_scale_len();
    uint8_t off = (sc < 14u) ? fw_scale_offs[sc] : 0u;
    int oct = ls_floor_div(semi, 12);
    int rem = semi - oct * 12;
    int best_d = 0, best_err = 99;
    for (int i = 0; i <= slen; i++) {
        int e = ((i < slen) ? (int)fw_scale_notes[off + (uint32_t)i] : 12) - rem;
        if (e < 0) e = -e;
        if (e < best_err) { best_err = e; best_d = i; }
    }
    return oct * slen + best_d;
}

/* Unified 16-key mask builder:
 *   scale_voicing!=0 -> (root = scale deg, qual = voicing 0..11) in active fw_scale
 *   scale_voicing==0 -> (root = semitone 0..11, qual = LS_Q_* 0..14), snapped if scale active */
static LS_SEC5 NOINLINE uint16_t ls_build_mask(int root, uint8_t qual, int scale_voicing)
{
    int slen = (int)ls_scale_len();
    uint16_t mask = 0u;
    if (scale_voicing) {
        const uint8_t *v = ls_scale_v7[qual % 12u];
        int base = root % slen;
        if (base < 0) base += slen;
        if (slen >= 7 && base >= slen - 3) base -= slen;
        int prev = -99;
        for (int i = 0; i < 4; i++) {
            int d = (int)v[i];
            if (d > 0 && slen != 7) {
                d = (d * slen + 3) / 7;
                if (d <= prev) d = prev + 1;
            }
            prev = d;
            int k = 3 + base + d;
            while (k < 0)  k += slen;
            while (k > 15) k -= slen;
            mask |= (uint16_t)(1u << k);
        }
    } else {
        int use_sc = ls_is_scale_active();
        int step_mod = use_sc ? slen : 12;
        int r = root % 12;
        if (r < 0) r += 12;
        int rbase = (r >= 9) ? (r - 12) : r;
        const uint8_t *qv = ls_qual_semi[(qual < 15u) ? qual : 0u];
        for (int i = 0; i < 4; i++) {
            int semi = rbase + (int)qv[i];
            int k = 3 + (use_sc ? ls_semi_to_nearest_deg(semi) : semi);
            while (k < 0)  k += step_mod;
            while (k > 15) k -= step_mod;
            mask |= (uint16_t)(1u << k);
        }
    }
    return mask ? mask : (uint16_t)(1u << 3);
}

static NOINLINE void ls_output_chromatic(int total_semi, int send_midi, uint32_t r3)
{
    int oct = ls_clamp(ls_floor_div(total_semi, 12), -2, 3);
    int rem = total_semi - ls_floor_div(total_semi, 12) * 12;
    uint8_t saved = fw_scale;
    fw_scale = 0u;
    cs_link_output_note(oct, 3 + rem, send_midi, r3);
    fw_scale = saved;
}

static LS_SEC5 NOINLINE int ls_mask_voices(uint16_t mask, uint8_t out_keys[4], int *total_out)
{
    uint8_t all[16];
    int n = 0;
    for (uint32_t k = 0; k < 16u; k++) if ((mask >> k) & 1u) all[n++] = (uint8_t)k;
    if (total_out) *total_out = n;
    if (n == 0) {
        out_keys[0] = out_keys[1] = out_keys[2] = out_keys[3] = 3u;
        return 0;
    }
    if (n <= 4) {
        for (int i = 0; i < 4; i++) out_keys[i] = all[i % n];
        return n;
    }
    out_keys[0] = all[0]; out_keys[1] = all[1];
    out_keys[2] = all[n - 2]; out_keys[3] = all[n - 1];
    return 4;
}

/* ---- 4-Voice Polyphonic MIDI Chord Out ---- */
static LS_SEC6 NOINLINE void ls_poly_all_off(void)
{
    if (!ls.poly_init) {
        for (uint32_t i = 0; i < 4u; i++) ls.poly_notes[i] = 0xFFu;
        ls.poly_init = 1u;
        return;
    }
    for (uint32_t i = 0; i < 4u; i++) {
        if (ls.poly_notes[i] != 0xFFu) {
            fw_midi_note_off(ls.poly_notes[i]);
            ls.poly_notes[i] = 0xFFu;
        }
    }
    ls.poly_gate_ms = 0u;
}

static LS_SEC6 NOINLINE void ls_poly_send_chord(uint16_t gate_ms)
{
    if (!(ls_p.flags & LS_FLAG_POLY_MIDI) || !fw_midi_tx_enable) return;
    ls_poly_all_off();
    uint8_t out[4];
    int cnt = 0;
    if (ls.harm_qual == LS_Q_MASK) {
        uint8_t vk[4];
        int vn = ls_mask_voices(ls.harm_mask, vk, 0);
        if (vn == 0) vn = 1;
        for (int i = 0; i < vn; i++) {
            uint8_t m = (uint8_t)ls_key_to_midi(0, (int)vk[i]);
            int dup = 0;
            for (int j = 0; j < cnt; j++) if (out[j] == m) dup = 1;
            if (!dup) out[cnt++] = m;
        }
    } else {
        /* Chromatic Factory quality (fw_scale==0; active scales already converted to LS_Q_MASK) */
        const uint8_t *qv = ls_qual_semi[(ls.harm_qual < 15u) ? ls.harm_qual : 0u];
        int r = (int)(ls.harm_root % 12u);
        int rfold = (r >= 7) ? (r - 12) : r;
        for (int i = 0; i < 4; i++) {
            uint8_t m = (uint8_t)ls_clamp(60 + (int)fw_tonic + rfold + (int)qv[i], 0, 127);
            int dup = 0;
            for (int j = 0; j < cnt; j++) if (out[j] == m) dup = 1;
            if (!dup) out[cnt++] = m;
        }
    }
    for (int i = 0; i < cnt; i++) {
        fw_midi_note_on(out[i]);
        ls.poly_notes[i] = out[i];
    }
    ls.poly_gate_ms = gate_ms;
}

/* ---- Follower Harmony Voicing (Triad & Bass, Smooth Voice-Leading + Scale-Native Mask) ---- */
static NOINLINE int ls_voice_harmony(int *oct, int *key, int send_midi, uint32_t r3, int direct_trig)
{
    uint8_t rx = ls_p.rx & 7u;
    if (!ls.harm_valid || (rx != LS_RX_HARM_TRIAD && rx != LS_RX_HARM_BASS)) return 0;

    int slen = (int)ls_scale_len();
    int in_oct = oct ? *oct : 0;
    int in_key = key ? *key : 3;

    if (ls.harm_qual == LS_Q_MASK) {
        uint8_t vk[4];
        int total = 0;
        int vn = ls_mask_voices(ls.harm_mask, vk, &total);
        int deg;
        if (rx == LS_RX_HARM_BASS) {
            uint8_t br = (uint8_t)(ls_p.mod1 >> 6);
            uint8_t bk = ((br & 2u) && (ls.bass_alt++ & 1u) && vn >= 3) ? vk[2] : vk[0];
            deg = ls_oct_key_to_deg(0, (int)bk, slen) + ((br & 1u) ? -1 : -2) * slen;
        } else {
            uint8_t role  = (uint8_t)(ls_p.mod1 >> 5);
            uint8_t style = (ls_p.mod2 < 85u) ? 0u : (ls_p.mod2 < 171u ? 1u : 2u);
            if (style == 2u && !direct_trig) {
                deg = ls_oct_key_to_deg(in_oct, in_key, slen) + ls_oct_key_to_deg(0, (int)vk[0], slen);
            } else {
                int oct_off = (style == 1u && !direct_trig) ? ls_clamp(in_oct, -1, 1) : 0;
                uint8_t ck = vk[0];
                if (role == 7u && total > 0) {
                    int pick = (int)(ls.arp_idx++ % (uint32_t)total), idx = 0;
                    for (uint32_t k = 0; k < 16u; k++)
                        if (((ls.harm_mask >> k) & 1u) && idx++ == pick) { ck = (uint8_t)k; break; }
                } else {
                    int vi = (role < 4u) ? (int)role : (int)(role - 3u);
                    if (role >= 4u) oct_off++;
                    if (vn > 0 && vi >= vn) { ck = vk[vi % vn]; oct_off++; }
                    else                    { ck = vk[vi & 3]; }
                }
                deg = ls_oct_key_to_deg(0, (int)ck, slen) + oct_off * slen;
            }
        }
        int o, k;
        ls_deg_to_oct_key(deg, slen, &o, &k);
        if (direct_trig) { cs_link_output_note(o, k, send_midi, r3); return 1; }
        *oct = o; *key = k;
        return 0;
    }

    /* Chromatic Factory Quality (smooth nearest-note voice leading & grounded bass) */
    const uint8_t *qv = ls_qual_semi[(ls.harm_qual < 15u) ? ls.harm_qual : 0u];
    int root  = (int)ls.harm_root;
    int rfold = (root >= 7) ? (root - 12) : root;
    int semi;

    if (rx == LS_RX_HARM_BASS) {
        uint8_t br = (uint8_t)(ls_p.mod1 >> 6);
        int fifth  = ((br & 2u) && (ls.bass_alt++ & 1u)) ? (int)qv[2] : 0;
        semi = rfold + fifth + ((br & 1u) ? -12 : -24);
    } else {
        uint8_t role  = (uint8_t)(ls_p.mod1 >> 5);
        uint8_t style = (ls_p.mod2 < 85u) ? 0u : (ls_p.mod2 < 171u ? 1u : 2u);
        int voice = (role < 4u) ? (int)role : (role < 7u ? (int)(role - 3u) : (int)(ls.arp_idx++ & 3u));
        int oct_off = (role >= 4u && role < 7u) ? 1 : 0;
        if (style == 2u && !direct_trig) {
            semi = ls_oct_key_to_semi(in_oct, in_key) + rfold;
        } else {
            semi = root + (int)qv[voice];
            int tgt = ls.has_prev_semi ? (int)ls.prev_semi : 4;
            while (semi - tgt > 6) semi -= 12;
            while (tgt - semi > 6) semi += 12;
            semi = ls_clamp(semi, -5, 16);
            ls.prev_semi = (int8_t)semi;
            ls.has_prev_semi = 1u;
            semi += (oct_off + ((style == 1u && !direct_trig) ? ls_clamp(in_oct, -1, 1) : 0)) * 12;
        }
    }

    if (ls_is_scale_active()) {
        int o, k;
        ls_deg_to_oct_key(ls_semi_to_nearest_deg(semi), slen, &o, &k);
        if (direct_trig) { cs_link_output_note(o, k, send_midi, r3); return 1; }
        *oct = o; *key = k;
        return 0;
    }
    ls_output_chromatic(semi, send_midi, r3);
    return 1;
}

/* ---- Progression Slot Helpers (Factory + Editable User Slots 0..15) ---- */
static LS_SEC5 NOINLINE uint16_t ls_slot_step_mask(uint8_t slot, uint8_t step)
{
    slot &= 0x0Fu; step &= 0x0Fu;
    if (ls_p.user_dirty_mask & (1u << slot)) return ls_p.progs[slot][step];
    if (step >= ls_fact_len[slot]) return 0u;
    uint8_t ch = ls_fact_chords[ls_fact_off[slot] + step];
    return ls_build_mask((int)(ch & 0x0Fu), (uint8_t)(ch >> 4), slot >= 10u);
}

static LS_SEC5 NOINLINE uint8_t ls_prog_step_count(uint8_t prog)
{
    prog &= 0x0Fu;
    if (!(ls_p.user_dirty_mask & (1u << prog)))
        return ls_fact_len[prog] ? ls_fact_len[prog] : 1u;
    uint8_t n = 0u;
    for (uint32_t i = 0; i < 16u; i++) if (ls_p.progs[prog][i]) n++;
    return n ? n : 1u;
}

static LS_SEC5 NOINLINE void ls_ce_ensure_editable(uint8_t slot)
{
    slot &= 0x0Fu;
    if (ls_p.user_dirty_mask & (1u << slot)) return;
    for (uint32_t i = 0; i < 16u; i++) ls_p.progs[slot][i] = ls_slot_step_mask(slot, (uint8_t)i);
    for (uint32_t i = 0; i < 8u; i++)  ls_p.prog_lens[slot][i] = 0u;
    ls_p.user_dirty_mask |= (uint16_t)(1u << slot);
    ls_mark_dirty();
}

/* Load progression slot `prog` at logical index `idx` (or physical step when phys_direct!=0) */
static LS_SEC5 NOINLINE int ls_load_chord_slot(uint8_t prog, uint8_t idx, int phys_direct)
{
    prog &= 0x0Fu;
    ls.harm_prog = prog;
    uint8_t phys = idx & 0x0Fu;

    if (ls_p.user_dirty_mask & (1u << prog)) {
        if (!phys_direct) {
            uint8_t cnt = ls_prog_step_count(prog), seen = 0u;
            if (idx >= cnt) idx = 0u;
            phys = 0u;
            for (uint32_t i = 0; i < 16u; i++) {
                if (ls_p.progs[prog][i]) {
                    if (seen++ == idx) { phys = (uint8_t)i; break; }
                }
            }
        }
        ls.harm_idx  = idx;
        ls.harm_phys = phys;
        uint16_t m   = ls_p.progs[prog][phys];
        if (phys_direct && m == 0u) return 0;
        ls.harm_mask  = m ? m : (uint16_t)(1u << 3);
        ls.harm_root  = 0u;
        ls.harm_qual  = LS_Q_MASK;
        ls.harm_valid = 1u;
        return 1;
    }

    uint8_t fl = ls_fact_len[prog];
    if (fl == 0u) {
        if (phys_direct) return 0;
        ls.harm_idx   = 0u;
        ls.harm_phys  = 0u;
        ls.harm_mask  = ls_build_mask((int)ls.harm_root, 3u, 1);
        ls.harm_qual  = LS_Q_MASK;
        ls.harm_valid = 1u;
        return 1;
    }
    if (phys_direct && idx >= fl) return 0;
    if (idx >= fl) idx = 0u;
    ls.harm_idx  = idx;
    ls.harm_phys = idx;
    uint8_t ch   = ls_fact_chords[ls_fact_off[prog] + idx];
    if (prog >= 10u || ls_is_scale_active()) {
        ls.harm_mask = ls_build_mask((int)(ch & 0x0Fu), (uint8_t)(ch >> 4), prog >= 10u);
        ls.harm_root = ch & 0x0Fu;
        ls.harm_qual = LS_Q_MASK;
    } else {
        ls.harm_root = ch & 0x0Fu;
        ls.harm_qual = (uint8_t)(ch >> 4);
    }
    ls.harm_valid = 1u;
    return 1;
}

/* ---- Raw SysEx TX helpers ---- */
static NOINLINE void ls_syx_header(uint8_t cmd, uint8_t src, uint8_t dst, uint8_t ttl)
{
    ls_tx(0xF0u); ls_tx(LS_SYX_ID); ls_tx(LS_SYX_MAGIC);
    ls_tx(cmd & 0x7Fu); ls_tx(src & 0x0Fu); ls_tx(dst & 0x7Fu); ls_tx(ttl & 0x7Fu);
}

static NOINLINE void ls_send_ctrl(uint8_t sub, uint8_t v1, uint8_t v2, uint8_t dst)
{
    if (!fw_midi_tx_enable) return;
    ls_syx_header(LS_CMD_CTRL, ls_my_id(), dst, LS_TTL_INIT);
    ls_tx(sub & 0x7Fu); ls_tx(v1 & 0x7Fu); ls_tx(v2 & 0x7Fu); ls_tx(0xF7u);
}

static NOINLINE void ls_send_harmony(uint8_t trig, uint8_t dst)
{
    if (!fw_midi_tx_enable) return;
    uint8_t meta = (uint8_t)((ls.harm_prog & 0x0Fu) | ((ls.harm_idx & 0x07u) << 4));
    ls_syx_header(LS_CMD_HARMONY, ls_my_id(), dst, LS_TTL_INIT);
    ls_tx(fw_scale & 0x0Fu);
    ls_tx(fw_tonic & 0x0Fu);
    ls_tx(ls.harm_root & 0x0Fu);
    ls_tx(ls.harm_qual & 0x0Fu);
    ls_tx(meta & 0x7Fu);
    ls_tx(trig & 0x7Fu);
    if (ls.harm_qual == LS_Q_MASK) {
        ls_tx(ls.harm_mask & 0x7Fu);
        ls_tx((ls.harm_mask >> 7) & 0x7Fu);
        ls_tx((ls.harm_mask >> 14) & 0x03u);
    }
    ls_tx(0xF7u);
}

static NOINLINE void ls_conductor_load_chord(int broadcast, uint8_t trig)
{
    ls_load_chord_slot(ls_get_prog(), ls.harm_idx, 0);
    if (broadcast) {
        ls.harm_sent_init = 1u;
        ls_send_harmony(trig, LS_DST_ALL);
        if (trig != 0u) ls_poly_send_chord((fw_playing == 0u) ? LS_AUD_GATE_MS : 0u);
    }
}

static NOINLINE void ls_conductor_step(int reset, int broadcast)
{
    uint8_t len = ls_prog_step_count(ls_get_prog());
    ls.harm_idx = reset ? 0u : (uint8_t)((ls.harm_idx + 1u) % len);
    ls_conductor_load_chord(broadcast, LS_TRIG_CHANGE);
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
            if (depth >= 180u && (fw_rand(0u) & 7u) == 0u) { notes[i] = 0u; continue; }
            int deg = ls_oct_key_to_deg((int)((n & 0x7Fu) >> 4) - 4, (int)(n & 0x0Fu), slen);
            int delta = 1 + (int)fw_rand((depth >= 140u) ? 4u : 2u);
            deg += fw_rand(2u) ? delta : -delta;
            int o, k;
            ls_deg_to_oct_key(deg, slen, &o, &k);
            notes[i] = (uint8_t)(0x80u | ((uint32_t)(ls_clamp(o, -2, 2) + 4) << 4) | ((uint32_t)k & 0x0Fu));
            if (depth >= 110u && (fw_rand(0u) & 3u) == 0u) cond[i] = (uint8_t)(51u + fw_rand(50u));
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
    int bake = (ls_p.tx & LS_TX_BAKE_MUT) != 0u;

    for (uint32_t i = 0; i < 16u; i++) {
        raw[i] = (bake && ((emask >> i) & 1u)) ? ls.evolved_notes[i] : fw_pat_notes[i];
        raw[16u + i] = fw_step_cond[i];
    }
    if (bake && ls_p.rx != LS_RX_HARM_TRIAD && ls_p.rx != LS_RX_HARM_BASS && !(ls_p.tx & LS_TX_HARMONY))
        ls_mutate_notes(raw, raw + 16u, (uint8_t)(((uint32_t)ls_p.mod1 * (uint32_t)ls_depth_scale()) >> 8));

    uint16_t act = fw_active_steps, tf = fw_ties_fwd, tr = fw_ties_rev;
    raw[32] = (uint8_t)act; raw[33] = (uint8_t)(act >> 8);
    raw[34] = (uint8_t)tf;  raw[35] = (uint8_t)(tf >> 8);
    raw[36] = (uint8_t)tr;  raw[37] = (uint8_t)(tr >> 8);
    raw[38] = fw_scale; raw[39] = fw_tonic;
    raw[40] = fw_cs_mode; raw[41] = fw_cs_mod1; raw[42] = fw_cs_mod2; raw[43] = fw_cs_flags;

    ls_syx_header(LS_CMD_PATTERN, ls_my_id(), dst, LS_TTL_INIT);
    for (uint32_t i = 0; i < LS_PAT_RAW_LEN; i += 7u) {
        uint32_t n = LS_PAT_RAW_LEN - i;
        if (n > 7u) n = 7u;
        uint8_t msb = 0u;
        for (uint32_t k = 0; k < n; k++) if (raw[i + k] & 0x80u) msb |= (uint8_t)(1u << k);
        ls_tx(msb);
        for (uint32_t k = 0; k < n; k++) ls_tx(raw[i + k] & 0x7Fu);
    }
    ls_tx(0xF7u);
}

static NOINLINE void ls_apply_pattern(const uint8_t raw[LS_PAT_RAW_LEN])
{
    uint8_t notes[16], cond[16];
    for (uint32_t i = 0; i < 16u; i++) { notes[i] = raw[i]; cond[i] = raw[16u + i]; }
    ls_mutate_notes(notes, cond, (uint8_t)(((uint32_t)ls_p.mod1 * (uint32_t)ls_depth_scale()) >> 8));
    for (uint32_t i = 0; i < 16u; i++) { fw_pat_notes[i] = notes[i]; fw_step_cond[i] = cond[i]; }
    fw_active_steps = (uint16_t)raw[32] | ((uint16_t)raw[33] << 8);
    fw_ties_fwd     = (uint16_t)raw[34] | ((uint16_t)raw[35] << 8);
    fw_ties_rev     = (uint16_t)raw[36] | ((uint16_t)raw[37] << 8);
    if (raw[38] < 14u) fw_scale = raw[38];
    if (raw[39] < 12u) fw_tonic = raw[39];
    if (fw_cs_mode == 0u && raw[40] < 16u) {
        fw_cs_mode = raw[40]; fw_cs_mod1 = raw[41]; fw_cs_mod2 = raw[42]; fw_cs_flags = raw[43];
    }
    ls.evolved_mask[0] = ls.evolved_mask[1] = ls.relay_step_cnt = 0u;
    ls.last_scale = fw_scale; ls.last_tonic = fw_tonic;
    cs_link_flush_pat();
    cs_link_reset_runtime();
}

static int ls_pattern_is_empty(void)
{
    for (uint32_t i = 0; i < 16u; i++) if (fw_pat_notes[i] & 0x80u) return 0;
    return 1;
}

/* ---- SysEx Packet Dispatch & Ring-Safe Soft Thru ---- */
static LS_SEC6 NOINLINE void ls_handle_sysex(void)
{
    if (!ls_p.enabled || ls.syx_len < 4u) return;
    uint8_t cmd = ls.syx_buf[0], src = ls.syx_buf[1] & 0x0Fu;
    uint8_t dst = ls.syx_buf[2], ttl = ls.syx_buf[3], me = ls_my_id();
    if (src == me) return;

    int for_me = (dst == LS_DST_ALL) || (dst == LS_DST_NEXT) || (dst == me);
    int fwd    = ((ls_p.tx & LS_TX_SOFT_THRU) != 0u) && (ttl > 1u) &&
                 ((dst == LS_DST_ALL) || (dst < 16u && dst != me));

    if (fwd && fw_midi_tx_enable) {
        ls_syx_header(cmd, src, dst, (uint8_t)(ttl - 1u));
        for (uint32_t i = 4u; i < ls.syx_len; i++) ls_tx(ls.syx_buf[i] & 0x7Fu);
        ls_tx(0xF7u);
    }
    if (!for_me) return;

    if (cmd == LS_CMD_HARMONY && ls.syx_len >= 10u) {
        uint8_t sc = ls.syx_buf[4], ton = ls.syx_buf[5], trig = ls.syx_buf[9], rx = ls_p.rx & 7u;
        ls.harm_root = ls.syx_buf[6] & 0x0Fu;
        ls.harm_qual = ls.syx_buf[7] & 0x0Fu;
        ls.harm_prog = ls.syx_buf[8] & 0x0Fu;
        ls.harm_idx  = (uint8_t)((ls.syx_buf[8] >> 4) & 0x07u);
        if (ls.harm_qual == LS_Q_MASK && ls.syx_len >= 13u) {
            ls.harm_mask = (uint16_t)(ls.syx_buf[10] & 0x7Fu)
                         | (uint16_t)((uint32_t)(ls.syx_buf[11] & 0x7Fu) << 7)
                         | (uint16_t)((uint32_t)(ls.syx_buf[12] & 0x03u) << 14);
        }
        ls.harm_valid = 1u;

        if (rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) {
            if (sc < 14u)  { fw_scale = sc;  ls.last_scale = sc;  }
            if (ton < 12u) { fw_tonic = ton; ls.last_tonic = ton; }
            int is_aud  = ((trig & LS_TRIG_AUDITION) != 0u) && (fw_playing == 0u);
            int is_lock = (rx == LS_RX_HARM_BASS) ? (ls_p.mod2 < 128u) : (ls_p.mod2 < 85u);
            if (is_aud || (((trig & LS_TRIG_CHANGE) != 0u) && is_lock && (fw_playing == 0u || ls_pattern_is_empty()))) {
                int o = 0, k = 3;
                ls_voice_harmony(&o, &k, 1, 0u, 1);
                fw_gate_trigger();
                ls.lock_gate_ms = is_aud ? LS_AUD_GATE_MS : LS_LOCK_GATE_MS;
            }
        }
        return;
    }

    if (cmd == LS_CMD_PATTERN && ls.syx_len >= (4u + LS_PAT_PKT_LEN)) {
        if ((ls_p.rx & 7u) != LS_RX_PAT_RELAY && dst != me) return;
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
            if ((ls_p.tx & LS_TX_BAR_QUANT) && fw_playing != 0u) {
                fw_memcpy(ls.rx_pat_buf, raw, LS_PAT_RAW_LEN);
                ls.rx_pat_pending = 1u;
            } else {
                ls_apply_pattern(raw);
            }
        }
        return;
    }

    if (cmd == LS_CMD_CTRL && ls.syx_len >= 7u) {
        uint8_t sub = ls.syx_buf[4], v1 = ls.syx_buf[5], v2 = ls.syx_buf[6], rx = ls_p.rx & 7u;
        if (sub == LS_SUB_TELEM && rx == LS_RX_CROSS_MOD) {
            ls.xmod_m1 = (uint8_t)(v1 << 1); ls.xmod_m2 = (uint8_t)(v2 << 1); ls.xmod_active = 1u;
        } else if (sub == LS_SUB_HOCKET && rx == LS_RX_HOCKET) {
            ls.hocket_note = ls_midi_to_pat_note((int)v1); ls.hocket_pend = 1u;
        } else if (sub == LS_SUB_PAT_SYNC && (rx != LS_RX_OFF || (ls_p.tx & LS_TX_SOFT_THRU))) {
            uint8_t pat = v1 & 0x0Fu;
            if (pat != fw_cur_pat) {
                ls.last_pat = pat;
                if (fw_playing != 0u) fw_pending_pat = pat;
                else                  fw_load_pattern(pat);
            }
        } else if (sub == LS_SUB_PROG_CMD) {
            int ic = (ls_p.tx & LS_TX_HARMONY) != 0u;
            if (v1 == 0u)      { ls_p.prog = v2 & 0x0Fu; ls_p.flags |= LS_FLAG_PROG_LOCK; ls_mark_dirty(); ls.harm_idx = 0u; ls_conductor_load_chord(ic, LS_TRIG_CHANGE); }
            else if (v1 <= 2u) { ls_conductor_step(v1 == 2u, ic); }
            else if (v1 == 3u) { ls.harm_idx = v2 & 0x0Fu; ls_conductor_load_chord(ic, LS_TRIG_CHANGE); }
        }
    }
}

/* ---- Hook 1: Unhide power-on MEMORY Device ID (1-16) & FUNC MIDI toggles ---- */
uint32_t ls_always_true(void) { return 1u; }

#define MO_CLK_OUT_OFF 0x0100u
#define MO_THRU        0x0200u

LS_SEC2 void ls_tx_rt(uint32_t b)
{
    if (!(fw_opts & MO_CLK_OUT_OFF)) ls_tx(b);
}

static struct { uint8_t st, n, d1, sx; } mo_th;

static LS_SEC4 NOINLINE void mo_thru(uint32_t b)
{
    if (b >= 0xF8u) {
        if (b < 0xFDu && (fw_opts & MO_CLK_OUT_OFF)) ls_tx(b);
        return;
    }
    if (b >= 0x80u) {
        mo_th.sx = (b == 0xF0u);
        mo_th.st = (b < 0xF0u) ? (uint8_t)b : 0u;
        mo_th.n  = 0u;
        return;
    }
    if (mo_th.sx || mo_th.st == 0u) return;
    if (mo_th.st >= 0xC0u && mo_th.st < 0xE0u) { ls_tx(mo_th.st); ls_tx(b); }
    else if (mo_th.n == 0u) { mo_th.d1 = (uint8_t)b; mo_th.n = 1u; }
    else { mo_th.n = 0u; ls_tx(mo_th.st); ls_tx(mo_th.d1); ls_tx(b); }
}

static LS_SEC6 NOINLINE void mo_cc(uint32_t cc, uint32_t val)
{
    if (cc == 116u) {
        if (val >= 64u) { ls_p.flags |= LS_FLAG_POLY_MIDI; ls_p.tx |= LS_TX_HARMONY; ls_p.enabled = 1u; }
        else            { ls_p.flags &= (uint8_t)~LS_FLAG_POLY_MIDI; ls_poly_all_off(); }
        ls_mark_dirty();
        return;
    }
    uint8_t v8 = (uint8_t)(val << 1);
    if (cc < 112u) {
        (&fw_cs_mod1)[cc - 110u] = v8;
    } else if (cc < 114u) {
        if (cc == 113u && v8 < 4u) v8 = 0u;
        (&fw_rvb_decay)[cc - 112u] = v8;
        fw_rvb_flags |= (uint8_t)(1u << (cc - 112u));
    } else {
        uint8_t fl = fw_rvb_flags;
        if (cc == 114u) { fw_rvb_preset = (uint8_t)(val >> 3); fl &= 0xF0u; }
        else            { fl = (uint8_t)((fl & 0x0Fu) | (val & 0x70u)); }
        fw_rvb_flags = fl;
    }
}

/* ---- Hook 2: MIDI RX byte stream ---- */
LS_SEC4 uint32_t ls_midi_rx_pop(void)
{
    for (;;) {
        uint32_t b = fw_midi_rx_pop();
        if (b == 0xFFu) return 0xFFu;
        if (fw_opts & MO_THRU) mo_thru(b);

        if (b >= 0xF8u) {
            if (b == 0xF8u && ls_p.enabled && (ls_p.tx & LS_TX_SOFT_THRU) &&
                (ls_p.tx & (LS_TX_HARMONY | LS_TX_PAT_RELAY)) && fw_clk_state == 0u)
                continue;
            return b;
        }
        if (b == 0xF0u) { ls.syx_state = 1u; ls.syx_len = 0u; return b; }
        if (b == 0xF7u) {
            if (ls.syx_state == 3u) { ls.syx_state = 0u; ls_handle_sysex(); }
            else ls.syx_state = 0u;
            return b;
        }
        if (b >= 0x80u) { ls.syx_state = 0u; return b; }
        if (ls.syx_state == 1u) { ls.syx_state = (b == LS_SYX_ID) ? 2u : 0u; return b; }
        if (ls.syx_state == 2u) {
            if (b == LS_SYX_MAGIC) { ls.syx_state = 3u; ls.syx_len = 0u; continue; }
            ls.syx_state = 0u; return b;
        }
        if (ls.syx_state == 3u) {
            if (ls.syx_len < LS_SYX_MAX) ls.syx_buf[ls.syx_len++] = (uint8_t)b;
            continue;
        }
        return b;
    }
}

/* ---- Hook 3: Custom MIDI CCs 102..116 & Swarm CC 40..49 Protection ---- */
LS_SEC3 void ls_midi_rx_cc(int ch, uint32_t cc, uint32_t val)
{
    uint8_t me = ls_my_id();
    if (cc >= 102u && cc <= 109u) {
        if (ch == (int)me || (ch == 15 && ls_p.enabled && ls_p.rx != LS_RX_OFF)) {
            int ic = ls_p.enabled && ((ls_p.tx & LS_TX_HARMONY) != 0u);
            switch (cc) {
            case 102u:
                ls_p.prog = (val < 16u) ? (uint8_t)val : (uint8_t)(val >> 3);
                ls_p.flags |= LS_FLAG_PROG_LOCK; ls_mark_dirty();
                ls.harm_idx = 0u; ls_conductor_load_chord(ic, LS_TRIG_CHANGE);
                return;
            case 103u:
                if (ls_get_prog() == 15u && !(ls_p.user_dirty_mask & (1u << 15)))
                    ls.harm_root = (uint8_t)(val % 12u);
                else
                    ls.harm_idx = (uint8_t)(val & 0x0Fu);
                ls_conductor_load_chord(ic, LS_TRIG_CHANGE);
                return;
            case 104u: ls_conductor_step(val == 0u, ic); return;
            case 105u: fw_scale = (uint8_t)(val % 14u); ls.last_scale = fw_scale; if (ic) ls_conductor_load_chord(1, 0u); return;
            case 106u: fw_tonic = (uint8_t)(val % 12u); ls.last_tonic = fw_tonic; if (ic) ls_send_harmony(0u, LS_DST_ALL); return;
            case 107u: ls_p.mod1 = (uint8_t)(val << 1); ls_mark_dirty(); return;
            case 108u: ls_p.mod2 = (uint8_t)(val << 1); ls_mark_dirty(); return;
            case 109u: ls_send_pattern((val == 0u) ? LS_DST_NEXT : (val <= 16u ? (uint8_t)(val - 1u) : LS_DST_ALL)); return;
            }
        }
        return;
    }
    if (cc >= 110u && cc <= 116u) { if (ch == (int)me) mo_cc(cc, val); return; }
    if (ls_p.enabled || ls.ui_active) return;
    fw_midi_rx_cc(ch, cc, val);
}

/* ---- Hook 4: Incoming MIDI Notes ---- */
LS_SEC6 void ls_midi_rx_note_on(int ch, int note, uint32_t vel)
{
    if (ls_p.enabled && ch == (int)ls_my_id()) {
        uint8_t rx = ls_p.rx & 7u;
        if (ls_p.tx & LS_TX_HARMONY) {
            if (ls_get_prog() == 15u && !(ls_p.user_dirty_mask & (1u << 15))) {
                ls.harm_root = (uint8_t)ls_midi_to_deg(note, 0);
                ls_conductor_load_chord(1, LS_TRIG_CHANGE);
            } else {
                ls_conductor_step(0, 1);
            }
        }
        if (rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) {
            int deg = ls_midi_to_deg(note, 0);
            ls.harm_root = (uint8_t)deg;
            ls.harm_mask = ls_build_mask(deg, 3u, 1);
            ls.harm_qual = LS_Q_MASK;
            ls.harm_valid = 1u;
            int is_lock = (rx == LS_RX_HARM_BASS) ? (ls_p.mod2 < 128u) : (ls_p.mod2 < 85u);
            if (is_lock && (fw_playing == 0u || ls_pattern_is_empty())) {
                int o = 0, k = 3;
                ls_voice_harmony(&o, &k, 1, 0u, 1);
                fw_gate_trigger();
                ls.lock_gate_ms = LS_LOCK_GATE_MS;
            }
            return;
        }
        if (rx == LS_RX_CROSS_MOD) {
            ls.xmod_m1 = (uint8_t)ls_clamp((note - 36) * 4, 0, 255);
            ls.xmod_m2 = (uint8_t)(vel << 1); ls.xmod_active = 1u; return;
        }
        if (rx == LS_RX_STEP_POKE) {
            uint8_t depth = (uint8_t)(((uint32_t)ls_p.mod1 * (uint32_t)ls_depth_scale()) >> 8);
            if (depth >= 160u && (note & 1)) ls.poke_ratchet = 1u;
            else ls.poke_step = (depth >= 80u) ? 3u : ((note & 1) ? 1u : 2u);
            return;
        }
        if (rx == LS_RX_NOTE_INJECT) {
            fw_pat_notes[fw_cur_step & 0x0Fu] = ls_midi_to_pat_note(note);
            int o = 0, deg = ls_midi_to_deg(note, &o);
            cs_link_inject_turing(o * (int)ls_scale_len() + deg);
            return;
        }
        if (rx == LS_RX_HOCKET) {
            ls.hocket_note = ls_midi_to_pat_note(note); ls.hocket_pend = 1u; return;
        }
    }
    fw_midi_rx_note_on(ch, note, vel);
}

LS_SEC2 void ls_midi_rx_note_off(int ch, uint32_t note)
{
    uint8_t rx = ls_p.rx & 7u;
    if (ls_p.enabled && ch == (int)ls_my_id() && rx != LS_RX_OFF && rx != LS_RX_PAT_RELAY) return;
    fw_midi_rx_note_off(ch, note);
}

/* ---- Hook 5: Touch Keyboard Note-On ---- */
LS_SEC2 void ls_kbd_note_on(int oct, int key, uint32_t src)
{
    if (ls_p.enabled && (ls_p.tx & LS_TX_HARMONY)) {
        int slen = (int)ls_scale_len();
        int deg  = ls_oct_key_to_deg(oct, key, slen);
        int rem  = deg - ls_floor_div(deg, slen) * slen;
        if (ls.harm_qual == LS_Q_MASK || ls_get_prog() >= 10u) {
            ls.harm_root = (uint8_t)rem;
            ls.harm_mask = ls_build_mask(rem, 3u, 1);
            ls.harm_qual = LS_Q_MASK;
        } else {
            int semi = ls_oct_key_to_semi(oct, key);
            ls.harm_root = (uint8_t)(semi - ls_floor_div(semi, 12) * 12);
        }
        ls.harm_valid = 1u;
        ls_send_harmony(LS_TRIG_CHANGE, LS_DST_ALL);
        ls_poly_send_chord((fw_playing == 0u) ? LS_AUD_GATE_MS : 0u);
    }
    fw_note_on_src(oct, key, src);
}

/* ---- Sequencer Callbacks from custom_seq.c ---- */
void ls_on_pre_step(int pat_wrapped)
{
    if (!ls_p.enabled) return;
    if (ls.rx_pat_pending && (pat_wrapped || fw_cur_step == 0u)) {
        ls.rx_pat_pending = 0u; ls_apply_pattern(ls.rx_pat_buf);
    }
    if (ls_p.tx & LS_TX_HARMONY) {
        if (!ls.harm_sent_init) {
            ls.harm_step_cnt = 0u;
            ls_conductor_load_chord(1, LS_TRIG_CHANGE);
        } else {
            uint8_t lc   = ls_get_step_len_code(ls_get_prog(), ls.harm_phys);
            uint8_t rate = lc ? ls_dur_tbl[lc] : ls_rate_tbl[ls_rate_zone(ls_p.mod2)];
            if (rate > 0u && ++ls.harm_step_cnt >= rate) {
                ls.harm_step_cnt = 0u;
                ls_conductor_step(0, 1);
                if (ls.ce_active && !ls.ce_sub) cs_link_redraw_ui();
            }
        }
    }
    if (ls_p.tx & LS_TX_PAT_RELAY) {
        uint8_t rate = ls_rate_tbl[ls_rate_zone(ls_p.mod2)];
        if (rate > 0u && ++ls.relay_step_cnt >= rate) {
            ls.relay_step_cnt = 0u; ls_send_pattern(ls_target_dst());
        }
    }
}

void ls_on_step_drop(uint32_t step, uint8_t note)
{
    if (!ls_p.enabled || !(ls_p.tx & LS_TX_HOCKET)) return;
    ls_send_ctrl(LS_SUB_HOCKET, (uint8_t)ls_key_to_midi((int)((note & 0x7Fu) >> 4) - 4, (int)(note & 0x0Fu)),
                 (uint8_t)(step & 0x0Fu), ls_target_dst());
}

int ls_should_force_play(uint32_t step, uint8_t *out_note)
{
    (void)step;
    if (ls_p.enabled && (ls_p.rx & 7u) == LS_RX_HOCKET && ls.hocket_pend) {
        ls.hocket_pend = 0u;
        *out_note = (ls.hocket_note & 0x80u) ? ls.hocket_note : (0x80u | (4u << 4) | 3u);
        return 1;
    }
    return 0;
}

int ls_transform_note(int *oct, int *key, int send_midi, uint32_t r3)
{
    int poly_own = ls_poly_owns_midi();
    if (ls_p.enabled) {
        if (ls_p.tx & LS_TX_BAKE_MUT) {
            uint32_t s = fw_cur_step & 0x0Fu;
            ls.evolved_notes[s] = (uint8_t)(0x80u | ((uint32_t)(ls_clamp(*oct, -2, 2) + 4) << 4) | ((uint32_t)ls_clamp(*key, 0, 15)));
            ls.evolved_mask[s >> 3] |= (uint8_t)(1u << (s & 7u));
        }
        if ((ls_p.tx & LS_TX_HARMONY) && ls_get_prog() == 15u && !(ls_p.user_dirty_mask & (1u << 15))) {
            uint8_t rate = ls_rate_tbl[ls_rate_zone(ls_p.mod2)];
            if (rate == 0u || ls.harm_step_cnt == 0u) {
                int slen = (int)ls_scale_len(), deg = ls_oct_key_to_deg(*oct, *key, slen);
                int rem = deg - ls_floor_div(deg, slen) * slen;
                if (!ls.harm_valid || ls.harm_root != (uint8_t)rem) {
                    ls.harm_root = (uint8_t)rem;
                    ls_conductor_load_chord(1, LS_TRIG_CHANGE);
                }
            }
        }
        if (ls_p.tx & LS_TX_TELEM) {
            ls_send_ctrl(LS_SUB_TELEM, (uint8_t)ls_clamp((ls_oct_key_to_semi(*oct, *key) + 24) * 2, 0, 127),
                         (uint8_t)((fw_cur_step * 8u) & 0x7Fu), ls_target_dst());
        }
        uint8_t rx = ls_p.rx & 7u;
        if ((rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) &&
            ls_voice_harmony(oct, key, poly_own ? 0 : send_midi, r3, 0))
            return 1;
    }
    if (poly_own) { fw_set_note(*oct, *key, 0, r3); return 1; }
    return 0;
}

static NOINLINE uint8_t ls_blend_mod(uint8_t base, uint8_t tgt)
{
    if (!ls_p.enabled || (ls_p.rx & 7u) != LS_RX_CROSS_MOD || !ls.xmod_active) return base;
    uint32_t d = ((uint32_t)ls_p.mod1 * (uint32_t)ls_depth_scale()) >> 8;
    return (uint8_t)ls_clamp((int)base + ((((int)tgt - (int)base) * (int)d) >> 8), 0, 255);
}

uint8_t ls_eff_mod1(uint8_t base) { return ls_blend_mod(base, ls.xmod_m1); }
uint8_t ls_eff_mod2(uint8_t base) { return ls_blend_mod(base, ls.xmod_m2); }

int ls_consume_poke_ratchet(void)
{
    if (!ls_p.enabled || !ls.poke_ratchet) return 0;
    ls.poke_ratchet = 0u;
    return 1;
}

int ls_consume_poke_step(int *delta_out)
{
    if (!ls_p.enabled || !ls.poke_step) return 0;
    uint8_t p = ls.poke_step;
    ls.poke_step = 0u;
    if (p == 3u) { fw_bounce_dir ^= 1u; *delta_out = 0; }
    else         { *delta_out = (p == 1u) ? 1 : -1; }
    return 1;
}

/* ---- Chord Editor Audition (Local + Live 4-Volca Swarm + 4-Voice Poly MIDI) ---- */
static LS_SEC6 NOINLINE void ls_ce_audition(int single_key)
{
    uint8_t slot = ls_p.prog & 0x0Fu;
    uint16_t mask = ls_slot_step_mask(slot, ls.ce_step);
    if (!ls_load_chord_slot(slot, ls.ce_step, 1) || mask == 0u) {
        ls.arp_prev_cnt = 0u;
        ls_poly_all_off();
        cs_link_stop_preview();
        return;
    }

    ls_send_harmony((uint8_t)(LS_TRIG_CHANGE | LS_TRIG_AUDITION), LS_DST_ALL);
    ls_poly_send_chord((fw_playing == 0u) ? LS_AUD_GATE_MS : 0u);
    if (fw_playing != 0u) return;

    uint8_t vk[4];
    int vn = ls_mask_voices(mask, vk, 0);
    if (single_key >= 0 || (ls_p.tx & LS_TX_HARMONY)) {
        ls.arp_prev_cnt = 0u;
        ls_trig_local(0, (single_key >= 0) ? single_key : (int)vk[0], LS_AUD_GATE_MS);
    } else {
        if (vn < 1) vn = 1;
        for (int i = 0; i < vn; i++) ls.arp_prev_keys[i] = vk[i];
        ls.arp_prev_cnt = (uint8_t)vn;
        ls.arp_prev_pos = 1u;
        ls.arp_prev_ms  = LS_ARP_STEP_MS;
        ls_trig_local(0, (int)vk[0], (uint16_t)(vn * LS_ARP_STEP_MS + 120u));
    }
}

LS_SEC6 void ls_on_ms_tick(void)
{
    if (ls.arp_prev_cnt > 1u && ls.arp_prev_ms != 0u && --ls.arp_prev_ms == 0u) {
        if (fw_playing == 0u && ls.arp_prev_pos < ls.arp_prev_cnt) {
            ls_trig_local(0, (int)ls.arp_prev_keys[ls.arp_prev_pos++], LS_ARP_STEP_MS + 60u);
            ls.arp_prev_ms = LS_ARP_STEP_MS;
        } else {
            ls.arp_prev_cnt = 0u;
        }
    }
    if (ls.lock_gate_ms != 0u && --ls.lock_gate_ms == 0u) {
        fw_gate_release();
        if (fw_last_midi_note != 0xFFu) { fw_midi_note_off(fw_last_midi_note); fw_last_midi_note = 0xFFu; }
    }
    if (ls.poly_gate_ms != 0u) {
        if (--ls.poly_gate_ms == 0u) ls_poly_all_off();
    } else if (fw_playing == 0u && ls.poly_init && ls.poly_notes[0] != 0xFFu) {
        ls_poly_all_off();
    }
    if (ls.knob_led_ms != 0u && --ls.knob_led_ms == 0u) {
        if ((fw_btn_held & (FW_BTN_FUNC | FW_BTN_MEM)) == 0u) cs_link_redraw_ui();
    }
    if (ls.rec_held && ((fw_hw_btns & FW_BTN_REC) == 0u)) {
        ls.rec_held = 0u;
        if (!ls.rec_acted) {
            if (ls.ce_active) {
                ls.ce_sub ^= 1u;
                ls.knob_led_ms = 0u;
                if (!ls.ce_sub) ls_ce_audition(-1);
                cs_link_redraw_ui();
            } else {
                ls_send_pattern(ls_target_dst());
                ls_flash(0x25u, 2);
            }
        }
        ls.rec_acted = 0u;
    }

    if (!ls.watch_init) {
        ls.watch_init = 1u;
        ls.last_scale = fw_scale; ls.last_tonic = fw_tonic;
        ls.last_pat = fw_cur_pat; ls.last_playing = fw_playing;
        return;
    }
    if (fw_playing != ls.last_playing) {
        if (fw_playing != 0u) {
            ls.harm_step_cnt = ls.relay_step_cnt = ls.harm_idx = ls.harm_sent_init = ls.arp_prev_cnt = 0u;
        } else {
            ls_poly_all_off();
        }
        ls.last_playing = fw_playing;
    }
    if (fw_scale != ls.last_scale || fw_tonic != ls.last_tonic) {
        ls.last_scale = fw_scale; ls.last_tonic = fw_tonic;
        if (ls_p.enabled && (ls_p.tx & LS_TX_HARMONY)) ls_conductor_load_chord(1, 0u);
    }
    if (fw_cur_pat != ls.last_pat) {
        ls.last_pat = fw_cur_pat;
        ls.evolved_mask[0] = ls.evolved_mask[1] = 0u;
        if (ls_p.enabled && (ls_p.tx & LS_TX_PAT_SYNC))
            ls_send_ctrl(LS_SUB_PAT_SYNC, fw_cur_pat & 0x0Fu, 0u, LS_DST_ALL);
    }
}

/* ---- Swarm Setup UI Callbacks ---- */
LS_SEC3 void ls_ui_draw_leds(void)
{
    ls.ui_active = 1u; ls.ce_active = 0u;
    ls_set_leds((uint16_t)((uint32_t)ls_p.tx << 8), (uint16_t)(1u << (ls_p.rx & 7u)));
    ls_led(0, 0x25u, 0); ls_led(2, 0x25u, 1);
    ls_led(0, 0x26u, 1); ls_led(2, 0x26u, 1);
    ls_led(0, 0x27u, ls_p.enabled != 0u); ls_led(2, 0x27u, 0);
    if (fw_playing != 0u && fw_cur_step < 16u) ls_led(1, fw_cur_step, 1);
}

LS_SEC2 void ls_ui_on_exit(void)
{
    ls.ui_active = ls.rec_held = ls.rec_acted = 0u;
    ls.knob_led_ms = 0u;
    ls_led(0, 0x26u, 0); ls_led(2, 0x26u, 0);
}

LS_SEC2 void ls_ui_on_rec_press(void) { ls.rec_held = 1u; ls.rec_acted = 0u; }

LS_SEC3 void ls_ui_on_step_tap(uint32_t mask)
{
    ls.knob_led_ms = 0u;
    for (uint32_t s = 0; s < 16u; s++) {
        if (!((mask >> s) & 1u)) continue;
        if (ls.rec_held) { ls.rec_acted = 1u; ls_send_pattern((uint8_t)s); ls_flash(s, 3); return; }
        if (s < 8u) {
            ls_p.rx = (uint8_t)s;
            if (s != LS_RX_OFF) ls_p.enabled = 1u;
            if (s == LS_RX_HARM_TRIAD && ls_p.mod1 == 0u) ls_p.mod1 = 48u;
            if ((s == LS_RX_HARM_TRIAD || s == LS_RX_HARM_BASS) && ls_p.mod2 == 0u) ls_p.mod2 = 128u;
        } else {
            uint8_t bit = (uint8_t)(1u << (s - 8u));
            ls_p.tx ^= bit;
            if (ls_p.tx & bit) {
                ls_p.enabled = 1u;
                if ((bit == LS_TX_HARMONY || bit == LS_TX_PAT_RELAY) && ls_p.mod2 == 0u) ls_p.mod2 = 128u;
                if (bit == LS_TX_HARMONY)   { ls.harm_step_cnt = 0u; ls_conductor_load_chord(1, LS_TRIG_CHANGE); }
                if (bit == LS_TX_PAT_RELAY) ls.relay_step_cnt = 0u;
            }
        }
        ls_mark_dirty();
        cs_link_redraw_ui();
        return;
    }
}

LS_SEC3 void ls_ui_on_knob(int id, uint32_t val)
{
    uint8_t v8 = (uint8_t)(val >> 2), rx = ls_p.rx & 7u;
    ls.knob_led_ms = ((fw_btn_held & FW_BTN_FUNC) == 0u) ? 900u : 0u;
    ls_mark_dirty();

    if (id == FW_PARAM_LPG1) {
        uint32_t idx = (val * 18u) >> 10;
        if (idx > 17u) idx = 17u;
        ls_p.target = (uint8_t)idx;
        if (idx == 0u)       ls_set_leds(0u, 1u);
        else if (idx <= 16u) ls_set_leds((uint16_t)(1u << (idx - 1u)), 0u);
        else                 ls_set_leds(0u, 0xFFFFu);
        return;
    }
    if (id == FW_PARAM_LPG2) {
        ls_p.mod1 = v8;
        if ((ls_p.tx & LS_TX_HARMONY) && rx != LS_RX_HARM_TRIAD && rx != LS_RX_HARM_BASS) {
            uint8_t p = (uint8_t)(v8 >> 4);
            ls_p.prog = p; ls_p.flags &= (uint8_t)~LS_FLAG_PROG_LOCK;
            ls.harm_idx = 0u;
            if (ls_p.enabled) ls_conductor_load_chord(1, 0u);
            ls_set_leds(0u, (uint16_t)(1u << p));
        } else if (rx == LS_RX_HARM_TRIAD) ls_set_leds(0u, (uint16_t)(1u << (v8 >> 5)));
        else if (rx == LS_RX_HARM_BASS)    ls_set_leds(0u, (uint16_t)(1u << (v8 >> 6)));
        else                               cs_link_show_bar((v8 * 16u + 128u) >> 8);
        return;
    }
    if (id == FW_PARAM_SPACE) {
        ls_p.mod2 = v8;
        if (ls_p.tx & (LS_TX_HARMONY | LS_TX_PAT_RELAY)) {
            static const uint8_t LS_RO5 bar_map[5] = { 1, 2, 4, 8, 16 };
            cs_link_show_bar(bar_map[ls_rate_zone(v8)]);
        } else if (rx == LS_RX_HARM_TRIAD || rx == LS_RX_HARM_BASS) {
            ls_set_leds((v8 < 85u) ? 0x001Fu : (v8 < 171u ? 0x03E0u : 0xFC00u), 0u);
        } else {
            cs_link_show_bar((v8 * 16u + 128u) >> 8);
        }
    }
}

LS_SEC3 void ls_ui_on_live_depth(uint32_t val)
{
    uint8_t v8 = (uint8_t)(val >> 2);
    ls_p.depth = (v8 == 0u) ? 1u : v8;
    ls_mark_dirty();
    cs_link_show_bar((v8 * 16u + 128u) >> 8);
}

/* ---- Hybrid On-Device Chord Progression Editor UI (CS_UI_CHORD_EDIT) ---- */
LS_SEC6 void ls_ce_on_enter(void) { ls.ce_sub = ls.ce_step = ls.ce_root = 0u; ls.ce_qual = 3u; }

LS_SEC6 void ls_ce_on_exit(void)
{
    if (ls.ce_active && fw_playing == 0u) ls_poly_all_off();
    ls.ce_active = ls.arp_prev_cnt = 0u;
}

LS_SEC6 void ls_ce_draw_leds(void)
{
    ls.ui_active = ls.ce_active = 1u;
    uint8_t slot = ls_p.prog & 0x0Fu;
    ls_led(0, 0x26u, 0); ls_led(2, 0x26u, 0);
    ls_led(0, 0x25u, ls.ce_sub); ls_led(2, 0x25u, !ls.ce_sub);
    ls_led(0, 0x27u, ls.ce_sub); ls_led(2, 0x27u, !ls.ce_sub);

    if (!ls.ce_sub) {
        uint16_t occ = 0u;
        for (uint32_t i = 0; i < 16u; i++) if (ls_slot_step_mask(slot, (uint8_t)i)) occ |= (uint16_t)(1u << i);
        ls_set_leds(occ, 0u);
        ls_led_mask(3, (uint16_t)(1u << (ls.ce_step & 0x0Fu)));
        if (fw_playing != 0u && ls.harm_phys < 16u) ls_led(1, ls.harm_phys, 1);
    } else {
        ls_set_leds(ls_slot_step_mask(slot, ls.ce_step), 0u);
    }
}

LS_SEC6 void ls_ce_draw_func_leds(void)
{
    ls_led_mask(0, (ls_p.flags & LS_FLAG_POLY_MIDI) ? (uint16_t)(1u << 13) : 0u);
}

LS_SEC6 int ls_ce_on_func_tap(void)
{
    if (!ls.ce_sub) return 0;
    ls.ce_sub = 0u;
    ls_ce_audition(-1);
    return 1;
}

LS_SEC6 void ls_ce_on_rec_press(void) { ls.rec_held = 1u; ls.rec_acted = 0u; }

LS_SEC6 void ls_ce_on_step_tap(uint32_t mask)
{
    uint8_t slot = ls_p.prog & 0x0Fu;
    ls.knob_led_ms = 0u;
    for (uint32_t s = 0; s < 16u; s++) {
        if (!((mask >> s) & 1u)) continue;
        if (!ls.ce_sub) {
            if (ls.rec_held) {
                ls.rec_acted = 1u;
                ls_ce_ensure_editable(slot);
                uint16_t cur = ls_p.progs[slot][s];
                if (cur) { ls.ce_saved_mask = cur; ls_p.progs[slot][s] = 0u; }
                else     { ls_p.progs[slot][s] = ls.ce_saved_mask ? ls.ce_saved_mask : ls_build_mask(0, 3u, 1); }
                ls.ce_step = (uint8_t)s;
                ls_mark_dirty();
            } else {
                ls.ce_step = (uint8_t)s;
                uint16_t cm = ls_slot_step_mask(slot, (uint8_t)s);
                if (cm) ls.ce_saved_mask = cm;
            }
            ls_ce_audition(-1);
        } else {
            ls_ce_ensure_editable(slot);
            uint16_t bit = (uint16_t)(1u << s);
            uint16_t cm  = ls_p.progs[slot][ls.ce_step] ^ bit;
            ls_p.progs[slot][ls.ce_step] = cm;
            if (cm) ls.ce_saved_mask = cm;
            ls_mark_dirty();
            ls_ce_audition((cm & bit) ? (int)s : -1);
        }
        cs_link_redraw_ui();
        return;
    }
}

LS_SEC6 void ls_ce_on_knob(int id, uint32_t val)
{
    uint8_t slot = ls_p.prog & 0x0Fu;
    ls.knob_led_ms = ((fw_btn_held & FW_BTN_FUNC) == 0u) ? 900u : 0u;

    if (id == FW_PARAM_TIME) {
        uint32_t code = (val * 10u) >> 10;
        if (code > 9u) code = 9u;
        ls_ce_ensure_editable(slot);
        uint8_t *bp = &ls_p.prog_lens[slot][(ls.ce_step & 0x0Fu) >> 1];
        if (ls.ce_step & 1u) *bp = (uint8_t)((*bp & 0x0Fu) | (code << 4));
        else                 *bp = (uint8_t)((*bp & 0xF0u) | code);
        ls_mark_dirty();
        if (code == 0u) ls_set_leds(0u, 1u);
        else            cs_link_show_bar(ls_dur_leds[code]);
        return;
    }

    if (id == FW_PARAM_LPG1) {
        uint8_t idx = (uint8_t)(val >> 6);
        if (!ls.ce_sub) {
            ls_p.prog = idx; ls_p.flags |= LS_FLAG_PROG_LOCK; ls_mark_dirty();
            ls.harm_idx = ls.ce_step = 0u;
            ls_conductor_load_chord(ls_p.enabled && (ls_p.tx & LS_TX_HARMONY), LS_TRIG_CHANGE);
            ls_set_leds(0u, (uint16_t)(1u << idx));
        } else {
            if (ls.ce_step != idx) { ls.ce_step = idx; ls_ce_audition(-1); }
            ls_set_leds(ls_slot_step_mask(slot, idx), (uint16_t)(1u << idx));
        }
        return;
    }

    int use_sc = ls_is_scale_active();
    uint32_t lim = (id == FW_PARAM_LPG2) ? (use_sc ? (uint32_t)ls_scale_len() : 12u) : (use_sc ? 12u : 15u);
    uint32_t v = (val * lim) >> 10;
    if (v >= lim) v = lim - 1u;
    if (id == FW_PARAM_LPG2) ls.ce_root = (uint8_t)v;
    else                     ls.ce_qual = (uint8_t)v;

    ls_ce_ensure_editable(slot);
    uint16_t cm = ls_build_mask((int)ls.ce_root, ls.ce_qual, use_sc);
    ls_p.progs[slot][ls.ce_step] = cm;
    ls.ce_saved_mask = cm;
    ls_mark_dirty();
    ls_ce_audition(-1);

    if (ls.ce_sub)               { ls.knob_led_ms = 0u; ls_set_leds(cm, 0u); }
    else if (id == FW_PARAM_LPG2) ls_set_leds(cm, (uint16_t)(1u << ((3u + ls.ce_root) & 0x0Fu)));
    else                          ls_set_leds((uint16_t)(1u << (ls.ce_qual & 0x0Fu)), 0u);
}

LS_SEC6 int ls_ce_on_func_step(uint32_t mask)
{
    uint8_t slot = ls_p.prog & 0x0Fu;
    if (mask & (1u << 13)) {
        ls_p.flags ^= LS_FLAG_POLY_MIDI;
        if (ls_p.flags & LS_FLAG_POLY_MIDI) { ls_p.tx |= LS_TX_HARMONY; ls_p.enabled = 1u; }
        else                                { ls_poly_all_off(); }
        ls_mark_dirty();
        ls_set_leds((ls_p.flags & LS_FLAG_POLY_MIDI) ? 0x000Fu : 0x0001u, 0u);
        ls.knob_led_ms = 500u;
        return 1;
    }
    if (mask & (1u << 14)) {
        ls_ce_ensure_editable(slot);
        if (ls.ce_sub) ls_p.progs[slot][ls.ce_step] = 0u;
        else {
            for (uint32_t i = 0; i < 16u; i++) ls_p.progs[slot][i] = 0u;
            for (uint32_t i = 0; i < 8u; i++)  ls_p.prog_lens[slot][i] = 0u;
        }
        ls_ce_audition(-1);
        ls_mark_dirty();
        ls_flash(14u, 3);
        return 1;
    }
    if (mask & (1u << 15)) {
        ls_p.user_dirty_mask &= (uint16_t)~(1u << slot);
        for (uint32_t i = 0; i < 8u; i++) ls_p.prog_lens[slot][i] = 0u;
        ls_mark_dirty();
        ls.harm_idx = ls.ce_sub = 0u;
        ls_conductor_load_chord(ls_p.enabled && (ls_p.tx & LS_TX_HARMONY), LS_TRIG_CHANGE);
        ls_flash(15u, 3);
        return 1;
    }
    return 0;
}

LS_SEC6 void ls_ce_save_to_slot(uint32_t dst_slot)
{
    uint8_t src = ls_p.prog & 0x0Fu, dst = (uint8_t)(dst_slot & 0x0Fu);
    if (src != dst) {
        for (uint32_t i = 0; i < 16u; i++) ls_p.progs[dst][i] = ls_slot_step_mask(src, (uint8_t)i);
        for (uint32_t i = 0; i < 8u; i++)
            ls_p.prog_lens[dst][i] = (ls_p.user_dirty_mask & (1u << src)) ? ls_p.prog_lens[src][i] : 0u;
        ls_p.user_dirty_mask |= (uint16_t)(1u << dst);
    }
    ls_p.prog = dst; ls_p.flags |= LS_FLAG_PROG_LOCK;
    ls_mark_dirty();
}
