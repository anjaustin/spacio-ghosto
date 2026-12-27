"""Replay the two pinned Sutherland exports with already installed Lean checkers.

No downloads or builds. See journal/xi_proof.md for provenance and setup.
"""

from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
from subprocess import PIPE, STDOUT, run
from tempfile import TemporaryDirectory


CHALLENGE = "challenge.ndjson"
SOLUTION = "readable-solution.ndjson"
HASHES = {
    CHALLENGE: "20eb99a04b40f6afe1b44931e7ee82b15208542517dc588ace9634acffc41694",
    SOLUTION: "baf221c81749bf4bcbd6cd56238adfb4e8e780c38ef92d6a7ab458d57df36fc1",
    "wrong-line.ndjson": "90d691f2f354aa82512d2a44d33437be68f4ef013084b5507d839e2c911f22c1",
}


def check_digest(path):
    h = sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(2**20), b""):
            h.update(block)
    if h.hexdigest() != HASHES[path.name]:
        raise ValueError(f"unexpected SHA-256 for {path}")
    print(f"{h.hexdigest()}  {path.name}", flush=True)


def change_line(src, dst):
    # These expression IDs refer only to the pinned challenge. In the concluding
    # equality (6114945), replace the real quotient 1/2 by its real numerator 1.
    edge = b'{"app":{"arg":6114944,"fn":747919},"ie":6114945}'
    text = src.read_bytes()
    if text.count(edge) != 1:
        raise ValueError("missing or ambiguous conclusion")
    dst.write_bytes(text.replace(edge, edge.replace(b'6114944', b'335383')))
    check_digest(dst)


def compare(checker, folder, challenge, *, control=False):
    result = run([checker, "--verified", "--jobs=4", "--compare", challenge, SOLUTION],
                 cwd=folder, stdout=PIPE, stderr=STDOUT, text=True)
    if control:
        message = "rejected: axiom riemannHypothesis is not justified by the solution"
        if result.returncode != 1 or message not in result.stdout:
            raise RuntimeError(f"expected a statement mismatch:\n{result.stdout}")
    else:
        if (result.returncode != 0 or "216571 declarations accepted" not in result.stdout
                or "theorem riemannHypothesis justified by the solution" not in result.stdout):
            raise RuntimeError(f"proof comparison failed:\n{result.stdout}")
    for line in result.stdout.splitlines():
        if ": stats:" not in line:
            print(line.split(" t=")[0], flush=True)
    print(f"exit {result.returncode}", flush=True)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("exports", type=Path)
    parser.add_argument("--bin-dir", type=Path, help="checker directory; defaults to PATH")
    args = parser.parse_args()
    root = args.exports.resolve()
    for name in (CHALLENGE, SOLUTION):
        check_digest(root / name)
    tools = ["con-ron", "con-leche"]
    if args.bin_dir:
        tools = [args.bin_dir.resolve() / name for name in tools]
    # Run one kernel at a time to limit peak memory.
    for tool in tools:
        compare(tool, root, CHALLENGE)
    with TemporaryDirectory(dir=root) as scratch:
        wrong = Path(scratch) / "wrong-line.ndjson"
        change_line(root / CHALLENGE, wrong)
        compare(tools[0], root, wrong, control=True)
