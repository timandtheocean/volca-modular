#!/usr/bin/env python3
"""
volca modular firmware update WAV <-> binary converter.

Reverse engineered from volcamodular_sys_0108.wav and the bootloader it contains.

Modulation
----------
* 44.1 kHz, 16-bit mono. One bit per full square-ish cycle:
    1 = short cycle (10 samples, 4410 Hz), 0 = long cycle (20 samples, 2205 Hz)
* Idle / leader = continuous 1s.
* A packet is a single 0 start bit followed by bytes, LSB first, no stop bits.

Stream layout
-------------
  leader   10000 x '1'
  header   0 | A9 | 32 bytes header | sum8(header)
  idle     13000 x '1'          (time for flash erase)
  192 x block, each preceded by 700 x '1':
      0 | A9 | 512 data bytes | 55 55 55 | sum8(data)
   or 0 | 4E | b | ~b                      (512 bytes filled with b)
  idle 700
  check    0 | A9 | 192 bytes | sum8
  tail     4000 x '1'

The first marker byte is ignored by the bootloader unless it is 0x4E.

Block 0..63   -> 32 KiB bootloader image (staged in RAM, flashed to 0x08000000)
Block 64..191 -> 64 KiB application, written to flash 0x08010000..0x0801FFFF

The check packet holds 96 little-endian CRC16 values, one per 1 KiB:
32 for the bootloader image then 64 for the application.
CRC: poly 0x8408 (reflected 0x1021), init 0xFFFF, no final xor
(CRC-16/MCRF4XX).
"""
import argparse
import os
import struct
import sys

import numpy as np
from scipy.io import wavfile

SR = 44100
SHORT = np.array([28672, 32767, 32767, 32767, 10752,
                  -28672, -32767, -32767, -32767, -10752], np.int16)
LONG = np.array([28672] + [32767] * 8 + [10752] +
                [-28672] + [-32767] * 8 + [-10752], np.int16)

LEADER, POST_HEADER, GAP, TAIL = 10000, 13000, 700, 4000
N_BLOCKS, BLOCK = 192, 512
BOOT_BLOCKS = 64
BOOT_SIZE, APP_SIZE = BOOT_BLOCKS * BLOCK, (N_BLOCKS - BOOT_BLOCKS) * BLOCK
BOOT_ADDR, APP_ADDR = 0x08000000, 0x08010000


def crc16(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0x8408 if crc & 1 else crc >> 1
    return crc


def crc_table(boot, app):
    out = b''
    for img in (boot, app):
        for i in range(0, len(img), 1024):
            out += struct.pack('<H', crc16(img[i:i + 1024]))
    return out


def sum8(data):
    return sum(data) & 0xFF


# ---------------------------------------------------------------- decoding
def wav_to_bits(path):
    sr, x = wavfile.read(path)
    if x.ndim > 1:
        x = x[:, 0]
    s = np.where(x.astype(np.int32) >= 0, 1, -1)
    ch = np.flatnonzero(np.diff(s)) + 1
    runs = np.diff(np.r_[0, ch, len(x)])
    n = len(runs) // 2
    cyc = runs[0:2 * n:2] + runs[1:2 * n:2]
    thr = 15 * sr / 44100.0
    return (cyc < thr).astype(np.uint8)


class BitReader:
    def __init__(self, bits):
        self.bits = bits
        self.pos = 0

    def sync(self):
        z = np.flatnonzero(self.bits[self.pos:] == 0)
        if not len(z):
            raise EOFError('no more packets')
        self.pos += z[0] + 1

    def read(self, n):
        seg = self.bits[self.pos:self.pos + 8 * n]
        if len(seg) < 8 * n:
            raise EOFError('truncated packet')
        self.pos += 8 * n
        return bytes(((seg.reshape(-1, 8) << np.arange(8)).sum(1)).astype(np.uint8).tolist())


def decode(path, strict=True):
    r = BitReader(wav_to_bits(path))
    errors = []

    r.sync()
    r.read(1)
    header = r.read(32)
    if r.read(1)[0] != sum8(header):
        errors.append('header checksum mismatch')

    blocks, kinds = [], []
    for i in range(N_BLOCKS):
        r.sync()
        marker = r.read(1)[0]
        if marker == 0x4E:
            b, nb = r.read(2)
            if b != (~nb & 0xFF):
                errors.append(f'block {i}: bad fill packet')
            blocks.append(bytes([b]) * BLOCK)
            kinds.append('fill')
        else:
            data = r.read(BLOCK)
            pad = r.read(3)
            cs = r.read(1)[0]
            if cs != sum8(data):
                errors.append(f'block {i}: checksum mismatch')
            if pad != b'\x55\x55\x55':
                errors.append(f'block {i}: unexpected pad {pad.hex()}')
            blocks.append(data)
            kinds.append('data')

    r.sync()
    r.read(1)
    check = r.read(192)
    if r.read(1)[0] != sum8(check):
        errors.append('check packet checksum mismatch')

    img = b''.join(blocks)
    boot, app = img[:BOOT_SIZE], img[BOOT_SIZE:]
    if crc_table(boot, app) != check:
        errors.append('CRC16 table mismatch')
    if errors and strict:
        raise ValueError('; '.join(errors))
    return header, boot, app, check, kinds, errors


# ---------------------------------------------------------------- encoding
def pkt_bits(payload):
    """start bit + bytes LSB first."""
    arr = np.frombuffer(payload, np.uint8)
    bits = ((arr[:, None] >> np.arange(8)) & 1).astype(np.uint8).ravel()
    return np.r_[np.zeros(1, np.uint8), bits]


def ones(n):
    return np.ones(n, np.uint8)


def encode_bits(header, boot, app):
    assert len(header) == 32 and len(boot) == BOOT_SIZE and len(app) == APP_SIZE
    parts = [ones(LEADER), pkt_bits(b'\xA9' + header + bytes([sum8(header)])),
             ones(POST_HEADER)]
    img = boot + app
    for i in range(N_BLOCKS):
        blk = img[i * BLOCK:(i + 1) * BLOCK]
        if i:
            parts.append(ones(GAP))
        if blk.count(blk[0]) == BLOCK:
            parts.append(pkt_bits(bytes([0x4E, blk[0], ~blk[0] & 0xFF])))
        else:
            parts.append(pkt_bits(b'\xA9' + blk + b'\x55\x55\x55' + bytes([sum8(blk)])))
    check = crc_table(boot, app)
    parts += [ones(GAP), pkt_bits(b'\xA9' + check + bytes([sum8(check)])), ones(TAIL)]
    return np.concatenate(parts)


def bits_to_samples(bits):
    lens = np.where(bits == 1, len(SHORT), len(LONG))
    out = np.empty(lens.sum(), np.int16)
    starts = np.r_[0, np.cumsum(lens)[:-1]]
    for val, tpl in ((1, SHORT), (0, LONG)):
        st = starts[bits == val]
        idx = st[:, None] + np.arange(len(tpl))
        out[idx] = tpl
    return out


def encode(header, boot, app, path):
    wavfile.write(path, SR, bits_to_samples(encode_bits(header, boot, app)))


# ---------------------------------------------------------------- CLI
def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    d = sub.add_parser('decode', help='WAV -> header.bin, boot.bin, app.bin, full.bin')
    d.add_argument('wav')
    d.add_argument('outdir')
    e = sub.add_parser('encode', help='header.bin + boot.bin + app.bin -> WAV')
    e.add_argument('indir')
    e.add_argument('wav')
    a = sub.add_parser('info', help='verify and describe a WAV')
    a.add_argument('wav')
    args = ap.parse_args()

    if args.cmd in ('decode', 'info'):
        header, boot, app, check, kinds, errors = decode(args.wav, strict=False)
        print(f'header : {header!r}')
        print(f'blocks : {kinds.count("data")} data, {kinds.count("fill")} fill')
        print(f'status : {"OK" if not errors else "; ".join(errors)}')
        if args.cmd == 'decode':
            os.makedirs(args.outdir, exist_ok=True)
            for name, blob in (('header.bin', header), ('boot.bin', boot),
                               ('app.bin', app), ('crc.bin', check)):
                with open(os.path.join(args.outdir, name), 'wb') as f:
                    f.write(blob)
            # full 128 KiB flash image (0x08000000..0x0801FFFF), gap 0x8000-0xFFFF unknown -> 0xFF
            full = boot + b'\xFF' * (APP_ADDR - BOOT_ADDR - BOOT_SIZE) + app
            with open(os.path.join(args.outdir, 'flash.bin'), 'wb') as f:
                f.write(full)
            print(f'written to {args.outdir}/ (boot.bin @0x{BOOT_ADDR:08X}, app.bin @0x{APP_ADDR:08X}, flash.bin @0x{BOOT_ADDR:08X})')
        sys.exit(1 if errors else 0)

    if args.cmd == 'encode':
        rd = lambda n: open(os.path.join(args.indir, n), 'rb').read()
        header, boot, app = rd('header.bin'), rd('boot.bin'), rd('app.bin')
        encode(header, boot, app, args.wav)
        print(f'wrote {args.wav}')


if __name__ == '__main__':
    main()
