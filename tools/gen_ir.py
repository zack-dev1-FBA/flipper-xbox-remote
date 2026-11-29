#!/usr/bin/env python3
"""Write the fallback .ir remote file from the signal table in xr_signals.c.

Usage: gen_ir.py <xr_signals.c> <output.ir>
"""
import re
import sys

# Extra signals for the .ir file only (not used by the app).
# Power: a code the reference database lists as "Power" for the Xbox. It is
# not a button on the media remote and may switch the console on or off.
EXTRAS = [("Power", 0x2F)]

ROW = re.compile(r'SIG\(\s*(\w+)\s*,\s*"([^"]+)"\s*,\s*0x([0-9A-Fa-f]{2})\s*\)')


def main(src: str, out: str) -> int:
    text = open(src, encoding="utf-8").read()
    rows = [(name, int(code, 16)) for _id, name, code in ROW.findall(text)]
    if not rows:
        print("no SIG(...) rows found in", src, file=sys.stderr)
        return 1
    rows += EXTRAS
    lines = [
        "Filetype: IR signals file",
        "Version: 1",
        "# ",
        "# Xbox media remote (Xbox One, Series X|S)",
        "# Generated from xr_signals.c - same codes as the Xbox Remote app",
        "# ",
    ]
    for name, code in rows:
        lines += [
            f"name: {name}",
            "type: parsed",
            "protocol: NECext",
            "address: 80 D8 00 00",
            f"command: {code:02X} {code ^ 0xFF:02X} 00 00",
            "# ",
        ]
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print(f"wrote {len(rows)} signals to {out}")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(__doc__, file=sys.stderr)
        sys.exit(2)
    sys.exit(main(sys.argv[1], sys.argv[2]))
