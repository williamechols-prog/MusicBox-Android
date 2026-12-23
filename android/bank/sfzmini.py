"""Tiny SFZ reader: just enough to get sample, key range, root key and velocity range out of the
Karoryfer-style files. Everything else (CC controls, LFOs, filters) is ignored on purpose."""
import os, re

def _strip(line):
    i = line.find('//')
    return line[:i] if i >= 0 else line

def parse(path):
    defines = {}
    regions = []
    ctrl = {'default_path': ''}
    scopes = {'global': {}, 'master': {}, 'group': {}, 'region': {}}
    cur = [None]

    def expand(s):
        for k in sorted(defines, key=len, reverse=True):
            s = s.replace(k, defines[k])
        return s

    def handle(p, depth=0):
        base = os.path.dirname(p)
        with open(p, encoding='utf-8', errors='replace') as f:
            text = f.read()
        for raw in text.splitlines():
            line = _strip(raw).strip()
            if not line:
                continue
            if line.startswith('#define'):
                parts = line.split(None, 2)
                if len(parts) == 3:
                    defines[parts[1]] = parts[2].strip()
                continue
            if line.startswith('#include'):
                m = re.search(r'"([^"]+)"', line)
                if m and depth < 6:
                    inc = os.path.join(base, expand(m.group(1)).replace('\\', '/'))
                    if not os.path.exists(inc):
                        inc = os.path.join(os.path.dirname(path), expand(m.group(1)).replace('\\', '/'))
                    if os.path.exists(inc):
                        handle(inc, depth + 1)
                continue
            line = expand(line)
            # split into tags and opcodes; opcode values may contain spaces only for 'sample'
            pos = 0
            for m in re.finditer(r'<(\w+)>|(\w+)=((?:(?!\s+\w+=|\s*<).)*)', line):
                if m.group(1):
                    tag = m.group(1)
                    if tag == 'region':
                        flush()
                        scopes['region'] = {}
                    elif tag == 'group':
                        flush(); scopes['group'] = {}; scopes['region'] = {}
                    elif tag == 'master':
                        flush(); scopes['master'] = {}; scopes['group'] = {}; scopes['region'] = {}
                    elif tag == 'global':
                        flush(); scopes['global'] = {}; scopes['master'] = {}; scopes['group'] = {}; scopes['region'] = {}
                    cur[0] = tag
                else:
                    k, v = m.group(2), m.group(3).strip()
                    if cur[0] == 'control':
                        ctrl[k] = v
                    elif cur[0] in scopes:
                        scopes[cur[0]][k] = v

    def flush():
        if cur[0] == 'region' and 'sample' in scopes['region']:
            d = {}
            for s in ('global', 'master', 'group', 'region'):
                d.update(scopes[s])
            regions.append(d)

    handle(path)
    flush()
    out = []
    root = os.path.dirname(path)
    for d in regions:
        sp = (ctrl.get('default_path', '') + d['sample']).replace('\\', '/')
        full = os.path.normpath(os.path.join(root, sp))
        if not os.path.exists(full):
            full = os.path.normpath(os.path.join(os.path.dirname(root), sp))
        def num(k, dflt):
            v = d.get(k)
            if v is None: return dflt
            try: return float(v)
            except ValueError: return dflt
        key = d.get('key')
        lo = num('lokey', 0); hi = num('hikey', 127); kc = num('pitch_keycenter', 60)
        if key is not None:
            try: lo = hi = kc = float(key)
            except ValueError: pass
        out.append(dict(path=full, lokey=int(lo), hikey=int(hi), root=int(kc), lovel=int(num('lovel', 0)), hivel=int(num('hivel', 127)),
                        lorand=num('lorand', 0.0), hirand=num('hirand', 1.0), seq=int(num('seq_position', 1)),
                        trigger=d.get('trigger', 'attack'), tune=num('tune', 0), loop=d.get('loop_mode', ''),
                        offset=int(num('offset', 0)), end=int(num('end', 0)), loop_start=int(num('loop_start', 0)), loop_end=int(num('loop_end', 0))))
    return out
