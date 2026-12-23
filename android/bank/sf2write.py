"""Minimal SoundFont 2 writer: mono/stereo-pair 16-bit samples, one instrument per preset, zones with
key/velocity ranges and a few envelope generators. Output is meant for TinySoundFont but follows the SF2 2.01 layout."""
import struct
import numpy as np

G = dict(pan=17, attack=34, hold=35, decay=36, sustain=37, release=38, keyRange=43, velRange=44,
         attenuation=48, coarse=51, fine=52, sampleID=53, sampleModes=54, rootKey=58, instrument=41, exclusive=57)

def tc(seconds):   # seconds -> timecents
    return int(round(1200.0 * np.log2(max(seconds, 0.001))))

def _name(s):
    b = s.encode('ascii', 'replace')[:19]
    return b + b'\0' * (20 - len(b))

def _chunk(cid, data):
    if len(data) & 1: data += b'\0'
    return cid + struct.pack('<I', len(data)) + data

def _list(kind, data):
    return _chunk(b'LIST', kind + data)

class Bank:
    def __init__(self, name='bank', comment=''):
        self.name, self.comment = name, comment
        self.samples = []      # (name, int16 array, rate, root, cents, link, type, loopstart, loopend)
        self.insts = []        # (name, [zones]) zone = (gens list [(op, val)], sampleIndex or None)
        self.presets = []      # (name, bank, program, inst)

    def add_sample(self, name, data, rate, root, cents=0, link=0, stype=1, loop=None):
        self.samples.append((name, np.asarray(data, dtype=np.int16), rate, root, cents, link, stype, loop))
        return len(self.samples) - 1

    def add_instrument(self, name, zones):
        self.insts.append((name, zones)); return len(self.insts) - 1

    def add_preset(self, name, bank, program, inst):
        self.presets.append((name, bank, program, inst))

    def tobytes(self):
        # sample data
        smpl = bytearray(); shdr = bytearray(); pos = 0
        for (n, d, rate, root, cents, link, stype, loop) in self.samples:
            start = pos; end = pos + len(d)
            ls, le = (start + loop[0], start + loop[1]) if loop else (start, start)
            shdr += _name(n) + struct.pack('<IIIIIBbHH', start, end, ls, le, rate, root, cents, link, stype)
            smpl += d.tobytes() + b'\0' * (46 * 2); pos = end + 46
        shdr += _name('EOS') + struct.pack('<IIIIIBbHH', 0, 0, 0, 0, 0, 0, 0, 0, 0)
        # instruments
        inst = bytearray(); ibag = bytearray(); igen = bytearray(); gcount = 0; bcount = 0
        for (n, zones) in self.insts:
            inst += _name(n) + struct.pack('<H', bcount)
            for (gens, sidx) in zones:
                ibag += struct.pack('<HH', gcount, 0); bcount += 1
                order = sorted([g for g in gens], key=lambda g: (g[0] != G['keyRange'], g[0] != G['velRange'], g[0]))
                for op, val in order:
                    if isinstance(val, tuple): igen += struct.pack('<HBB', op, val[0], val[1])
                    else: igen += struct.pack('<Hh', op, val)
                    gcount += 1
                if sidx is not None:
                    igen += struct.pack('<HH', G['sampleID'], sidx); gcount += 1
        inst += _name('EOI') + struct.pack('<H', bcount)
        ibag += struct.pack('<HH', gcount, 0); igen += struct.pack('<HH', 0, 0)
        imod = b'\0' * 10
        # presets: one zone each
        phdr = bytearray(); pbag = bytearray(); pgen = bytearray(); pg = 0
        for i, (n, bank, prog, ii) in enumerate(self.presets):
            phdr += _name(n) + struct.pack('<HHHIII', prog, bank, i, 0, 0, 0)
            pbag += struct.pack('<HH', pg, 0); pgen += struct.pack('<HH', G['instrument'], ii); pg += 1
        phdr += _name('EOP') + struct.pack('<HHHIII', 255, 255, len(self.presets), 0, 0, 0)
        pbag += struct.pack('<HH', pg, 0); pgen += struct.pack('<HH', 0, 0)
        pmod = b'\0' * 10
        info = _chunk(b'ifil', struct.pack('<HH', 2, 1)) + _chunk(b'isng', b'EMU8000\0') + _chunk(b'INAM', self.name.encode() + b'\0') \
             + _chunk(b'ICMT', self.comment.encode() + b'\0')
        pdta = _chunk(b'phdr', bytes(phdr)) + _chunk(b'pbag', bytes(pbag)) + _chunk(b'pmod', pmod) + _chunk(b'pgen', bytes(pgen)) \
             + _chunk(b'inst', bytes(inst)) + _chunk(b'ibag', bytes(ibag)) + _chunk(b'imod', imod) + _chunk(b'igen', bytes(igen)) \
             + _chunk(b'shdr', bytes(shdr))
        body = b'sfbk' + _list(b'INFO', info) + _list(b'sdta', _chunk(b'smpl', bytes(smpl))) + _list(b'pdta', pdta)
        return b'RIFF' + struct.pack('<I', len(body)) + body
