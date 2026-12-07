/*
 * Knob / MIDI CC soft takeover.
 *
 * Stock 1.08: a turned knob (FUN_080107a8) and an incoming CC 40-49
 * (FUN_080168a0) both call fw_set_param() for the same parameter, which
 * writes the same PWM control voltage. With a CC stream coming in while the
 * knob is turned, the voltage jumps between the two values on every update
 * -> glitching until the knob stops, after which the CC "locks" the
 * parameter. Patch-cable CV is summed after the PWM in the analog domain and
 * is not affected by this patch.
 *
 * New behaviour per parameter:
 *   - an incoming CC takes the parameter over (as before),
 *   - after that, the knob is ignored until it reaches/crosses the CC value
 *     (soft takeover / pickup), then the knob owns the parameter again,
 *   - while the knob is being turned (and for HOLD_MS after it stops),
 *     incoming CCs for that parameter are ignored.
 *
 * Hooks (tools/patch.py):
 *   0x08010828  bl  fw_set_param -> knob_set_param   (knob scan, params 1..9)
 *   0x080109a6  bl  fw_set_param -> knob_set_param   (knob scan, param 0)
 *   0x080168e0  b.w fw_set_param -> cc_set_param     (CC receive, tail call)
 */
#include "fw.h"

#define NPARAM      10
#define PICKUP_TH   8      /* knob within this distance of CC value -> pickup (10-bit) */
#define MOVE_TH     3      /* knob change that counts as "being turned" (ignores ADC jitter) */
#define HOLD_MS     500
#define HOLD_TICKS  ((uint32_t)(HOLD_MS * FW_TICKS_PER_MS))

struct param_state {
    uint32_t knob_time;    /* last real knob movement */
    uint16_t cc_val;       /* last CC value applied */
    uint16_t knob_val;     /* last knob value seen */
    uint16_t knob_anchor;  /* knob value at last real movement */
    int8_t   side;         /* sign(knob - cc) when the CC took over, 0 = unknown */
    uint8_t  cc_owned;
    uint8_t  knob_valid;
};

/* .bss in unused SRAM (see link.ld); the reset handler zeroes all SRAM */
static struct param_state st[NPARAM];

static int sgn(int x) { return (x > 0) - (x < 0); }
static int iabs(int x) { return x < 0 ? -x : x; }

void cc_set_param(int id, uint32_t val, int send_cc)
{
    if ((unsigned)id < NPARAM) {
        struct param_state *s = &st[id];
        if (!s->cc_owned && s->knob_valid &&
            (uint32_t)(fw_ticks - s->knob_time) < HOLD_TICKS)
            return;                                   /* knob is being turned */
        s->cc_owned = 1;
        s->cc_val = (uint16_t)val;
        s->side = s->knob_valid ? (int8_t)sgn((int)s->knob_val - (int)val) : 0;
    }
    fw_set_param(id, val, send_cc);
}

void knob_set_param(int id, uint32_t val, int send_cc)
{
    if ((unsigned)id < NPARAM) {
        struct param_state *s = &st[id];
        uint32_t now = fw_ticks;

        if (!s->knob_valid) {
            s->knob_valid = 1;
            s->knob_anchor = (uint16_t)val;
            s->knob_time = now - HOLD_TICKS;
        } else if (iabs((int)val - (int)s->knob_anchor) >= MOVE_TH) {
            s->knob_anchor = (uint16_t)val;
            s->knob_time = now;
        }
        s->knob_val = (uint16_t)val;

        if (s->cc_owned) {
            int d = (int)val - (int)s->cc_val;
            if (iabs(d) <= PICKUP_TH || (s->side != 0 && sgn(d) != s->side)) {
                s->cc_owned = 0;                      /* picked up */
            } else {
                if (s->side == 0)
                    s->side = (int8_t)sgn(d);
                return;                               /* not yet: ignore knob */
            }
        }
    }
    fw_set_param(id, val, send_cc);
}
