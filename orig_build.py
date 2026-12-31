#!/usr/bin/env python3
"""Clean rebuild of TCPIRC.DLL (IRC Client for MajorTCP/IP, DOS, 1996-10-26) from src/.

    python3 -I build.py        rebuilds obj/ and out/ from nothing, then compares with the original

BCC 4.52, IMPLIB and TLINK run in DOSBox.  Nothing is done to the DLL after the link.
From the distribution archives the build takes TCPIRC.MSG (message numbers) and Vircom's
TCPLIB.DLL (input of IMPLIB); the original TCPIRC.DLL is read by compare.py only.
"""
import calendar
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, OBJ, OUT, REF = (HERE / name for name in ('src', 'obj', 'out', 'ref'))
MODULES = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Internet & Networking')
ARCHIVE = MODULES / 'IRC Client/IRC Client unknown (1996-10-26) DOS.zip'
TCPLIB = MODULES / 'Vircom Major TCP-IP/TCPLIB - TCPLIB 2.00-0 DOS.zip'

RESEARCH = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research'
MOUNTS = {
    'b': RESEARCH / 'dos-ico/toolchain/BC45',           # Borland C++ 4.52
    'p': RESEARCH / 'dos-ico/toolchain/PHAR312',        # Phar Lap 286|DOS-Extender SDK 3.12
    's': RESEARCH / 'wg200-patches/work/base200/src',   # Worldgroup 2.00 SDK: headers
    'l': RESEARCH / 'wg200-patches/toolchain/WG20DLIB', # Worldgroup 2.00 SDK: import libraries
}
FLAGS = '-2 -P-c -d -mh! -h -Tt -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op -g0 -w- -v'
INCLUDE = r'-IC:\;S:\;B:\INCLUDE;P:\INC'

# BCC writes the date of each source file into the debug information (DOS time: even seconds)
SOURCES = {
    'WG3CMP.C': (1996, 8, 28, 11, 39, 48),
    'TCPIRC.C': (1996, 10, 26, 21, 9, 52),
    'TCPIRC.H': None, 'TCPLIB.H': None, 'LICENSE.H': None,
}
SCRIPT = {
    'TCPIRC.CFG': [FLAGS, INCLUDE],
    'WG3CMP.CFG': [FLAGS + ' -zC_TEXT', INCLUDE],
    'TURBOC.CFG': [''],
    'TLINK.CFG': [''],
    'TCPIRC.DEF': ['PROTMODE'],
    'TCPIRC.LNK': [r'P:\BC4\LIB\C0PHDLL +', 'WG3CMP TCPIRC', 'TCPIRC', 'TCPIRC /m',
                   r'P:\BC4\LIB\PHAPI L:\GALIMP L:\GSBLIMP TCPLIB /Twd /s /n /v', 'TCPIRC'],
    'BUILD.BAT': ['@echo off', r'set PATH=B:\BIN',
                  r'BCC @TCPIRC.CFG .\TCPIRC.C > TCPIRC.LOG', 'if errorlevel 1 goto end',
                  r'BCC @WG3CMP.CFG .\WG3CMP.C > WG3CMP.LOG', 'if errorlevel 1 goto end',
                  'IMPLIB TCPLIB.LIB TCPLIB.DLL > IMPLIB.LOG', 'if errorlevel 1 goto end',
                  'TLINK @TCPIRC.LNK > TLINK.LOG', 'if errorlevel 1 goto end',
                  'echo ok > DONE', ':end'],
}
DOSBOX = ('[sdl]\noutput=surface\n[dosbox]\nmemsize=32\n[cpu]\ncore=normal\ncpu_cycles=max\n'
          '[mixer]\nnosound=true\n')


def distribution(name):
    """A file of the IRC.ZIP inside the distribution archive (imploded: unzip, not zipfile)."""
    with tempfile.TemporaryDirectory() as folder:
        inner = Path(folder) / 'IRC.ZIP'
        with zipfile.ZipFile(ARCHIVE) as outer:
            inner.write_bytes(outer.read('IRC.ZIP'))
        return subprocess.run(['unzip', '-p', inner, name], capture_output=True, check=True).stdout


def crlf(path, lines):
    path.write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def message_numbers(text):
    """The #defines MSGIDX makes: the options and messages of a .MSG file, numbered in order."""
    rows, number, at = [], 0, 0
    while (start := text.find('{', at)) >= 0:
        name = re.search(r'([A-Z][A-Z0-9]*)\s*$', text[at:start])[1]
        if not name.startswith('LEVEL'):
            rows.append(f'#define {name:<8} {number}')
        number += 1
        at = text.index('}', start) + 1
    return rows


def dosbox(command, timeout=300):
    home = OBJ / 'home'
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', TZ='UTC')
    env.pop('DISPLAY', None)
    env.pop('WAYLAND_DISPLAY', None)
    for kind in ('config', 'state', 'cache', 'data'):
        (home / kind).mkdir(parents=True)
        env[f'XDG_{kind.upper()}_HOME'] = str(home / kind)
    (home / 'dosbox.conf').write_text(DOSBOX)
    run = ['timeout', str(timeout), 'dosbox-staging', '-conf', str(home / 'dosbox.conf'), '-noprimaryconf']
    for drive, path in MOUNTS.items():
        run += ['-c', f'mount {drive} "{path}" -ro']
    run += ['-c', f'mount c "{OBJ}"', '-c', 'c:', '-c', command, '-c', 'exit']
    with (OBJ / 'DOSBOX.LOG').open('w') as log:
        return subprocess.run(run, env=env, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT).returncode


def build():
    for folder in (OBJ, OUT):
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir()
    crlf(OBJ / 'IRCMSG.H', message_numbers(distribution('TCPIRC.MSG').decode('latin1')))
    with zipfile.ZipFile(TCPLIB) as z:
        (OBJ / 'TCPLIB.DLL').write_bytes(z.read('TCPLIB/TCPLIB.DLL'))
    for name, date in SOURCES.items():
        crlf(OBJ / name, (SRC / name).read_text('ascii').splitlines())
        if date:
            os.utime(OBJ / name, (calendar.timegm(date),) * 2)
    for name, lines in SCRIPT.items():
        crlf(OBJ / name, lines)
    code = dosbox('call BUILD.BAT')
    for name in ('TCPIRC.LOG', 'WG3CMP.LOG', 'IMPLIB.LOG', 'TLINK.LOG'):
        if (OBJ / name).exists():
            for line in (OBJ / name).read_text('cp437').splitlines():
                if re.match(r'(Error|Fatal|Warning|Undefined)', line):
                    print(line)
    if code or not (OBJ / 'DONE').exists():
        raise SystemExit(f'build failed (dosbox exit {code}); see {OBJ}')
    shutil.copy(OBJ / 'TCPIRC.DLL', OUT / 'TCPIRC.DLL')
    print('built', OUT / 'TCPIRC.DLL')


if __name__ == '__main__':
    build()
    sys.exit(subprocess.run([sys.executable, '-I', str(HERE / 'compare.py')]).returncode)
