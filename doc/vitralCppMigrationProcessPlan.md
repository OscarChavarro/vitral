# Vitral C/C++ Migration Process Plan

## 0. Purpose and audience

This document is an executable process specification for AI programming agents.
It defines how to take any existing program written in K&R C, ANSI C (C89/C90,
C99) or C++ (any vintage, including pre-standard and STL-heavy code) and migrate
it, gradually and verifiably, into a project aligned with
[Vitral](https://github.com/OscarChavarro/vitral): its code style, its package
architecture, its `java::` abstraction layer, its persistence model, and
eventually its DNA, so that the migrated knowledge can be assimilated into
Vitral itself (the Borg strategy: every computer-graphics program that
approaches the collective is scanned, its knowledge integrated into the Vitral
genome, and the program re-expressed as a minimal "protein" over that genome).

The process is designed for **totally unattended execution**. A migration may
take hundreds of phases and days of machine time, and the target may have
millions of lines of code. The user must not be blocked hundreds of times for
permissions, progress reports or trivial choices. Section 3 defines the
two-agent organisation that makes this possible; section 3.4 defines the only
decisions that may interrupt the user.

This plan is not theoretical. It is distilled from the recorded histories of
three real migrations by the same author, plus the current state of Vitral:

| Project | Origin | History analysed | What it teaches |
|---|---|---|---|
| [dcrawCpp](https://github.com/OscarChavarro/dcrawCpp) | Dave Coffin's `dcraw.c` v9.28, one ~10K-line ANSI C file | 60 commits, 2023-07-01 to 2023-07-29 | The early stages: pristine import, module extraction by responsibility, first style normalisation. It stopped mid-process (globals, public attributes, mixed naming remain), so it also shows what an unfinished migration looks like. |
| [povCpp](https://github.com/OscarChavarro/povCpp) | POV-Ray 1.0 (1992), K&R/ANSI C | 440 commits, 2026-05-16 to 2026-12-24 | The complete arc in fast motion: modernised build in one day, structs to classes, functions to methods, globals eliminated, getters/setters, immutability, thread-safety, parallel renderer, golden-image gate (108 scenes, absolute error 0), performance-review series, and final convergence onto Vitral geometry/scene with Vitral as an external dependency. |
| [rpkCpp](https://github.com/OscarChavarro/rpkCpp) | RenderPark radiosity engine, C with Motif UI | 1,625 commits, 2023-12-30 to 2026-12-24 | The long arc: test scripts from the first week, macro-by-macro elimination, identifier renaming package by package, `void*` elimination, union elimination, field privatisation class by class, memory-leak campaigns, multi-port parity, golden corpus with a shared corpus table, and gradual promotion of packages into Vitral. |
| [vitral](https://github.com/OscarChavarro/vitral) | The DNA itself | 1,584 commits, 2007-06-14 to 2026-12-24; C++ port under `cpp/` | The target state: package layout, the `java::` layer that replaces the STL, `PersistenceElement`, immutable value classes, naming rules, include guards, portability rules (`doc/cppConsiderations.md`), attribute naming rules (`doc/attributesGettersAndSettersNames.md`). |

Where this plan states a rule, the evidence column in the style registry
(section 14) names the commit, file or document the rule was extracted from.
An agent executing this plan must treat the registry as normative: a result
that compiles and passes tests but violates the registry is not aligned with
Vitral and is not done.

### 0.1 Vocabulary

- **Stage**: one of the large steps of section 5 (intake, test harness,
  language modernisation, module split, classes, encapsulation, immutability,
  Vitral assimilation, architecture, convergence). Stages have a fixed order.
- **Phase**: one unit of work executed by one phase agent. A stage decomposes
  into as many phases as the inventory requires (one package, one class family,
  one macro family, one subsystem). Phases are generated from measured debt
  counters (section 4), never hand-enumerated in advance for a large codebase.
- **Gate**: the verification battery of section 6. Every phase ends at the
  gate. A phase that does not pass the gate does not merge.
- **Debt counter**: a mechanically countable quantity that must decrease
  monotonically (macros, globals, `void*`, STL uses, public attributes, files
  with more than one class, warnings, leaks, ...). Counters are the progress
  metric of the whole migration.
- **Orchestrator**: the long-lived agent that owns the plan state.
- **Phase agent**: the short-lived agent that executes exactly one phase.
- **Blocking decision**: a decision only the user may take (section 3.4).
  Everything else is decided by the agents and recorded.

## 1. Non-negotiable invariants

These hold from the first commit to the last, in every phase, at any scale.
They are the distilled essence of the three example histories.

1. **The program always compiles.** Every commit on the migration branch
   builds. The single historical exception (dcrawCpp, "Intermediate commit,
   code not compiling", 2023-07-01) is recorded as an anti-pattern: it is
   forbidden. If a phase cannot finish, it is split until each part compiles.
2. **Behaviour is preserved until a decision says otherwise.** The migrated
   program must produce the same outputs as the original for the same inputs,
   bit-for-bit where the original is deterministic (golden images with
   absolute error 0, byte-identical files, identical console output modulo
   documented message cleanup). Behaviour changes are separate, explicit,
   recorded events (section 6.5), never side effects of refactoring.
3. **Zero warnings.** The build finishes without errors *and without
   warnings* on every supported platform and compiler (g++ and clang at
   minimum; macOS Apple clang when available). "Warnings fixed, linted
   format" was the third commit of povCpp; "build with no errors and no
   warnings" is a stated goal of dcrawCpp and of Vitral's
   `doc/cppConsiderations.md`. A warning introduced by a phase blocks the
   phase. A pre-existing warning is debt with a counter and a phase that
   removes it; it is never silenced with a flag except as a recorded,
   platform-scoped exception (see registry P-41).
4. **The gate runs before the work is declared done, every time.** Compile,
   unit tests, golden corpus, performance panel (section 6). No phase is
   merged on the strength of "it should be equivalent".
5. **One concept per phase, one phase per commit series.** Each phase changes
   one kind of thing (one macro family, one package's identifiers, one class's
   encapsulation). Commit subjects in the examples name exactly that one thing
   ("Moving macros to inline functions for colorAdd, colorAddScaled, ...",
   "Refactor: making fields private (RayHit.getPoint)"). Mixed phases are
   unreviewable and unrevertable; the orchestrator rejects them.
6. **Counters only go down.** No phase may increase any debt counter, even
   temporarily in a merged commit. (Locally, inside a phase agent's worktree,
   anything goes; the merged result is what counts.)
7. **Provenance and licence are preserved.** Original authorship, copyright
   notices, paper citations and licence texts travel with the code. When code
   is promoted into Vitral, licence compatibility is checked first
   (rpkCpp is GPL-3.0; dcrawCpp is LGPL-2.1; povCpp recorded its licence
   explicitly once the rewrite diverged from POV-Ray 1). Removing an
   attribution is a blocking decision.
8. **No silent scope change.** Dropping a feature, a file format, a platform,
   a command-line option or a test is a blocking decision (section 3.4),
   except dead code proven unreachable (section 11.4) and tests of a
   capability the user already decided to remove.
9. **The original stays reachable.** The pristine imported sources remain in
   git history (first commits), and the reference outputs (goldens) are
   generated from the original program, so any later doubt can be settled by
   running the ancestor.
10. **Style is part of correctness.** The registry of section 14 is applied
    as phases progress; the final audit (section 13) verifies it mechanically
    where possible.

## 2. Target state: what "aligned with Vitral" means

A finished migration has all of the following properties. This is the
definition of done; section 13 turns it into a checklist.

- **Language**: ISO C++11 (`CMAKE_CXX_STANDARD 11`, `STANDARD_REQUIRED ON`,
  `EXTENSIONS OFF`), the standard of the Vitral C++ port and of povCpp. No
  compiler extensions in project code. Floating point compiled with
  `-fno-fast-math -ffp-contract=off` so results are bit-identical across
  compilers and ports.
- **Build**: CMake, one `scripts/compile.sh` entry point that configures and
  builds everything with one job per logical CPU, explicit source lists in
  `CMakeLists.txt` (no globbing), Vitral consumed as an external checkout via
  `VITRAL_HOME` (never a copied mirror inside the project; povCpp commit
  "Vitral is now an external dependency, not a local sub-copy", 2026-12-21).
- **Layout**: packages by conceptual layer (`app`, `common`, `environment`,
  `io`, `render`, plus domain packages), sources under `src/main`-style roots
  mirroring the package path, tests beside them, `etc/` for data and corpora,
  `doc/` for design documents and references, `scripts/` for every repeatable
  operation. Dependencies flow downward: `app` orchestrates, `io` reads and
  writes, `environment` models, `render`/processing computes, `common`
  supports. `io` never depends on `render`; the model never depends on `io`.
- **Modules**: one class or one enum per module; file name equals class name
  (`PovRayMaterial.h` / `PovRayMaterial.cpp`); templates split into `.h` +
  `.txx`; include guards are the classic `#ifndef __CLASS_NAME__` /
  `#define __CLASS_NAME__` / `#endif`, never `#pragma once`.
- **Classes**: no structs with behaviour left as structs, no unions used as
  variant types, no `void*` generic data, no global variables, no global
  functions (except `main`), no type-tag dispatch where a hierarchy belongs,
  no friend classes, no forward declarations used to dodge includes.
- **Encapsulation and immutability**: attributes private with semantic
  camelCase names, access through `getX()`/`setX(value)` or record-style
  `x()` for value types; value classes immutable (operations return new
  instances, `withX(...)` copiers, no setters); mutable state concentrated in
  explicit context/configuration/statistics objects passed as parameters, so
  the code is reentrant and thread-safe.
- **Vitral substrate**: strings are `java::String`; containers are
  `java::ArrayList`, `java::HashMap`, `java::ArrayDeque`,
  `java::PriorityQueue`, `java::TreeMap`, `java::TreeSet`; algorithms come
  from `java::Collections` and `java::Math`; randomness from `java::Random`;
  threads from `java::Thread`/`java::Runnable` and
  `java::util::concurrent` executors, futures, locks and atomics; networking
  from `java::net` sockets and datagrams; file and stream I/O from `java::io`
  and `java::nio`; regular expressions from `java::util::regex`; digests from
  `java::security::MessageDigest`; binary/text persistence of formats through
  `PersistenceElement` and its file/gzip/monitored implementations; logging
  through `Logger`; counters through statistics classes; command-line parsing
  through the Vitral command-line options package. The STL is gone from
  project code (system headers for C library facilities remain where the
  `java::` layer itself uses them).
- **Domain reuse**: whatever Vitral already implements (linear algebra,
  color, images, geometry, materials, cameras, lights, scene containers,
  solid textures, polynomial solvers, tone mapping, ...) is used from Vitral,
  not reimplemented locally. Local duplicates are deleted once the Vitral
  class is adopted, and generally useful local packages are candidates for
  promotion into Vitral (section 12).
- **Verification**: a golden corpus with absolute-error-0 comparison, unit
  tests, a performance panel with a recorded baseline, leak/sanitizer
  cleanliness, coverage reporting, and style/debt audits, all runnable from
  scripts and all green.
- **Documentation**: README with build/run instructions and compatibility
  guarantees, `doc/` design notes, bibliographic references for algorithms
  (the `[PERL1985]` citation style), and a migration log recording decisions,
  re-baselines and accepted performance hits.

## 3. Agent organisation: unattended by design

### 3.1 The two roles

**The orchestrator** is a single long-lived agent. It stays alive and latent
for the whole migration (days, if needed). It owns:

- the plan state (stage, phase queue, debt counters, baselines),
- decomposition of stages into phases from the inventory,
- dispatching phase agents, integrating their results, running the gate,
- the decision log, the blocking-decision queue, and status reporting,
- recovery: if a phase agent dies, times out or produces a red gate, the
  orchestrator re-dispatches, splits or rolls back without involving the user.

The orchestrator does not edit source code itself, except for plan/state
files. Keeping one writer of state and many writers of code is what makes
hundreds of phases tractable.

**A phase agent** is ephemeral. It receives exactly one phase brief
(section 3.3), executes it in an isolated worktree/branch, runs the fast gate
itself, and returns a phase report (section 3.5). It does not choose the next
phase, does not talk to the user, and does not merge its own work. When its
phase is integrated or rejected, it terminates. A fresh phase agent has no
memory of previous phases beyond what the brief and the repository state
contain; therefore briefs must be self-contained and the repository must carry
its own documentation (decision log, migration log) rather than relying on
agent memory.

For very large codebases the orchestrator may run several phase agents in
parallel on disjoint shards (different packages with no shared files), plus
the integration discipline of section 3.6. Parallelism is an optimisation,
never a correctness requirement: the same plan must work with one phase agent
at a time.

### 3.2 State files (the orchestrator's memory)

All state lives in the repository (or a sibling state directory if the user
prefers the migration metadata out of the product history), in plain text,
diffable and resumable after any crash:

- `doc/migration/plan.md` — this plan, specialised with the project's name,
  origin, licence and stage configuration.
- `doc/migration/inventory.md` — the measured inventory (section 4): file and
  line counts by package and language vintage, debt counters with their
  current values and the command that measures each.
- `doc/migration/ledger.md` — one line per phase: id, stage, title, status
  (pending / running / gated / merged / rejected / split), branch, gate
  result summary, counter deltas. Append-only; corrections are new lines.
- `doc/migration/decisions.md` — every non-trivial decision the agents took
  without asking: date, phase, decision, alternatives considered, rationale,
  reversibility. This is where "we decided X so as not to block you" lives.
- `doc/migration/blocking.md` — the queue of blocking decisions awaiting the
  user, each with options and a recommendation. The migration continues on
  every front that does not depend on a queued decision.
- `doc/migration/baselines/` — performance baselines, golden corpus manifest,
  tolerance registry, coverage baseline. Versioned; changes follow
  section 6.5.
- `doc/migration/status.md` — a short human-readable status (stage, phases
  merged/pending, counters, last gate, open blocking decisions), rewritten by
  the orchestrator after each integration. This replaces progress chatter:
  the user reads it when they want; nobody pushes it at them.

### 3.3 Phase brief contract

Every phase brief contains, in this order:

1. Phase id and title; stage; the single concept being changed.
2. Scope: exact packages/files in scope, and explicit out-of-scope list.
3. Inputs: branch/commit to start from, relevant registry rules (by id),
   relevant decision-log entries, the counters this phase must move and by
   how much (target values).
4. Method constraints: allowed transformations, forbidden transformations
   (e.g. "rename only; do not change evaluation order of floating-point
   expressions"), codemod/tooling to use if any.
5. Gate: which gate tier to run (section 6.1) and the exact commands.
6. Deliverable: commits on the phase branch with subjects following
   section 14.9, plus the phase report.
7. Stop conditions: the only circumstances in which the phase agent returns
   early without completing (gate cannot be made green after the retry
   budget of section 3.7; a blocking decision from section 3.4 is genuinely
   required; scope turns out to be more than twice the estimate, in which
   case it proposes a split).

### 3.4 Blocking decisions: the only interruptions allowed

The orchestrator may interrupt the user **only** for a decision that is
irreversible, externally visible, or a matter of product intent that the
repository cannot answer. The complete list:

1. Licence incompatibility or unclear provenance of code to be assimilated,
   or removing/altering attribution.
2. Dropping a feature, file format, platform, GUI, command-line option or
   public API, or changing any of them incompatibly (CLI flags, file format
   bytes, scene/language syntax, exit codes, console output contract).
3. Re-baselining golden outputs beyond the tolerance registry (section 6.5),
   i.e. accepting that the migrated program now produces different results.
4. Changing numerical semantics: precision changes (`float` to `double` or
   the reverse; povCpp and rpkCpp both did this as explicit, recorded
   decisions), epsilon policy, evaluation-order changes that alter bits,
   replacing the random-number generator or its seeding (changes every
   stochastic golden).
5. Accepting a permanent performance regression beyond the budget
   (section 6.4) in exchange for architecture, when no recovery phase is
   known.
6. Deleting tests or corpus entries other than those of a capability already
   decided to be removed; lowering coverage or gate strictness.
7. Anything requiring credentials, payment, publishing, pushing to a remote
   the user controls, or contacting third parties.
8. A genuine ambiguity of intent where two readings produce different
   products and the code, docs and history do not disambiguate.

Everything else is decided by the agents and logged. In particular, agents
**never** ask: permission to start or continue a phase; whether to run the
gate; naming choices covered by the registry; package placement covered by
section 7/12 rules; which of two equivalent refactorings to apply; whether a
phase is finished (the gate decides); or for progress acknowledgement.
Phase completion is recorded in the ledger and `status.md`, not announced.
With hundreds of phases, a single unnecessary question per phase is hundreds
of interruptions; the budget for trivial questions is zero.

When a blocking decision arises, the orchestrator writes it to
`blocking.md` with options, trade-offs, evidence and a recommendation,
notifies the user once (batched if several accumulate within a short window),
and **keeps working** on all phases that do not depend on the answer. A
blocked front never blocks the whole migration.

### 3.5 Phase report contract

The phase agent returns: phase id; commits produced; files touched (count and
list); counter deltas (before/after per counter); gate tier run and its
result (build warnings count, unit tests passed/failed, golden AE summary,
performance table if the tier includes it); decisions taken (to be appended to
`decisions.md`); surprises (dead code found, bugs found — fixed only if the
fix is behaviour-preserving and in scope, otherwise reported); proposed
follow-up phases. The orchestrator verifies the report against the actual
diff and gate output before integrating; a report is a claim, not evidence.

### 3.6 Integration discipline

- Phase branches are integrated one at a time into the migration branch,
  in dependency order. After each integration the orchestrator runs the gate
  tier appropriate to the stage (section 6.1) on the integrated result, not
  only on the phase branch: two individually green phases can compose into a
  red tree (duplicate class names, duplicate include guards — exactly what
  rpkCpp's `classAudit.py` exists to catch).
- Parallel phase agents work on disjoint file sets declared in their briefs.
  If two phases turn out to need the same file, the later one is rebased and
  re-gated, or serialised; never merged blind.
- Rejected phases are not patched by the orchestrator. They are returned with
  the gate evidence, split, or re-briefed to a fresh phase agent with the
  failure included in the brief.

### 3.7 Failure, retry and rollback

- A phase agent that cannot make the gate green gets a bounded retry budget
  (default: 3 substantive attempts, each changing approach, not just
  re-running). Exhausting it returns the phase with a failure report; the
  orchestrator splits the phase or reorders it after a prerequisite phase.
  It does not ask the user.
- Any merged phase can be reverted as a unit (the histories contain honest
  reverts: "Revert \"Removed CHECKER_TEXTURE_TEXTURE\"", the rejected ANTLR
  parser experiment in povCpp, the reverted `std::` math namespace change in
  rpkCpp). Experiments that fail are reverted and the negative result is
  recorded in `decisions.md` so no agent retries them blindly.
- The migration branch is always green. Work that is not green lives only on
  phase branches.

### 3.8 Scaling to millions of lines

- **Inventory first, phases from counters.** Nobody enumerates phases by hand
  for a million-line codebase; the orchestrator generates them by sharding
  each counter by package until each phase fits the size budget (default:
  one package or ~2,000 changed lines, whichever is smaller; mechanical
  codemod phases may be larger if the transformation is uniform and the gate
  is full).
- **Codemods before hand edits.** Mechanical transformations (include-guard
  normalisation, `NULL` to `nullptr`, macro to `constexpr`, header
  modernisation, rename maps) are done with scripts/clang-tidy and committed
  as their own phases, with the script kept in `scripts/` or
  `doc/migration/tools/` so the transformation is auditable and repeatable.
  povCpp's `scripts/lint.sh` fixes with a conservative clang-tidy set
  (`modernize-loop-convert`, `modernize-use-nullptr`, `modernize-use-override`,
  `modernize-use-bool-literals`, `readability-braces-around-statements`,
  `readability-container-size-empty`, `readability-else-after-return`,
  `readability-redundant-control-flow`); checks run `clang-analyzer-*`.
- **Gate tiers** (section 6.1) keep the per-phase cost bounded: fast gate per
  phase, full gate per stage boundary and nightly, so a huge corpus does not
  serialise the migration.
- **Corpus subsetting**: the golden corpus is tagged (smoke / representative /
  full); fast gate runs smoke+representative, full gate runs everything.
  Coverage data tells which corpus entries exercise which packages, so a
  phase touching one package can run the corpus entries that cover it.
- **Build caching** (ccache or equivalent) and parallel builds are assumed;
  a phase agent never waits on a serial build of a million lines.
- **Shard parallelism**: independent packages migrate concurrently; the
  orchestrator is the only integrator, which bounds merge complexity.


## 4. Inventory and debt counters

Before any code changes (but after the pristine import, section 5.1), the
orchestrator measures the starting point. Every later claim of progress is a
counter delta against this inventory.

### 4.1 Inventory contents

- Origin: upstream project, version, date, licence, authors, where the
  pristine sources came from; language vintage per file (K&R, ANSI C, C++98,
  modern C++); build system and its assumptions; platforms; external
  dependencies (libraries, data files, environment variables).
- Size: files and lines by package/directory and by kind (source, header,
  test, data, documentation); largest files; files with more than one class;
  classes per file distribution.
- Entry points: executables, libraries, public APIs, file formats read and
  written, command-line surface, exit codes, console output.
- Existing tests: what exists, what it covers, whether it passes on the
  pristine code. (Often: nothing. That is what section 5.2 is for.)
- Determinism audit: uses of `rand()`/time/PID/address-dependent ordering,
  uninitialised memory, floating-point sensitivity, locale dependence,
  thread-scheduling dependence. Each source of nondeterminism gets a
  containment plan before goldens are generated.

### 4.2 Debt counters

Each counter has a measuring command recorded in `inventory.md`, a starting
value, a target (usually 0) and the stage that drives it down. Minimum set:

| Counter | Measures | Target stage |
|---|---|---|
| `warnings` | compiler warnings, g++ and clang, `-Wall -Wextra -Wpedantic` | 7, then 0 forever |
| `krDefinitions` | K&R-style function definitions, implicit int, missing prototypes | 7 |
| `macrosFunction` / `macrosConstant` | function-like and object-like macros in project code | 7 |
| `cHeaders` | `<stdio.h>`-style headers, C library calls with C++ replacements | 7 |
| `voidStar` | `void*` generic data channels | 9 |
| `unions` | unions used as variant/tagged types | 9 |
| `typeTags` | enum/int type fields + switch dispatch on them | 9/11 |
| `globals` | mutable global variables; `extern` declarations | 9/10 |
| `globalFunctions` | free functions outside classes (excluding `main`) | 9 |
| `multiClassFiles` | files defining more than one class/enum | 8 |
| `nameMismatch` | files whose name differs from the class/enum they define | 8 |
| `guardViolations` | headers without classic `__CLASS_NAME__` guards, `#pragma once`, duplicate guards | 8 |
| `publicAttributes` | public data members (outside value-type exceptions) | 10 |
| `settersOnValueClasses` | mutators on classes classified as values | 10 |
| `stlUses` | `std::` containers/strings/algorithms/threading in project code | 11 |
| `cStringUses` | `char*`/`char[]` text handling, `strcpy` family, `sprintf` | 7/11 |
| `pthreadUses` | direct pthread/`std::thread` use outside the `java::` layer | 11 |
| `rawFileIo` | `FILE*`/fd/stream I/O outside `PersistenceElement`/`java::io` | 11 |
| `randUses` | C RNG and ad-hoc RNGs outside `java::Random` | 11 |
| `socketUses` | raw socket calls outside `java::net` | 11 |
| `friendClasses`, `forwardDecls` | friend declarations; class forward declarations dodging includes | 8/10 |
| `deadCode` | unreachable/unused functions, classes, files (compiler + coverage evidence) | 11 |
| `leaks` | LeakSanitizer/valgrind reported leaks on the corpus | 10/12 |
| `duplicateClasses` | same class name defined by two headers in the link closure (rpkCpp `classAudit.py`) | 8, then 0 forever |
| `namingViolations` | attribute/method naming rule violations (Vitral `scripts/checkAttributeNames.py` model) | 9/10 |
| `localDuplicatesOfVitral` | local classes duplicating a Vitral capability | 11/12 |
| `coverage` | line coverage of the corpus+unit tests (must not decrease) | 5.2, then monotonic |

Counters are recomputed by the orchestrator at every integration and recorded
in the ledger. A counter that cannot be measured mechanically is replaced by
a sampled manual audit with the sample recorded; it is never simply dropped.

## 5. Stage 0 and Stage 1: intake and the verification harness

The order in the example histories is unambiguous: **first make it build,
then make it verifiable, then change it.** rpkCpp normalised test scripts and
added a result-verification script in its first three days; povCpp had a
CMake build and zero warnings on day one and coverage reporting within eight
days; dcrawCpp added sample data per camera as it extracted loaders. The
harness is not overhead; it is what allows hundreds of unattended phases.

### 5.1 Stage 0: pristine import and reproducible build

1. Import the original sources **unmodified** as the first content commit
   ("Original program: dcraw.c v9.28"; "Modernized C++ build of original
   Povray 1.0 code from 1992" came after the import discipline was already
   understood — for a new migration, import pristine first, modernise
   second). Record provenance and licence in `doc/migration/plan.md` and keep
   original notices in place.
2. Make it compile with the project's own build first, unmodified if
   possible; record the exact commands, compiler versions and flags.
3. Introduce CMake and `scripts/compile.sh` (with its `clean.sh`, section 5.3)
   as the single build entry point
   ("Proyect controlled now by cmake" was povCpp's second commit). Keep the
   original build working until CMake reproduces it; then retire the
   original build in its own phase.
4. Pin the language standard and floating-point flags from the start
   (C++11, `-fno-fast-math -ffp-contract=off`) so goldens generated later are
   stable. If the original only compiles as C, compile it as C in this stage;
   the C-to-C++ step is Stage 2 (section 7), gated like everything else.
5. `.gitignore` for build/output directories; no generated files, IDE files
   or binaries in history.

Exit criteria: clean checkout builds with one script; inventory (section 4)
recorded; licence/provenance recorded; any licence blocker already queued in
`blocking.md`.

### 5.2 Stage 1: golden corpus, unit tests, performance panel

This stage creates the gate of section 6. Nothing is refactored before it
exists, except the build work of Stage 0.

1. **Corpus selection.** Collect representative inputs exercising every
   subsystem: the upstream test suite if any (povCpp: the 108 original
   POV-Ray 1 scenes in `etc/level1..3`), sample data per format/variant
   (dcrawCpp: sample raw files per camera), scenes per algorithm (rpkCpp:
   cube/corridor/hospital/office/soda...). Where upstream data is missing,
   generate inputs covering each parser branch, each format variant and each
   algorithm option; use coverage to prove the corpus reaches the code.
   Tag entries smoke / representative / full, and record in a corpus table
   (rpkCpp `cpp/scripts/corpus.sh` model: one line per entry — output name,
   run script, log name — shared by the runner and the checker).
2. **Golden generation from the original.** Run the *original* program (or
   the Stage-0 build, before any refactoring) on the corpus and store the
   outputs as goldens (`etc/goldenImagesForTests/`, `referenceTestImages/`
   model). For images, compare with absolute error (ImageMagick `AE`) and
   require **AE = 0**; for other outputs, byte comparison; for console
   output, exact text comparison modulo a documented normalisation list
   (paths, timings, addresses). Record for each golden: input, command line,
   environment, original version/commit.
3. **Determinism containment.** Fix seeds; where the original consumes a
   global RNG stream in scheduling-dependent order (povCpp's texture
   randomness under `-parallel`), either serialise that consumption, seed
   per work item, or register the entry in the tolerance registry with a
   measured bound (povCpp: serial AE = 0, parallel normalised RMSE ≤ 0.04,
   worst case measured over repeated runs, tolerant scenes listed by name
   with the reason). Tolerance entries are explicit, measured and few; they
   are never a blanket epsilon.
4. **Unit/characterisation tests.** Add tests around the units that later
   stages will touch first: parsers, math, containers, format readers.
   Characterisation tests pin current behaviour, including bugs, labelled as
   such; fixing a pinned bug later is a behaviour change under section 6.5.
   Tests live beside the code (`src/test` mirroring `src/main`, Vitral
   model) or in `tests/` (povCpp model), run by one script, and report
   pass/fail counts.
5. **Performance panel.** Choose a small set of corpus entries spanning the
   hot paths (povCpp `scripts/benchmarkPanel.sh`; rpkCpp `perfBaseline.sh` /
   `perfCompare.sh`). Record the baseline table: entry, wall time, CPU time,
   peak RSS, machine, compiler, flags, commit. Measure with the same binary
   configuration that goldens use, minus instrumentation: povCpp's baseline
   was once ~2x wrong because a stale `-pg` flag hid in a CMake cache — the
   panel script must verify the build configuration it measures and the
   baseline record must state it. Repeat runs and record variance; a single
   timing is not a baseline.
6. **Coverage.** Wire coverage reporting (povCpp: "Can generate accumulative
   coverage reports", day 8) so corpus adequacy and dead code are measurable.
7. **Scripts.** Every operation gets a script in `scripts/`:
   `compile.sh`, `testAgainstGoldenImages.sh` (or the domain equivalent),
   unit-test runner, `benchmarkPanel.sh`, `lint.sh`, `clean.sh`, corpus
   runner/checker pair. Scripts are `set -euo pipefail`, work from any
   directory, and exit non-zero on failure. If it is not scripted, an
   unattended agent cannot be trusted to do it the same way twice. Section
   5.3 defines the folders and the scripts each one must have.

Exit criteria: gate (section 6) runs end-to-end from scripts on the
unrefactored code and is green; baselines recorded; tolerance registry
written (possibly empty); coverage baseline recorded.

### 5.3 The `scripts/` folders

The project, and each sub-project it has per port (`cpp/`, `java/`,
`typescript/`, `turboc/`...), has a folder named `scripts/`, as Vitral does.
A single-port project (povCpp, chocolate-doom) has only the one at its root.
Each folder holds at least:

| Script | What it does | When it is required |
|---|---|---|
| `clean.sh` | Removes what the build and the runs generate, and nothing else: never sources, goldens or data. Afterwards `compile.sh` works as in a clean checkout. | Always |
| `compile.sh` | Configures (when needed) and builds everything: libraries, programs and tests, with one job per logical CPU, and runs the unit tests when the port's build does. | Always |
| `run.sh` | Runs the program with its default input, and passes its arguments on to it (`"$@"`). | Only where a launcher is missing |

1. **Root and ports.** With several ports, the root scripts contain no build
   logic: they call the script of the same name of each port in turn, go on
   when one fails, list the failed ports at the end and exit non-zero (Vitral
   `scripts/clean.sh` and `scripts/compile.sh`). Each port's script also works
   by itself, without the root one.
2. **Where `run.sh` is missing.** In Vitral the ports are libraries: their
   `scripts/` have no `run.sh`, and each program of the testsuite has its own
   beside it (`cpp/testsuite/ApplicationCases/SceneEditorApplication/run.sh`).
   Keep existing launchers, also those with other names (chocolate-doom
   `scripts/runDoom.sh`, `runHexen.sh`...), and do not add a second one that
   does the same. Add `run.sh` where a program has none: beside the program in
   a testsuite, or in `scripts/` when the program is the project or the port
   itself.
3. **Common rules.** They are those of item 7 of section 5.2: they stop at the
   first error (except the root loops of item 1), work from any directory and
   exit non-zero on failure. They are executable, and begin with a comment
   that says what they do and which arguments they take. A port for old
   systems uses only what their shell has (`#!/bin/sh`, `set -e`: Vitral
   `turboc/scripts/compile.sh`).
4. **When.** `compile.sh` and `clean.sh` appear with the reproducible build of
   Stage 0, and `run.sh` as soon as the program runs. A new port gets its
   `scripts/` folder in the same phase that creates it, and is added to the
   root scripts there.

Exit criteria: from a clean checkout, `scripts/compile.sh`, the launcher of
each program and `scripts/clean.sh` work in this order, at the root and in each
port, and `git status` shows no changes at the end.

## 6. The gate

### 6.1 Gate tiers

- **Fast gate** (every phase, run by the phase agent and re-run by the
  orchestrator on integration): build with zero warnings (g++); unit tests;
  smoke+representative golden corpus at AE = 0 / byte equality; counter
  deltas in the declared direction; style checks for touched files
  (guards, naming, one-class-per-file, duplicate-class audit).
- **Full gate** (every stage boundary, nightly during long stages, and
  before any merge to a release/main line): fast gate plus clang build with
  zero warnings, full golden corpus, performance panel against baseline,
  leak/sanitizer run over the corpus (AddressSanitizer + LeakSanitizer or
  valgrind), coverage not below baseline, full counter audit.
- **Platform gate** (when the project supports them): macOS/clang/libc++
  build, legacy-compiler build. Vitral's `doc/cppConsiderations.md` is the
  checklist: `.txx` visibility, `override` consistency, overloaded-virtual
  hiding, unused-entity differences, type-size-dependent warnings,
  writable-strings, third-party API differences, linker flag guards,
  include-what-you-use. A Linux-only gate does not prove a macOS build.

### 6.2 Correctness criteria

- Golden images: AE = 0 for every non-tolerant entry. Tolerant entries:
  within their registered bound, with the reason still true.
- Other outputs: byte-identical, or identical after the documented
  normalisation list.
- Unit tests: all pass; test count never decreases except under
  section 3.4(6).
- Exit codes and console contract unchanged.

### 6.3 Build criteria

- Zero errors, zero warnings, both compilers, `-Wall -Wextra -Wpedantic`
  (povCpp builds its core with `-O3 -Wall -pedantic`; the migration gate
  adds `-Wextra` for project code even if the shipped build is quieter).
- No new duplicate class names or duplicate include guards in the link
  closure (class-audit script in the build, rpkCpp model).
- Link succeeds from a clean tree (no reliance on stale objects; the
  `.txx`-visibility class of link errors only appears clean).

### 6.4 Performance criteria

- The panel is compared against the recorded baseline as a table
  (entry, baseline, current, ratio), never as a single aggregate number.
- Default budget: no panel entry regresses more than 2% beyond measured
  variance in a single phase, and cumulative regression against the stage
  baseline stays within 5%, unless the phase is an architecture phase whose
  brief declares an expected hit. The examples annotate such commits
  honestly ("(performance hit)") and then run dedicated performance-review
  series to recover (povCpp ran 28 numbered performance-review phases; the
  recovery is part of the plan, not a hope). An accepted hit is recorded in
  the ledger with the recovery phase that will address it; an unrecovered
  hit at stage end escalates to a blocking decision (section 3.4(5)).
- Performance work is measured before/after under identical conditions;
  optimisation claims without the table are rejected by the orchestrator.

### 6.5 Re-baselining protocol

Goldens change only when behaviour intentionally changes, and then:

1. The cause is identified and recorded (bug fix, precision change,
   algorithm change, upstream sync) — povCpp's "(Golden images
   re-baseline)" commits name the decoupling that forced it.
2. The diff is quantified per entry (AE, RMSE, max channel delta, number of
   changed entries) and shown to be consistent with the cause (e.g. only
   entries using the changed feature move).
3. Old and new goldens are both in history; the commit subject says
   "Golden images re-baseline" and the ledger entry links the decision.
4. If the change is a product-visible behaviour change, it was a blocking
   decision first (section 3.4(3)).

Silent re-baselining to make a red gate green is the one unforgivable sin of
this process; the orchestrator treats an unexplained golden change as a
failed phase regardless of other results.

### 6.6 Progress reporting

At each stage boundary (and in `status.md` continuously) the orchestrator
records the table: stages/phases finished, in progress, pending; counter
values against inventory; gate status; open blocking decisions. This is the
steering-committee view. It is written to files, not pushed to the user,
except at stage boundaries or when a blocking decision needs them.


## 7. Stage 2: language modernisation

Goal: the code is clean, warning-free ISO C++11, still recognisably the same
program, with the same structure. No architectural change yet. povCpp did
most of this on 2026-05-16/17; rpkCpp spread it over its first months,
package by package; dcrawCpp began it (snprintf, standard unsigned types,
FORC macro as function) and stopped.

Phases, in dependency order (each sharded by package for large codebases):

1. **Compile as C++**: rename `.c` to `.cpp` translation unit by unit (or
   build the same files as C++), fixing what the stricter language rejects:
   implicit `void*` conversions, missing prototypes, K&R definitions to
   prototyped definitions, implicit int, old-style casts where they hide
   errors. Keep the C ABI at external boundaries explicitly (`extern "C"`
   only where a real external consumer requires it).
2. **Headers**: C headers to C++ headers (`<cstdio>`, `<cstdlib>`, `<cmath>`,
   `<cstring>`...; rpkCpp: "only C++ headers used, no more ANSI-C
   dependencies"), include-what-you-use (libc++ does not transitively
   include what libstdc++ does), minimum includes (povCpp: "Minimum C
   includes"), redundant includes removed, canonical include order
   (registry P-08).
3. **Types**: `bool` instead of int-as-boolean ("Using C++ bool type"),
   `nullptr` instead of `NULL`/`0`, fixed-width/standard integer types where
   width matters ("standard unsigned int types"), `double` as the default
   floating type (povCpp "Using double in all modules"; rpkCpp migrated all
   ports to double precision as an explicit decision — precision change is
   section 3.4(4) if it changes results), enums instead of int constants and
   `#define` value sets ("Normalization of enum types"), `const` correctness
   sweep ("Making symbols const when possible", parts 1-2; "start using
   consts").
4. **Macros**: object-like macros to `static constexpr` constants ("Using
   constants instead of macros"; constants become class attributes in
   Stage 4/5 — "Constants are now class attributes", "constants to Config
   class"); function-like macros to inline functions, one macro family per
   phase (rpkCpp eliminated the color macros in six commits, then patch,
   radiance, vector macros...); iteration macros unrolled before replacing
   the underlying list ("patch list iterator macros unrolled", then
   "patch lists using ArrayList"); conditional-compilation macros audited:
   platform/feature tests kept and documented, dead branches removed
   ("Cleaning unused branches, deadcode"), version-macro tests replaced by
   feature tests or adapter types (cppConsiderations section 7).
5. **Unsafe C library use**: `sprintf` to `snprintf` (dcrawCpp commit 6;
   rpkCpp "C Modernization: sprintf calls replaced by snprintf"), `strcpy`
   family to bounded operations (full string migration is Stage 7),
   `gets`-class functions eliminated, format-string warnings to zero.
6. **Declarations**: one variable declaration per line (dcrawCpp and povCpp
   both, independently — registry P-15), declarations merged with
   initialisations ("Code modernization: merge declarations and
   initializations"), no declarations hiding in macro expansions.
7. **Warnings to zero** under `-Wall -Wextra -Wpedantic` on g++ and clang:
   signed/unsigned comparisons, unused parameters/variables/functions,
   shadowing, missing `override` consistency, overloaded-virtual hiding
   (fix with using-declarations), unused private fields, self-assignment,
   `long double` passed to `double` functions. Warning *mitigation* by
   casts is acceptable only where the cast states a true fact; otherwise fix
   the code. Lint configuration (`.clang-format`, `.clang-tidy`) is committed
   in this stage so style stops depending on taste (registry P-12/P-13).
8. **Format normalisation**: apply the formatter to the whole tree in its
   own phase(s) ("Warnings fixed, linted format"; "code format: indent with
   spaces"; "braces at the end of first line"), separated from semantic
   changes so diffs stay readable. Formatting a million lines is one
   codemod phase with a full gate, not a thousand mixed diffs.

Exit criteria: `warnings = 0` both compilers, `krDefinitions = 0`,
`macrosFunction`/`macrosConstant` at their floor (only include guards and
genuine conditional-compilation remain), gate green, counters recorded.

## 8. Stage 3: module split and package architecture

Goal: every class and enum in its own module, modules grouped in layered
packages, dependencies acyclic and downward. dcrawCpp is the textbook early
example: "new module strategy, using empty new files", then extraction by
responsibility — globals, options, I/O functions, image representation,
then one raw-loader module per camera family (Canon, Nikon, Sony, Kodak,
Pentax, PhaseOne, ...), interpolators, postprocessors, persistence
readers/writers. povCpp: "Structs and unions are classes now, and each class
is in its own module" (day one), "Each class in its own module", "Empty
modules removed", "Modules and class names are coherent", "Architecture
review, classes in conceptual levels".

Rules:

1. **One class or enum per module.** File name = class name, `.h` + `.cpp`
   (`.txx` for template definitions). Aggregator headers that only include
   others (dcrawCpp `Interpolator.h`) are transitional and get a removal
   phase. Empty placeholder modules are a legitimate *starting* strategy
   (create the target file set, move code into it incrementally) but the
   stage is not done while placeholders remain.
2. **Include guards** on every header: `#ifndef __CLASS_NAME__` /
   `#define __CLASS_NAME__` / `#endif`, guard derived from the class name in
   upper snake case, disambiguated with a package prefix when needed
   (`__JAVA_UTIL_RANDOM__` vs a hypothetical other `Random`). Never
   `#pragma once`. Duplicate guards in the link closure are a build failure
   (class audit, section 6.3). ("No repetition guards normalized", povCpp.)
3. **No forward declarations as an include dodge** ("Removing class forward
   declarations"; "Class forward declarations replaced by proper includes").
   Include what you use; simplify includes by breaking dependency cycles,
   not by hiding them ("Architecture: simplifying #includes", "Decoupling
   #includes", "module dependencies clear"). A forward declaration is
   acceptable only inside the `java::` layer style for mutually referencing
   emulation classes, and is recorded.
4. **Packages by conceptual level.** Default layering, adapted to the domain:
   `app` (entry point, options, orchestration) → `io` (parsers, readers,
   writers; one small parser class per grammar concept — povCpp split its
   parser in 31 numbered phases and ended with per-concept parsers such as
   `ColorParser`) → `environment` (domain model: geometry, scene, material)
   → `render`/processing (algorithms) → `common` (support: logging,
   statistics, configuration). Persistence readers/writers live under `io`
   (dcrawCpp `src/persistence/readers|writers`), never inside the model.
   Package names are lowerCamelCase directories; class names PascalCase.
5. **Dependency direction is enforced**, by the build (separate OBJECT/static
   libraries per layer where practical) and by a dependency audit
   (dependencyGraphAnalyzer or an include-graph script): no upward edges, no
   cycles between packages. Decoupling phases in the histories are mostly
   about restoring this direction ("Render decoupled from io", "Io decoupled
   from render", "Geometry decoupled from material", "Scene contains
   Geometry, is not a Geometry").
6. **Move, don't copy.** When a module moves to its package (or later, to
   Vitral), the old location is deleted in the same phase. Mirrored copies
   are how povCpp accumulated a 1,784-file stale `base/`; the rule that
   replaced it is: one definition, external dependency, sync by version.
7. **CMake lists are explicit** and updated in the same commit as file
   moves; a file not in the build does not exist.

Exit criteria: `multiClassFiles = 0`, `nameMismatch = 0`,
`guardViolations = 0`, `duplicateClasses = 0`, package graph acyclic and
downward, gate green.

## 9. Stage 4: from C structures to classes

Goal: object-oriented structure with Vitral naming, still with public
attributes (encapsulation is Stage 5; doing both at once makes phases
unreviewable). This is the longest stage in all three histories.

1. **Structs and unions become classes** with public attributes first
   ("Structs and unions are classes now"; dcrawCpp `ColorRgb`,
   `CameraImageInformation`, `Options` with public data). Misleading unions
   become explicit fields or a class hierarchy ("removing misleading union
   in favor of explicit fields", "ELEMENT union ... Element class
   hierarchy"). `void*` data channels become typed attributes or hierarchy
   ("Geometry not using generic void * for data" — rpkCpp marked these
   "Fundamental:").
2. **Functions become methods**, family by family ("Moving functions to
   class methods", "Putting functions inside classes as methods", parts
   1-6; "Migration from functions to methods: Shaft public methods", then
   private methods). The class that owns the data owns the operation.
   Remaining free functions are a counter with a phase each.
3. **Globals become class attributes, then context objects.** First gather
   them ("global vars extracted to module", dcrawCpp; "Moving global
   variables to class attributes", parts 1-4, povCpp; "global variables
   replaced with static class attributes", rpkCpp), then eliminate the
   static state by passing explicit context/configuration/statistics objects
   ("Replacing globals and static methods for thread safe parameters",
   parts 1-8; "Statistics attributes replaces global variables"). Global
   *instances* with shouty names (`OPTIONS_values`) are transitional debt,
   counted in `globals`.
4. **Type-tag dispatch becomes hierarchy.** C vtable structs and
   `geometryType`-style tags become C++ class hierarchies with virtual
   methods ("C style virtual functions tables migrated to C++ class
   hierarchy", "Tag geometryType dispatch replaced by C++ polymorphism");
   residual tags only where the tag is data, not dispatch (CSG node kind),
   recorded in decisions. `dynamic_cast` confined to parser/builder code,
   never in hot loops.
5. **Naming normalisation**, package by package, with rename maps kept:
   classes PascalCase semantic nouns; methods lowerCamelCase verbs
   (`doIntersectionFirstHit` style: operation names say what they do);
   attributes semantic camelCase (section 10.2); no abbreviations that need
   a glossary (`colour` to `color` in code — external format spellings stay
   compatible: povCpp accepts both in `.pov` files, code says `ColorRgba`);
   consistent pairs (`get`/`set`, `import`/`export`, `read`/`write`);
   "Standard names for classes and functions/methods", "Names normalized
   for variables and functions", identifier updates per package in rpkCpp
   (geometry, patch, galerkin, mgf reader, options, BRDF, kdtree, ...).
   Renames are their own phases, never mixed with behaviour change.
6. **Big classes split by responsibility.** Parser god-classes, renderer
   god-classes and "util" dumping grounds are decomposed ("Parse decoupled
   in several small classes", "Bezier class splitted in smaller modules",
   "Internal bakedScene structures extracted to classes", "Image and
   geometry structures extracted to classes"). A class over ~1,000 lines is
   a candidate; a class with two reasons to change is a certainty.
7. **Constructors and value semantics.** Classes get proper constructors
   (no `init()` rituals), copy constructor/assignment where copies happen
   ("Geometry class hierarchy uses C++ copy constructor", "Material using
   copy constructor"), destructors that release owned resources; ownership
   is stated in comments where raw pointers remain (who deletes what).
   Memory-leak campaigns belong here and in Stage 6 (povCpp: 14 numbered
   leak-fix phases before parallelising; rpkCpp: repeated "Memory leaks
   mitigation"). Leak counter measured on the corpus, target 0.

Exit criteria: `voidStar = 0`, `unions = 0` (or recorded exceptions),
`globalFunctions = 0` except `main`, `globals` reduced to explicit context
objects, `typeTags` at recorded floor, naming violations trending to 0,
leaks 0 on corpus, gate green.

## 10. Stage 5 and 6: encapsulation, immutability, thread-safety

### 10.1 Encapsulation (Stage 5)

Attributes become private, class by class, package by package ("Getters and
setters in environment layer", "...in render", "...in Camera", "...in other
classes, part 7"; rpkCpp "making fields private (Material)", then per
accessor for `RayHit`). Rules:

- Accessors `getX()` / `setX(value)`; boolean predicates may be `isX()` /
  `hasX()`. The setter parameter is named `value`.
- No friend classes ("No friend classes", povCpp). If a friend seems needed,
  the API is missing an operation; add the operation.
- Builders for incrementally-constructed objects (`PovRayMaterialBuilder`):
  parsers accumulate into a builder, the product class stays clean and can
  become immutable in Stage 6.
- Configuration objects for option clusters (`RendererConfiguration`,
  `RpkConfiguration`, `Options`): no method takes more than 15 parameters
  (povCpp's explicit rule; the commit that enforced it is annotated
  "(performance hit)" and the hit was accepted and recorded — the model for
  section 6.4). Parameter objects are immutable snapshots where possible
  (`CameraSnapshot`, the immutable camera copy).
- Statistics/counters in dedicated statistics classes passed explicitly
  (`GeometryStatistics`, `RenderRayStatistics`, ...), never global counters;
  logging through `Logger`, never `printf` scattered in model code
  ("Using Logger for info messages", "Output messages cleaned", "Cleaner
  logs").

### 10.2 Attribute naming (normative, from Vitral)

From `doc/attributesGettersAndSettersNames.md`, enforced by an audit script
in the model of `scripts/checkAttributeNames.py`:

- Semantic camelCase, no leading/trailing `_`, no snake_case, no 1-2 letter
  names (`height`, not `h`; `bottomRadius`, not `r1`).
- Accessor name matches attribute name (`bottomRadius` ↔
  `getBottomRadius()`/`setBottomRadius(value)`), because generic editors and
  control specifications derive accessors from attribute names.
- Exceptions, recorded in the audit script, not improvised: value types
  (vectors, colors, pixels, quaternions, matrices) whose accessors are the
  component names (`x()`, `r()`) and whose C++ storage may be `x_`, `r_`;
  established notation (coordinates `x y z w u v`, plane `a b c d`, ray
  parameter `t`, paper notation with citation); third-party API emulation
  (`java::` layer); external formats (JSON keys, file columns, shader
  uniforms) keep their external names.
- Same names across ports; Java is the reference where a Java counterpart
  exists.

### 10.3 Immutability (Stage 6)

Value classes become immutable, family by family ("Making classes
immutable", parts 1-9, povCpp; `Vector3Dd`, `ColorRgb`, `Ray`, `Material`,
`Light`, `CameraSnapshot` in Vitral; "ColorRgb with no setters", rpkCpp):

- Attributes private, set only by constructors; no setters; operations are
  `const` and return new instances (`add`, `multiply`, `normalized`,
  `withX(...)` copiers, `copyOf(...)` factories).
- Equality and hashing where the class is used in containers
  (`equals`/`operator==`, `hashCode` with the 31-multiplier recipe),
  `toString()` returning `java::String` for diagnostics.
- Component expressions evaluated in a fixed left-to-right order so results
  are bit-identical across ports and compilers (stated in `ColorRgb`).
- Mutable classes that remain (scene containers, builders, statistics,
  caches) say so, and their mutation points are explicit methods.
- Immutability is what makes the next step safe: **thread-safety**.
  Remaining statics and globals are eliminated or made thread-local by
  design; geometry/model operations become reentrant ("Making geometry
  thread-safe / reentrant"); per-thread state lives in worker/context
  objects (`RenderWorker`, tile generators); shared caches are either
  immutable after construction, locked (`java::util::concurrent::locks`),
  or sharded. Only after this does parallel execution get switched on
  (section 12.1) — povCpp's order was immutability (Jun 18-19), thread-safe
  parameters (Jun 19), leak campaign (Jun 21), parallel renderer (Jun 21).

Exit criteria: `publicAttributes = 0` outside recorded value-type
exceptions, `settersOnValueClasses = 0`, `globals = 0` mutable statics
outside recorded caches, naming audit green, gate green including a
parallel-run golden comparison where parallelism exists.


## 11. Stage 7: Vitral assimilation

Goal: everything Vitral already provides is used from Vitral, in Vitral
style; the local code keeps only what is genuinely specific to the migrated
program. This stage has two halves: substrate replacement (11.1-11.3) and
architecture convergence (11.4-11.6).

### 11.1 The `java::` substrate replaces the STL and C library

Vitral's C++ port emulates the Java standard library in namespace `java`
(classes outside `vsdk`, following the JDK API: "java abstraction layer
following JDK API", "aligning vitral java abstraction layer with JDK API").
The reason is port parity: the same class and method names exist in the Java,
C++, Turbo C++ and TypeScript ports, so knowledge moves between ports
mechanically. Migrated code adopts it wholesale:

| Replace | With | Notes from history |
|---|---|---|
| `std::string`, `char*` text, `char[]` buffers | `java::String`, `java::StringBuilder` | Vitral migrated in 5 numbered parts (2026-05-26). `c_str()` only at C API boundaries. |
| `std::vector` | `java::ArrayList<T>` (+ `.txx` include rule, registry P-30) | 6 numbered parts in Vitral; "Geometry lists using ArrayList", "Static arrays replaced by ArrayLists", "BlobList replaced by ArrayList" in povCpp; "patch lists using ArrayList" in rpkCpp. |
| `std::map` / `unordered_map` | `java::HashMap<K,V>` | "Vitral sync, HashMap and Collections". |
| `std::set` | `java::ArrayList` or `java::TreeSet` | Vitral chose ArrayList where order/duplicates allowed. |
| `std::deque` | `java::ArrayDeque` | |
| `std::priority_queue` | `java::PriorityQueue` | povCpp made its pool a template over it; "Optimization by making a better use of PriorityQueue". |
| `<algorithm>` | `java::Collections`, `java::Math`, specific headers | "migrate from <algorithm> to java::Math and specific headers", parts 1-2. |
| `std::thread`, raw pthreads | `java::Thread` + `java::Runnable`; `java::util::concurrent` `ExecutorService`, `Executors`, `Future`, `Callable`, `ConcurrentLinkedQueue`, `atomic::AtomicLong`, `locks::ReentrantLock`/`Condition` | "java support for multi-threads with pthreads" — pthreads live *inside* the layer, never in project code. |
| `rand()`/`srand()`, ad-hoc RNGs | `java::Random` | Same 48-bit LCG as Java: same seed, same sequence across ports. Replacing a different RNG changes stochastic goldens: section 3.4(4) + re-baseline protocol. Seed explicitly; never seed from time in tests. |
| Raw sockets, `getaddrinfo` | `java::net::Socket`, `ServerSocket`, `DatagramSocket`/`DatagramPacket`, `InetAddress`, `InetSocketAddress`; `java::nio::channels` where non-blocking is needed | "java net abstraction layer revisited". |
| `FILE*`, fds, `std::fstream` | `java::io` streams/readers/writers, `java::io::File`, `java::nio::file::Files`/`Path`, `java::nio::ByteBuffer` | "Normalizing file operations", "FileLocator in vitral". |
| `printf` diagnostics | `Logger` (Vitral common/logging), `java::io::PrintStream`/`PrintWriter`, `java::util::Formatter` | Output contract changes are section 3.4(2); internal diagnostics are free. |
| Regex libraries | `java::util::regex::Pattern`/`Matcher` | |
| Hash/checksum code | `java::security::MessageDigest` | |
| Hand-rolled CLI parsing | Vitral `common/commandLineOptions` package | "command line options processor moved to vitral" (rpkCpp); CLI surface itself unchanged unless decided. |
| Ad-hoc epsilon/format helpers | `VSDK::EPSILON`, `VSDK::formatDouble` | Epsilon as a parameter where algorithms need it ("EPSILON is now a parameter", "Polynomial epsilon is a parameter"), not a hidden global. |

Rules:

- Replacement is package by package, one substrate family per phase series,
  gated each time; counters `stlUses`, `cStringUses`, `pthreadUses`,
  `rawFileIo`, `randUses`, `socketUses` go to 0 in project code. (The
  `java::` layer itself, and thin platform adapters, are exempt and live
  outside the migrated packages.)
- If the `java::` layer lacks something, **extend the layer following the
  JDK API** (new class/method with Java name and semantics, in the matching
  `java/...` package, private helpers prefixed `_` as in
  `_HashMapEntry.h`, `_SocketInputStream.h`) instead of falling back to the
  STL locally. The extension is a candidate contribution back to Vitral
  (section 12.2). Inventing a non-JDK API in the layer is a decision-log
  entry with rationale.
- Semantics first: where STL and `java::` semantics differ (iteration
  invalidation, hash ordering, exception vs status return), the phase brief
  states the difference and the equivalence test. Hash-order-dependent
  output is a determinism bug to fix, not to preserve.
- Exceptions: the layer throws `java::` exception types mirroring Java
  (`IOException`, `IllegalArgumentException`, ...); persistence checked
  operations return status instead (11.2). Project code does not invent its
  own exception hierarchy where a `java::` one fits.

### 11.2 Persistence through `PersistenceElement`

All binary/text format reading and writing goes through Vitral's
`vsdk::toolkit::io::PersistenceElement` (in the C++ port, global namespace
class `PersistenceElement`, header `vsdk/toolkit/io/PersistenceElement.h`):
a positioned channel of typed data bound to a file, stream, memory buffer or
remote resource, with width- and byte-order-explicit operations
(`readInt32LE`, `readUInt16BE`, `readFloat64LE`, `readAsciiLine`,
`readUtf8String`, `readFixedSizeAsciiString`, ...), `seek`/`position`/
`length`/`skip`, label hints (`startLabel`/`endLabel`) for format structure,
and `PersistenceStatus` returns (`PERSISTENCE_OK`,
`PERSISTENCE_END_OF_STREAM`, `PERSISTENCE_IO_ERROR`,
`PERSISTENCE_INVALID_ARGUMENT`, `PERSISTENCE_NOT_SEEKABLE`) instead of
exceptions. Implementations: `FilePersistenceElement`,
`GzipPersistenceElement`, `MonitoredPersistenceElement`.

Migration rules (rpkCpp: "Replacing cstdio by PersistenceElement";
"WRL persistence decoupled from rendering, now using just the scene model";
"MGF persistence moved to vitral"; povCpp: io geometry decoupled from scene,
image writer decoupled from sampler):

- Readers/writers depend on the model and on `PersistenceElement`, never on
  rendering/processing and never on `FILE*`. The model never depends on
  readers/writers.
- Byte order and width are explicit at every call; no `fread(&struct)`, no
  dumping in-memory layout, no assuming host endianness (dcrawCpp's
  "little endian constants and math macros in its own module" is the
  transitional form; the final form names endianness in the operation).
- Round-trip tests per format: read → write → byte-compare; read of golden
  files → model assertions. Format bytes are an external contract
  (section 3.4(2)).
- Error handling: checked operations return status; the caller decides.
  Readers do not call `exit`, do not print and continue silently, and report
  filename + offset on failure ("Image error logs includes filename").

### 11.3 Domain reuse from Vitral

Inventory every local class against Vitral's packages and adopt, in this
order of increasing coupling: `common` (linealAlgebra `Vector2Dd/3Dd/4Dd`,
`Matrix4x4d`, `Quaternion`; color `ColorRgb/Rgba`, palettes, tone mapping;
statistics; logging; command-line options), `numericalAnalysis` (polynomial
solvers — povCpp moved its solver to Vitral after revisiting its design and
making epsilon a parameter), `media` (images `RGBAImage...`,
`IndexedColorImage...`, solid textures), `environment` (geometry, scene,
material, camera, lights), `io` (image persistence, mesh/scene readers),
`render` (raytracing contracts, shaders), `processing`, `physics`,
`animation`, `gui` adapters.

Adoption pattern, repeated throughout povCpp/rpkCpp history ("Migrating to
vitral Vector3Dd class", "Using Triangle from Vitral", "Light hierarchy
moved to Vitral", "Using Intersection class from Vitral", "Camera from
vitral being used", "material model revisited, using vitral model"):

1. Align names/semantics locally first (rename local class/methods to the
   Vitral contract, "Vitral alignment: ..." commits).
2. Switch the implementation to the Vitral class; delete the local one.
3. Gate: goldens AE = 0. If bits move, the cause is understood and recorded
   before proceeding (inlined `Vector3Dd` doubled performance; a transform
   bug was found and fixed the same week — both recorded).
4. Where the local class is *better* or more general, promote it into Vitral
   instead (section 12.2) and then consume it from there. Solid textures
   and the polynomial solver travelled this road from povCpp; Galerkin,
   tone mapping, MGF/WRL persistence and command-line options from rpkCpp.

### 11.4 Architecture convergence and dead code

- Layer decoupling completed: `io` ↔ model ↔ processing/render separated;
  parser context separated from scene elements; material separated from
  geometry; statistics separated from algorithms. Each decoupling is a
  phase series with the dependency audit as its counter.
- Dead code removed with evidence: compiler unused warnings, coverage
  showing unreached code, link closure analysis. ("Dead code cleanup",
  "Removing unused code", parts 1-2, "Cleaning unused methods/branches",
  "Empty modules removed", "Unused constructors clean up".) Removing code
  that is reachable but untested is not dead-code removal; it is a feature
  decision (section 3.4).
- Duplicated subsystems unified (two list implementations, two color types,
  two parsers for one format) — one survives, chosen by gate + performance,
  the other deleted.
- Algorithmic structure made explicit: hierarchies and interfaces where
  variation exists (`BoundingVolumeHierarchy` interface, intersector
  families, shader pipeline as separate classes per shading step), baked/
  prepared representations for hot loops where measurement justifies them
  (povCpp baked scene; Vitral `PreparedScene`), with the bake step itself a
  named, tested transformation.

### 11.5 Documentation and references

- README: what it is, compatibility guarantees, build, run, architecture
  summary with layer table, licence.
- `doc/`: design objectives, architecture notes, performance notes/analysis,
  plans for remaining work, references directory with the papers the
  algorithms implement, cited in code as `[PERL1985]`, `[ROTH1982]` style
  keys ("paper citations added to texture implementation modules").
- Comments: explain why, contracts, invariants, ownership, numerical
  caveats; remove verbose/restating comments ("Verbose comments removed
  from code", "Modernized comments", "Removing old-fashioned styling
  comments from headers and footers"). Class-level `/** ... */` doc comments
  in the Vitral style for public contracts.

### 11.6 Exit criteria

Substrate counters at 0, persistence through `PersistenceElement`,
`localDuplicatesOfVitral` at recorded floor (each survivor justified),
dependency audit clean, gate green.

## 12. Stage 8: performance, parallelism, convergence

### 12.1 Parallelism and performance recovery

- Parallelise only after Stage 6 (immutability/thread-safety) and a green
  leak campaign. Pattern: work decomposition into tiles/tasks, worker
  objects with per-thread context and statistics merged at the end,
  executor from `java::util::concurrent`, serial path kept and gated
  (serial goldens AE = 0; parallel goldens AE = 0 or tolerance-registered
  with measured bounds). Thread count is a command-line/configuration
  parameter, never hard-coded; tests run serial and parallel.
- Performance-review series: profile, hypothesise, change one thing,
  measure on the panel, keep or revert by the table. povCpp's 28-part
  series and its `doc/performanceAnalysis.md` / `performanceNotes.md` are
  the model: every part records baseline, change, result. Inlining hot
  value-class operations, baked/prepared scenes, container choice
  (`PriorityQueue` use), dispatch cost (virtual call vs tag vs table) are
  decided by measurement, with the losing alternatives recorded.
- Accepted architecture hits from earlier stages are recovered here or
  escalated (section 6.4).

### 12.2 Promotion into Vitral (assimilation proper)

For each generally useful package in the migrated project:

1. Decouple it from project-specific types (the Galerkin pattern: dissolve
   the coupling to local `Patch`/`Scene` into immutable snapshots, index
   identity instead of pointers, narrow interfaces; counters for coupling
   mentions go monotonically to 0).
2. Generalise names and contracts to Vitral style; add unit tests and
   examples in Vitral's testsuite form.
3. Move it into the matching Vitral package; the project then consumes it
   from the external Vitral checkout (`VITRAL_HOME`, pinned version
   reference), and the local copy is deleted. Sync commits ("Vitral sync")
   update the pin deliberately, gated like any phase.
4. Licence check before the move (section 3.4(1)); provenance and citations
   travel with the code; name equivalences to upstream recorded
   (`doc/cgalNameEquivalences.md` model).

The end state is the protein: the migrated program contains its specific
application logic and consumes the minimal Vitral closure it needs, with
goldens still AE = 0. Minimality is auditable: removing any consumed Vitral
module breaks the build or a test.

### 12.3 Multi-port note

If the migrated knowledge is promoted into Vitral, port parity (Java,
TypeScript, Turbo C++, future Rust) is Vitral's own process and out of scope
here, except that C++ code written in this migration must not make parity
impossible: `java::` substrate, Java-style names, deterministic evaluation
order, no C++-only idioms in promoted packages (no operator-overload-only
APIs, no template metaprogramming beyond the container style, no exceptions
across the persistence boundary).

## 13. Final audit and definition of done

The orchestrator runs the full gate and produces the closing audit:

- [ ] Clean checkout, one script builds, zero warnings g++ and clang
      (and platform gate where applicable).
- [ ] The root and each port have their `scripts/` folder with the minimum
      scripts of section 5.3, and they work.
- [ ] Full golden corpus AE = 0 / byte-identical; tolerance registry
      entries each still justified and measured.
- [ ] Unit tests green; coverage ≥ Stage-1 baseline (normally much higher).
- [ ] Performance panel table vs original baseline; regressions explained
      or recovered.
- [ ] Leak/sanitizer clean on the corpus; parallel and serial runs gated.
- [ ] All debt counters at target or recorded floor with justification.
- [ ] Style registry audit (section 14) mechanically checked where
      possible: guards, one-class-per-file, naming, include order, no STL,
      no globals, duplicate-class audit.
- [ ] Package dependency graph acyclic, downward, documented.
- [ ] Vitral consumed externally at a pinned version; local duplicates
      deleted; promoted packages listed with their Vitral locations.
- [ ] README, `doc/`, references, licence, migration log complete;
      decisions and re-baselines all recorded.
- [ ] `status.md` final; blocking queue empty or explicitly handed over.

Only then does the orchestrator notify the user that the migration is done,
with the audit summary. That notification, stage-boundary summaries and
blocking decisions are the only unsolicited messages in the whole process.


## 14. Style and pattern registry

Every pattern below was observed in Vitral, povCpp, rpkCpp or dcrawCpp
(commits, files or documents named in the evidence column). Phase briefs cite
rules by id. Where the examples disagree (early dcrawCpp vs current Vitral),
the current Vitral form wins and the older form is marked transitional.

### 14.1 Files, modules, guards, includes

| Id | Rule | Evidence |
|---|---|---|
| P-01 | One class or one enum per module; file name equals class/enum name (`PovRayMaterial.h/.cpp`, `GeometryContainment.h`). Template definitions in `.txx` beside the `.h` (`ArrayList.h` + `ArrayList.txx`). | povCpp "each class is in its own module", "Module names consistent with classes contained"; Vitral tree |
| P-02 | Include guards are classic `#ifndef __CLASS_NAME__` / `#define __CLASS_NAME__` / `#endif`, guard = class name in upper snake case wrapped in double underscores; package prefix added only to disambiguate (`__JAVA_UTIL_RANDOM__`, `__POV_RAY_MATERIAL__`, `__VECTOR_3_DD__`). **Never `#pragma once`.** | All sampled headers in the four projects; povCpp "No repetition guards normalized"; vitral "include guards updated" |
| P-03 | No two headers in the link closure share a guard; no class name is defined by two headers. Enforced by a class-audit script in the build with an allow-list that only shrinks. | rpkCpp `cpp/scripts/classAudit.py` + `classAudit.allow` ("debt to remove, not a precedent") |
| P-04 | Aggregator headers (only includes) and empty placeholder modules are transitional scaffolding with a removal phase. | dcrawCpp `Interpolator.h`, "new module strategy, using empty new files"; povCpp "Empty modules removed" |
| P-05 | No class forward declarations to avoid includes; include what you use. Exceptions inside the `java::` emulation layer are recorded. | povCpp "Removing class forward declarations", "Class forward declarations replaced by proper includes" |
| P-06 | Redundant includes removed; includes simplified by breaking cycles, not by hiding them. | povCpp "Redundant includes removed", "Architecture: simplifying #includes", "Decoupling #includes" |
| P-07 | Include what you use, explicitly: `<cstring>` for `memcpy`, `<cmath>` for `std::sqrt`, etc. Never rely on transitive includes (libc++ vs libstdc++). | vitral `doc/cppConsiderations.md` §8 |
| P-08 | Canonical include order: system/C++ headers, blank line, `java/...` headers, `vsdk/...` headers, project headers, each group alphabetical; own header first in `.cpp` files. | povCpp "Includes in canonical order", "Includes normalized"; vitral "include order normalized", "normalizing includes"; sampled headers |
| P-09 | Include paths are package paths from the source root (`#include "vsdk/toolkit/environment/material/Material.h"`, `#include "java/lang/String.h"`), never relative `../` paths. | Sampled headers in vitral/povCpp |
| P-10 | Packages are lowerCamelCase directories mirroring conceptual layers (`environment/material/povray`, `io/persistence/readers/rawloaders` style, `mathCore/linealAlgebra`); tests mirror main packages. | Vitral/povCpp/rpkCpp trees; dcrawCpp `src/persistence/readers/rawloaders` |
| P-11 | Private helper classes of a package/layer are prefixed `_` (`_HashMapEntry`, `_SocketInputStream`, `_PolyhedralBoundedSolidFace`) and are not public API. | Vitral `java/util`, `java/net`, vsdk tree |

### 14.2 Formatting

| Id | Rule | Evidence |
|---|---|---|
| P-12 | Formatter configuration committed (`.clang-format`: LLVM base, indent 4, tab width 4, never tabs, continuation indent 4, `AlignAfterOpenBracket: DontAlign`, return type on its own line for definitions, braces: after function on new line, after class/struct/enum/namespace on same line, control statements same line, `else`/`catch` same line). Early dcrawCpp used 2-space indent; 4 is the current norm. | povCpp `.clang-format`; dcrawCpp "indent with spaces, tab as 2 spaces" (transitional); rpkCpp "Code format: inline methods and private/public position" |
| P-13 | Lint configuration committed (`.clang-tidy` with identifier-naming: variables, parameters, members, functions, methods all camelBack; `lint.sh --check/--fix` with conservative fix set, section 3.8). | povCpp `.clang-tidy`, `scripts/lint.sh` |
| P-14 | Braces at the end of the first line for control statements; function definitions open brace on its own line. | dcrawCpp "braces at the end of first line"; `.clang-format` BraceWrapping |
| P-15 | One variable declaration per line. | dcrawCpp and povCpp, independently ("Code format, one variable declaration per line") |
| P-16 | Declarations merged with initialisations; no declare-then-assign rituals. | povCpp "Code modernization: merge declarations and initializations" |
| P-17 | Access sections in a consistent order within a class (private state and helpers, then public API; or the `java::` layer's 2-space variant inside `java/...` only). Data members grouped with blank lines by role, trailing `//` comments only where they add information. | Sampled `PovRayMaterial.h`, `java/lang/String.h`, `java/lang/Thread.h` |
| P-18 | Formatting changes are their own commits/phases, never mixed with semantic change. | povCpp "Linted", "Code format, attributes names"; dcrawCpp format commits |

### 14.3 Naming

| Id | Rule | Evidence |
|---|---|---|
| P-19 | Classes/enums PascalCase semantic nouns (`CameraImageInformation`, `GeometryContainment`); interfaces may carry `I` prefix where the family uses it (`ICheckerTextureSlot`); builders suffixed `Builder`, configurations `Configuration`, statistics `Statistics`, snapshots `Snapshot`, workers `Worker`. | All four trees |
| P-20 | Methods lowerCamelCase, verb-first, saying what they do (`doIntersectionFirstHit`, `obtainSphericalThetaAngle`, `epsilonEquals`, `copyOf`, `withX`). Accessors `getX`/`setX(value)`, predicates `isX`/`hasX`; value-type components `x()`, `r()`. | Vitral sampled headers; attributes doc |
| P-21 | Attributes semantic camelCase, no `_` prefix/suffix, no snake_case, no 1-2 letter names; exceptions only as listed in section 10.2 (value-type storage `x_`/`r_`, established notation, third-party emulation, external formats). | vitral `doc/attributesGettersAndSettersNames.md` + `scripts/checkAttributeNames.py` |
| P-22 | Constants `UPPER_SNAKE_CASE`, as `static constexpr` class attributes or a `Config` class; no macro constants. Enum values PascalCase for `enum class` (`GeometryContainment::Inside`), `UPPER_SNAKE_CASE` for C-style status enums (`PERSISTENCE_OK`). | `PovRayMaterial::DEFAULT_NUMBER_OF_WAVES`, `GeometryContainment.h`, `PersistenceElement.h`; povCpp "constants to Config class" |
| P-23 | American spelling in code (`color`, not `colour`); external format spellings remain accepted on input. | povCpp "no more colour at source code, now we see in color", README compatibility note |
| P-24 | No shouty global instance names (`OPTIONS_values`, `CAMERA_IMAGE_information` are transitional dcrawCpp debt); no Hungarian notation; no abbreviations needing a glossary. Renames recorded as rename maps. | dcrawCpp sampled headers; rpkCpp identifier-update series |
| P-25 | Scripts lowerCamelCase `.sh` (`testAgainstGoldenImages.sh`, `benchmarkPanel.sh`, `runCorpus.sh`); numbered corpus scripts keep their numbers (`01_runCubeJacobi.sh`); docs lowerCamelCase `.md` in `doc/` (`performanceNotes.md`, `cppConsiderations.md`); plans named `*Plan.md`. | povCpp/rpkCpp/vitral trees |
| P-26 | Test classes/files mirror the class under test (`EarClippingTriangulatorTest`, `ArrayListTest`); golden data under `etc/goldenImagesForTests/` or `referenceTestImages/`; corpus entries named by output. | Vitral tests, rpkCpp corpus |

### 14.4 Language and API patterns

| Id | Rule | Evidence |
|---|---|---|
| P-27 | ISO C++11, extensions off, `-fno-fast-math -ffp-contract=off`; `bool`, `nullptr`, `constexpr`, `override` (consistent within a class), using-declarations to un-hide base overloads. | povCpp/vitral CMake; cppConsiderations §2-3 |
| P-28 | No `using namespace` in project code; `vsdk`/project classes live in the global namespace; only the emulation layers use namespaces (`java::`, `org::w3c::dom`, `javax::...`). | vitral "not using namespace in base", "OpenGL not using namespace"; rpkCpp "Remove namespaces", "Namespaces cleaned" |
| P-29 | `const` correctness: const methods, const references for inputs, const locals; symbols made const wherever possible, in dedicated sweeps. | povCpp "Making symbols const when possible" 1-2, "start using consts" |
| P-30 | A `.cpp` that constructs/copies/destroys/calls a `java::` container includes its `.txx`; a header whose inline code instantiates container members includes the `.txx` itself. No `-Wundefined-func-template` warnings under clang. | cppConsiderations §1 (the clang link-error class) |
| P-31 | No friend classes; no `void*` generic data; no variant unions; no type-tag dispatch; no global mutable state; no free functions except `main` and recorded utilities. | povCpp "No friend classes"; rpkCpp "Fundamental:" series |
| P-32 | Value classes immutable: private attributes, constructor-only initialisation, operations return new instances, `withX` copiers, `equals`/`hashCode`/`toString`, fixed left-to-right evaluation order. | `Vector3Dd.h`, `ColorRgb.h`; immutability series in povCpp/vitral/rpkCpp |
| P-33 | Ownership stated where raw pointers remain (who deletes, lifetime); destructors release owned resources; leak counter 0 on corpus. Smart pointers are not the house style; explicit ownership + immutability + containers are. | Leak campaigns; `java::Thread` doc comment ("The target is not owned") |
| P-34 | Methods take at most 15 parameters; clusters become configuration/context/parameter objects. | povCpp "All methods receiving 15 or less parameters" |
| P-35 | Epsilon and tolerances are parameters or named constants (`VSDK::EPSILON`), never magic literals scattered in algorithms. | rpkCpp "EPSILON is now a parameter"; povCpp "Polynomial epsilon is a parameter" |
| P-36 | `snprintf`, never `sprintf` (except recorded legacy-port exceptions); read-only text parameters are `const char*` at C boundaries, `java::String` elsewhere; no string literals converted to `char*`. | dcrawCpp/rpkCpp snprintf commits; cppConsiderations §6, §8 |
| P-37 | Never pass `long double`/`long` to `double`/`int` C functions; use `std::` overloads; never assume type sizes. | cppConsiderations §5 |
| P-38 | Platform/API differences handled by feature tests or adapter types, not version macros; compiler/linker flags guarded by compiler and platform in CMake. | cppConsiderations §7-8 |
| P-39 | Errors: `java::` exceptions for API misuse and I/O in the substrate; `PersistenceStatus` returns for checked persistence; `Logger` for diagnostics; no `exit()` in library code; failures report filename/offset/context. | `PersistenceElement.h`; vitral logging; "Image error logs includes filename" |
| P-40 | Determinism: explicit seeds (`java::Random`), no time/PID/address-dependent behaviour in gated paths, hash-order independence, serial path always available and gated. | povCpp tolerance registry; `java/util/Random.h` |

### 14.5 Build, scripts, verification

| Id | Rule | Evidence |
|---|---|---|
| P-41 | Zero warnings is a build property, not an aspiration; warning suppressions are platform-scoped, commented with the reason, and counted. | dcrawCpp README goal; cppConsiderations; povCpp `-Wall -pedantic` |
| P-42 | CMake with explicit source lists; OBJECT libraries per layer where practical; no output-directory overrides that make secondary build trees overwrite the primary binary; Vitral via external checkout (`VITRAL_HOME`, `cmake/Vitral.cmake`), never a copied mirror. | povCpp `CMakeLists.txt` comments, `cmake/Vitral.cmake`; "Vitral is now an external dependency" |
| P-43 | One script per repeatable operation in `scripts/`, `set -euo pipefail`, runnable from anywhere, non-zero exit on failure: compile, lint, golden test, corpus run/check, benchmark panel, coverage, clean. At least `clean.sh`, `compile.sh` and, where a launcher is missing, `run.sh`, at the root and in each port (section 5.3). | povCpp/rpkCpp `scripts/`; vitral `scripts/`, `<port>/scripts/` |
| P-44 | Golden comparison AE = 0; tolerant entries named individually with measured bounds and reasons; re-baselines labelled in commit subjects. | povCpp `testAgainstGoldenImages.sh`; rpkCpp corpus table |
| P-45 | Performance baselines record machine, compiler, flags, commit and build configuration; comparisons are tables, entry by entry. | povCpp `benchmarkPanel.sh` (incl. the stale `-pg` correction note); rpkCpp `perfBaseline.sh`/`perfCompare.sh` |
| P-46 | Coverage reporting wired early and used for corpus adequacy and dead-code evidence. | povCpp "Can generate accumulative coverage reports", `parseCoverage.sh` |

### 14.6 Comments and documentation

| Id | Rule | Evidence |
|---|---|---|
| P-47 | Class/contract doc comments `/** ... */` stating purpose, invariants, ownership, numerical caveats; `//` for local explanation; no restating-the-code comments; no licence banners duplicated per file where the project licence file governs (original notices preserved, section 1.7). | Sampled Vitral headers; povCpp "Verbose comments removed", "Modernized comments" |
| P-48 | Algorithms cite their papers with `[KEYYEAR]` references in code and `doc/references/`. | povCpp `[PERL1985]`, `[ROTH1982]` |
| P-49 | Design decisions, plans and performance analyses live in `doc/*.md`, written before or with the work, not reconstructed after. | povCpp `doc/designObjectives.md`, `performanceAnalysis.md`; vitral `doc/*Plan.md` |

### 14.7 Commit and phase conventions

| Id | Rule | Evidence |
|---|---|---|
| P-50 | Commit subject names the single concept changed, in English, imperative or noun phrase: "Moving macros to inline functions for colorAdd", "Refactor: making fields private (Material)", "Vitral alignment: Geometry::normal is private", "Cpp port: using ArrayList instead of STL vector (part 3)". Series numbered "(part N)". | All three histories |
| P-51 | Consequences annotated in the subject: "(performance hit)", "(Golden images re-baseline)", "bug fix ... scene recovered". | povCpp history |
| P-52 | Reverts and rejected experiments are honest commits with the negative result recorded; never force-pushed away. | povCpp ANTLR rejection; rpkCpp reverts |
| P-53 | Sync/promotion commits name the direction: "Vitral sync", "Solid textures moved to vitral library", "Migration of geometry and scene to vitral, part N". | povCpp/rpkCpp histories |

## 15. Worked decomposition pattern

For a newly arrived codebase, the orchestrator's first decomposition looks
like this (phase counts scale with the inventory; order is fixed):

1. Stage 0: import, build, CMake, inventory. (3-10 phases)
2. Stage 1: corpus, goldens, unit tests, panel, coverage, scripts.
   (5-20 phases; corpus growth continues opportunistically in later stages
   whenever a subsystem lacks coverage.)
3. Stage 2: compile-as-C++, headers, types, macros by family, unsafe C
   library, declarations, warnings, formatting. (Sharded by package;
   macro families and warning classes are natural phase units.)
4. Stage 3: empty-module scaffolding per target package, extraction by
   responsibility, one-class-per-file completion, guards, include cleanup,
   dependency audit. (dcrawCpp's 60 commits are roughly this stage for a
   10K-line program.)
5. Stage 4: structs to classes, functions to methods by family, globals to
   attributes to context objects, hierarchies replacing tags, naming by
   package, big-class splits, leak campaign. (Usually the largest count;
   povCpp spent ~150 phases here.)
6. Stages 5-6: encapsulation by layer, builders/configurations, immutability
   by value-class family, thread-safety. (~50 phases in povCpp.)
7. Stage 7: substrate families (String, containers, Math/Collections,
   Random, Thread/concurrent, net, io, regex, digest, CLI), persistence,
   domain adoption class by class, decoupling, dead code, docs.
8. Stage 8: parallelisation, performance series, promotion to Vitral,
   protein minimality audit.
9. Final audit (section 13).

A phase that grows beyond twice its brief estimate is split by the
orchestrator; a stage whose counters stall is re-inventoried. The plan is a
control loop over counters, not a script: stages give order, counters give
phases, the gate gives truth.

## Appendix A. Evidence timelines (condensed)

**dcrawCpp** (60 commits, Jul 2023): pristine `dcraw.c` v9.28 import →
empty-module strategy → endian/math macros module → snprintf → globals
module → options class → format rules (spaces, braces, one declaration per
line) → sample data per camera → unused code removal → standard unsigned
types → I/O modules → image representation module → raw-loader modules per
camera family → interpolators/postprocessors/persistence packages. Stopped
with globals, public attributes, mixed snake_case/camelCase naming, C
strings and aggregator headers: Stages 0-3 substantially done, 4 begun.

**povCpp** (440 commits, May-Dec 2026): modernised build + CMake + zero
warnings + structs-to-classes + one-class-per-module (May 16) → methods,
naming, C++11 headers, constants/inline instead of macros, parser split
(May 17) → layers, Logger, Java-like classes instead of STL, globals to
attributes, coverage (May 23-24) → parser reorganisation ×31, ANTLR
experiment rejected (May 24-27) → includes, bool, Vitral Vector/Matrix
adoption, solid textures, color model, canonical includes, no friends,
const sweep, enum normalisation, `java::Math`, solid textures and
polynomial solver promoted to Vitral (Jun 7-14) → hierarchies replace
vtables/tags, ArrayList adoption, getters/setters by layer, guards,
immutability ×9, thread-safe parameters ×8, ≤15 parameters, builders,
leak campaign ×14, parallel renderer (Jun 15-21) → forward declarations
removed, Intersection/Camera/statistics from Vitral, golden re-baselines
labelled, performance review ×28 (Jun 22-Jul 4) → Vitral alignment series,
light hierarchy to Vitral, baked-scene classes (Jul 5-7) → geometry/scene
migration to Vitral ×11, basic alignment completed (Nov) → java layer
following JDK API, Vitral as external dependency, GPL-3.0 recorded,
generalised raytracing interface (Dec).

**rpkCpp** (1,625 commits, Dec 2023-Dec 2026): base C++ port without Motif,
test scripts normalised, verification script (first week) → classes to
packages, macros to inline functions family by family, identifier updates
package by package, list macros unrolled then ArrayList, `void*` and union
elimination ("Fundamental:"), snprintf, warnings mitigation (Jan-Feb 2024)
→ functions to methods, fields private class by class and accessor by
accessor, global variables to class attributes (Mar-May 2024) → multi-port
parity discipline, encapsulation campaigns, `PersistenceElement` replacing
cstdio, namespaces cleaned then removed, immutable ColorRgb (2026) →
alignment with Vitral, golden corpus table, class audit, packages promoted
to Vitral (linear algebra, image infrastructure, tone mapping, material
model, MGF/WRL persistence, command-line options, Galerkin), Vitral as
external library, parallel solvers gated against goldens (Nov-Dec 2026).

**Vitral** (target state): C++11 port, `java::` substrate following the JDK
API (String/ArrayList/HashMap/ArrayDeque/Collections/Math migrations in
numbered parts, May 2026), immutable value classes, attribute naming rules
with audit script, include-guard discipline, portability rules in
`doc/cppConsiderations.md`, `PersistenceElement` typed persistence,
statistics/logging/configuration packages, golden-image parity across ports.

## Appendix B. Templates

### B.1 Phase brief

```text
Phase: <stage>.<n>  Title: <single concept>
Start from: <branch/commit>   Shard: <packages/files>
In scope: ...   Out of scope: ...
Counters to move: <name> <before> -> <target> (measure: <command>)
Registry rules: P-xx, P-yy
Method constraints: ...
Forbidden: behaviour change / renames outside scope / golden changes
Gate: fast | full   Commands: scripts/compile.sh; scripts/<tests>; ...
Deliverable: commits on phase branch (subjects per P-50) + phase report
Stop conditions: gate red after 3 substantive attempts; blocking decision
  (section 3.4) required; scope > 2x estimate (propose split)
```

### B.2 Phase report

```text
Phase: <id>  Result: green | red | split-proposed | blocked
Commits: <hashes + subjects>
Files touched: <count>  Lines: +<a>/-<b>
Counters: <name> <before> -> <after> (each)
Gate: tier, warnings, unit tests x/y, golden AE summary, perf table ref
Decisions taken: ... (for decisions.md)
Surprises / bugs found: ...
Follow-up phases proposed: ...
```

### B.3 Blocking decision entry

```text
Decision needed: <one sentence>
Why it blocks: <fronts waiting on it>
Options: A ... B ... (trade-offs, evidence, reversibility)
Recommendation: <option> because ...
Default if unanswered: migration continues on independent fronts;
  this front stays parked at <commit>.
```

### B.4 Ledger line

```text
<date> | <phase id> | <title> | merged|rejected|split | <commit> |
gate: <tier/result> | counters: <deltas> | notes: <re-baseline/perf hit>
```
