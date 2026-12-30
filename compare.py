#!/usr/bin/env python3
"""Compare out/TCPIRC.DLL with the original, extracted afresh from the distribution archive.

    python3 -I compare.py      exit status 0 only when the files are byte-identical
"""
import hashlib
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE / 'tools')]
from build import OUT, REF, distribution    # noqa: E402
from lines import records                   # noqa: E402
from ne import NE                           # noqa: E402

SHA256 = '0aa9ec857c5a5e7015891b6d6c1f1abcf31e9f76a0a60e0d804fead2a7d993b2'


def relocations(image, segment):
    return sorted((r['off'], r['type'], r['add'], str(r['target'])) for r in image.rels if r['seg'] == segment)


def main():
    REF.mkdir(exist_ok=True)
    ref, new = REF / 'TCPIRC.DLL', OUT / 'TCPIRC.DLL'
    ref.write_bytes(distribution('TCPIRC.DLL'))
    a, b = ref.read_bytes(), new.read_bytes()
    if hashlib.sha256(a).hexdigest() != SHA256:
        raise SystemExit('the archive holds another TCPIRC.DLL')
    for label, data in (('original', a), ('built', b)):
        print(f'{label:9}{len(data):7} bytes  sha256 {hashlib.sha256(data).hexdigest()}')
    A, B = NE(ref), NE(new)
    print('segment  size (original/built)  bytes differing  relocations (original/built)  differing')
    for x, y in zip(A.segs, B.segs):
        p, q = relocations(A, x['n']), relocations(B, y['n'])
        bad = sum(m != n for m, n in zip(x['data'], y['data'])) + abs(x['size'] - y['size'])
        print(f"{x['n']:4}{x['size']:14} /{y['size']:6}{bad:15}{len(p):17} /{len(q):5}{len(set(p) ^ set(q)):21}")
    end = A.segs[0]['start']
    tail = max(s['start'] + s['size'] + (2 + 8 * s['nrel'] if s['nrel'] else 0) for s in A.segs)
    print('headers and NE tables equal:', a[:end] == b[:end])
    print('line records:', len(records(ref)), '/', len(records(new)), 'equal:', records(ref) == records(new))
    print('debug information equal:', a[tail:] == b[tail:], f'({len(a) - tail} bytes)')
    status = subprocess.run(['cmp', '-s', ref, new]).returncode
    print('cmp -s exit status:', status)
    return status


if __name__ == '__main__':
    sys.exit(main())
