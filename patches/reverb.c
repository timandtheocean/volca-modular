/*
 * Korg Volca Modular "SPACE OUT" — Stereo Delay + Dattorro / Beads Reverb Engine
 *
 * Builds both as:
 *   1. A portable C module for any standalone C/C++ audio app:
 *        cc -O2 -c patches/reverb.c
 *   2. An in-place Volca Modular firmware replacement via tools/patch.py:
 *        python3 tools/patch.py reverb
 *
 * Panel & CV control on Volca Modular:
 *   - SPACE OUT knob      : Dry/Wet mix & stereo width (CV adds to it, like stock)
 *   - SPACE OUT CV        : Modulates Reverb Decay (Presets 1-8) or Delay Time (Presets 9-16)
 *   - [MEMORY] + SPACE OUT: Select Preset 1-16 (Step LEDs 1-16: 1-8 Reverb, 9-16 Delay / Delay+Reverb)
 *   - [MEMORY] + TIME     : Adjust Decay / Feedback (Step LEDs 1-16 bar, Catch-protected)
 *   - [MEMORY] + LPG2     : Adjust Tape Drive (0 = Clean / no quality DSP; >0 = Mode 4 [TAPE]
 *                           saturation, warm bandwidth & wow/flutter, Step LEDs 1-16 bar)
 */
#include "reverb.h"

#ifdef __ARM_EABI__
#include "fw.h"
#define REVERB_SECT   __attribute__((section(".text.reverb")))
#define REVERB_RODATA __attribute__((section(".rodata.reverb")))
#ifdef WITH_LINK_SWARM
#define RVB_SYNC_SECT __attribute__((section(".text.ext3.rvb")))
#else
#define RVB_SYNC_SECT
#endif
#define VM_HW_REVERB  ((vm_reverb_t *)0x20000000u)
#else
#define REVERB_SECT
#define REVERB_RODATA
#define RVB_SYNC_SECT
#endif

/* Compile-time check that state + 12 Dattorro buffers + 2,048-float Delay fit in lower 32 KiB SRAM */
typedef char vm_reverb_sram_fit_check[(sizeof(vm_reverb_t) <= 0x8000u) ? 1 : -1];

/*
 * 16 Curated Space Out Presets (4 bytes each = 64 bytes in .rodata.reverb):
 *   Presets 1-8  (dly_time == 0): Pure Dattorro Reverb (CV modulates Reverb Decay)
 *   Presets 9-16 (dly_time >  0): Stereo / Ping-Pong / Tape Delay & Delay->Reverb (CV modulates Delay Time)
 */
typedef struct {
    uint8_t def_decay; /* default [MEM]+TIME (0..255) */
    uint8_t def_drive; /* default [MEM]+LPG2 (0=Clean, >0=Mode 4 [TAPE] drive) */
    uint8_t dly_time;  /* 0=Reverb only; >0: base delay time in 12 kHz samples / 8 */
    uint8_t cfg;       /* bits 0..1: style/ratio (0..3), bits 2..3: delay->reverb mix (0..3) */
} rvb_preset_t;

static const rvb_preset_t REVERB_RODATA rvb_presets[VM_RVB_NUM_PRESETS] = {
    /* 1-8: Reverb Presets */
    {  64u,   0u,   0u, 0x00u }, /*  1: Tight Room (Clean) */
    { 120u,   0u,   0u, 0x01u }, /*  2: Studio Plate (Clean) */
    { 148u,  72u,   0u, 0x01u }, /*  3: Warm Chamber (Gentle Tape) */
    { 184u,   0u,   0u, 0x02u }, /*  4: Concert Hall (Clean) */
    { 136u, 144u,   0u, 0x00u }, /*  5: Vintage Spring / Tape Room */
    { 212u, 104u,   0u, 0x03u }, /*  6: Lush Clouds (Warm Tape) */
    { 228u,  48u,   0u, 0x02u }, /*  7: Cathedral (Subtle Tape) */
    { 250u, 208u,   0u, 0x03u }, /*  8: Infinite Tape Cloud (Heavy Tape) */
    /* 9-16: Delay & Delay->Reverb Presets */
    {  72u,   0u,  68u, 0x00u }, /*  9: Slapback Echo (~45 ms, Clean) */
    { 148u,   0u, 140u, 0x01u }, /* 10: Clean Stereo Delay (~93 ms, Clean) */
    { 172u,   0u, 176u, 0x02u }, /* 11: Ping-Pong Delay (~117 ms, Clean) */
    { 184u, 168u, 204u, 0x07u }, /* 12: Vintage Tape Echo (~136 ms, Tape) */
    { 136u,   0u,  75u, 0x09u }, /* 13: Slapback + Studio Plate (Clean) */
    { 180u,   0u, 156u, 0x0Au }, /* 14: Stereo Echo + Concert Hall (Clean) */
    { 212u, 116u, 188u, 0x0Eu }, /* 15: Ping-Pong + Lush Clouds (Warm Tape) */
    { 240u, 220u, 228u, 0x0Fu }, /* 16: Dub Tape Space (~152 ms, Heavy Tape) */
};

static const float REVERB_RODATA rvb_dly_ratios[4] = { 0.85f, 0.75f, 0.50f, 0.66f };

/* Wet-path limiter ceiling (before dry is added) */
#define VM_RVB_WET_CEIL 0.62f

/* Clamp float to [lo, hi] */
static inline float reverb_clamp(float x, float lo, float hi)
{
    if (x >= hi)
        return hi;
    return (x > lo) ? x : lo;
}

static inline float reverb_fabsf(float x)
{
    return __builtin_fabsf(x);
}

/* Rational Pade tanh approximation */
static float REVERB_SECT rvb_fast_tanh(float x)
{
    if (x > 3.0f)
        return 1.0f;
    if (x < -3.0f)
        return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* Mode 4 [TAPE] harmonic drive + soft passivity ceiling inside feedback loops */
static float REVERB_SECT rvb_drive_and_limit(float x, float sat)
{
    if (sat > 0.005f) {
        x = x * (1.0f - sat * 0.5f) + rvb_fast_tanh(x * (1.0f + sat * 1.4f)) * (sat * 0.5f);
    }
    float ax = reverb_fabsf(x);
    if (ax <= 0.82f)
        return x;
    float e = (ax - 0.82f) * (1.0f / 0.28f);
    float y = 0.82f + 0.28f * rvb_fast_tanh(e);
    return (x < 0.0f) ? -y : y;
}

/* C1-continuous soft-knee output limiter: linear in [-0.75, +0.75], asymptotic to +-1.0 */
static __attribute__((noinline)) float REVERB_SECT rvb_out_soft_clip(float x)
{
    float ax = reverb_fabsf(x);
    if (ax <= 0.75f)
        return x;
    float e = (ax - 0.75f) * 4.0f;
    float y = 0.75f + 0.25f * (e / (1.0f + e));
    return (x < 0.0f) ? -y : y;
}

/* Convert float in (-1.0f, 1.0f) to signed 32-bit PCM with hardware saturation */
static inline int32_t reverb_f2s32(float x)
{
    float scaled = x * 2147483648.0f; /* 0x4f000000 = 2^31 */
#ifdef __ARM_EABI__
    return (int32_t)scaled; /* vcvt.s32.f32 hardware-saturates in 1 cycle */
#else
    if (scaled >= 2147483647.0f)
        return (int32_t)0x7FFFFFFF;
    if (scaled <= -2147483648.0f)
        return (int32_t)0x80000000u;
    return (int32_t)scaled;
#endif
}

/* Zero 32-bit words */
static void REVERB_SECT reverb_zero32(void *dst, uint32_t count)
{
    uint32_t *p = (uint32_t *)dst;
    while (count--)
        *p++ = 0;
}

/* Standard Schroeder / Dattorro all-pass filter */
static float REVERB_SECT rvb_allpass(float *buf, uint32_t len, uint16_t *pos, float in, float coeff)
{
    uint32_t p = *pos;
    float d = buf[p];
    float v = in + d * coeff;
    buf[p] = v;
    if (++p >= len)
        p = 0u;
    *pos = (uint16_t)p;
    return d - v * coeff;
}

/* LFO-modulated fractional all-pass filter in tank */
static float REVERB_SECT rvb_allpass_mod(float *buf, uint32_t len, uint16_t *pos,
                                         float in, float coeff, float mod_offset)
{
    uint32_t w = *pos;
    float rpos = (float)w - ((float)(len - 12u) + mod_offset);
    if (rpos < 0.0f)
        rpos += (float)len;
    else if (rpos >= (float)len)
        rpos -= (float)len;
    uint32_t i0 = (uint32_t)rpos;
    float frac  = rpos - (float)i0;
    if (i0 >= len)
        i0 -= len;
    uint32_t i1 = i0 + 1u;
    if (i1 >= len)
        i1 = 0u;
    float d = buf[i0] + frac * (buf[i1] - buf[i0]);

    float v = in + d * coeff;
    buf[w] = v;
    if (++w >= len)
        w = 0u;
    *pos = (uint16_t)w;
    return d - v * coeff;
}

/* Zero-stack leaf circular delay tap reader */
static __attribute__((noinline)) float REVERB_SECT rvb_delay_tap(
    const float *buf, int32_t len, int32_t wpos, int32_t tap)
{
    int32_t r = wpos - tap;
    if (r < 0)
        r += len;
    return buf[r];
}

/* Fractional read from power-of-two circular delay buffer (VM_RVB_DLY_LEN = 2048) */
static __attribute__((noinline)) float REVERB_SECT rvb_dly_read_frac(
    const float *buf, uint32_t wpos, float delay_samps)
{
    uint32_t id = (uint32_t)delay_samps;
    float frac  = delay_samps - (float)id;
    uint32_t i0 = (wpos - id) & (VM_RVB_DLY_LEN - 1u);
    uint32_t i1 = (i0 - 1u)   & (VM_RVB_DLY_LEN - 1u);
    float d0    = buf[i0];
    return d0 + frac * (buf[i1] - d0);
}

/* Recompute Delay + Reverb parameters from amount, cv, cv_dst, preset, decay, and drive */
static __attribute__((noinline)) void rvb_recalc_params(vm_reverb_t *r)
{
    uint32_t dst = r->cv_dst & 7u;
    float cv     = r->cv;
    float x      = r->amount;
    if ((dst & 5u) == 0u) { /* VM_RVB_CV_AUTO (0) or VM_RVB_CV_WET (2) */
        x += cv;
        if (x > 1.0f)
            x = 1.0f;
    }

    uint32_t p = r->preset & 0x0Fu;
    float dec  = r->decay;
    float drv  = r->drive;
    uint32_t step = 0u;

    if (dst == VM_RVB_CV_PRESET) {
        step = (uint32_t)(cv * 15.0f + 0.5f);
        p    = (p + step) & 0x0Fu;
    } else if (dst == VM_RVB_CV_DRIVE) {
        drv += cv * (1.0f - drv);
    }

    const rvb_preset_t *pr = &rvb_presets[p];
    if (step != 0u) {
        dec = (float)pr->def_decay * (1.0f / 256.0f);
        drv = (float)pr->def_drive * (1.0f / 256.0f);
    }
    uint32_t style = pr->cfg & 3u;
    float fstyle   = (float)style * 0.0625f; /* 0.50 * style * 0.125 */

    /* Piecewise wet target curve (SPACE OUT knob, plus CV in Auto / Dry-Wet modes) */
    float w;
    if (x < 0.25f)
        w = x + x;
    else if (x < 0.75f)
        w = x * 0.5f + 0.375f;
    else
        w = x * 1.75f - 0.75f;
    r->wet_target = w * 0.01f;

    float sw = x * 0.875f + 0.125f;
    if (dst == VM_RVB_CV_MOD)
        sw += cv * 0.375f;
    r->stereo_width = (sw > 0.5f) ? 0.5f : sw;

    /* Preset-voiced input & tank diffusion (+ CV diffusion in Delay-Time mode on Reverb presets) */
    if (dst == VM_RVB_CV_DLY && pr->dly_time == 0u)
        fstyle += cv * 0.1875f; /* stays <= 0.375 -> diff1 <= 0.875, diff2 <= 0.75 */
    r->diff1 = 0.50f  + fstyle;
    r->diff2 = 0.375f + fstyle;

    /* Reverb Decay / Delay Feedback */
    if (dst == VM_RVB_CV_DECAY || (dst == VM_RVB_CV_AUTO && pr->dly_time == 0u))
        dec += cv * (1.0f - dec);
    float xs   = dec * (2.0f - dec);
    /* Long decay / feedback builds tank energy: trim the tank input to keep headroom */
    r->in_comp = 1.0f - 0.5f * xs;
    r->krt     = 0.3125f + 0.64f * xs;
    if (r->krt_smooth < 0.1f)
        r->krt_smooth = r->krt;

    if (pr->dly_time == 0u) {
        r->dly_target  = 0.0f;
        r->dly_mix     = 0.0f;
        r->rvb_in_gain = 1.0f;
        r->rvb_wet     = 1.0f;
    } else {
        r->dly_fb     = 0.15625f + 0.75f * xs;
        float base    = (float)((uint32_t)pr->dly_time << 3);
        float dly_tgt = base;
        if ((dst & 3u) == 0u) /* VM_RVB_CV_AUTO (0) or VM_RVB_CV_DLY (4) */
            dly_tgt += cv * ((float)(VM_RVB_DLY_LEN - 8u) - base);
        r->dly_target = dly_tgt;
        if (r->dly_len_smooth < 16.0f) {
            r->dly_lp_s1      = dly_tgt;
            r->dly_len_smooth = dly_tgt;
        }
        r->dly_ratio = rvb_dly_ratios[style];

        float rm       = (float)((pr->cfg >> 2) & 3u) * 0.25f;
        r->dly_mix     = 0.875f   - 0.25f * rm;
        r->dly_to_rvb  = 0.15625f + 0.75f * rm;
        r->rvb_in_gain = 0.15625f + 0.625f * rm;
        r->rvb_wet     = 0.15625f + 1.0f * rm;
    }

    /* Quality Mode: drive == 0 -> Clean (no quality DSP); drive > 0 -> Mode 4 [TAPE] */
    float in_lp, damp, sat, mod;
    if (drv <= 0.0f) {
        in_lp = 1.0f;
        damp  = 0.8125f;
        sat   = 0.0f;
        mod   = 1.5f + 2.5f * x;
    } else {
        in_lp = 0.75f    - 0.375f * drv;
        damp  = 0.625f   - 0.375f * drv;
        sat   = 0.15625f + 0.625f * drv;
        mod   = (0.375f  + 0.625f * x) * (3.5f + 4.5f * drv);
    }

    if (dst == VM_RVB_CV_DAMP) {
        float sc = 1.0f - 0.75f * cv;
        in_lp *= sc;
        damp  *= sc;
    } else if (dst == VM_RVB_CV_MOD) {
        mod += cv * 6.0f;
        if (mod > 10.5f)
            mod = 10.5f;
    }
    r->in_lp    = in_lp;
    r->damp_c   = damp;
    r->tank_sat = sat;
    r->mod_amp  = mod;
}

#ifdef __ARM_EABI__
/* Sync per-pattern preset, decay, drive, and CV target from pattern buffer (0x2000e0ec..0x2000e0ef) */
static int RVB_SYNC_SECT rvb_sync_pat(vm_reverb_t *r)
{
    uint8_t p      = fw_rvb_preset & 0x0Fu;
    uint8_t fl     = fw_rvb_flags;
    uint8_t cv_dst = (fl >> 4) & 7u;
    if ((fl & 1u) == 0u)
        fw_rvb_decay = rvb_presets[p].def_decay;
    if ((fl & 2u) == 0u)
        fw_rvb_drive = rvb_presets[p].def_drive;
    fw_rvb_flags = (uint8_t)((fl & 0xF0u) | 3u);

    uint8_t dec8 = fw_rvb_decay;
    uint8_t drv8 = fw_rvb_drive;
    if (r->preset != p || r->raw_decay != dec8 || r->raw_drive != drv8 || r->cv_dst != cv_dst) {
        r->preset    = p;
        r->cv_dst    = cv_dst;
        r->raw_decay = dec8;
        r->raw_drive = drv8;
        r->decay     = (float)dec8 * (1.0f / 255.0f);
        r->drive     = (drv8 < 4u) ? 0.0f : ((float)drv8 * (1.0f / 255.0f));
        r->quality   = (drv8 < 4u) ? VM_RVB_Q_CLEAN : VM_RVB_Q_TAPE;
        return 1;
    }
    return 0;
}
#endif

/* Initialize Delay + Reverb state (FUN_08015dc4) */
void REVERB_SECT vm_reverb_init(vm_reverb_t *r)
{
    reverb_zero32(r, sizeof(vm_reverb_t) / sizeof(uint32_t));
    r->lfo1_c         = 1.0f;
    r->lfo2_c         = 1.0f;
    r->dry_gain       = 1.0f;
    r->lim_gain       = 1.0f;
    r->last_raw_param = -1;
    r->preset         = 1u; /* Studio Plate default */
    r->raw_decay      = rvb_presets[1].def_decay;
    r->decay          = (float)r->raw_decay * (1.0f / 255.0f);
    rvb_recalc_params(r);
}

#ifndef __ARM_EABI__
/* Select Space Out Preset 0..15 (loads preset default decay & drive) */
void vm_reverb_set_preset(vm_reverb_t *r, uint8_t preset)
{
    uint8_t p    = preset & 0x0Fu;
    r->preset    = p;
    r->raw_decay = rvb_presets[p].def_decay;
    r->raw_drive = rvb_presets[p].def_drive;
    r->decay     = (float)r->raw_decay * (1.0f / 255.0f);
    r->drive     = (r->raw_drive < 4u) ? 0.0f : ((float)r->raw_drive * (1.0f / 255.0f));
    r->quality   = (r->raw_drive < 4u) ? VM_RVB_Q_CLEAN : VM_RVB_Q_TAPE;
    rvb_recalc_params(r);
}

/* Set Decay / Feedback from normalized float in [0.0f, 1.0f] ([MEM] + TIME) */
void vm_reverb_set_decay(vm_reverb_t *r, float decay)
{
    r->decay     = reverb_clamp(decay, 0.0f, 1.0f);
    r->raw_decay = (uint8_t)(r->decay * 255.0f);
    rvb_recalc_params(r);
}

/* Set Tape Quality Drive in [0.0f, 1.0f] ([MEM] + LPG2: 0 = Clean, >0 = Mode 4 [TAPE]) */
void vm_reverb_set_drive(vm_reverb_t *r, float drive)
{
    float d      = reverb_clamp(drive, 0.0f, 1.0f);
    r->drive     = (d <= 0.005f) ? 0.0f : d;
    r->raw_drive = (uint8_t)(r->drive * 255.0f);
    r->quality   = (r->drive <= 0.0f) ? VM_RVB_Q_CLEAN : VM_RVB_Q_TAPE;
    rvb_recalc_params(r);
}

/* Set SPACE OUT CV modulation in [0.0f, 1.0f] (routed according to cv_dst) */
void vm_reverb_set_cv(vm_reverb_t *r, float cv)
{
    r->cv = reverb_clamp(cv, 0.0f, 1.0f);
    rvb_recalc_params(r);
}

/* Set SPACE OUT CV input target 0..7 ([MEM] + LPG1 or CC 115) */
void vm_reverb_set_cv_dst(vm_reverb_t *r, uint8_t dst)
{
    r->cv_dst = dst & 7u;
    rvb_recalc_params(r);
}

/* Backwards-compatible quality setter (0 = Clean drive 0, 1..3 = Mode 4 [TAPE] drive) */
void vm_reverb_set_quality(vm_reverb_t *r, uint8_t quality)
{
    uint8_t q  = quality & 3u;
    r->drive   = (float)q * (1.0f / 3.0f);
    r->quality = q;
    rvb_recalc_params(r);
}

/* Set SPACE OUT Dry/Wet amount from normalized float in [0.0f, 1.0f] */
void vm_reverb_set_amount(vm_reverb_t *r, float amount)
{
    r->amount = reverb_clamp(amount, 0.0f, 1.0f);
    rvb_recalc_params(r);
}
#endif

/* Set SPACE OUT parameter from raw Volca parameter (FUN_08016652) */
void vm_reverb_set_param(vm_reverb_t *r, int32_t raw_param)
{
#ifdef __ARM_EABI__
    (void)raw_param;
    uint32_t knob_u10 = fw_space_knob & 0x3FFu;
    uint32_t cv_u10   = fw_space_cv   & 0x3FFu;
    uint32_t prev_cv  = r->last_cv_u10;
    int32_t  cdiff    = (int32_t)(cv_u10 - prev_cv);
    if ((cv_u10 - 1u) < 1022u && cdiff <= 2 && cdiff >= -2)
        cv_u10 = prev_cv;
    else
        r->last_cv_u10 = (uint16_t)cv_u10;

    int      pat_chg  = rvb_sync_pat(r);
    int32_t  key      = (int32_t)((knob_u10 << 10) | cv_u10);
    if (!pat_chg && r->last_raw_param == key)
        return;
    r->last_raw_param = key;
    r->amount         = (float)knob_u10 * (1.0f / 1023.0f);
    r->cv             = (float)cv_u10   * (1.0f / 1023.0f);
    rvb_recalc_params(r);
#else
    if (r->last_raw_param == raw_param)
        return;
    r->last_raw_param = raw_param;
    float norm = (float)(uint32_t)raw_param * 2.3283064365386963e-10f;
    vm_reverb_set_amount(r, norm);
#endif
}

/* Block-rate update: sync pattern settings, renormalize LFOs, smooth wet/dry */
void REVERB_SECT vm_reverb_update_block(vm_reverb_t *r)
{
#ifdef __ARM_EABI__
    if (rvb_sync_pat(r))
        rvb_recalc_params(r);
#endif
    /* Periodic quadrature LFO renormalization (1st-order Taylor 1/sqrt) */
    float g1 = 1.5f - 0.5f * (r->lfo1_s * r->lfo1_s + r->lfo1_c * r->lfo1_c);
    r->lfo1_s *= g1;
    r->lfo1_c *= g1;

    float g2 = 1.5f - 0.5f * (r->lfo2_s * r->lfo2_s + r->lfo2_c * r->lfo2_c);
    r->lfo2_s *= g2;
    r->lfo2_c *= g2;

    float wet = r->wet_target + r->wet_gain * 0.99000001f;
    r->wet_gain = wet;
    r->dry_gain = 1.0f - wet;
}

/* Single Figure-8 stereo tank branch (used for both Branch A and Branch B) */
static __attribute__((noinline)) float REVERB_SECT rvb_tank_branch(
    float d, float fb_in, float *dc_state,
    float *dap_mod_buf, uint32_t dap_mod_len, uint16_t *p_dap_mod,
    float *del_a_buf,   uint32_t del_a_len,   uint16_t *p_del_a,
    float *damp_state,
    float *dap_buf,     uint32_t dap_len,     uint16_t *p_dap,
    float *del_b_buf,   uint32_t del_b_len,   uint16_t *p_del_b,
    float mod_ofs, const vm_reverb_t *r)
{
    float krt = r->krt_smooth;
    *dc_state += 0.0047f * (fb_in - *dc_state);
    /* Sum input + feedback before saturation & soft ceiling so tank can never overload */
    float a = rvb_drive_and_limit(d + (fb_in - *dc_state) * krt, r->tank_sat);
    a = rvb_allpass_mod(dap_mod_buf, dap_mod_len, p_dap_mod, a, -r->diff1, mod_ofs);

    uint32_t pa = *p_del_a;
    del_a_buf[pa] = a;
    float da_out = rvb_delay_tap(del_a_buf, (int32_t)del_a_len, (int32_t)pa, (int32_t)(del_a_len - 4u));
    if (++pa >= del_a_len)
        pa = 0u;
    *p_del_a = (uint16_t)pa;

    *damp_state += r->damp_c * (da_out - *damp_state);
    float a2 = rvb_allpass(dap_buf, dap_len, p_dap, (*damp_state) * krt, r->diff2);

    uint32_t pb = *p_del_b;
    del_b_buf[pb] = a2;
    float db_out = rvb_delay_tap(del_b_buf, (int32_t)del_b_len, (int32_t)pb, (int32_t)(del_b_len - 4u));
    if (++pb >= del_b_len)
        pb = 0u;
    *p_del_b = (uint16_t)pb;
    return db_out;
}

/* Process a block of mono 32-bit PCM samples into stereo 32-bit PCM (FUN_08016040) */
void REVERB_SECT vm_reverb_process(vm_reverb_t *r, int32_t *out_stereo, const int32_t *in_mono, int n_in)
{
    vm_reverb_update_block(r);

    const float s32_to_f32 = 4.65661287e-10f; /* 2^-31 */
    const float lfo1_inc   = 0.00013875f;     /* 0.53 Hz at 24 kHz tank rate */
    const float lfo2_inc   = 0.00020682f;     /* 0.79 Hz at 24 kHz tank rate */

    float diff1   = r->diff1;
    float diff2   = r->diff2;
    float in_lp   = r->in_lp;
    float mod_amp = r->mod_amp;
    float width   = r->stereo_width;
    float dry_g   = r->dry_gain;
    float wet_g   = r->wet_gain;
    float dly_mix = r->dly_mix;
    float rvb_wet = r->rvb_wet;
    float in_comp = r->in_comp;
    float lim_env = r->lim_env;
    float lim_g   = r->lim_gain;

    for (int i = 0; i < n_in; i += 2) {
        float dry0 = (float)in_mono[i]     * s32_to_f32;
        float dry1 = (float)in_mono[i + 1] * s32_to_f32;

        /* 1. 2x decimation + ~5 kHz anti-aliasing lowpass; extra tape bandwidth LP in Mode 4 */
        r->in_lp_aa += 0.625f * (0.5f * (dry0 + dry1) - r->in_lp_aa);
        float x = r->in_lp_aa;
        if (in_lp < 0.99f) {
            r->lp_in += in_lp * (x - r->lp_in);
            x = r->lp_in;
        }
        x *= in_comp;

        /* Per-sample reverb feedback gain smoothing to prevent CV zipper noise */
        r->krt_smooth += (1.0f / 256.0f) * (r->krt - r->krt_smooth);

        /* 2. Quadrature LFO step */
        float s1 = r->lfo1_s + lfo1_inc * r->lfo1_c;
        float c1 = r->lfo1_c - lfo1_inc * s1;
        r->lfo1_s = s1;
        r->lfo1_c = c1;

        float s2 = r->lfo2_s + lfo2_inc * r->lfo2_c;
        float c2 = r->lfo2_c - lfo2_inc * s2;
        r->lfo2_s = s2;
        r->lfo2_c = c2;

        /* 3. Stereo / Ping-Pong / Tape Delay stage (active in Presets 9-16) */
        float rvb_in = x;
        float cur_dl = 0.0f;
        float cur_dr = 0.0f;
        if (dly_mix > 0.0f) {
            r->dly_phase ^= 1u;
            if (r->dly_phase != 0u) {
                /* 2-pole C1-continuous per-sample delay-time smoother (eliminates CV zipper/robotic steps) */
                r->dly_lp_s1      += (3.0f / 512.0f) * (r->dly_target - r->dly_lp_s1);
                r->dly_len_smooth += (3.0f / 512.0f) * (r->dly_lp_s1  - r->dly_len_smooth);

                float dlen = r->dly_len_smooth + s2 * (r->tank_sat * 1.5f);
                dlen       = reverb_clamp(dlen, 16.0f, (float)(VM_RVB_DLY_LEN - 4u));
                uint32_t w = r->p_dly;
                float dr   = rvb_dly_read_frac(r->dly, w, dlen);
                float dl   = rvb_dly_read_frac(r->dly, w, dlen * r->dly_ratio);

                /* Delay loop damping + Tape Drive + soft ceiling */
                r->dly_lp    += r->damp_c * (dr - r->dly_lp);
                float dly_in  = 0.5f * (x + r->dly_in_prev);
                r->dly[w]     = rvb_drive_and_limit(dly_in + r->dly_lp * r->dly_fb, r->tank_sat);
                r->p_dly      = (uint16_t)((w + 1u) & (VM_RVB_DLY_LEN - 1u));
                r->dly_prev_l = r->dly_out_l;
                r->dly_prev_r = r->dly_out_r;
                r->dly_out_l  = dl;
                r->dly_out_r  = dr;
                cur_dl        = 0.5f * (r->dly_prev_l + dl);
                cur_dr        = 0.5f * (r->dly_prev_r + dr);
            } else {
                r->dly_in_prev = x;
                cur_dl         = r->dly_out_l;
                cur_dr         = r->dly_out_r;
            }
            rvb_in = x * r->rvb_in_gain + cur_dr * r->dly_to_rvb;
        }

        /* 4. 4-Stage All-Pass Input Diffuser */
        float d = rvb_allpass(r->ap1, VM_RVB_AP1_LEN, &r->p_ap1, rvb_in, diff1);
        d       = rvb_allpass(r->ap2, VM_RVB_AP2_LEN, &r->p_ap2, d,      diff1);
        d       = rvb_allpass(r->ap3, VM_RVB_AP3_LEN, &r->p_ap3, d,      diff2);
        d       = rvb_allpass(r->ap4, VM_RVB_AP4_LEN, &r->p_ap4, d,      diff2);

        /* 5. Figure-8 Stereo Tank — Branch A (Right->Left) & Branch B (Left->Right) */
        float prev_tank_l = r->tank_l;
        float prev_tank_r = r->tank_r;

        r->tank_l = rvb_tank_branch(
            d, prev_tank_r, &r->dc_r,
            r->dap1, VM_RVB_DAP1_LEN, &r->p_dap1,
            r->del1, VM_RVB_DEL1_LEN, &r->p_del1,
            &r->damp1,
            r->dap2, VM_RVB_DAP2_LEN, &r->p_dap2,
            r->del2, VM_RVB_DEL2_LEN, &r->p_del2,
            s1 * mod_amp, r);

        r->tank_r = rvb_tank_branch(
            d, prev_tank_l, &r->dc_l,
            r->dap3, VM_RVB_DAP3_LEN, &r->p_dap3,
            r->del3, VM_RVB_DEL3_LEN, &r->p_del3,
            &r->damp2,
            r->dap4, VM_RVB_DAP4_LEN, &r->p_dap4,
            r->del4, VM_RVB_DEL4_LEN, &r->p_del4,
            s2 * mod_amp, r);

        int32_t p_del1 = r->p_del1;
        int32_t p_del2 = r->p_del2;
        int32_t p_del3 = r->p_del3;
        int32_t p_del4 = r->p_del4;

        /* 6. 12-tap decorrelated stereo reverb output + stereo delay mix */
        float rev_l = 0.42f * rvb_delay_tap(r->del3, VM_RVB_DEL3_LEN, p_del3, 91)
                    + 0.36f * rvb_delay_tap(r->del3, VM_RVB_DEL3_LEN, p_del3, 683)
                    - 0.30f * rvb_delay_tap(r->dap4, VM_RVB_DAP4_LEN, r->p_dap4, 443)
                    + 0.32f * rvb_delay_tap(r->del4, VM_RVB_DEL4_LEN, p_del4, 463)
                    - 0.24f * rvb_delay_tap(r->del1, VM_RVB_DEL1_LEN, p_del1, 461)
                    - 0.22f * rvb_delay_tap(r->del2, VM_RVB_DEL2_LEN, p_del2, 247);

        float rev_r = 0.42f * rvb_delay_tap(r->del1, VM_RVB_DEL1_LEN, p_del1, 83)
                    + 0.36f * rvb_delay_tap(r->del1, VM_RVB_DEL1_LEN, p_del1, 839)
                    - 0.30f * rvb_delay_tap(r->dap2, VM_RVB_DAP2_LEN, r->p_dap2, 283)
                    + 0.32f * rvb_delay_tap(r->del2, VM_RVB_DEL2_LEN, p_del2, 619)
                    - 0.24f * rvb_delay_tap(r->del3, VM_RVB_DEL3_LEN, p_del3, 489)
                    - 0.22f * rvb_delay_tap(r->del4, VM_RVB_DEL4_LEN, p_del4, 281);

        float wet_l = (rev_l * rvb_wet + cur_dl * dly_mix) * 1.5f;
        float wet_r = (rev_r * rvb_wet + cur_dr * dly_mix) * 1.5f;

        /* 7a. 200 Hz 1-pole highpass filter on wet reverb/delay signal (at 24 kHz) */
        r->wet_hp_l += (13.0f / 256.0f) * (wet_l - r->wet_hp_l);
        wet_l       -= r->wet_hp_l;
        r->wet_hp_r += (13.0f / 256.0f) * (wet_r - r->wet_hp_r);
        wet_r       -= r->wet_hp_r;

        /* 7b. 2x linear upsampling + 5 kHz 6 dB/octave (1-pole) lowpass rolloff (at 48 kHz) */
        float wl0 = r->wet_lp_l + 0.46875f * (0.5f * (r->wet_prev_l + wet_l) - r->wet_lp_l);
        float wl1 = wl0         + 0.46875f * (wet_l - wl0);
        r->wet_prev_l = wet_l;
        r->wet_lp_l   = wl1;

        float wr0 = r->wet_lp_r + 0.46875f * (0.5f * (r->wet_prev_r + wet_r) - r->wet_lp_r);
        float wr1 = wr0         + 0.46875f * (wet_r - wr0);
        r->wet_prev_r = wet_r;
        r->wet_lp_r   = wr1;

        /* 8. Mid/Side stereo width, Dry/Wet mix & C1-continuous soft-knee output protection */
        float mid0  = (wl0 + wr0) * 0.5f;
        float side0 = (wr0 - wl0) * width;
        float mid1  = (wl1 + wr1) * 0.5f;
        float side1 = (wr1 - wl1) * width;

        /* Wet-path peak limiter: instant-attack envelope, slow release, smoothed gain.
         * Keeps the wet signal under VM_RVB_WET_CEIL so the output soft clip is only a safety net. */
        float wpk = (reverb_fabsf(mid1) + reverb_fabsf(side1)) * wet_g;
        lim_env *= 0.9995f;
        if (wpk > lim_env)
            lim_env = wpk;
        float lim_t = (lim_env > VM_RVB_WET_CEIL) ? (VM_RVB_WET_CEIL / lim_env) : 1.0f;
        lim_g += ((lim_t < lim_g) ? 0.25f : 0.0005f) * (lim_t - lim_g);
        float wg = wet_g * lim_g;

        float out_l0 = rvb_out_soft_clip(dry_g * dry0 + wg * (mid0 - side0));
        float out_r0 = rvb_out_soft_clip(dry_g * dry0 + wg * (mid0 + side0));
        float out_l1 = rvb_out_soft_clip(dry_g * dry1 + wg * (mid1 - side1));
        float out_r1 = rvb_out_soft_clip(dry_g * dry1 + wg * (mid1 + side1));

        out_stereo[2 * i + 0] = reverb_f2s32(-out_l0);
        out_stereo[2 * i + 1] = reverb_f2s32(-out_r0);
        out_stereo[2 * i + 2] = reverb_f2s32(-out_l1);
        out_stereo[2 * i + 3] = reverb_f2s32(-out_r1);
    }
    r->lim_env  = lim_env;
    r->lim_gain = lim_g;
}

#ifndef __ARM_EABI__
/* Convenience float wrapper for standalone C/C++ host applications */
void vm_reverb_process_f32(vm_reverb_t *r, float *out_stereo, const float *in_mono, int n_frames)
{
    int32_t in_buf[16];
    int32_t out_buf[32];
    const float s32_to_f32 = 4.65661287e-10f;

    int pos = 0;
    while (pos < n_frames) {
        int chunk = n_frames - pos;
        if (chunk > 16)
            chunk = 16;
        chunk &= ~1;
        if (chunk <= 0)
            break;
        for (int i = 0; i < chunk; i++)
            in_buf[i] = reverb_f2s32(reverb_clamp(in_mono[pos + i], -1.0f, 1.0f));
        vm_reverb_process(r, out_buf, in_buf, chunk);
        for (int i = 0; i < chunk * 2; i++)
            out_stereo[pos * 2 + i] = -(float)out_buf[i] * s32_to_f32;
        pos += chunk;
    }
}
#endif

#ifdef __ARM_EABI__
extern void rvb_next_knob_set_param(int id, uint32_t val, int send_cc);

/* ---- Firmware entry points (operate on SRAM at 0x20000000) ---- */
void REVERB_SECT reverb_init(void)
{
    vm_reverb_init(VM_HW_REVERB);
    FW_U32(0x2000d608) = 0x3d4ccccdu; /* 0.05f */
}

void REVERB_SECT reverb_set_param(int32_t raw_param)
{
    vm_reverb_set_param(VM_HW_REVERB, raw_param);
}

void REVERB_SECT reverb_process(int32_t *out_stereo, const int32_t *in_mono, int n_in)
{
    vm_reverb_process(VM_HW_REVERB, out_stereo, in_mono, n_in);
}

/*
 * Standalone [MEMORY] + TIME / LPG1 / LPG2 / SPACE OUT handler when reverb is built
 * without custom_seq (when custom_seq is built, custom_seq handles these first).
 */
void rvb_knob_set_param(int id, uint32_t val, int send_cc)
{
#ifndef WITH_LINK_SWARM
    int k = id - FW_PARAM_TIME;
    if ((unsigned)k < 4u) {
        vm_reverb_t *r = VM_HW_REVERB;
        if ((fw_btn_held & (FW_BTN_MEM | FW_BTN_FUNC)) == FW_BTN_MEM) {
            if (!r->catch_locked[k]) {
                r->catch_locked[k] = 1u;
                r->catch_target[k] = (uint16_t)(fw_param_val(id) & 0x3FFu);
            }
            int d = (int)val - (int)r->catch_target[k];
            r->catch_side[k] = (int8_t)((d > 10) ? 1 : (d < -10 ? -1 : 0));

            uint8_t v8 = (uint8_t)(val >> 2);
            uint16_t mask;
            if (id == FW_PARAM_SPACE) {
                uint8_t p = (uint8_t)((val >> 6) & 0x0Fu);
                if ((fw_rvb_preset & 0x0Fu) != p) {
                    fw_rvb_preset = p;
                    fw_rvb_flags &= 0xF0u;
                }
                mask = (uint16_t)(1u << p);
            } else if (id == FW_PARAM_LPG1) {
                uint8_t dst = (uint8_t)((val >> 7) & 7u);
                fw_rvb_flags = (uint8_t)((fw_rvb_flags & 0x0Fu) | (dst << 4));
                mask = (uint16_t)(1u << dst);
            } else {
                if (id == FW_PARAM_TIME) {
                    fw_rvb_decay  = v8;
                    fw_rvb_flags |= 1u;
                } else {
                    v8 = (v8 < 4u) ? 0u : v8;
                    fw_rvb_drive  = v8;
                    fw_rvb_flags |= 2u;
                }
                uint32_t bar = (v8 == 0u) ? 0u : (1u + (((uint32_t)v8 * 15u + 127u) >> 8));
                mask = (bar == 0u) ? 0u : (bar >= 16u ? 0xFFFFu : (uint16_t)((1u << bar) - 1u));
            }
            if (rvb_sync_pat(r))
                rvb_recalc_params(r);
            fw_led_set_mask(0, 0, mask);
            fw_led_set_mask(2, 0, 0);
            return;
        }
        if (r->catch_locked[k]) {
            uint16_t live = (uint16_t)(fw_param_val(id) & 0x3FFu);
            if (live != r->catch_target[k]) {
                r->catch_target[k] = live;
                r->catch_side[k]   = 0;
            }
            int d  = (int)val - (int)r->catch_target[k];
            int ad = (d < 0) ? -d : d;
            int s  = (d > 0) - (d < 0);
            if (ad <= 10 || (r->catch_side[k] != 0 && s != r->catch_side[k])) {
                r->catch_locked[k] = 0u;
            } else {
                if (r->catch_side[k] == 0)
                    r->catch_side[k] = (int8_t)s;
                return;
            }
        }
    }
#endif
    rvb_next_knob_set_param(id, val, send_cc);
}
#endif
