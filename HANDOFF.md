# IRC Client for MajorTCP/IP (1996-10-26, DOS): TCPIRC.DLL

Status: `out/TCPIRC.DLL` is byte-identical to the original.

- 116065 bytes, SHA-256 `0aa9ec857c5a5e7015891b6d6c1f1abcf31e9f76a0a60e0d804fead2a7d993b2`
- `python3 -I build.py` deletes `obj/` and `out/`, rebuilds, and runs `compare.py`
- `python3 -I compare.py` extracts the original afresh from the archive; exit 0 only if identical
- Nothing is done to the DLL after TLINK.

## Toolchain

- Borland C++ 4.52 (BCC, TLINK 7.00, IMPLIB 2.0) in DOSBox Staging; no assembler
- Phar Lap 286|DOS-Extender SDK 3.12: `C0PHDLL.OBJ`, `PHAPI.LIB` (not the Worldgroup 3 `C0WGDLL`)
- Worldgroup 2.00 SDK: headers, `GALIMP.LIB`, `GSBLIMP.LIB`
- `TCPLIB.LIB`: made by IMPLIB from Vircom's TCPLIB.DLL 2.00-0 (its own archive)
- BCC: `-2 -P-c -d -mh! -h -Tt -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op -g0 -w- -v`;
  `WG3CMP.C` also has `-zC_TEXT`
- TLINK: `/Twd /s /n /v`, DEF file `PROTMODE`

## Source

- `TCPIRC.C`, `TCPIRC.H`: the module. `WG3CMP.C`: `usroff()`.
- `TCPLIB.H`: the part of the MajorTCP/IP developer header this module needs, reconstructed.
- `LICENSE.H`: a registration number the DLL compares with `bturno`. **Do not publish or commit it.**

The original was linked with `/v`, so 32 KB of Turbo Debugger tables are part of the file and had
to match too. They give the original names (routines, variables, members, locals) and the line of
every statement. Consequences:

- The line of each statement matters. Blank lines, `} else x;` and the few long lines are in the
  original places. After an edit, `python3 -I tools/lines.py -v` shows what moved.
- The dates of the two C files are in the tables; `build.py` sets them (1996-08-28 11:39:48 and
  1996-10-26 21:09:52). They are inputs of the compiler, not a patch.
- Order of the exports follows the order of the prototypes.

Inferred, since they leave no code: comments, `#define` names, and `TRACE()`. The original has a
constant expression statement at lines 1661 and 4049, which only shows as a line record and as a
barrier to tail merging. What it was cannot be known.

`tools/fdiff.py` compares the code function by function.
