#!/usr/bin/env python3
"""Builds the Studio 'premium' SoundFont from free sample libraries.

usage: build_bank.py SRC_DIR OUT.sf2
SRC_DIR holds the unpacked libraries (see fetch_sources.sh):
  salamander/  (Salamander Grand Piano V3, CC BY 3.0, Alexander Holm)
  meatbass/    (Karoryfer Meatbass, CC0)
  growlybass/  (Karoryfer Growlybass, CC0)
Every library is trimmed and converted to 16-bit 44.1 kHz so the bank stays small enough for a phone.
"""
import glob, os, subprocess, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sfzmini
from sf2write import Bank, G, tc

RATE = 44100
NOTE = {'c': 0, 'd': 2, 'e': 4, 'f': 5, 'g': 7, 'a': 9, 'b': 11}
_cache = {}

def load(path, channels):
    key = (path, channels)
    if key in _cache: return _cache[key]
    cmd = ['ffmpeg', '-v', 'error', '-i', path, '-f', 'f32le', '-ac', str(channels), '-ar', str(RATE), '-']
    raw = subprocess.run(cmd, capture_output=True, check=True).stdout
    a = np.frombuffer(raw, dtype=np.float32).reshape(-1, channels).copy()
    return a

def shape(a, seconds, fade):
    n = int(seconds * RATE)
    a = a[:n]
    f = min(int(fade * RATE), len(a))
    if f > 0:
        a[-f:] *= (0.5 * (1 + np.cos(np.linspace(0, np.pi, f))))[:, None]
    # a very short fade-in avoids a click when a sample starts mid-waveform
    k = min(48, len(a))
    a[:k] *= np.linspace(0, 1, k)[:, None]
    return a

def to16(a, gain):
    return np.clip(np.round(a * gain * 32767.0), -32768, 32767).astype(np.int16)

def note_number(name):
    """'c#3' / 'eb1' / 'A0' -> MIDI number with C4 = 60 (Karoryfer and Salamander use this convention)."""
    s = name.lower(); n = NOTE[s[0]]; i = 1
    if s[i] == '#': n += 1; i += 1
    elif s[i] == 'b': n -= 1; i += 1
    return 12 * (int(s[i:]) + 1) + n

def split_ranges(layers, lo=1, hi=127):
    """evenly split velocity range among layer ids."""
    n = len(layers); out = []
    edges = [lo - 1 + round(i * (hi - lo + 1) / n) for i in range(n + 1)]
    for i, l in enumerate(layers): out.append((l, edges[i] + 1, edges[i + 1]))
    return out

def piano(bank, src, layers=((4, 1, 60), (8, 61, 84), (12, 85, 104), (15, 105, 127))):
    sdir = os.path.join(src, 'salamander', 'Samples')
    zones = []
    roots = list(range(21, 109, 3))
    names = ['a', 'c', 'd#', 'f#']
    pairs = [(v, lo_, hi_) for (v, lo_, hi_) in layers]
    tunes = [int(l.split()[2]) for l in open(os.path.join(src, 'salamander', 'Data', 'tune_ret.txt')) if l.startswith('#define')]
    peak = 0.0
    loaded = []
    for r in roots:
        octv = (r - 12) // 12 - 1 + 1
        nm = {0: 'c', 3: 'd#', 6: 'f#', 9: 'a'}[(r % 12)]
        octave = r // 12 - 1
        for (v, vlo, vhi) in pairs:
            fn = os.path.join(sdir, '%s%d' % (nm.upper(), octave) + 'v%d.flac' % v)
            if not os.path.exists(fn): raise SystemExit('missing ' + fn)
            dur = 5.5 if r < 48 else (3.8 if r < 75 else 2.2)
            a = shape(load(fn, 2), dur, dur * 0.35)
            peak = max(peak, float(np.abs(a).max()))
            loaded.append((r, vlo, vhi, v, a, tunes[roots.index(r)]))
    gain = 0.95 / peak
    for (r, vlo, vhi, v, a, tune) in loaded:
        lo = 21 if r == 21 else r - 1
        hi = 108 if r + 1 >= 108 else r + 1
        if r >= 75:   # the top octaves do not need a stereo image: one mono sample halves their size
            m = bank.add_sample('Pf%d_v%d' % (r, v), to16(a.mean(axis=1, keepdims=True), gain), RATE, r, tune, 0, 1)
            zones.append(([(G['keyRange'], (lo, hi)), (G['velRange'], (vlo, vhi)), (G['release'], tc(0.45)), (G['sampleModes'], 0)], m))
            continue
        l = bank.add_sample('Pf%d_v%dL' % (r, v), to16(a[:, 0:1], gain), RATE, r, tune, 0, 4)
        rr = bank.add_sample('Pf%d_v%dR' % (r, v), to16(a[:, 1:2], gain), RATE, r, tune, l, 2)
        bank.samples[l] = bank.samples[l][:5] + (rr,) + bank.samples[l][6:]
        common = [(G['keyRange'], (lo, hi)), (G['velRange'], (vlo, vhi)), (G['release'], tc(0.45)), (G['sampleModes'], 0)]
        zones.append((common + [(G['pan'], -500)], l))
        zones.append((common + [(G['pan'], 500)], rr))
    return bank.add_instrument('Salamander Grand', zones)

def region_set(sfz, trig='attack', drop_softest=False):
    regs = [r for r in sfzmini.parse(sfz) if r['trigger'] == trig and r['lorand'] < 0.01 and r['seq'] == 1]
    if drop_softest:   # the very softest layer is rarely played; the next one then covers its velocities
        lows = sorted(set(r['lovel'] for r in regs))
        if len(lows) > 3:
            regs = [r for r in regs if r['lovel'] != lows[0]]
            for r in regs:
                if r['lovel'] == lows[1]: r['lovel'] = 0
    return regs

def mono_instrument(bank, name, regs, dur_fn, release, vel_layers=None, vel_remap=None, gain_peak=0.95, fade_frac=0.3):
    """regs: parsed SFZ regions (round robin 1). Keeps every velocity layer unless vel_layers limits them."""
    loaded = []; peak = 0.0
    for r in regs:
        a = load(r['path'], 1)
        a = shape(a, dur_fn(r['root']), dur_fn(r['root']) * fade_frac)
        peak = max(peak, float(np.abs(a).max()))
        loaded.append((r, a))
    gain = gain_peak / peak
    zones = []
    lo_all = min(r['lokey'] for r, _ in loaded); hi_all = max(r['hikey'] for r, _ in loaded)
    for (r, a) in loaded:
        if r['lokey'] == lo_all: r['lokey'] = 0          # never leave the ends of the keyboard silent
        if r['hikey'] == hi_all: r['hikey'] = 127
        idx = bank.add_sample('%s%d_%d' % (name[:6], r['root'], r['lovel']), to16(a, gain), RATE, r['root'], int(round(r['tune'])))
        zones.append(([(G['keyRange'], (r['lokey'], r['hikey'])), (G['velRange'], (r['lovel'], r['hivel'])),
                       (G['release'], tc(release)), (G['sampleModes'], 0)], idx))
    return bank.add_instrument(name, zones)

def build(src, out):
    bank = Bank('Chiptune Box Studio Bank',
                'Salamander Grand Piano V3 (Alexander Holm, CC BY 3.0); Karoryfer Meatbass and Growlybass (CC0). Trimmed and converted.')
    presets = []
    presets.append(('Grand Piano', piano(bank, src)))
    mb = glob.glob(os.path.join(src, 'meatbass', '*', 'Programs', 'pizz_three.sfz'))[0]
    presets.append(('Upright Bass', mono_instrument(bank, 'Upright Bass', region_set(mb, drop_softest=True), lambda root: 2.6, 0.22)))
    gb = glob.glob(os.path.join(src, 'growlybass', '*', 'growlybass_clean.sfz'))[0]
    presets.append(('Jazz Bass', mono_instrument(bank, 'Jazz Bass', region_set(gb), lambda root: 2.6, 0.18)))
    for i, (n, ii) in enumerate(presets):
        bank.add_preset(n, 0, i, ii)
    data = bank.tobytes()
    with open(out, 'wb') as f: f.write(data)
    print('wrote %s: %.1f MB, %d samples' % (out, len(data) / 1e6, len(bank.samples)))

if __name__ == '__main__':
    build(sys.argv[1], sys.argv[2])
