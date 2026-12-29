"""Check Lean's declarations, including those produced by elaboration.

The inventory records the theorems with source ranges (including projections
of propositions). Check axiom use even in generated declarations without ranges.
Usage: proof_axioms.py LEAN
"""
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCES = sorted([*(ROOT / "research").glob("ca_*/*.lean"), *(ROOT / "experiments/native").glob("Proof*.lean")])


def inventory():
    """Each paragraph gives a module, namespace and all its named theorems."""
    expected = {}
    for block in Path(__file__).with_name("theorems.txt").read_text().strip().split("\n\n"):
        module, namespace, *names = block.split()
        if module in expected or not names or len(names) != len(set(names)):
            raise ValueError(f"invalid theorem inventory for {module}")
        expected[module] = {namespace + "." + name for name in names}
    return expected


# Compare actual Lean Names before converting any of them to text. Only the
# requested modules are scanned; collectAxioms follows their dependencies.
PROBE = """
import Lean
open Lean
run_cmd do
  let env ← getEnv
  let allowed := [``propext, ``Quot.sound, ``Classical.choice]
  for mod in [WANTED] do
    let some idx := env.getModuleIdx? mod | throwError "missing module {mod}"
    let constants := env.header.moduleData[idx.toNat]!.constants
    let mut names : Array String := #[]
    let mut errors : Array String := #[]
    for c in constants do
      if let .axiomInfo _ := c then
        errors := errors.push s!"declares the axiom {c.name}"
      if let .thmInfo _ := c then
        if (← findDeclarationRanges? c.name).isSome then
          names := names.push c.name.toString
      for ax in (← collectAxioms c.name) do
        unless allowed.contains ax do
          errors := errors.push s!"{c.name} uses {ax}"
    IO.println (Json.mkObj [("module", toJson mod.toString), ("count", toJson constants.size),
                            ("names", toJson names), ("errors", toJson errors)]).compress
"""

CHALLENGES = {
    # name: (declarations, what must be wrong with them; None for a source that must pass)
    "fine_plain": ("theorem t : True := by trivial", None),
    "fine_protected": ("protected theorem t : ∀ p : Prop, p ∨ ¬p := fun p => Classical.em p", None),
    "fine_private": ("private theorem t : 1 + 1 = 2 := by rfl", None),
    "fine_attributed": ("@[simp] theorem t : (1 : Nat) + 0 = 1 := by rfl", None),
    "protected_on_axiom": ("axiom premise : False\nprotected theorem t : False := premise", ".t uses protected_on_axiom.premise"),
    "private_sorry": ("private theorem t : False := by sorry", "sorryAx"),
    "attributed_sorry": ("@[simp] theorem t : False := by sorry", "sorryAx"),
    "unused_axiom": ("axiom premise : False\ntheorem t : True := by trivial", "axiom"),
    "definition_sorry": ("def n : Nat := sorry\ntheorem t : True := by trivial", "sorryAx"),
    "instance_sorry": ("instance : Inhabited Empty := sorry\ntheorem t : True := by trivial", "sorryAx"),
    "opaque_sorry": ("opaque n : Nat := sorry\ntheorem t : True := by trivial", "sorryAx"),
    "extra_theorem": ("theorem s : True := by trivial\ntheorem t : True := by trivial", "inventory"),
    "renamed_theorem": ("theorem other : True := by trivial", "inventory"),
}


def run(lean, *args, **kwargs):
    result = subprocess.run([lean, *args], capture_output=True, text=True, **kwargs)
    if result.returncode or result.stderr:
        raise ValueError(f"Lean failed on {args[-1]}:\n{result.stdout}{result.stderr}")
    return result.stdout


def declarations(lean, where, modules):
    """What the second Lean process reports about the compiled modules, grouped by module."""
    names = ", ".join(f"`{m}" for m in modules)
    source = "".join(f"import {m}\n" for m in modules) + PROBE.replace("WANTED", names)
    output = run(lean, "--stdin", input=source, env=dict(os.environ, LEAN_PATH=str(where)))
    found = [json.loads(line) for line in output.splitlines()]
    if [r["module"] for r in found] != modules:
        raise ValueError("incomplete module report")
    return found


def judge(lean, sources, expected):
    modules = [s.stem for s in sources]
    if sorted(modules) != sorted(expected):
        raise ValueError(f"the inventory does not list exactly these modules: {modules}")
    with tempfile.TemporaryDirectory() as work:
        where = Path(work)
        for s in sources:
            run(lean, f"--root={s.parent}", "-o", str(where / (s.stem + ".olean")), str(s))
        reports = declarations(lean, where, modules)
    for report in reports:
        want = expected[report["module"]]
        got = set(report["names"])
        if got != want:
            report["errors"].append(f"inventory: missing {sorted(want-got)}, extra {sorted(got-want)}")
    return reports


def main(lean):
    reports = judge(lean, SOURCES, inventory())
    for report in reports:
        if report["errors"]:
            raise ValueError(report["module"] + ".lean: " + "; ".join(report["errors"]))
    print(sum(len(r["names"]) for r in reports), "named theorems in", len(reports), "files;",
          sum(r["count"] for r in reports), "declarations checked for axioms", flush=True)

    with tempfile.TemporaryDirectory() as work:
        where = Path(work)
        files = {name: where / (name + ".lean") for name in CHALLENGES}
        for name, (body, _) in CHALLENGES.items():
            files[name].write_text(f"import Std\nnamespace {name}\n{body}\nend {name}\n")
        expected = {m: {m + ".t"} for m in files}
        for name in ("fine_private", "private_sorry"):
            expected[name] = {f"_private.{name}.0.{name}.t"}
        controls = judge(lean, list(files.values()), expected)
    for report in controls:
        name, found = report["module"], report["errors"]
        fault = CHALLENGES[name][1]
        if fault is None:
            if found:
                raise ValueError(f"control {name} was refused: {found}")
        elif not any(fault in f for f in found):
            raise ValueError(f"control {name} with '{fault}' was not refused: {found}")
        print("control", name, "accepted" if fault is None else "refused: " + "; ".join(found), flush=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: proof_axioms.py LEAN")
    try:
        main(sys.argv[1])
    except (OSError, ValueError) as error:
        sys.exit(str(error))
