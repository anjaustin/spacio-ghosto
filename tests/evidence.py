"""Negative controls for the offline verifiers and disposable build directories."""
import contextlib
import hashlib
import io
import os
import re
import struct
import subprocess
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / "experiments/native"
CELLS = ROOT / "experiments/cellfile"
sys.path[:0] = [str(NATIVE), str(ROOT / "research/ca_routing")]
import check as nets
import gpu

PYTHON = [sys.executable, "-B", "-S"]


class Evidence(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.work = Path(work.name).resolve()

    def test_net_reports(self):
        net = self.work / "two.net"
        net.write_text("ticks 4\ncolumn a 1\ncolumn b 1\nwire a.0 -> b.0 delay 1\ninput a.0 at 0\n")
        self.assertEqual(nets.check(NET, net), ("every-start", []))
        run = nets.said
        layout = run([NET, str(net)]).stdout
        summary = run([NET, "--starts", str(net)]).stdout
        self.assertIn("wire on line 4: delay 1", layout)
        limit = "too many starts to run each one"
        for stage, code, out, err in (
            ("own", 2, "", "parse error"), ("own", 0, "", ""),
            ("layout", 0, "", ""), ("layout", 1, "", ""), ("layout", 2, "", ""),
            ("layout", -9, layout, ""), ("layout", 0, layout.replace("delay", "missing"), ""),
            ("layout", 0, layout + "  wire on line 4: delay 2\n", ""),
            ("layout", 0, layout.replace("delay 1", "delay 2"), ""),
            ("--starts", 2, "", "other error"), ("--starts", 1, "", ""),
            ("--starts", 0, "net ok", ""), ("--line", 2, "", limit),
            ("--starts", 0, summary.replace("runtime-differs 0", "runtime-differs 1"), ""),
            ("--starts", 0, summary.replace("good 4", "good 3 good 4"), ""),
            ("--starts", 0, summary.replace("end rest ", ""), ""),
            ("--starts", 0, summary.replace("ticks 4", "ticks 5"), ""),
            ("--starts", 0, summary.replace("wires 1", "wires 0"), ""),
            ("--starts", 0, summary.replace("safe always", "safe never"), ""),
            ("--starts", 2, "", limit),
            ("own", 1, "", ""), ("every", 2, "", "unsupported"),
            # Counts that cannot all hold, numbers that are not whole, and the two reports
            # telling different stories.
            ("--starts", 0, summary.replace("pulses 4", "pulses 0"), ""),
            ("--starts", 0, summary.replace("refused 0", "refused 4"), ""),
            ("--starts", 0, summary.replace("meeting 0", "meeting 4"), ""),
            ("--starts", 0, summary.replace("cannot-cut 0", "cannot-cut 4"), ""),
            ("--starts", 0, summary.replace("inputs 1", "inputs 0"), ""),
            ("--starts", 0, summary.replace("links 1", "links 2049"), ""),
            ("--starts", 0, summary.replace("links 1", "links 2049").replace("good 4", "good 0"), ""),
            ("--starts", 0, summary.replace("last-tick 1", "last-tick 2"), ""),
            ("--starts", 0, summary.replace("every-start 4", "every-start 5"), ""),
            ("--starts", 0, summary.replace("good 4", "good 4 no-room"), ""),
            ("--starts", 0, summary.replace("good 4", "good 4.8"), ""),
            ("--starts", 0, summary.replace("runtime-differs 0", "runtime-differs 0.5"), ""),
            ("--starts", 0, summary.replace("scalar agrees neon agrees", "scalar agrees neon agrees neon DIFFERS"), ""),
            ("--starts", 0, summary.replace("a state 1", "b state 1"), ""),
            ("--starts", 0, summary.replace("b state 1", "b state 1g"), ""),
            ("--starts", 0, summary.replace("end rest", "end rest end running"), ""),
            ("--starts", 0, summary.replace("a state 1", "a state 0"), ""),
            ("layout", 0, layout.replace("2 parts", "3 parts"), ""),
            ("layout", 0, layout.replace("Switches 1.", "Switches 0."), ""),
            ("layout", 0, layout.replace("north 1", "north 2", 1), ""),
            ("layout", 0, layout.replace("east 0", "east 5", 1), ""),
            ("layout", 0, layout.replace("nothing refused; at rest.", "nothing refused; a wire's pulse fell past the end of the run."), ""),
            ("layout", 0, layout.replace("Timetable found without running it", "Timetable found by running it"), ""),
            ("layout", 0, layout.replace("Ran on the runtime: nothing refused; at rest.\n", ""), ""),
            ("layout", 0, layout.replace("at rest.", "at rest. then refused."), ""),
            ("layout", 0, layout + "  wire on line 5: delay 1 bogus\n", ""),
            ("layout", 0, layout + "  THE RUNTIME DISAGREES WITH THE TOOL. Please report the net.\n", ""),
        ):
            def change(cmd):
                if cmd[0] == NET:
                    step = "layout" if len(cmd) == 2 else cmd[1]
                else:
                    step = "own" if "--own" in cmd else "every"
                calls.append(step)
                if step == stage:
                    return subprocess.CompletedProcess(cmd, code, out, err)
                if step == "--starts" and stage == "--line":
                    return subprocess.CompletedProcess(cmd, 2, "", limit)
                return run(cmd)

            with self.subTest(stage=stage, code=code, out=out), patch.object(nets, "said", change):
                calls = []
                self.assertTrue(nets.check(NET, net)[1])
                self.assertIn(stage, calls)

        required = NATIVE / "nets/one-link-too-many.net"
        result = subprocess.run([*PYTHON, NATIVE / "check.py", "true", required], capture_output=True)
        self.assertEqual(result.returncode, 1)
        self.assertIn(b"gave no result", result.stdout)

    def test_start_counts(self):
        # The first "every-start" is a grid name. Of eight starts, exactly
        # four have the pulse. A loose bound [0,8] would admit five.
        maybe = self.work / "maybe.net"
        maybe.write_text("ticks 4\ncolumn every-start 1\ncolumn b 1\n"
                         "wire every-start.0 -> b.0 delay 1\nmaybe every-start.0 at 0\n")
        cut = self.work / "cuts.net"
        cut.write_text("ticks 4\ncolumn a 2\ninput a.0 at 3\n")
        flip = self.work / "flip.net"
        flip.write_text("ticks 20\ncolumn a 3 start 1\ninput a.0 at 4\nflip a at 6\n")
        wire = self.work / "wire.net"
        wire.write_text("ticks 6\ncolumn a 3 start 1\ncolumn b 1\nwire a.2 -> b.0 delay 2\n"
                        "input a.0 at 0\nflip a at 4\n")
        meet = self.work / "meeting.net"
        meet.write_text("ticks 5\ngrid g 2 2 start 3\ninput g.0 at 0\ninput g.2 at 1\nwire g.3 -> g.0 delay 1\n")
        run = nets.said
        for path, stage, old, new in (
            (maybe, "--starts", "pulses 4", "pulses 5"),
            (cut, "layout", "2 can be cut", "0 can be cut"),
            (cut, "layout", "ended with a pulse inside", "ended with no pulse inside"),
            # A pulse inside at a flip prevents the cut. A pulse in a wire
            # alone prevents a settled flip but can cross the cut.
            (flip, "--starts", "cannot-cut 2", "cannot-cut 0"),
            (wire, "--starts", "cannot-cut 0", "cannot-cut 4"),
            (flip, "--starts", "runtime-differs 0", "runtime-differs 0 unlinked 1"),
            (meet, "--starts", "meeting 2", "meeting 3"),
            (meet, "--starts", "unlinked 2", "unlinked 9"),
            (NATIVE / "nets/every-start-by-running.net", "--starts", "starts 16 good 16", "starts 16 good 15"),
            (NATIVE / "nets/wire-on-input.net", "--starts", "refused 4", "refused 0"),
            (NATIVE / "nets/wire-on-input.net", "--starts", "meeting 0", "meeting 4"),
        ):
            self.assertEqual(nets.check(NET, path), ("every-start", []))

            def change(cmd):
                reply = run(cmd)
                if cmd[0] == NET and ("layout" if len(cmd) == 2 else cmd[1]) == stage:
                    self.assertIn(old, reply.stdout)
                    reply.stdout = reply.stdout.replace(old, new, 1)
                return reply

            with self.subTest(path=path), patch.object(nets, "said", change):
                self.assertTrue(nets.check(NET, path)[1])

    def test_cell_verdicts(self):
        original = min((CELLS / "cells").glob("*.cell"))
        bad = self.work / "bad.cell"
        bad.write_bytes(original.read_bytes()[:-1])
        for paths, code in (([], 2), ([original], 0), ([bad], 1), ([bad, original], 1),
                            ([self.work / "missing", original], 1)):
            result = subprocess.run([*PYTHON, CELLS / "verify.py", *paths], capture_output=True)
            self.assertEqual(result.returncode, code, result.stderr)
            if len(paths) == 2:
                self.assertIn(b"1 of 2 files accepted", result.stdout)
        # The file digest alone cannot vouch for a complete header or a run.
        for payload in (b"SGC1" + bytes(32), b"SGC1" + bytes(12) + hashlib.sha256(b"").digest()):
            bad.write_bytes(payload + hashlib.sha256(payload).digest())
            result = subprocess.run([*PYTHON, CELLS / "verify.py", bad], capture_output=True)
            self.assertEqual(result.returncode, 1)
            self.assertFalse(result.stderr)

        # Two ticks on a single switch, one input bit. Supply the exact
        # outcomes a reader ignoring duplicate drives or ordering would get.
        t0, t1 = struct.pack("<HH", 0, 0), struct.pack("<HH", 1, 0)
        high = b"\x00\x01"
        for fixed, cond, taps, final, verdict in (
            (t0, b"", b"", 1, "accepted"),
            (t0 + t0, b"", b"", 1, "bad drive"),
            (t0, t0 + high, b"", 1, "bad conditional drive"),
            (b"", t1 + high + t0 + high, b"", 0, "bad conditional drive"),
            (b"", t0 + high + t1 + high, b"", 0, "accepted"),
            (b"", b"", t1 + t0, 0, "bad tap"),
        ):
            header = struct.pack("<4sH8BH", b"SGC1", 2, 1, 1, len(fixed)//4, len(cond)//6,
                                 0, 0, 0, len(taps)//4, 1)
            body = header + b"\x01\x01" + fixed + cond + taps + b"\x00"
            payload = body + hashlib.sha256(bytes([0, 0, final]) * 2).digest()
            bad.write_bytes(payload + hashlib.sha256(payload).digest())
            result = subprocess.run([*PYTHON, CELLS / "verify.py", bad], capture_output=True, text=True)
            self.assertIn(f": {verdict},", result.stdout)
            self.assertEqual(result.returncode, int(verdict != "accepted"))

    def test_fractional_walls(self):
        data = subprocess.check_output([WALLS, "dump"], text=True)
        command = [*PYTHON, NATIVE / "walls.py", "check"]
        result = subprocess.run(command, text=True, input=data, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "runs 40 the-same 40\n")
        rows = data.splitlines()
        # The dump is forty distinct runs: ten layouts at each of four settings, each
        # turning forty cells. Forty empty runs, or forty copies of one, are not the dump.
        layouts = {}
        for row in rows:
            head, rest = row.split(" walls", 1)
            walls, rest = rest.split(" changes", 1)
            self.assertEqual(head.split()[0], "16")
            self.assertTrue(1 <= len(walls.split()) <= 256)  # walls on a 16 by 16 grid
            self.assertEqual(len(rest.split(" seen", 1)[0].split()), 40)
            layouts.setdefault(int(head.split()[1]), set()).add(walls)
        self.assertEqual(sorted(layouts), [1, 17, 33, 49])
        self.assertEqual([len(layouts[k]) for k in sorted(layouts)], [10, 10, 10, 10])
        self.assertEqual(len(set(data.splitlines())), 40)
        # Keep all inputs intact in the last two cases to exercise the replay itself.
        for bad in ("", "\n".join(rows[:-1]), (rows[0] + "\n") * 40,
                    "0 0 walls changes seen truth\n" * 40,
                    re.sub(r" changes \d+,\d+", " changes", data, count=1),
                    data.replace(rows[0], rows[0].rsplit(" ", 1)[0]),
                    re.sub(r" seen \d+", " seen 999999", data, count=1)):
            result = subprocess.run(command, text=True, input=bad, capture_output=True)
            self.assertEqual(result.returncode, 1)
            self.assertNotIn("Traceback", result.stderr)

    def test_cell_inventory(self):
        # A missing query8.cell would drop 2,048 of the 2,240 cases.
        files = sorted((CELLS / "cells").glob("*.cell"))
        self.assertEqual([f.name for f in files], sorted(
            [f"gate-a{i}.cell" for i in range(6)] + [f"gate-b{i}.cell" for i in range(10)] +
            ["lesson4.cell", "query4.cell", "query8.cell"]))
        result = subprocess.run([*PYTHON, CELLS / "verify.py", *map(str, files)], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("19 of 19 files accepted, 2240 cases", result.stdout)

    def test_gpu_build_directory(self):
        here = self.work / "research/ca_routing"
        data = here / "physical"
        (data / "parity").mkdir(parents=True)
        (here / "feedback.cl").write_text("fixture")
        link = self.work / "alias"
        link.symlink_to(data, target_is_directory=True)
        with patch.object(gpu, "HERE", here), patch.object(gpu, "DATA", data):
            for args in ([], ["--parity"], ["--directory", str(self.work)],
                         ["--directory", str(link / "build")], ["--directory", str(here / "build")],
                         ["--directory", str(self.work / "RESEARCH/ca_routing/build")]):
                with patch.object(sys, "argv", ["gpu.py", "--build", "false", *args]), \
                     contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as exit:
                    gpu.main()
                self.assertEqual(exit.exception.code, 2)
            self.assertEqual(list(here.rglob("feedback_source.h")), [])
            dest = self.work / "build"
            with self.assertRaises(subprocess.CalledProcessError):
                gpu.build("false", dest)
            self.assertTrue((dest / "feedback_source.h").is_file())

    def test_clean_requires_marker(self):
        env = {k: v for k, v in os.environ.items() if k not in ("MAKEFLAGS", "MAKELEVEL", "BUILD")}
        for name in ("build", "elsewhere"):
            make = ["make", "-s", "-f", ROOT / "Makefile"]
            if name != "build":
                make.append("BUILD=" + name)
            path = self.work / name
            path.mkdir()
            keep = path / "preserve"
            keep.write_text("kept")
            # Make told to ignore errors reports success after the refusal; it must
            # still have removed nothing. So must a forced run, or one that keeps going.
            for flags, code in (([], 2), (["-k"], 2), (["-B"], 2), (["-i"], 0), (["--ignore-errors"], 0), (["-i", "-B"], 0)):
                result = subprocess.run([*make, *flags, "clean"], cwd=self.work, env=env, capture_output=True)
                self.assertEqual(result.returncode, code, result.stderr)
                self.assertIn(b"Nothing was removed", result.stderr)
                self.assertEqual(keep.read_text(), "kept")
            result = subprocess.run([*make, "clean"], cwd=self.work, env=dict(env, MAKEFLAGS="i"), capture_output=True)
            self.assertEqual((result.returncode, keep.read_text()), (0, "kept"))
            # Forced rebuilding must not claim an existing directory.
            subprocess.run([*make, "-B", name], cwd=self.work, env=env, check=True)
            self.assertFalse((path / "made-by-make").exists())
            keep.unlink()
            path.rmdir()
            subprocess.run([*make, name], cwd=self.work, env=env, check=True)
            self.assertTrue((path / "made-by-make").is_file())
            subprocess.run([*make, "clean"], cwd=self.work, env=env, check=True)
            self.assertFalse(path.exists())
            # A dangling link fails -e. It still belongs to the caller.
            path.symlink_to("missing", target_is_directory=True)
            subprocess.run([*make, "-i", "clean"], cwd=self.work, env=env, capture_output=True, check=True)
            self.assertTrue(path.is_symlink())

    def test_kit_docs(self):
        """Build twice. A newer staging copy must never displace a source."""
        sys.path.insert(0, str(ROOT / "tools"))
        import kit_docs
        env = {k: v for k, v in os.environ.items() if k not in ("MAKEFLAGS", "MAKELEVEL", "BUILD")}
        name = "spacio-ghosto-native"
        build = self.work / "kit"
        for cached in (False, True):
            if cached:
                stale = build / name / "src/lanes.c"
                stale.write_text("stale")
                newer = (ROOT / "src/lanes.c").stat().st_mtime + 60
                os.utime(stale, (newer, newer))
            subprocess.run(["make", "-s", "dist", "BUILD=" + str(build), "PYTHON=" + sys.executable],
                           cwd=ROOT, env=env, check=True)
            with tarfile.open(build / (name + ".tar.gz")) as archive:
                kit = {f.name.split("/", 1)[1]: archive.extractfile(f).read() for f in archive if f.isfile()}
            self.assertIn("src/lanes.c", kit)
            self.assertIn("journal/native_grid.md", kit)
            for path, data in kit.items():
                if path not in ("RUNTIME.md", "USAGE.md"):
                    self.assertEqual(data, (ROOT / path).read_bytes(), path)
        for doc in ("RUNTIME.md", "USAGE.md"):
            labels = re.findall(r"\(full checkout: `([^`#]*)(?:#[^`]*)?`\)", kit[doc].decode())
            self.assertTrue(labels)
            for target in labels:
                self.assertNotIn(target, kit)
                self.assertTrue((ROOT / target).exists(), target)
        index = kit["USAGE.md"].decode().split(kit_docs.INDEX)[1].splitlines()
        for doc, data in kit.items():
            if doc.startswith("journal/"):
                for _, url in kit_docs.LINK.findall(data.decode()):
                    target = kit_docs.target_of(doc, url)
                    if target and target not in kit:
                        self.assertTrue((ROOT / target).exists())
                        self.assertIn(f"* `{doc}` → `{target}`", index)
        dangling = self.work / "dangling.md"
        dangling.write_text("[x](nowhere.md)\n")
        with self.assertRaises(ValueError):
            kit_docs.render(str(dangling), set())


if __name__ == "__main__":
    _, NET, WALLS = sys.argv
    unittest.main(argv=sys.argv[:1], verbosity=2)
