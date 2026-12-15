#!/usr/bin/env python3
"""Check scripts/mappings_83.csv against the files of the turboc port.

map_to_83.py renames only the files of the table, and it stops when a source of
base/Makefile has no row, so every new file of the port needs one.  This
script finds, in the files that git tracks (and the new ones it does not
ignore):

  missing     files of the port without a row (all of them but the host
              scripts of scripts/ and the generated batches of base/)
  stale       rows of files that are not in the port any more (not of ../)
  not 8.3     target paths with a part that is not an 8.3 DOS name
  collision   two files with one target path, in any case
  object      two sources of base/src/main with one object name (the DOS
              build puts every object of the library in one folder)
  path        target folders longer than the DOS limit of 63 characters
              under C:\\VITRAL\\TURBOC

With --add, it appends a row for each missing file: the folders keep the names
that the table gives them, new folders and files get an abbreviation of the
words of their names (the tests of base/src/test end in TE), and a digit
replaces the last character when the name is taken.  Check the new rows: the
names of the table were chosen by hand, and a better abbreviation is welcome.
"""
import argparse
import csv
import re
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True  # scripts/__pycache__ is tracked
sys.path.insert(0, str(Path(__file__).resolve().parent))
from map_to_83 import REGENERATED_FILES, build_node_map, load_mappings  # noqa: E402

NAME_83 = re.compile(r"[A-Za-z0-9_$~-]{1,8}(\.[A-Za-z0-9_$~-]{1,3})?")
WORD = re.compile(r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|\d+")
DOS_ROOT = "C:\\VITRAL\\TURBOC\\"
DOS_PATH_LIMIT = 63
LIBRARY_SOURCES = "base/src/main/"
TESTS = "base/src/test/"


def port_files(port_root: Path):
    """Files of the port that need a row"""
    listed = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "."], cwd=port_root,
                            check=True, capture_output=True, text=True).stdout.split("\n")
    regenerated = {name.upper() for name in REGENERATED_FILES}
    return sorted(rel for rel in listed
                  if rel and not rel.startswith("scripts/") and "/__pycache__/" not in rel
                  and rel.upper() not in regenerated and (port_root / rel).is_file())


def abbreviation(name: str, size: int) -> str:
    """At most size characters of the words of name, the first ones first"""
    words = [w.upper() for w in WORD.findall(name)] or [re.sub(r"[^A-Za-z0-9]", "", name).upper() or "X"]
    if len("".join(words)) <= size:
        return "".join(words)
    words = words[:size]
    taken = [1] * len(words)
    left = size - len(words)
    while left > 0:
        grown = False
        for i, word in enumerate(words):
            if left > 0 and taken[i] < len(word):
                taken[i] += 1
                left -= 1
                grown = True
        if not grown:
            break
    return "".join(word[:n] for word, n in zip(words, taken))


def unique(name: str, taken) -> str:
    if name.upper() not in taken:
        return name
    for digit in range(1, 100):
        suffix = str(digit)
        candidate = name[:8 - len(suffix)] + suffix
        if candidate.upper() not in taken:
            return candidate
    raise RuntimeError(f"No free 8.3 name for {name}")


def stem_and_extension(name: str):
    if "." in name.lstrip("."):
        stem, extension = name.rsplit(".", 1)
        return stem, extension
    return name, ""


def object_stem(target: str) -> str:
    return stem_and_extension(target.rsplit("/", 1)[-1])[0].upper()


def propose(missing, mappings):
    """Rows for the missing files: (old_path, new_path_8_3, old_name, new_name_8_3)"""
    nodes = build_node_map(mappings)
    # Names in use in each target folder, and object names of the library
    used = {}
    for node, target in nodes.items():
        if node:
            folder = target.rsplit("/", 1)[0] if "/" in target else ""
            used.setdefault(folder, set()).add(target.rsplit("/", 1)[-1].upper())
    objects = {object_stem(dst) for src, dst in mappings if src.startswith(LIBRARY_SOURCES)}
    # (target folder, source stem) -> target stem, so that X.h and X.cpp match
    stems = {(dst.rsplit("/", 1)[0] if "/" in dst else "", stem_and_extension(src.rsplit("/", 1)[-1])[0]):
             stem_and_extension(dst.rsplit("/", 1)[-1])[0] for src, dst in mappings}
    rows = []
    for rel in missing:
        parts = rel.split("/")
        target = []
        for depth in range(1, len(parts)):
            folder = "/".join(parts[:depth])
            if folder not in nodes:
                parent = "/".join(target)
                nodes[folder] = (parent + "/" if parent else "") + unique(
                    abbreviation(parts[depth - 1], 8), used.setdefault(parent, set()))
                used[parent].add(nodes[folder].rsplit("/", 1)[-1].upper())
            target = nodes[folder].split("/")
        parent = "/".join(target)
        stem, extension = stem_and_extension(parts[-1])
        key = (parent, stem)
        if key not in stems:
            if rel.startswith(TESTS) and stem.endswith("Test") and len(stem) > 4:
                short = abbreviation(stem[:-4], 6) + "TE"
            else:
                short = abbreviation(stem, 8)
            taken = used.setdefault(parent, set())
            # Folder names and the stems of other files of the folder
            taken = {name.split(".")[0] for name in taken} | (objects if rel.startswith(LIBRARY_SOURCES) else set())
            stems[key] = unique(short, taken)
            if rel.startswith(LIBRARY_SOURCES):
                objects.add(stems[key].upper())
        name = stems[key] + ("." + extension[:3].upper() if extension else "")
        if name.upper() in used.setdefault(parent, set()):
            raise RuntimeError(f"No free 8.3 name for {rel}: {name}")
        used[parent].add(name.upper())
        nodes[rel] = (parent + "/" if parent else "") + name
        rows.append((rel, nodes[rel], parts[-1], name))
    return rows


def check(port_root: Path, mappings):
    findings = []
    files = port_files(port_root)
    mapped = {src for src, _dst in mappings}
    missing = [rel for rel in files if rel not in mapped]
    findings += [f"missing: {rel}" for rel in missing]
    findings += [f"stale: {src}" for src, _dst in mappings
                 if not src.startswith("../") and not (port_root / src).is_file()]
    targets = {}
    objects = {}
    long_folders = set()
    for src, dst in mappings:
        if not all(NAME_83.fullmatch(part) for part in dst.split("/") if part != ".."):
            findings.append(f"not 8.3: {src} -> {dst}")
        key = dst.upper()
        if key in targets and targets[key] != src:
            findings.append(f"collision: {targets[key]} / {src} -> {dst}")
        targets[key] = src
        if src.startswith(LIBRARY_SOURCES) and src.endswith((".cpp", ".c")):
            stem = object_stem(dst)
            if stem in objects:
                findings.append(f"object: {objects[stem]} / {src} -> {stem}.OBJ")
            objects[stem] = src
        if not src.startswith("../"):
            folder = DOS_ROOT + dst.rsplit("/", 1)[0].replace("/", "\\") if "/" in dst else ""
            if len(folder) > DOS_PATH_LIMIT and folder not in long_folders:
                long_folders.add(folder)
                findings.append(f"path: {folder} ({len(folder)} characters)")
    return missing, findings


def main():
    script_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0],
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--csv", default=str(script_dir / "mappings_83.csv"), help="Path to mappings_83.csv")
    parser.add_argument("--add", action="store_true", help="Append a row for each missing file")
    args = parser.parse_args()
    port_root = script_dir.parent
    csv_path = Path(args.csv).resolve()
    mappings = load_mappings(csv_path)
    build_node_map(mappings)  # Consistent folders, same depth
    missing, findings = check(port_root, mappings)
    if args.add and missing:
        rows = propose(missing, mappings)
        with csv_path.open("a", newline="", encoding="utf-8") as f:
            csv.writer(f, lineterminator="\n").writerows(rows)
        for rel, dst, _old, _new in rows:
            print(f"added: {rel} -> {dst}")
        mappings = load_mappings(csv_path)
        build_node_map(mappings)
        missing, findings = check(port_root, mappings)
    for finding in findings:
        print(finding)
    print(f"{len(mappings)} rows, {len(findings)} findings")
    return 1 if findings else 0


if __name__ == "__main__":
    raise SystemExit(main())
