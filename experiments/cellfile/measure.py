"""Measurements for journal/cell_file.md.

    python3 measure.py CELL_BINARY

Run from the repository root. Writes out-ref.json, out-time.jsonl,
out-process.json and out-tamper.jsonl beside this file."""
import json, os, statistics, subprocess, sys, time

here = os.path.dirname(os.path.abspath(__file__))
cell = sys.argv[1]
made = [json.loads(l) for l in open(os.path.join(here, "out-make.jsonl"))]
files = [m["file"] for m in made]

# 1. Machine code of the reference functions, from symbol addresses.
obj = os.path.join(os.path.dirname(cell), "cellfile-ref.o")
exe = os.path.join(os.path.dirname(cell), "cellfile-ref")
subprocess.run(["cc", "-O2", "-arch", "arm64", "-c", os.path.join(here, "ref.c"), "-o", obj], check=True)
subprocess.run(["cc", "-O2", "-DREF_MAIN", os.path.join(here, "ref.c"), "-o", exe], check=True)
syms = []
for line in subprocess.run(["nm", "-n", obj], check=True, capture_output=True, text=True).stdout.splitlines():
    addr, kind, name = line.split()
    if kind == "T":
        syms.append((int(addr, 16), name.lstrip("_")))
sizes = {name: syms[i + 1][0] - addr for i, (addr, name) in enumerate(syms[:-1])}
check = subprocess.run([exe], check=True, capture_output=True, text=True).stdout.splitlines()
json.dump({"machine_code_bytes": sizes, "self_check": check}, open(os.path.join(here, "out-ref.json"), "w"), indent=1)

# 2. Verification: both backends accept; time inside the process; time as a process.
with open(os.path.join(here, "out-time.jsonl"), "w") as out:
    for f, m in zip(files, made):
        for backend in ("neon", "scalar"):
            subprocess.run([cell, "verify", f, backend], check=True, capture_output=True)
            loops = "2000" if m["cases"] <= 64 else "200"
            out.write(subprocess.run([cell, "time", f, backend, loops], check=True, capture_output=True, text=True).stdout)

def wall(argv, n=301):
    ts = []
    for _ in range(n):
        t0 = time.perf_counter_ns()
        subprocess.run(argv, stdout=subprocess.DEVNULL, check=True)
        ts.append(time.perf_counter_ns() - t0)
    ts.sort()
    return {"runs": n, "min_us": ts[0] / 1e3, "median_us": statistics.median(ts) / 1e3, "max_us": ts[-1] / 1e3}

process = {"floor: /usr/bin/true": wall(["/usr/bin/true"])}
for f in files:
    process[f] = wall([cell, "verify", f, "neon"])
json.dump(process, open(os.path.join(here, "out-process.json"), "w"), indent=1)

# 3. Tampering.
with open(os.path.join(here, "out-tamper.jsonl"), "w") as out:
    for f in files:
        out.write(subprocess.run([cell, "tamper", f], check=True, capture_output=True, text=True).stdout)
print("done")
