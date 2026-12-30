"""Line records of the Turbo Debugger information embedded in the DLL.

    python3 -I tools/lines.py [-v]     compare the records of obj/TCPIRC.DLL with the reference
"""
import difflib
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SIGNATURE = b'\xfb\x52'


def records(path):
    """[(source line, code offset)], in the order of the table; all modules."""
    b = Path(path).read_bytes()
    at = b.rindex(SIGNATURE)
    symbols, modules, count, files = (struct.unpack_from('<I', b, at + k)[0] for k in (0x14, 0x1c, 0x28, 0x2c))
    start = at + 0x80 + symbols * 14 + modules * 20 + files * 8
    return [struct.unpack_from('<HH', b, start + 4 * i) for i in range(count)]


if __name__ == '__main__':
    ref, new = records(ROOT / 'ref/TCPIRC.DLL'), records(ROOT / 'obj/TCPIRC.DLL')
    source = (ROOT / 'src/TCPIRC.C').read_text('ascii').splitlines()
    print(len(ref), 'reference records,', len(new), 'built')
    bad = 0
    for tag, a, b, c, d in difflib.SequenceMatcher(None, ref, new, autojunk=False).get_opcodes():
        if tag != 'equal':
            bad += 1
            print('R', ' '.join(f'{n}:{x:04x}' for n, x in ref[a:b]) or '-', '  B',
                  ' '.join(f'{n}:{x:04x}' for n, x in new[c:d]) or '-')
            if '-v' in sys.argv and new[c:d]:
                print('     ', ' | '.join(source[n - 1].strip()[:70] for n, _ in new[c:d][:4] if n <= len(source)))
    print(bad, 'differences')
