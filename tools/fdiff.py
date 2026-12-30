"""Per-function comparison of the module's code segment.

    python3 -I tools/fdiff.py [function|-] [DLL]
"""
import re
import sys
import difflib
import subprocess
import tempfile
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from ne import NE     # noqa: E402

START = re.compile(rb'(\x55\x8b\xec|\xc8..\x00)?(\x56)?(\x57)?\x1e\xb8..\x8e\xd8', re.S)


def names():
    text = (ROOT / 'src/TCPIRC.C').read_text('ascii')
    return re.findall(r'^([a-z][a-z0-9_]*)\((?=[^;{]*\n\{|void\))', text[text.index('\ninit__tcpirc(void)'):], re.M)


def disassemble(data):
    with tempfile.NamedTemporaryFile(suffix='.bin') as f:
        f.write(data)
        f.flush()
        text = subprocess.run(['objdump', '-D', '-z', '-b', 'binary', '-m', 'i8086', '-M', 'intel', f.name],
                              capture_output=True, text=True).stdout
    for line in text.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+)\t?(.*)', line)
        if m:
            yield int(m[1], 16), len(m[2].split()), re.sub(r'\s+', ' ', m[3]).strip()


def functions(path):
    image = NE(path)
    data = image.segs[1]['data']
    strings = image.segs[2]['data']
    rels = {r['off']: r for r in image.rels if r['seg'] == 2}
    starts = sorted({m.start() for m in START.finditer(data)
                     if m.start() == 0 or b'\xcb' in data[max(0, m.start() - 200):m.start()]})
    out = []
    for a, b in zip(starts, starts[1:] + [len(data)]):
        rows = []
        for at, size, text in disassemble(data[a:b]):
            notes = []
            for k in range(a + at, a + at + size):
                if k in rels:
                    t = rels[k]['target']
                    notes.append(f'CODE{starts.index(t[2]) if t[2] in starts else "?"}' if t[:2] == ('int', 2)
                                 else 'DATA' if t[0] == 'int' else f'{t[1]}.{t[2]}')
            m = re.match(r'(j\w+|call|loop) 0x([0-9a-f]+)$', text)
            if m and not notes:
                x = int(m[2], 16)
                if not 0 <= x < b - a:
                    x = (x + a) & 0xffff
                    text = f'{m[1]} F{starts.index(x) if x in starts else "?"}'
                else:
                    text = f'{m[1]} +{x:x}'
            def name(m):
                x = int(m[1], 16)
                if x in starts and x and 'ds:' not in text:
                    return f'F{starts.index(x)}'
                if 0x19ac <= x < len(strings) and re.match(r'(push|mov (ax|dx|bx|si|di),|add)', text):
                    return repr(strings[x:strings.index(0, x)].decode('latin1')) if strings[x:x + 1] != b'0' else '<digits>'
                return m[0]
            text = re.sub(r'\b0x([0-9a-f]+)', name, text)
            rows.append((a + at, text, ' '.join(notes)))
        out.append((a, b, rows))
    return image, out


def key(row):
    return re.sub(r'^(j\w+) \+.*', r'\1', row[1]), row[2]


def differences(x, y):
    return [op for op in difflib.SequenceMatcher(None, [key(r) for r in x], [key(r) for r in y],
                                                 autojunk=False).get_opcodes() if op[0] != 'equal']


if __name__ == '__main__':
    N = names()
    rimg, R = functions(ROOT / 'ref/TCPIRC.DLL')
    bimg, B = functions(sys.argv[2] if len(sys.argv) > 2 else ROOT / 'obj/TCPIRC.DLL')
    if len(sys.argv) > 1 and sys.argv[1] != '-':
        i = N.index(sys.argv[1])
        x, y = R[i][2], B[i][2]
        for tag, a, b, c, d in differences(x, y):
            print('---', tag)
            print('\n'.join([f'  R {r[0]:04x} {r[1]} {r[2]}' for r in x[a:b]] +
                            [f'  B {r[0]:04x} {r[1]} {r[2]}' for r in y[c:d]]))
        same = {}
        for tag, a, b, c, d in difflib.SequenceMatcher(None, [key(r) for r in x], [key(r) for r in y],
                                                       autojunk=False).get_opcodes():
            if tag == 'equal':
                same.update({x[a + k][0] - R[i][0]: y[c + k][0] - B[i][0] for k in range(b - a)})
        rows = {r[0] - B[i][0]: r for r in y}
        for r in x:
            m = re.match(r'j\w+ \+(.*)', r[1])
            if m and r[0] - R[i][0] in same:
                t = rows[same[r[0] - R[i][0]]]
                u, v = int(m[1], 16), int(re.match(r'j\w+ \+(.*)', t[1])[1], 16)
                if same.get(u) != v:
                    back = {q: p for p, q in same.items()}
                    print(f'jump R {r[0]:04x} -> {R[i][0] + u:04x}   B {t[0]:04x} -> {B[i][0] + v:04x}'
                          + (f' (= R {R[i][0] + back[v]:04x})' if v in back else ' (no counterpart)'))
    else:
        print(len(N), len(R), len(B))
        for n, r, b in zip(N, R, B):
            d = sum(max(o[2] - o[1], o[4] - o[3]) for o in differences(r[2], b[2]))
            print(f'{n:12} R {r[0]:04x} {r[1] - r[0]:5}  B {b[0]:04x} {b[1] - b[0]:5}  diff {d}')
        for n in (rimg, bimg):
            print([(s['size'], hex(s['flags']), s['alloc'], s['nrel']) for s in n.segs], n.shift, len(n.b))
