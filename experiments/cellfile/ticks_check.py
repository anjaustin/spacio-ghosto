"""Where the accepted header flips of level 2 are: flip each bit of the
16-byte header, restore the file digest, and ask the verifier.

Usage: python3 experiments/cellfile/ticks_check.py CELL_BINARY FILE..."""
import hashlib, os, subprocess, sys, tempfile

cell, files = sys.argv[1], sys.argv[2:]
in_ticks = elsewhere = 0
values = {}
with tempfile.TemporaryDirectory() as d:
    for f in files:
        data = open(f, "rb").read()
        for i in range(128):
            b = bytearray(data)
            b[i // 8] ^= 1 << i % 8
            b[-32:] = hashlib.sha256(bytes(b[:-32])).digest()
            p = os.path.join(d, "x.cell")
            open(p, "wb").write(b)
            if subprocess.run([cell, "verify", p, "neon"], capture_output=True).returncode == 0:
                if 32 <= i < 48:
                    in_ticks += 1
                    t = b[4] | b[5] << 8
                    values[t] = values.get(t, 0) + 1
                else:
                    elsewhere += 1
print(f"accepted header flips: {in_ticks} in the tick count, {elsewhere} elsewhere")
print("tick counts accepted:", dict(sorted(values.items())))
