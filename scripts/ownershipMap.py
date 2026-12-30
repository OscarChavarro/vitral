#!/usr/bin/env python3
"""
Writes the ownership map of the C++ port (doc/ownershipMap.md) from the
ownership comments of its sources: for each class, the tag of each attribute
that is a pointer or a reference, and its expression in safe Rust (see
doc/agents/rustPreparationPlan.md); and the static mutable state.

Usage:
  scripts/ownershipMap.py            writes doc/ownershipMap.md
  scripts/ownershipMap.py --check    fails if the document is not up to date

The scanner is heuristic (brace tracking over the source text, no parser).
It ends with code 1 when an attribute that is a pointer or a reference has no
tag, or when the name of a pointer does not agree with its tag (`Ref` for
BORROW, ARENA and SHARED). The attributes of the Turbo C++ port are also
checked for a tag, but the document has only those of C++.
"""
import os
import re
import sys
from concurrent.futures import ProcessPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = "cpp/base/src/main"
ALSO_CHECKED = "turboc/base/src/main"
OUTPUT = "doc/ownershipMap.md"
FUTURE = {
    "OWN": "value or `Box`",
    "ARENA": "typed index",
    "SHARED": "`Arc`",
    "BORROW": "see the next table",
    "SCRATCH": "workspace value",
}
# Kinds of BORROW: (name, expression in Rust, meaning)
BORROWS = {
    "text": ("`&str`", "Text: a constant, or characters of the caller"),
    "read": ("`&T`", "Object that is only read, during a call"),
    "write": ("`&mut T`", "Object that can change, during a call"),
    "threads": ("`Mutex`, atomic, or results joined at the end",
                "Object that the threads of a parallel call change: only one could have `&mut`"),
    "identity": ("index or identifier", "Only the address is used, to compare it"),
    "keptRead": ("`&T` or `Rc<T>`", "Object that is only read, kept longer than a call"),
    "keptWrite": ("`Rc<RefCell<T>>`, `Weak` or parameter",
                  "Object that can change, kept longer than a call: `&mut` would block its owner"),
    "own": ("index or accessor", "Part of the same object, or of one that it owns: a reference to itself is not possible"),
    "either": ("`enum` or `Rc<T>`", "Own object or one of the caller, according to the case"),
    "back": ("parameter or `Weak`", "Object that owns this one or has it as a member"),
    "allocator": ("not ported", "Allocator of arrays: `Vec` replaces it"),
}
TAG = re.compile(r"^(OWN|ARENA|SHARED|BORROW|SCRATCH):\s*(.*)$", re.S)
CLASS = re.compile(r"^\s*(?:template\s*<[^{;]*>\s*)?(?:class|struct|union)\s+"
                   r"(?:alignas\([^)]*\)\s*)?(\w+)(?:\s*<[^{;]*>)?(?:\s+final)?\s*(?::[^{;]*)?$", re.S)
MEMBER = re.compile(r"^(?:mutable\s+|static\s+|inline\s+|const\s+|thread_local\s+|volatile\s+)*"
                    r"(?:(?:unsigned|signed|long|short|struct|typename)\s+)*"
                    r"[\w:]+(?:\s*<.*>)?(?:::\w+)*(?:\s+const)?[\s*&]*(?:const\s+)?\b(\w+)\s*((?:\[[^\]]*\]\s*)*)(?:=.*)?$",
                    re.S)


def is_reference(declaration):
    """True for `T &name`; false when the `&` is inside template arguments."""
    depth = 0
    for c in declaration:
        depth += (c == "<") - (c == ">")
        if c == "&" and depth == 0:
            return True
    return False


def borrow_kind(declaration, text, siblings):
    """Kind of a BORROW attribute, from its type and the words of its comment."""
    plain = re.sub(r"\s+", " ", declaration)
    if "ArrayAllocator" in plain:
        return "allocator"
    if re.search(r"\bchar\b", plain) and re.search(r"\bconst\b[^*]*\*", plain) and "unsigned" not in plain:
        return "text"
    named = [name for name in re.findall(r"`(\w+)`", text) if name in siblings]
    if named and re.search(r"`(%s)`,? or\b|\bor `(%s)`" % ("|".join(named), "|".join(named)), text) \
            and re.search(r"caller|application|wrapped|given", text):
        return "either"
    if re.search(r"only (compared|used as a key|to compare)|used only as a key|only its address|never used", text):
        return "identity"
    if re.search(r"(that|which) (owns|holds|has) this|as a member|widget that holds|"
                 r"owns the tree of this|outlives its elements|state of the solve;", text):
        return "back"
    if re.search(r"of this \w+, which owns them|deleted with (this|it\b|them\b)|owned by the (dialog|bod)|"
                 r"(owned by|(button|control|element|elements|camera|light|label|list)s? (of|in)) (the )?`(%s)`"
                 % ("|".join(map(re.escape, siblings)) or "-"), text):
        return "own"
    constant = re.search(r"\bconst\b[^*&]*[*&]", plain) is not None
    if not constant and re.search(r"waits for its workers|joins the thread|shared with the", text):
        return "threads"
    if re.search(r"\bvalid (only )?(during|in\b|until)|waits for (its|the)|"
                 r"until its `run` ends|during the culling", text):
        return "read" if constant else "write"
    return "keptRead" if constant else "keptWrite"


STATIC = re.compile(r"^[ \t]*(?:inline\s+)?static\s+(?!inline\b)(?:thread_local\s+)?"
                    r"((?:(?:unsigned|long|struct)\s+)*[\w:]+(?:\s*<[^;(){}=]*>)?[\s*&]*(?:const\s+)?)\b((?:\w+::)*\w+)\s*((?:\[[^\]]*\]\s*)*)"
                    r"(=[^;]*|\([^;)]*\))?;", re.M)
# Variable of an anonymous namespace: in the sources they start in the first column
LOCAL = re.compile(r"^(?!(?:static|const|constexpr|class|struct|union|enum|using|typedef|template|namespace|extern|return|"
                   r"friend|inline|public|private|protected|void|virtual|explicit|goto|case|delete|else|throw)\b)"
                   r"((?:unsigned\s+|thread_local\s+)*[\w:]+(?:\s*<[^;(){}=]*>)?[\s*&]+)(\w+)\s*((?:\[[^\]]*\]\s*)*)"
                   r"(=[^;]*|\([^;)]*\))?;", re.M)


def static_state(path):
    """Gives (declaration, line) of the static variables of a file that can change."""
    with open(path, encoding="utf-8", errors="replace") as source:
        text = blank_strings(source.read())
    text = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group()), text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    result = []
    found = list(STATIC.finditer(text)) + (list(LOCAL.finditer(text)) if path.endswith(".cpp") else [])
    for match in found:
        kind, name, sizes = (" ".join(g.split()) for g in match.groups()[:3])
        rest = match.group(4) or ""
        if re.match(r"\(\s*(void\s*)?\)|\(.*?([\w:>][\s*&]+\w|[*&>]\s*[,)])|\(\s*(int|long|double|float|char|bool)\b", rest, re.S):
            continue  # declaration of a function
        if kind.endswith("const") or ("*" not in kind and re.match(r"(const|constexpr|class|struct|void)\b", kind)):
            continue
        result.append((("thread_local " if "thread_local" in match.group() else "") + kind, name + sizes))
    return result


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
    result.append((".".join(scopes), member.group(1), "*" in declaration or is_reference(declaration), match.group(1) if match else None,
                   match.group(2) if match else "", line, declaration))


def scan_folder(sources):
    """Gives {relative path: (attributes, static state)} of the sources of a port."""
    paths = [os.path.join(folder, name) for folder, _, files in os.walk(os.path.join(ROOT, sources))
             for name in files if name.endswith((".h", ".txx", ".cpp"))]
    with ProcessPoolExecutor() as workers:
        found = workers.map(scan_file, paths, chunksize=16)
        return {os.path.relpath(path, os.path.join(ROOT, sources)).replace(os.sep, "/"): each
                for path, each in zip(paths, found)}


def scan_file(path):
    return scan(path), static_state(path)


def main():
    rows, problems, statics = {}, [], []
    for relative, (attributes, state) in scan_folder(ALSO_CHECKED).items():
        problems += [f"{ALSO_CHECKED}/{relative}:{a[5]}: `{a[0]}.{a[1]}` has no tag"
                     for a in attributes if a[2] and a[3] is None]
    for relative, (attributes, state) in sorted(scan_folder(SOURCES).items()):
        statics += [(relative, kind, name) for kind, name in state]
        siblings = {}
        for a in attributes:
            siblings.setdefault(a[0], []).append(a[1])
        for owner, attribute, pointer, tag, text, line, declaration in attributes:
            if tag is None:
                if pointer:
                    problems.append(f"{relative}:{line}: `{owner}.{attribute}` has no tag")
                continue
            is_list = "<" in declaration and not is_reference(declaration)
            refers = tag in ("BORROW", "ARENA", "SHARED")
            constant = re.search(r"\*\s*const\b", declaration) or attribute.isupper()
            if not is_list and not constant and not is_reference(declaration) and "has no `Ref`" not in text \
                    and refers != attribute.endswith("Ref"):
                problems.append(f"{relative}:{line}: `{owner}.{attribute}` is {tag}")
            kind = borrow_kind(declaration, text, [n for n in siblings[owner] if n != attribute]) \
                if tag == "BORROW" else None
            rows.setdefault(relative, []).append((owner, attribute, tag, text, is_list, kind))
    entries = [entry for each in rows.values() for entry in each]
    count = {t: sum(e[2] == t for e in entries) for t in FUTURE}
    kinds = {k: sum(e[5] == k for e in entries) for k in BORROWS}
    lines = ["# Ownership map of the C++ port", "",
             "<!-- Generated by scripts/ownershipMap.py from the comments of the sources: do not edit by hand -->", "",
             "For each class of `cpp/base/src/main` that has pointers or references: the tag of each attribute, its",
             "expression in safe Rust (see [rustPreparationPlan.md](agents/rustPreparationPlan.md)), and the comment that",
             "names the owner. When the attribute is a list, the tag speaks of its elements. A class that is not here has",
             "no pointers. The adapters (`cpp/opengl4`, `cpp/xlib`, ...) are not here: in Rust, safe crates replace them.",
             "", "| Tag | Attributes | Expression in Rust |", "|---|---|---|"]
    lines += [f"| `{t}` | {count[t]} | {FUTURE[t]} |" for t in FUTURE]
    lines += ["", "The expression of a `BORROW` depends on how long the reference is kept and on whether the object can change.",
              "The script deduces it from the type and from the words of the comment, so it is a proposal:",
              "", "| `BORROW` | Attributes | Expression in Rust |", "|---|---|---|"]
    lines += [f"| {BORROWS[k][1]} | {kinds[k]} | {BORROWS[k][0]} |" for k in BORROWS]
    lines += ["", "## Static mutable state", "",
              "Variables that the whole process shares. Safe Rust has no `static mut`: each one becomes an atomic, a",
              "`Mutex`, a `LazyLock`, a `thread_local!` or, better, an attribute of the object that runs the algorithm.",
              "", "| File | Type | Variables |", "|---|---|---|"]
    grouped = {}
    for relative, kind, name in statics:
        grouped.setdefault((relative, kind), []).append(f"`{name}`")
    lines += [f"| {relative} | `{kind}` | {', '.join(names)} |" for (relative, kind), names in grouped.items()]
    package = None
    for relative in sorted(rows):
        folder = os.path.dirname(relative)
        if folder != package:
            package = folder
            lines += ["", f"## {package}"]
        owners = {}
        for entry in rows[relative]:
            owners.setdefault(entry[0], []).append(entry)
        for owner, attributes in owners.items():
            lines += ["", f"### `{owner}` ({os.path.basename(relative)})", "",
                      "| Attribute | Tag | Expression in Rust | Owner and validity |", "|---|---|---|---|"]
            for _, attribute, tag, text, is_list, kind in attributes:
                future = BORROWS[kind][0] if kind else FUTURE[tag]
                future = f"list of {future}" if is_list else future
                text = text.replace("|", "\\|")
                lines.append(f"| `{attribute}` | {tag} | {future} | {text} |")
    document = "\n".join(lines) + "\n"
    output = os.path.join(ROOT, OUTPUT)
    print(f"{len(entries)} attributes in {len(rows)} files; {len(problems)} problems")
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
