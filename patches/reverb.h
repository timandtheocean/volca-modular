/*
 * Korg Volca Modular "SPACE OUT" — Beads / Dattorro Stereo Algorithmic Reverb
 *
 * Ported from SoundTracker (src/core/fx/st-fx-reverb.c) to fit in the Volca
 * Modular's 32 KiB lower SRAM (0x20000000..0x20007C00) and 2.8 KiB reverb
 * flash slot (.text_reverb at 0x08015CF4).
 *
 * Architecture:
 *   - 2x decimated / 2x zero-stuffed interpolated Dattorro Figure-8 tank
 *   - 4 Beads Quality Modes (selectable via [MEMORY] + SPACE OUT knob,
 *     shown on Step LEDs 1-4 and saved per pattern in fw_cs_flags bits 6-7):
 *       0: Hi-Fi    (Step 1) - wide bandwidth, clean tank, subtle chorus
 *       1: Clouds   (Step 2) - warm 10.5 kHz bandwidth, lush smear, gentle drive
 *       2: Tape     (Step 3) - 8 kHz bandwidth, tape saturation & wow/flutter
 *       3: Cassette (Step 4) - 5.2 kHz lo-fi bandwidth, warm compression & warble
 *   - 4-stage input allpass diffuser (ap1..ap4)
 *   - Figure-8 cross-coupled stereo tank:
 *       2 modulated allpasses (dap1, dap3) driven by quadrature LFOs
 *       2 tank allpasses (dap2, dap4)
 *       4 delay lines (del1..del4) with 1-pole loop damping, soft tanh
 *       harmonic saturation, and smooth passivity ceiling (rvb_fb_soft_limit)
 *   - 12-tap decorrelated stereo output (6 taps Left, 6 taps Right)
 *   - Mid/Side stereo width + smoothed Dry/Wet mix
 *
 * Can be built into any standalone C/C++ host application or compiled into
 * the Volca Modular firmware (SRAM state at 0x20000000) via tools/patch.py.
 */
#ifndef VM_REVERB_H
#define VM_REVERB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 4 Beads Quality Modes (stored in bits 6..7 of fw_cs_flags per pattern) */
typedef enum {
    VM_RVB_Q_HIFI     = 0, /* Step LED 1: Clean Hi-Fi Dattorro plate/hall */
    VM_RVB_Q_CLOUDS   = 1, /* Step LED 2: Mutable Clouds lush diffuser + drive */
    VM_RVB_Q_TAPE     = 2, /* Step LED 3: Warm vintage tape saturation + flutter */
    VM_RVB_Q_CASSETTE = 3, /* Step LED 4: Lo-fi cassette bandwidth + warble */
} vm_reverb_quality_t;

/* Coprime delay line lengths scaled to fit in 32 KiB SRAM (7,896 floats = 31,584 B) */
#define VM_RVB_AP1_LEN   109u
#define VM_RVB_AP2_LEN    89u
#define VM_RVB_AP3_LEN   241u
#define VM_RVB_AP4_LEN   179u
#define VM_RVB_DAP1_LEN  419u
#define VM_RVB_DEL1_LEN 1399u
#define VM_RVB_DAP2_LEN  661u
#define VM_RVB_DEL2_LEN 1163u
#define VM_RVB_DAP3_LEN  499u
#define VM_RVB_DEL3_LEN 1319u
#define VM_RVB_DAP4_LEN  829u
#define VM_RVB_DEL4_LEN  989u

/*
 * Beads / Dattorro Reverb DSP state.
 * Placed at 0x20000000 on Volca Modular (total size: 31,744 bytes = 0x7C00,
 * fitting entirely below pattern RAM at 0x20008000).
 */
typedef struct vm_reverb {
    /* Decimation / reconstruction lowpass biquad */
    float    bq_coeffs[4];          /* [b0, b1, a1, a2] (b2 = b0) */
    float    in_bq_state[4];        /* input decimation biquad state */
    float    out_l_bq_state[4];     /* output Left upsampling biquad state */
    float    out_r_bq_state[4];     /* output Right upsampling biquad state */

    /* Dattorro / Beads scalar states */
    float    lp_in;                 /* input bandwidth 1-pole lowpass state */
    float    damp1;                 /* Branch A loop damping 1-pole LP state */
    float    damp2;                 /* Branch B loop damping 1-pole LP state */
    float    tank_l;                /* Branch A figure-8 feedback output */
    float    tank_r;                /* Branch B figure-8 feedback output */
    float    dc_l;                  /* Branch A feedback DC blocker state */
    float    dc_r;                  /* Branch B feedback DC blocker state */

    /* Quadrature tank LFOs (sin/cos state) */
    float    lfo1_s, lfo1_c;
    float    lfo2_s, lfo2_c;

    /* Delay buffer write indices */
    uint16_t p_ap1,  p_ap2,  p_ap3,  p_ap4;
    uint16_t p_dap1, p_dap2, p_dap3, p_dap4;
    uint16_t p_del1, p_del2, p_del3, p_del4;

    /* Control parameters (derived from SPACE OUT amount + Quality Mode) */
    uint8_t  quality;               /* vm_reverb_quality_t (0..3) */
    uint8_t  catch_locked;          /* standalone knob catch flag */
    uint16_t catch_target;          /* standalone knob catch target (10-bit) */
    int8_t   catch_side;            /* standalone knob catch direction */
    uint8_t  reserved[3];
    int32_t  last_raw_param;        /* cached raw (u10 << 22) | quality */
    float    amount;                /* normalized SPACE OUT amount (0..1) */
    float    krt;                   /* decay feedback gain (0.35..0.95) */
    float    diff1;                 /* diffuser 1 & tank mod allpass coeff */
    float    diff2;                 /* diffuser 2 & tank allpass coeff */
    float    in_lp;                 /* input bandwidth LP coeff */
    float    damp_c;                /* tank loop damping LP coeff */
    float    tank_sat;              /* tank harmonic saturation amount */
    float    mod_amp;               /* LFO excursion in samples */
    float    stereo_width;          /* Mid/Side stereo width (0..1) */
    float    wet_target;            /* target wet gain * 0.01 */
    float    wet_gain;              /* smoothed wet gain (0..1) */
    float    dry_gain;              /* dry gain (1 - wet_gain) */

    /* 12 Dattorro delay buffers (7,896 floats = 31,584 bytes) */
    float    ap1[VM_RVB_AP1_LEN];
    float    ap2[VM_RVB_AP2_LEN];
    float    ap3[VM_RVB_AP3_LEN];
    float    ap4[VM_RVB_AP4_LEN];
    float    dap1[VM_RVB_DAP1_LEN];
    float    del1[VM_RVB_DEL1_LEN];
    float    dap2[VM_RVB_DAP2_LEN];
    float    del2[VM_RVB_DEL2_LEN];
    float    dap3[VM_RVB_DAP3_LEN];
    float    del3[VM_RVB_DEL3_LEN];
    float    dap4[VM_RVB_DAP4_LEN];
    float    del4[VM_RVB_DEL4_LEN];
} vm_reverb_t;

/* Initialize Beads/Dattorro reverb state and clear delay lines (FUN_08015dc4). */
void vm_reverb_init(vm_reverb_t *r);

/* Set Beads Quality Mode (0=Hi-Fi, 1=Clouds, 2=Tape, 3=Cassette). */
void vm_reverb_set_quality(vm_reverb_t *r, uint8_t quality);

/* Set SPACE OUT reverb amount from normalized float in [0.0f, 1.0f]. */
void vm_reverb_set_amount(vm_reverb_t *r, float amount);

/* Set SPACE OUT reverb amount from raw Volca param (u10 << 22, FUN_08016652). */
void vm_reverb_set_param(vm_reverb_t *r, int32_t raw_param);

/* Update block-rate wet/dry smoothing and quality mode sync (FUN_08015f44). */
void vm_reverb_update_block(vm_reverb_t *r);

/*
 * Process a block of mono 32-bit signed PCM input into interleaved stereo 32-bit PCM output.
 *   out_stereo : output buffer of length (2 * n_in) int32_t words [L0, R0, L1, R1, ...]
 *   in_mono    : input buffer of length n_in int32_t words (must be even; firmware uses n_in = 16)
 *   n_in       : number of mono input samples
 * Matches FUN_08016040.
 */
void vm_reverb_process(vm_reverb_t *r, int32_t *out_stereo, const int32_t *in_mono, int n_in);

/*
 * Convenience float wrapper for standalone C/C++ audio apps:
 * Processes n_frames mono float samples in [-1.0f, 1.0f] into stereo float [L0, R0, L1, R1, ...].
 * n_frames must be even.
 */
void vm_reverb_process_f32(vm_reverb_t *r, float *out_stereo, const float *in_mono, int n_frames);

#ifdef __cplusplus
}
#endif

#endif /* VM_REVERB_H */
