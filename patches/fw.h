/* Firmware 1.08 symbols used by patches. Addresses are Thumb entry points (|1 added in FW_CALL). */
#ifndef FW_H
#define FW_H
#include <stdint.h>

#define FW_FN(addr, ret, args) ((ret (*) args)((addr) | 1u))
#define FW_U8(addr)  (*(volatile uint8_t  *)(addr))
#define FW_U16(addr) (*(volatile uint16_t *)(addr))
#define FW_U32(addr) (*(volatile uint32_t *)(addr))
#define FW_ARR(addr, type) ((volatile type *)(addr))

/* ---- functions ---- */
/* bootloader memcpy & LED helpers */
#define fw_memcpy         FW_FN(0x080004b8, void, (void *dst, const void *src, uint32_t len))
/* bootloader LED control: layer 0=solid, 1=step-play, 2=blink, 3=alt */
#define fw_led_set        FW_FN(0x080013c8, void, (int layer, uint32_t led, int on))
#define fw_led_set_mask   FW_FN(0x08001414, void, (int layer, uint32_t unused, uint16_t mask))
#define fw_led_flash      FW_FN(0x08001424, void, (uint32_t led, int count))
/* UI modal stack & button helpers */
#define fw_view_push      FW_FN(0x08010c60, int,  (int view))
#define fw_view_pop       FW_FN(0x08010cb0, void, (int view))
#define fw_close_modals   FW_FN(0x08010d48, void, (void))
#define fw_mem_btn        FW_FN(0x08010e00, void, (int press, int cancel))
#define fw_func_step_btn  FW_FN(0x080111bc, void, (uint32_t mask))
/* pre-step sequencer housekeeping called at 0x08013860 */
#define fw_pre_step_hook  FW_FN(0x080115e4, void, (void))
#define fw_gate_release   FW_FN(0x08011684, void, (void))       /* envelope/gate release */
#define fw_gate_trigger   FW_FN(0x080116d8, void, (void))       /* envelope/gate trigger */
#define fw_write_step     FW_FN(0x0801261c, void, (void))       /* record current key into step */
#define fw_update_mem_led FW_FN(0x08012790, void, (int mode))   /* MEMORY / WRITE LED display */
/* compute pitch for (octave, key) and output it; send_midi!=0 -> MIDI note on, stores note in last_midi_note */
#define fw_set_note       FW_FN(0x080127f0, void, (int oct, int key, int send_midi, uint32_t r3))
#define fw_update_vco2    FW_FN(0x080128fc, void, (int mod_only))
#define fw_play_step      FW_FN(0x0801293c, void, (void))       /* play current sequencer step */
#define fw_init_empty_pat FW_FN(0x08012b18, void, (uint32_t pat))
#define fw_view_leds      FW_FN(0x08012b80, void, (uint32_t view))
#define fw_clear_all      FW_FN(0x08012f68, void, (void))
#define fw_active_tap     FW_FN(0x080130c8, void, (uint32_t mask))
#define fw_toggle_rec     FW_FN(0x0801346c, void, (void))
#define fw_ms_tick        FW_FN(0x08013514, void, (void))       /* 1 ms sequencer/gate tick */
#define fw_step_rec_enter FW_FN(0x08013594, void, (void))
#define fw_step_rec_exit  FW_FN(0x080135c4, void, (void))
#define fw_step_rec_adv   FW_FN(0x080135f4, void, (int play_or_tie))
#define fw_kbd_release    FW_FN(0x0801368c, void, (void))       /* release held touch keyboard */
#define fw_load_pattern   FW_FN(0x08013768, void, (uint32_t pat))
#define fw_save_pattern   FW_FN(0x08013d68, void, (uint32_t pat))
#define fw_motion_stop    FW_FN(0x080142d8, void, (void))       /* clear active motion recording */
#define fw_motion_end     FW_FN(0x080142fc, int,  (int prev_step, uint32_t cur_step, int rev))
#define fw_motion_restore FW_FN(0x080143b0, void, (void))       /* restore knob params from motion */
#define fw_motion_interp  FW_FN(0x08014230, void, (void))       /* per-subtick motion interpolation */
#define fw_midi_note_on   FW_FN(0x08016860, void, (uint32_t note)) /* 9n note 7F, honours TX enable */
#define fw_midi_note_off  FW_FN(0x08016880, void, (uint32_t note)) /* 8n note 00, honours TX enable */
#define fw_midi_rx_cc     FW_FN(0x080168a0, void, (int ch, uint32_t cc, uint32_t val))
#define fw_midi_rx_note_on  FW_FN(0x080168ee, void, (int ch, int note, uint32_t vel))
#define fw_midi_rx_note_off FW_FN(0x0801690c, void, (int ch, uint32_t note))
#define fw_midi_tx_byte   FW_FN(0x080169fc, void, (uint32_t b))
#define fw_midi_rx_pop    FW_FN(0x08016aaa, uint32_t, (void))      /* 0xFF if RX ring empty */
#define fw_glob_load      FW_FN(0x080176c0, void, (void))          /* load GLOB from active flash sector */
#define fw_midi_ch_get    FW_FN(0x08017838, uint32_t, (void))      /* saved MIDI ch / Device ID (0..15) */
#define fw_glob_save_prep FW_FN(0x080178c0, void, (void *buf))     /* prepare 16 KiB SVDHEAD save buffer */
#define fw_note_on_src    FW_FN(0x080129ec, void, (int oct, int key, uint32_t src))
/* set panel parameter id (0..9) to a 10-bit value; send_cc!=0 -> transmit CC, also motion-records */
#define fw_set_param      FW_FN(0x080140d8, void, (int id, uint32_t val, int send_cc))
/* xorshift128 PRNG: range==0 -> full 32-bit, range>0 -> [0, range-1] */
#define fw_rand           FW_FN(0x08014504, uint32_t, (uint32_t range))

/* ---- variables ---- */
#define fw_pat_slots      ((uint8_t *)0x20008000)  /* 16 x 0x300-byte pattern RAM slots */
#define fw_cur_pat_buf    ((uint8_t *)0x2000e0c4)  /* active 0x300-byte pattern buffer */
#define FW_PAT_SIZE       0x300u

#define fw_hw_btns        FW_U8(0x2000d16e)  /* debounced live buttons: 0x10 PLAY, 0x20 REC, 0x40 MEM, 0x80 FUNC */
#define fw_btn_held       FW_U8(0x2000d20c)  /* bit 7 (0x80) = FUNC held, bit 6 (0x40) = MEMORY held */
#define fw_ui_view        FW_U8(0x2000d20d)  /* active UI view code (0=norm, 0x13=FUNC, 0x14=MEM, 0x26=ACT) */
#define fw_func_leds      FW_U16(0x2000d21c) /* FUNC-view step LED mask (bit 10=BOUNCE, bit 11=STOCH) */
#define fw_touch_held     FW_U16(0x2000d222) /* live 16-bit bitmask of currently held step strip keys */
#define fw_clk_state      FW_U8(0x2000d243)  /* 0=internal, 1=locking, 2=external MIDI clock locked */
#define fw_cur_step       FW_U8(0x2000d363)  /* current playback step (0..15) */
#define fw_step_rec       FW_U8(0x2000d365)  /* !=0 when in step-recording mode */
#define fw_bounce_dir     FW_U8(0x2000d366)  /* 0=forward (+1), 1=reverse (-1) */
#define fw_prev_step      FW_U8(0x2000d367)  /* previous step for ties (0xFF = none) */
#define fw_chain_mask     FW_U16(0x2000d372) /* 16-bit pattern chain mask (0 = single pattern) */
#define fw_cur_pat        FW_U8(0x2000d374)  /* currently loaded pattern slot (0..15) */
#define fw_pending_pat    FW_U8(0x2000d375)  /* pending pattern switch (0xFF = none) */
#define fw_scale_lens     FW_ARR(0x2000d377, uint8_t)  /* notes per octave per scale (14 entries) */
#define fw_scale_offs     FW_ARR(0x2000d385, uint8_t)  /* offset into fw_scale_notes (14 entries) */
#define fw_last_midi_note FW_U8(0x2000d39a)  /* 0xFF = none */
#define fw_note_source    FW_U8(0x2000d3a8)  /* 0 none, 1 sequencer, 0x10 MIDI in, 0x11 keyboard */
#define fw_rec_armed      FW_U8(0x2000d3ad)  /* !=0 when live REC is armed/active */
#define fw_playing        FW_U8(0x2000d3af)  /* !=0 when sequencer is playing */
#define fw_subtick        FW_U8(0x2000d3b0)  /* sub-step clock tick counter (0..fw_step_len-1) */
#define fw_ui_led_view    FW_U8(0x2000d3b6)  /* cached view code inside FUN_08012b80 */
#define fw_motion_step    FW_U8(0x2000d3b7)  /* linear/motion step counter (0..15) */
#define fw_stoch_th0      FW_U8(0x2000d3ba)  /* stochastic cumulative thresholds (0..255) */
#define fw_stoch_th1      FW_U8(0x2000d3bb)
#define fw_stoch_th2      FW_U8(0x2000d3bc)
#define fw_seq_first_step FW_U8(0x2000d3fd)  /* !=0 on very first step after PLAY */
#define fw_step_len       FW_U8(0x2000d400)  /* sub-ticks per step (stock = 72 = 0x48) */
#define fw_chain_first    FW_U8(0x2000d401)  /* first pattern slot in chain */
#define fw_dirty_flash    FW_U16(0x2000d404) /* bitmask of pattern slots to persist on power-off */
#define fw_motion_base    ((volatile uint8_t *)0x2000d40c) /* 10 x 0x24-byte motion param structs */
#define fw_param_val(id)  FW_U32(0x2000d410u + (uint32_t)(id) * 0x24u) /* live 10-bit param value */
#define fw_motion_steps   FW_U16(0x2000d574) /* bitmask of steps where motion recording started */
#define fw_space_knob     FW_U16(0x2000d57a) /* live 10-bit SPACE OUT knob value (0..1023) */
#define fw_space_cv       FW_U16(0x2000d57c) /* live 10-bit SPACE OUT CV input (0..1023) */
#define fw_midi_rx_clk    FW_U8(0x2000d631)
#define fw_midi_rx_note   FW_U8(0x2000d632)
#define fw_midi_tx_enable FW_U8(0x2000d633)
#define fw_glob_valid     FW_U8(0x2000de60)  /* !=0 when active SVDHEAD flash sector is valid */
#define fw_glob_sector    FW_U8(0x2000de61)  /* active flash sector index (0 or 1) */
#define fw_opts           (*(volatile uint16_t *)0x2000de62) /* power-on FUNC settings word; bits 8.. = MIDI options */
#define fw_glob_dirty     FW_U8(0x2000de6a)  /* !=0 triggers GLOB sector flash commit on power-off */
#define fw_sector_tbl     ((const uint32_t *)0x0801b6ec)     /* 2-word entries: [idx*2] = flash offset (0x8000/0xC000) */
#define fw_pat_notes      FW_ARR(0x2000e0dc, uint8_t) /* 16 note bytes: bit7=on, 6..4=oct+4, 3..0=key */
/* 4 unused bytes at +0x028..+0x02B (0x2000e0ec..0x2000e0ef, saved to flash per pattern):
 *   +0x028 (0x2000e0ec): Space Out preset (0..15: 0..7=Reverb, 8..15=Delay / Delay+Reverb)
 *   +0x029 (0x2000e0ed): Space Out decay/feedback (0..255, [MEM]+TIME)
 *   +0x02A (0x2000e0ee): Space Out tape drive (0=Clean, 1..255=Mode 4 [TAPE] drive, [MEM]+LPG2)
 *   +0x02B (0x2000e0ef): Space Out flags (bit 0=decay init, bit 1=drive init, bits 4..6=CV target 0..7) */
#define fw_rvb_preset     FW_U8(0x2000e0ec)
#define fw_rvb_decay      FW_U8(0x2000e0ed)
#define fw_rvb_drive      FW_U8(0x2000e0ee)
#define fw_rvb_flags      FW_U8(0x2000e0ef)
#define fw_active_steps   FW_U16(0x2000e0f4) /* 16-bit active-step mask (0 = all active) */
#define fw_ties_fwd       FW_U16(0x2000e0f8) /* forward-direction tie mask */
#define fw_ties_rev       FW_U16(0x2000e0fa) /* reverse-direction tie mask */
#define fw_seq_flags      FW_U16(0x2000e0fc) /* bit 9=GATE, 10=BOUNCE, 11=STOCH, 12=MOTION */
#define fw_scale          FW_U8(0x2000e100)  /* current scale index (0..13; 13=Chromatic Reverse) */
#define fw_tonic          FW_U8(0x2000e101)  /* tonic offset (0..11) */
#define fw_motion_data    FW_ARR(0x2000e124, uint8_t) /* active pattern motion data (10*16*4 B) */
/* 28 unused bytes in the 0x300-byte pattern struct (+0x2E0..+0x2FB, saved to flash per pattern):
 *   +0x2E0..+0x2EF (0x2000e3a4): per-step trig prob / A:B condition (0 = 100% always)
 *   +0x2F0..+0x2F3 (0x2000e3b4): custom_seq mode (0..15), mod1 (0..255), mod2 (0..255), flags
 *   +0x2F4..+0x2FB (0x2000e3b8): link_swarm rx, tx, mod1, mod2, target, depth, prog, flags */
#define fw_step_cond      FW_ARR(0x2000e3a4, uint8_t)
#define fw_cs_mode        FW_U8(0x2000e3b4)
#define fw_cs_mod1        FW_U8(0x2000e3b5)
#define fw_cs_mod2        FW_U8(0x2000e3b6)
#define fw_cs_flags       FW_U8(0x2000e3b7)
#define fw_ls_rx          FW_U8(0x2000e3b8)
#define fw_ls_tx          FW_U8(0x2000e3b9)
#define fw_ls_mod1        FW_U8(0x2000e3ba)
#define fw_ls_mod2        FW_U8(0x2000e3bb)
#define fw_ls_target      FW_U8(0x2000e3bc)
#define fw_ls_depth       FW_U8(0x2000e3bd)
#define fw_ls_prog        FW_U8(0x2000e3be)
#define fw_ls_flags       FW_U8(0x2000e3bf)
#define fw_scale_notes    ((const int8_t *)0x0801ac5e)
/* TIM10 half-overflow counter: 1 tick = 32768 / 84 MHz = 0.39 ms */
#define fw_ticks          (*(volatile uint32_t *)0x2000df00)
#define FW_TICKS_PER_MS   2.5634f

/* ---- constants ---- */
#define FW_BTN_FUNC       0x80u
#define FW_BTN_MEM        0x40u
#define FW_BTN_REC        0x20u
#define FW_BTN_PLAY       0x10u
#define FW_SEQ_BOUNCE     0x0400u
#define FW_SEQ_STOCH      0x0800u
#define FW_PARAM_TIME     6
#define FW_PARAM_LPG1     7
#define FW_PARAM_LPG2     8
#define FW_PARAM_SPACE    9

#endif
