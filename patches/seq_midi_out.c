/*
 * Sequencer MIDI out.
 *
 * Stock 1.08 only sends MIDI notes for the touch keyboard. The sequencer step
 * function (0x0801293c) calls fw_set_note(..., send_midi=0) and releases the
 * gate through fw_gate_release() at several places, always guarded by
 * "note_source == sequencer".
 *
 * Hooks (see tools/patch.py):
 *   0x080129c4  bl fw_set_note      -> seq_note_on
 *   0x08012976, 0x08013556, 0x080135d4, 0x08013732, 0x08013b4e, 0x08013c66
 *               bl fw_gate_release  -> seq_gate_release
 */
#include "fw.h"

/* Sequencer starts a note (new step, or legato/tie into the next step). */
void seq_note_on(int oct, int key, int send_midi, uint32_t r3)
{
    (void)send_midi;
    uint8_t old = fw_last_midi_note;

    if (old == 0xFF) {
        /* normal step: gate was released before, plain note on */
        fw_set_note(oct, key, 1, r3);
        return;
    }

    /* legato: compute the new note without transmitting, then send
     * note on (new) before note off (old) so receivers glide/legato. */
    uint8_t en = fw_midi_tx_enable;
    fw_midi_tx_enable = 0;
    fw_set_note(oct, key, 1, r3);
    fw_midi_tx_enable = en;

    uint8_t now = fw_last_midi_note;
    if (now != old) {
        fw_midi_note_on(now);
        fw_midi_note_off(old);
    }
}

/* Sequencer releases its gate (gate time over, rest, stop, ...). */
void seq_gate_release(void)
{
    fw_gate_release();
    uint8_t n = fw_last_midi_note;
    if (n != 0xFF) {
        fw_midi_note_off(n);
        fw_last_midi_note = 0xFF;
    }
}
