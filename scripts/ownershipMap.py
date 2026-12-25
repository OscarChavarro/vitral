#!/usr/bin/env python3
"""
Writes the ownership map of the C++ port (doc/ownershipMap.md) from the
ownership comments of its sources: for each class, the tag of each pointer
attribute and the future expression that the tag implies (see
doc/rustPreparationPlan.md, sections 2 and 3).

Usage:
  scripts/ownershipMap.py            writes doc/ownershipMap.md
  scripts/ownershipMap.py --check    fails if the document is not up to date

The scanner is heuristic (brace tracking over the source text, no parser).
It ends with code 1 when an attribute that is a pointer has no tag, or when
its name does not agree with its tag (`Ref` for BORROW, ARENA and SHARED).
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = "cpp/base/src/main"
OUTPUT = "doc/ownershipMap.md"
FUTURE = {
    "OWN": "value or `Box`",
    "ARENA": "typed index",
    "SHARED": "`Arc`",
    "BORROW": "`&` / `&mut`",
    "SCRATCH": "workspace value",
}
TAG = re.compile(r"^(OWN|ARENA|SHARED|BORROW|SCRATCH):\s*(.*)$", re.S)
CLASS = re.compile(r"^\s*(?:template\s*<[^{;]*>\s*)?(?:class|struct|union)\s+"
                   r"(?:alignas\([^)]*\)\s*)?(\w+)(?:\s*<[^{;]*>)?(?:\s+final)?\s*(?::[^{;]*)?$", re.S)
MEMBER = re.compile(r"^(?:mutable\s+|static\s+|inline\s+|const\s+|thread_local\s+|volatile\s+)*"
                    r"[\w:]+(?:\s*<.*>)?(?:\s+const)?[\s*&]*(?:const\s+)?\b(\w+)\s*((?:\[[^\]]*\]\s*)*)(?:=.*)?$", re.S)


def blank_strings(text):
    return re.sub(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)\'',
                  lambda m: m.group()[0] + "_" * (len(m.group()) - 2) + m.group()[0], text)


def scan(path):
    """Gives (class, attribute, isPointer, tag, text, line) of each attribute."""
    with open(path, encoding="utf-8", errors="replace") as source:
        text = blank_strings(source.read())
    scopes = []  # name of a class, or None for any other block
    statement, comment, start, line = "", [], 1, 1
    i, n, parens, result = 0, len(text), 0, []
    while i < n:
        c = text[i]
        if text.startswith("///", i):
            end = text.find("\n", i)
            end = n if end < 0 else end
            if not statement.strip():
                comment.append(text[i + 3:end].strip())
            i = end
            continue
        if text.startswith("//", i):
            end = text.find("\n", i)
            i = n if end < 0 else end
            continue
        if text.startswith("/*", i):
            end = text.find("*/", i)
            end = n if end < 0 else end + 2
            line += text.count("\n", i, end)
            i = end
            continue
        if c == "#" and not text[text.rfind("\n", 0, i) + 1:i].strip():
            end = i
            while True:
                end = text.find("\n", end)
                if end < 0 or text[end - 1] != "\\":
                    break
                end += 1
            end = n if end < 0 else end
            line += text.count("\n", i, end)
            i = end
            continue
        if c == "\n":
            line += 1
        if c == "(":
            parens += 1
        elif c == ")":
            parens -= 1
        if c == "{" and parens == 0:
            opened = CLASS.match(statement.strip())
            if not opened and scopes and scopes[-1] and re.search(r"=\s*$|\w\s*$", statement) \
                    and "(" not in statement and not re.search(r"\b(enum|namespace|extern)\b", statement):
                depth = 0  # initializer of an attribute
                while i < n:
                    depth += {"{": 1, "}": -1}.get(text[i], 0)
                    line += text[i] == "\n"
                    i += 1
                    if depth == 0:
                        break
                continue
            scopes.append(opened.group(1) if opened else None)
            statement, comment = "", []
        elif c == "}" and parens == 0:
            if scopes:
                scopes.pop()
            statement, comment = "", []
        elif c == ";" and parens == 0:
            body = statement.strip()
            if scopes and scopes[-1]:
                add(result, [s for s in scopes if s], body, comment, start)
            statement, comment = "", []
        elif c == ":" and re.fullmatch(r"\s*(public|private|protected)\s*", statement):
            statement, comment = "", []
        else:
            if not statement.strip() and not c.isspace():
                start = line
            statement += c
        i += 1
    return result


def add(result, scopes, body, comment, line):
    if re.match(r"(friend|using|typedef|template|enum|class|struct|union|virtual|explicit|operator|return)\b", body):
        return
    function_pointer = re.match(r"[^()]*\(\s*\*+\s*(?:const\s+)?\w+", body)
    if ("(" in body.split("=")[0] and not function_pointer) or not body:
        return
    if function_pointer:
        return  # code, not memory
    member = MEMBER.match(body)
    if not member:
        return
    if member.group(1) == "operator":
        return
    declaration = re.sub(r"\[[^\]]*\]", "[]", body.split("=")[0])
    match = TAG.match(" ".join(comment).strip())
    if not match:
        tags = [k for k, c in enumerate(comment) if TAG.match(c)]
        match = TAG.match(" ".join(comment[tags[-1]:])) if tags else None
    result.append((".".join(scopes), member.group(1), "*" in declaration, match.group(1) if match else None,
                   match.group(2) if match else "", line, declaration))


def main():
    rows, problems = {}, []
    for folder, _, files in os.walk(os.path.join(ROOT, SOURCES)):
        for name in files:
            if not name.endswith((".h", ".txx", ".cpp")):
                continue
            path = os.path.join(folder, name)
            relative = os.path.relpath(path, os.path.join(ROOT, SOURCES)).replace(os.sep, "/")
            for owner, attribute, pointer, tag, text, line, declaration in scan(path):
                if tag is None:
                    if pointer:
                        problems.append(f"{relative}:{line}: `{owner}.{attribute}` has no tag")
                    continue
                is_list = "<" in declaration
                refers = tag in ("BORROW", "ARENA", "SHARED")
                constant = re.search(r"\*\s*const\b", declaration) or attribute.isupper()
                if not is_list and not constant and "has no `Ref`" not in text and refers != attribute.endswith("Ref"):
                    problems.append(f"{relative}:{line}: `{owner}.{attribute}` is {tag}")
                rows.setdefault(relative, []).append((owner, attribute, tag, text, is_list))
    lines = ["# Ownership map of the C++ port", "",
             "<!-- Generated by scripts/ownershipMap.py from the comments of the sources: do not edit by hand -->", "",
             "For each class of `cpp/base/src/main` that has pointers: the tag of each attribute, the expression that it",
             "implies in a future port (see [rustPreparationPlan.md](rustPreparationPlan.md)), and the comment that names the",
             "owner. When the attribute is a list, the tag speaks of its elements. A class that is not here has no pointers.",
             "", "| Tag | Attributes | Future expression |", "|---|---|---|"]
    count = {t: 0 for t in FUTURE}
    for entries in rows.values():
        for entry in entries:
            count[entry[2]] += 1
    lines += [f"| `{t}` | {count[t]} | {FUTURE[t]} |" for t in FUTURE]
    package = None
    for relative in sorted(rows):
        folder = os.path.dirname(relative)
        if folder != package:
            package = folder
            lines += ["", f"## {package}"]
        owners = {}
        for entry in rows[relative]:
            owners.setdefault(entry[0], []).append(entry)
        for owner, entries in owners.items():
            lines += ["", f"### `{owner}` ({os.path.basename(relative)})", "",
                      "| Attribute | Tag | Future expression | Owner and validity |", "|---|---|---|---|"]
            for _, attribute, tag, text, is_list in entries:
                future = f"list of {FUTURE[tag]}" if is_list else FUTURE[tag]
                text = text.replace("|", "\\|")
                lines.append(f"| `{attribute}` | {tag} | {future} | {text} |")
    document = "\n".join(lines) + "\n"
    output = os.path.join(ROOT, OUTPUT)
    print(f"{sum(count.values())} attributes in {len(rows)} files; {len(problems)} problems")
    for problem in problems:
        print("  " + problem)
    if "--check" in sys.argv[1:]:
        current = open(output, encoding="utf-8").read() if os.path.exists(output) else ""
        if current != document:
            print(f"{OUTPUT} is not up to date: run scripts/ownershipMap.py")
            return 1
    else:
        with open(output, "w", encoding="utf-8") as target:
            target.write(document)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
