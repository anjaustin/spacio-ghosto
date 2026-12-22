"""Random programs for the red-team check of journal/medium_lane.md, in the
format of lane-programs.txt: grids 3 wide with a lane of 0 to 2 rows, random
lane bits, pulses at boundary sites and links between any sites.

Usage: python3 -B -S experiments/stacking/random_programs.py COUNT SEED
"""
import random
import sys

count, seed = int(sys.argv[1]), int(sys.argv[2])
rng = random.Random(seed)
for index in range(count):
    lanes = rng.randrange(3)
    height = 6 + lanes
    sites = 3 * height
    ports = [i for i in range(sites) if i % 3 == 0 or i < 3]
    used = set()
    drives = []
    for _ in range(rng.randrange(1, 9)):
        slot = (rng.randrange(16), rng.choice(ports))
        if slot not in used:
            used.add(slot)
            drives.append(slot)
    links = []
    for _ in range(rng.randrange(0, 5)):
        t = rng.randrange(0, 20)
        slot = (rng.randrange(t + 1, 24), rng.choice(ports))
        if slot not in used:
            used.add(slot)
            links.append((t, rng.randrange(sites), *slot))
    out = [f"random-{index}", lanes, rng.randrange(1 << 3 * lanes), len(drives)]
    for t, s in drives:
        out += [t, s]
    out.append(len(links))
    for link in links:
        out += link
    print(*out)
