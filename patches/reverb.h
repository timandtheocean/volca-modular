/*
 * Korg Volca Modular "SPACE OUT" — Stereo Delay + Dattorro / Beads Reverb Engine
 *
 * Fits in the Volca Modular's 32 KiB lower SRAM (0x20000000..0x20007FFF) and
 * 2.8 KiB reverb flash slot (.text_reverb at 0x08015CF4).
 *
 * Panel & CV Controls:
 *   - SPACE OUT knob       : Dry/Wet mix & stereo width (CV adds to it in Auto / Dry/Wet modes)
 *   - SPACE OUT CV input   : Configurable target via [MEMORY] + LPG1 (or CC 115, saved per pattern):
 *                              1 = Auto (Default: Dry/Wet + Reverb Decay 1-8 / Delay Time 9-16)
 *                              2 = FX Preset Scan (scans Presets 1-16 from selected base preset)
 *                              3 = Dry/Wet Mix only (stock SPACE CV behavior)
 *                              4 = Reverb Decay / Delay Feedback (dub swells)
 *                              5 = Delay Time (9-16) / Tank Diffusion (1-8)
 *                              6 = Tape Drive / Saturation (Clean -> Mode 4 [TAPE])
 *                              7 = Wet Tone / Damping (open -> dark dub tail)
 *                              8 = Tank Mod Depth & Stereo Width (subtle -> lush chorus)
 *   - [MEMORY] + SPACE OUT : Select Preset 1-16 (shown on Step LEDs 1-16, saved per pattern):
 *                              1-8  = Reverb Presets (Room, Plate, Chamber, Hall, Spring,
 *                                     Clouds, Cathedral, Infinite Tape Cloud)
 *                              9-16 = Delay & Delay->Reverb Presets (Slapback, Stereo Delay,
 *                                     Ping-Pong, Tape Echo, Slap+Plate, Echo+Hall,
 *                                     Ping-Pong+Clouds, Dub Tape Space)
 *   - [MEMORY] + TIME      : Adjust Reverb Decay / Delay Feedback (Step LEDs 1-16 bar)
 *   - [MEMORY] + LPG1      : Select SPACE OUT CV Input Target 1-8 (Step LEDs 1-8)
 *   - [MEMORY] + LPG2      : Adjust Tape Quality Drive (Step LEDs 1-16 bar):
 *                              0 (CCW)  = Clean Mode (no quality DSP: bypasses saturation,
 *                                         input LP & tape warble)
 *                              >0 (CW)  = Mode 4 [TAPE] (warm tape bandwidth, saturation
 *                                         drive & wow/flutter modulation)
 */
#ifndef VM_REVERB_H
#define VM_REVERB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Quality Modes: 0 = Clean (no quality DSP), 1..3 = Mode 4 [TAPE] drive */
typedef enum {
    VM_RVB_Q_CLEAN    = 0, /* Clean: no quality DSP (drive == 0) */
    VM_RVB_Q_HIFI     = 0, /* Alias for backwards compatibility */
    VM_RVB_Q_CLOUDS   = 1,
    VM_RVB_Q_TAPE     = 2, /* Mode 4 [TAPE] saturation + wow/flutter */
    VM_RVB_Q_CASSETTE = 3,
} vm_reverb_quality_t;

/* 16 Space Out Presets (0..7 = Reverb, 8..15 = Delay & Delay->Reverb) */
#define VM_RVB_NUM_PRESETS 16u

/* 8 selectable SPACE OUT CV input destinations ([MEMORY] + LPG1 or CC 115) */
typedef enum {
    VM_RVB_CV_AUTO   = 0, /* Default: Dry/Wet + Reverb Decay (1-8) / Delay Time (9-16) */
    VM_RVB_CV_PRESET = 1, /* Scan through FX Presets 1-16 from base preset */
    VM_RVB_CV_WET    = 2, /* Dry/Wet mix & stereo width only (stock) */
    VM_RVB_CV_DECAY  = 3, /* Reverb Decay (1-8) & Delay Feedback (9-16) */
    VM_RVB_CV_DLY    = 4, /* Delay Time (9-16) / Tank Diffusion (1-8) */
    VM_RVB_CV_DRIVE  = 5, /* Clean -> Mode 4 [TAPE] Drive & Saturation */
    VM_RVB_CV_DAMP   = 6, /* Wet Tone / Loop Damping (bright -> dark dub) */
    VM_RVB_CV_MOD    = 7, /* Tank LFO Modulation Depth & Stereo Width */
} vm_reverb_cv_dst_t;

#define VM_RVB_NUM_CV_DSTS 8u

/* Coprime Dattorro delay line lengths + 2,048-sample circular Delay buffer
 * (7,942 floats = 31,768 B; total struct size < 32 KiB below 0x20008000) */
#define VM_RVB_AP1_LEN    89u
#define VM_RVB_AP2_LEN    73u
#define VM_RVB_AP3_LEN   179u
#define VM_RVB_AP4_LEN   137u
#define VM_RVB_DAP1_LEN  313u
#define VM_RVB_DEL1_LEN 1039u
#define VM_RVB_DAP2_LEN  499u
#define VM_RVB_DEL2_LEN  863u
#define VM_RVB_DAP3_LEN  373u
#define VM_RVB_DEL3_LEN  977u
#define VM_RVB_DAP4_LEN  613u
#define VM_RVB_DEL4_LEN  739u
#define VM_RVB_DLY_LEN  2048u

/*
 * Stereo Delay + Dattorro Reverb DSP state.
 * Placed at 0x20000000 on Volca Modular (fitting entirely below pattern RAM at 0x20008000).
 */
typedef struct vm_reverb {
    /* Input anti-aliasing & wet output 200 Hz HPF + 5 kHz 6 dB/oct LPF states */
    float    in_lp_aa;              /* 48->24 kHz input ~5 kHz anti-aliasing LP state */
    float    wet_hp_l;              /* 200 Hz wet highpass state (Left) */
    float    wet_hp_r;              /* 200 Hz wet highpass state (Right) */
    float    wet_prev_l;            /* previous 24 kHz wet sample for 2x linear interp (Left) */
    float    wet_prev_r;            /* previous 24 kHz wet sample for 2x linear interp (Right) */
    float    wet_lp_l;              /* 5 kHz 6 dB/oct wet lowpass state at 48 kHz (Left) */
    float    wet_lp_r;              /* 5 kHz 6 dB/oct wet lowpass state at 48 kHz (Right) */

    /* Delay + Dattorro scalar states */
    float    lp_in;                 /* input tape bandwidth 1-pole lowpass state */
    float    damp1;                 /* Branch A loop damping 1-pole LP state */
    float    damp2;                 /* Branch B loop damping 1-pole LP state */
    float    tank_l;                /* Branch A figure-8 feedback output */
    float    tank_r;                /* Branch B figure-8 feedback output */
    float    dc_l;                  /* Branch A feedback DC blocker state */
    float    dc_r;                  /* Branch B feedback DC blocker state */
    float    dly_in_prev;           /* previous 24 kHz sample for 12 kHz delay input average */
    float    dly_lp;                /* Delay feedback loop damping LP state */
    float    dly_lp_s1;             /* 1st stage of 2-pole per-sample delay length smoother */
    float    dly_len_smooth;        /* 2nd stage C1-smooth fractional delay length in samples */
    float    dly_prev_l;            /* previous Left delay tap for 12->24 kHz linear interp */
    float    dly_prev_r;            /* previous Right delay tap for 12->24 kHz linear interp */
    float    dly_out_l;             /* Current Left delay tap output */
    float    dly_out_r;             /* Current Right delay tap output */
    float    krt_smooth;            /* Per-sample smoothed reverb feedback gain */

    /* Quadrature tank & tape LFOs (sin/cos state) */
    float    lfo1_s, lfo1_c;
    float    lfo2_s, lfo2_c;

    /* Delay buffer write indices */
    uint16_t p_ap1,  p_ap2,  p_ap3,  p_ap4;
    uint16_t p_dap1, p_dap2, p_dap3, p_dap4;
    uint16_t p_del1, p_del2, p_del3, p_del4;
    uint16_t p_dly;
    uint16_t last_cv_u10;           /* cached 10-bit CV for ADC jitter hysteresis */
    uint8_t  dly_phase;
    uint8_t  preset;                /* active preset (0..15) */

    /* Control parameters */
    uint8_t  quality;               /* 0 = Clean, >0 = Mode 4 [TAPE] */
    uint8_t  cv_dst;                /* SPACE OUT CV target (vm_reverb_cv_dst_t, 0..7) */
    uint8_t  raw_decay;             /* cached per-pattern decay byte (0..255) */
    uint8_t  raw_drive;             /* cached per-pattern drive byte (0..255) */
    uint8_t  catch_locked[4];       /* standalone knob catch flags (TIME, LPG1, LPG2, SPACE) */
    int8_t   catch_side[4];         /* standalone knob catch directions */
    uint16_t catch_target[4];       /* standalone knob catch targets (10-bit) */
    int32_t  last_raw_param;        /* cached raw knob/CV/pattern state key */

    float    amount;                /* normalized SPACE OUT knob Dry/Wet amount (0..1) */
    float    cv;                    /* normalized SPACE OUT CV (0..1 -> Decay or Delay Time) */
    float    decay;                 /* normalized [MEM]+TIME decay/feedback (0..1) */
    float    drive;                 /* normalized [MEM]+LPG2 tape drive (0=Clean, >0=Tape) */
    float    krt;                   /* reverb decay feedback gain (0.30..0.96) */
    float    diff1;                 /* diffuser 1 & tank mod allpass coeff */
    float    diff2;                 /* diffuser 2 & tank allpass coeff */
    float    in_lp;                 /* input bandwidth LP coeff */
    float    damp_c;                /* tank & delay loop damping LP coeff */
    float    tank_sat;              /* Mode 4 [TAPE] harmonic saturation amount (0=Clean) */
    float    mod_amp;               /* LFO excursion in samples */
    float    dly_target;            /* target delay time in 12 kHz samples */
    float    dly_fb;                /* delay feedback gain (0..0.93) */
    float    dly_mix;               /* stereo delay wet gain */
    float    dly_ratio;             /* L tap ratio relative to R tap (0.5=ping-pong, 0.75=dotted) */
    float    dly_to_rvb;            /* delay send into reverb tank */
    float    rvb_in_gain;           /* direct input send into reverb tank */
    float    rvb_wet;               /* reverb tank output level */
    float    stereo_width;          /* Mid/Side stereo width (0..1) */
    float    wet_target;            /* target wet gain * 0.01 */
    float    wet_gain;              /* smoothed wet gain (0..1) */
    float    dry_gain;              /* dry gain (1 - wet_gain) */
    float    in_comp;               /* tank input level compensation for long decay / feedback */
    float    lim_env;               /* wet-path limiter peak envelope */
    float    lim_gain;              /* wet-path limiter smoothed gain (<= 1) */

    /* 12 Dattorro reverb delay buffers + 2,048-float Delay line */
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
    float    dly[VM_RVB_DLY_LEN];
} vm_reverb_t;

/* Initialize Delay + Reverb state and clear delay lines (FUN_08015dc4). */
void vm_reverb_init(vm_reverb_t *r);

/* Select Space Out Preset 0..15 (0..7 = Reverb, 8..15 = Delay & Delay->Reverb). */
void vm_reverb_set_preset(vm_reverb_t *r, uint8_t preset);

/* Set Decay / Feedback from normalized float in [0.0f, 1.0f] ([MEM] + TIME). */
void vm_reverb_set_decay(vm_reverb_t *r, float decay);

/* Set Tape Quality Drive in [0.0f, 1.0f] ([MEM] + LPG2: 0.0f = Clean, >0.0f = Mode 4 [TAPE]). */
void vm_reverb_set_drive(vm_reverb_t *r, float drive);

/* Set SPACE OUT CV modulation in [0.0f, 1.0f] (routed according to cv_dst). */
void vm_reverb_set_cv(vm_reverb_t *r, float cv);

/* Set SPACE OUT CV input target 0..7 ([MEM] + LPG1 or CC 115). */
void vm_reverb_set_cv_dst(vm_reverb_t *r, uint8_t dst);

/* Backwards-compatible quality setter (0 = Clean drive 0, 1..3 = Tape drive). */
void vm_reverb_set_quality(vm_reverb_t *r, uint8_t quality);

/* Set SPACE OUT Dry/Wet amount from normalized float in [0.0f, 1.0f]. */
void vm_reverb_set_amount(vm_reverb_t *r, float amount);

/* Set SPACE OUT parameter from raw Volca param (FUN_08016652). */
void vm_reverb_set_param(vm_reverb_t *r, int32_t raw_param);

/* Update block-rate wet/dry smoothing, delay time slew, and pattern sync (FUN_08015f44). */
void vm_reverb_update_block(vm_reverb_t *r);

/*
 * Process a block of mono 32-bit signed PCM input into interleaved stereo 32-bit PCM output.
 * Matches FUN_08016040.
 */
void vm_reverb_process(vm_reverb_t *r, int32_t *out_stereo, const int32_t *in_mono, int n_in);

/*
 * Convenience float wrapper for standalone C/C++ audio apps.
 */
void vm_reverb_process_f32(vm_reverb_t *r, float *out_stereo, const float *in_mono, int n_frames);

#ifdef __cplusplus
}
#endif

#endif /* VM_REVERB_H */
