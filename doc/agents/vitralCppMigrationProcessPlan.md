# Vitral C/C++ Migration Process Plan

## 0. Purpose and audience

This document is an executable process specification for AI programming agents.
It defines how to take a program written in K&R C, ANSI C or C++ (of any
vintage) and migrate it, gradually and verifiably, into a project aligned with
[Vitral](https://github.com/OscarChavarro/vitral): its code style, its package
architecture, its `java::` abstraction layer and its persistence model, so that
its knowledge can be assimilated into Vitral itself (the Borg strategy of
[VitralBorgStrategy.md](VitralBorgStrategy.md)) and the program becomes a minimal
application over it.

The process is in use by several projects, which cite its section and rule
numbers: **do not renumber them**. Paths such as `doc/...` and `scripts/...` are
of the project under migration, unless the text says that they are of Vitral.

It is designed for **totally unattended execution**. A migration may take
hundreds of phases, and the target may have millions of lines. The user must not
be blocked for permissions, progress reports or trivial choices. Section 3
defines the two-agent organisation that makes this possible, and section 3.4 the
only decisions that may interrupt the user.

These projects are the examples to consult:

| Project | Origin | What it shows |
|---|---|---|
| [povCpp](https://github.com/OscarChavarro/povCpp) | POV-Ray 1.0, K&R/ANSI C | A complete migration: golden images with absolute error 0, performance panel, Vitral as an external dependency |
| [rpkCpp](https://github.com/OscarChavarro/rpkCpp) | RenderPark radiosity engine, C with a Motif UI | Shared corpus table, class audit, several ports, packages promoted to Vitral |
| [dcrawCpp](https://github.com/OscarChavarro/dcrawCpp) | `dcraw.c`, one ANSI C file | An unfinished migration: modules by responsibility, with globals, public attributes and mixed naming |
| [vitral](https://github.com/OscarChavarro/vitral) | The library itself, C++ port under `cpp/` | The target state: package layout, `java::` layer, `PersistenceElement`, immutable values, portability rules (`doc/cppConsiderations.md`), names (`doc/attributesGettersAndSettersNames.md`) |

The registry of section 14 is normative: a result that compiles and passes its
tests but violates it is not aligned with Vitral and is not done.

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


1. **The program always compiles.** Every commit on the migration branch
   builds. If a phase cannot finish, it is split until each part compiles.
2. **Behaviour is preserved until a decision says otherwise.** The migrated
   program must produce the same outputs as the original for the same inputs,
   bit-for-bit where the original is deterministic (golden images with
   absolute error 0, byte-identical files, identical console output modulo
   documented message cleanup). Behaviour changes are separate, explicit,
   recorded events (section 6.5), never side effects of refactoring.
3. **Zero warnings.** The build finishes without errors *and without
   warnings* on every supported platform and compiler (g++ and clang at
   minimum; macOS Apple clang when available; see
   `doc/cppConsiderations.md` of Vitral). A warning introduced by a phase blocks the
   phase. A pre-existing warning is debt with a counter and a phase that
   removes it; it is never silenced with a flag except as a recorded,
   platform-scoped exception (see registry P-41).
4. **The gate runs before the work is declared done, every time.** Compile,
   unit tests, golden corpus, performance panel (section 6). No phase is
   merged on the strength of "it should be equivalent".
5. **One concept per phase, one phase per commit series.** Each phase changes
   one kind of thing (one macro family, one package's identifiers, one class's
   encapsulation), and its commit subject names it. Mixed phases are
   unreviewable and unrevertable; the orchestrator rejects them.
6. **Counters only go down.** No phase may increase any debt counter, even
   temporarily in a merged commit. (Locally, inside a phase agent's worktree,
   anything goes; the merged result is what counts.)
7. **Provenance and licence are preserved.** Original authorship, copyright
   notices, paper citations and licence texts travel with the code. When code
   is promoted into Vitral, licence compatibility is checked first. Removing an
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
  `EXTENSIONS OFF`), the standard of the Vitral C++ port. No
  compiler extensions in project code. Floating point compiled with
  `-fno-fast-math -ffp-contract=off` so results are bit-identical across
  compilers and ports.
- **Build**: CMake, one `scripts/compile.sh` entry point that configures and
  builds everything with one job per logical CPU, explicit source lists in
  `CMakeLists.txt` (no globbing), Vitral consumed as an external checkout via
  `VITRAL_HOME`  (never a copied mirror inside the project).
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
   section 14.7, plus the phase report.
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
4. Changing numerical semantics: precision changes (`float` to `double` or the reverse), epsilon policy, evaluation-order changes that alter bits,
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
- Any merged phase can be reverted as a unit. Experiments that fail are reverted and the negative result is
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

**First make it build, then make it verifiable, then change it.** The harness is
what allows hundreds of unattended phases.

### 5.1 Stage 0: pristine import and reproducible build

1. Import the original sources **unmodified** as the first content commit, and
   modernise after it. Record provenance and licence in
   `doc/migration/plan.md` and keep the original notices in place.
2. Make it compile with the project's own build first, unmodified if
   possible; record the exact commands, compiler versions and flags.
3. Introduce CMake and `scripts/compile.sh` (with its `clean.sh`, section 5.3)
   as the single build entry point. Keep the original build working until CMake
   reproduces it; then retire it in its own phase.
4. Pin the language standard and floating-point flags from the start
   (C++11, `-fno-fast-math -ffp-contract=off`) so goldens generated later are
   stable. If the original only compiles as C, compile it as C in this stage;
   the C-to-C++ step is Stage 2 (section 7).
5. `.gitignore` for build and output directories; no generated files, IDE files
   or binaries in history.

Exit criteria: a clean checkout builds with one script; inventory (section 4),
licence and provenance recorded; any licence blocker queued in `blocking.md`.

### 5.2 Stage 1: golden corpus, unit tests, performance panel

This stage creates the gate of section 6. Nothing is refactored before it
exists, except the build work of Stage 0.

1. **Corpus selection.** Collect representative inputs exercising every
   subsystem: the upstream test suite if any, sample data per format or
   variant, scenes per algorithm. Where upstream data is missing, generate
   inputs covering each parser branch, format variant and algorithm option; use
   coverage to prove that the corpus reaches the code. Tag entries smoke /
   representative / full, in a corpus table with one line per entry (output
   name, run script, log name), shared by the runner and the checker (model:
   rpkCpp `cpp/scripts/corpus.sh`).
2. **Golden generation from the original.** Run the *original* program (or
   the Stage-0 build) on the corpus and store its outputs as goldens
   (`etc/goldenImagesForTests/`). Images are compared with absolute error
   (ImageMagick `AE`) and require **AE = 0**; other outputs, byte by byte;
   console output, as exact text after a documented normalisation list (paths,
   timings, addresses). Record for each golden: input, command line,
   environment, original version.
3. **Determinism containment.** Fix seeds. Where the original consumes a
   global RNG stream in an order that depends on scheduling, serialise that
   consumption, seed per work item, or register the entry in the tolerance
   registry with a bound measured over repeated runs and its reason (model:
   the parallel runs of povCpp). Tolerance entries are explicit, measured and
   few; never a blanket epsilon.
4. **Unit/characterisation tests.** Add tests around the units that later
   stages touch first: parsers, math, containers, format readers.
   Characterisation tests pin current behaviour, including bugs, labelled as
   such; fixing a pinned bug later is a behaviour change (section 6.5).
   Tests live in `src/test`, mirroring `src/main`, or in `tests/`, run by one
   script, and report pass/fail counts.
5. **Performance panel.** Choose a small set of corpus entries spanning the
   hot paths (models: povCpp `scripts/benchmarkPanel.sh`, rpkCpp
   `perfBaseline.sh` / `perfCompare.sh`). Record the baseline table: entry, wall
   time, CPU time, peak RSS, machine, compiler, flags, commit. The panel script
   verifies the build configuration that it measures (a stale profiling flag in
   a CMake cache doubles the times), and the record states it. Repeat runs and
   record variance; a single timing is not a baseline.
6. **Coverage.** Wire coverage reporting, so corpus adequacy and dead code are
   measurable.
7. **Scripts.** Every operation gets a script in `scripts/`:
   `compile.sh`, `testAgainstGoldenImages.sh` (or the domain equivalent),
   unit-test runner, `benchmarkPanel.sh`, `lint.sh`, `clean.sh`, corpus
   runner/checker pair. Scripts are `set -euo pipefail`, work from any
   directory, and exit non-zero on failure.

Exit criteria: the gate (section 6) runs end-to-end from scripts on the
unrefactored code and is green; baselines, tolerance registry (possibly empty)
and coverage baseline recorded.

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
  (also when the shipped build is quieter).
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
  brief declares an expected hit. Such commits are annotated "(performance hit)", and a
  performance-review series recovers it (section 12.1). An accepted hit is recorded in
  the ledger with the recovery phase that will address it; an unrecovered
  hit at stage end escalates to a blocking decision (section 3.4(5)).
- Performance work is measured before/after under identical conditions;
  optimisation claims without the table are rejected by the orchestrator.

### 6.5 Re-baselining protocol

Goldens change only when behaviour intentionally changes, and then:

1. The cause is identified and recorded (bug fix, precision change,
   algorithm change, upstream sync).
2. The diff is quantified per entry (AE, RMSE, max channel delta, number of
   changed entries) and shown to be consistent with the cause (e.g. only
   entries using the changed feature move).
3. Old and new goldens are both in history; the commit subject says
   "Golden images re-baseline" and the ledger entry links the decision.
4. If the change is a product-visible behaviour change, it was a blocking
   decision first (section 3.4(3)).

Never re-baseline silently to make a red gate green: the orchestrator treats an unexplained golden change as a
failed phase regardless of other results.

### 6.6 Progress reporting

At each stage boundary (and in `status.md` continuously) the orchestrator
records the table: stages/phases finished, in progress, pending; counter
values against inventory; gate status; open blocking decisions. This is the
steering-committee view. It is written to files, not pushed to the user,
except at stage boundaries or when a blocking decision needs them.


## 7. Stage 2: language modernisation

Goal: the code is clean, warning-free ISO C++11, still recognisably the same
program, with the same structure. No architectural change yet.

Phases, in dependency order (each sharded by package for large codebases):

1. **Compile as C++**: rename `.c` to `.cpp` translation unit by unit (or
   build the same files as C++), fixing what the stricter language rejects:
   implicit `void*` conversions, missing prototypes, K&R definitions,
   implicit int, old-style casts where they hide errors. Keep the C ABI only
   where a real external consumer requires it (`extern "C"`).
2. **Headers**: C headers to C++ headers (`<cstdio>`, `<cstdlib>`, `<cmath>`,
   `<cstring>`...), include-what-you-use (libc++ does not transitively
   include what libstdc++ does), redundant includes removed, canonical include
   order (registry P-08).
3. **Types**: `bool` instead of int-as-boolean, `nullptr` instead of
   `NULL`/`0`, standard integer types where width matters, `double` as the
   default floating type (a precision change that alters results is
   section 3.4(4)), enums instead of int constants and `#define` value sets,
   `const` correctness sweep.
4. **Macros**: object-like macros to `static constexpr` constants, which
   become class attributes in Stages 4 and 5; function-like macros to inline
   functions, one macro family per phase; iteration macros unrolled before
   replacing the underlying list; conditional-compilation macros audited:
   platform and feature tests kept and documented, dead branches removed,
   version-macro tests replaced by feature tests or adapter types
   (cppConsiderations section 7).
5. **Unsafe C library use**: `sprintf` to `snprintf`, `strcpy` family to
   bounded operations (full string migration is Stage 7), `gets`-class
   functions eliminated, format-string warnings to zero.
6. **Declarations**: one variable declaration per line (registry P-15),
   declarations merged with initialisations, no declarations hidden in macro
   expansions.
7. **Warnings to zero** under `-Wall -Wextra -Wpedantic` on g++ and clang:
   signed/unsigned comparisons, unused parameters/variables/functions,
   shadowing, missing `override` consistency, overloaded-virtual hiding
   (fix with using-declarations), unused private fields, self-assignment,
   `long double` passed to `double` functions. A cast is acceptable only where
   it states a true fact; otherwise fix the code. Lint configuration
   (`.clang-format`, `.clang-tidy`) is committed in this stage (registry
   P-12/P-13).
8. **Format normalisation**: apply the formatter to the whole tree in its
   own phase, separated from semantic changes. Formatting a million lines is
   one codemod phase with a full gate, not a thousand mixed diffs.

Exit criteria: `warnings = 0` both compilers, `krDefinitions = 0`,
`macrosFunction`/`macrosConstant` at their floor (only include guards and
genuine conditional-compilation remain), gate green, counters recorded.

## 8. Stage 3: module split and package architecture

Goal: every class and enum in its own module, modules grouped in layered
packages, dependencies acyclic and downward. Extract by responsibility:
globals, options, I/O functions, data representations, then one module per
format or algorithm family.

Rules:

1. **One class or enum per module.** File name = class name, `.h` + `.cpp`
   (`.txx` for template definitions). Headers that only include others are
   transitional and get a removal phase. Empty placeholder modules are a
   legitimate *starting* strategy, but the stage is not done while they remain.
2. **Include guards** on every header: `#ifndef __CLASS_NAME__` /
   `#define __CLASS_NAME__` / `#endif`, guard derived from the class name in
   upper snake case, disambiguated with a package prefix when needed
   (`__JAVA_UTIL_RANDOM__`). Never `#pragma once`. Duplicate guards in the link
   closure are a build failure (class audit, section 6.3).
3. **No forward declarations as an include dodge.** Include what you use;
   simplify includes by breaking dependency cycles, not by hiding them. A
   forward declaration is acceptable only inside the `java::` layer style for
   mutually referencing emulation classes, and is recorded.
4. **Packages by conceptual level.** Default layering, adapted to the domain:
   `app` (entry point, options, orchestration) → `io` (parsers, readers,
   writers; one small parser class per grammar concept) → `environment`
   (domain model: geometry, scene, material) → `render`/processing
   (algorithms) → `common` (support: logging, statistics, configuration).
   Readers and writers live under `io`, never inside the model. Package names
   are lowerCamelCase directories; class names PascalCase.
5. **Dependency direction is enforced**, by the build (separate OBJECT/static
   libraries per layer where practical) and by a dependency audit
   (dependencyGraphAnalyzer or an include-graph script): no upward edges, no
   cycles between packages. Typical decouplings: render from io, io from
   render, geometry from material; a scene contains geometry, it is not a
   geometry.
6. **Move, don't copy.** When a module moves to its package (or later, to
   Vitral), the old location is deleted in the same phase: one definition,
   external dependency, no mirrored copies.
7. **CMake lists are explicit** and updated in the same commit as file
   moves; a file not in the build does not exist.

Exit criteria: `multiClassFiles = 0`, `nameMismatch = 0`,
`guardViolations = 0`, `duplicateClasses = 0`, package graph acyclic and
downward, gate green.

## 9. Stage 4: from C structures to classes

Goal: object-oriented structure with Vitral naming, still with public
attributes (encapsulation is Stage 5; doing both at once makes phases
unreviewable). This is usually the longest stage.

1. **Structs and unions become classes**, with public attributes first.
   Misleading unions become explicit fields or a class hierarchy. `void*` data
   channels become typed attributes or a hierarchy.
2. **Functions become methods**, family by family. The class that owns the data
   owns the operation. Remaining free functions are a counter with a phase each.
3. **Globals become class attributes, then context objects.** First gather
   them, then eliminate the static state by passing explicit
   context/configuration/statistics objects. Global *instances* are
   transitional debt, counted in `globals`.
4. **Type-tag dispatch becomes hierarchy.** C vtable structs and type tags
   become C++ class hierarchies with virtual methods; residual tags only where
   the tag is data, not dispatch (CSG node kind), recorded in decisions.
   `dynamic_cast` confined to parser/builder code, never in hot loops.
5. **Naming normalisation**, package by package, with rename maps kept:
   classes PascalCase semantic nouns; methods lowerCamelCase verbs
   (`doIntersectionFirstHit` style); attributes semantic camelCase
   (section 10.2); no abbreviations that need a glossary; American spelling in
   code, while external format spellings stay compatible (`colour` is accepted
   in `.pov` files); consistent pairs (`get`/`set`, `import`/`export`,
   `read`/`write`). Renames are their own phases, never mixed with behaviour
   change.
6. **Big classes split by responsibility.** Parser and renderer god-classes and
   "util" dumping grounds are decomposed. A class over ~1,000 lines is a
   candidate; a class with two reasons to change is a certainty. The procedure
   is in section 9.1.
7. **Constructors and value semantics.** Classes get proper constructors
   (no `init()` rituals), copy constructor/assignment where copies happen, and
   destructors that release owned resources. Ownership is stated in comments
   where raw pointers remain (who deletes what; the tags are in
   [rustPreparationPlan.md](rustPreparationPlan.md)). Memory-leak campaigns
   belong here and in Stage 6. Leak counter measured on the corpus, target 0.

Exit criteria: `voidStar = 0`, `unions = 0` (or recorded exceptions),
`globalFunctions = 0` except `main`, `globals` reduced to explicit context
objects, `typeTags` at recorded floor, naming violations trending to 0,
leaks 0 on corpus, gate green.

### 9.1 Splitting big classes by responsibility

The aim is to raise the cohesion of each class and to lower the coupling of
the system. Fewer lines are a consequence, not the aim. The pass is done in
this stage and repeated in Stage 7 (section 11.4), because classes grow again
while the program is completed. It changes structure only, never behaviour.

1. **Measure the graph before.** Open the project in the DAG tool
   (dependencyGraphAnalyzer), with one group per package, and record in the
   ledger: nodes, relations, cycles, red lines (upward edges) and the visible
   knots. For each candidate, select its node and flood the graph from it, to
   see which modules depend on it and on which ones it depends.
2. **Find the big classes with `cloc`.** A class is the sum of its `.h`,
   `.cpp` and `.txx`. This lists the ones over 1,000 lines of code (without
   blanks or comments), the largest first:

   ```sh
   cloc --by-file --csv --quiet --force-lang="C++",txx \
       --include-lang="C++,C/C++ Header" src |
       awk -F, '$1 ~ /^C/ { sub(/\.[^.\/]*$/, "", $2); n[$2] += $5 }
           END { for (c in n) if (n[c] > 1000) print n[c], c }' | sort -rn
   ```

   The limit finds candidates; it does not decide. Tables of data and one long
   algorithm can be big and cohesive: they stay, with the reason in
   `decisions.md`. A smaller class with many attributes and unrelated reasons
   to change is a candidate too.
3. **List the responsibilities of each one**, and order them by size. For each
   responsibility write down its methods, the attributes that only it uses,
   its lines, and who calls it. Attributes that are always used together mark
   a class that is not yet written.
4. **Decide where each responsibility goes**, starting with the largest:
   - Large (as a guide, over 100 lines) and with its own state: a new class.
   - Small, but its data already live in another class: it moves there.
   - Small and without a natural owner: it stays where it is.

   Both extremes are defects. A *god class* knows and does everything. An
   *anaemic class* only forwards calls, or holds a few lines that nobody can
   understand without reading its owner. Splitting a class in halves by
   length, or into parts that need each other's attributes, only moves the
   problem.
5. **Give the new classes meaningful names.** The name says what the class is
   or decides in the domain (`RaceMenus`, `PreparedRoads`), not that it is a
   piece of another one (`GameMenusPart2`, `RaceHelper`, `MenuManager`). A
   class that is hard to name usually has the wrong limits. Check that the
   name is free in the whole project.
6. **Cut the coupling, not only the file.** The original class keeps the order
   of the steps and owns the parts. The parts do not include it, nor each
   other in a cycle: they receive what they need as parameters, or leave a
   result that the original one applies. Callers that need one thing ask its
   part, and stop knowing the whole.
7. **Prove that nothing changed.** One class per phase, with the full gate.
   Besides, run the former and the new version with the same inputs and
   compare their states, not only their final output. Measure which lines of
   the new classes the comparison reaches, and force the cases that it misses;
   what is still not reached is compared by reading and reported as such.
8. **Measure the graph after**, in the DAG tool, with the groups updated, and
   compare with step 1. More nodes are expected. There must be no new cycles
   or red lines, and there should be fewer modules that depend on the original
   class, or smaller knots. If the knot is the same, the split improved
   cohesion but not coupling: say so in the ledger, and look for the relation
   that ties it (step 6) before going on with the next class.

Exit criteria of the pass: every class over the limit is split or has its
reason recorded, no anaemic classes were created, the graph is not worse than
before, gate green.

Example, from the C++ port of Need for Speed Underground 2 (all the lines of
`.h` and `.cpp`, with comments). The last two were under the limit, and were
chosen by their attributes (29 and 32) and their responsibilities:

| Class | Lines | New classes |
|---|---|---|
| `GameMenus` | 1,710 → 794 | `ShopMenus`, `RaceMenus`, `OptionMenus`, `MenuInput` |
| `PreparedRace` | 948 → 578 | `PreparedCars`, `PreparedRoads`, `PreparedStreet` |
| `RoamRacer` | 886 → 558 | `RoamConduct`, `RoamRoad`, `RoamMoment`; the rest moved to classes that already had the data |

## 10. Stage 5 and 6: encapsulation, immutability, thread-safety

### 10.1 Encapsulation (Stage 5)

Attributes become private, class by class, package by package. Rules:

- Accessors `getX()` / `setX(value)`; boolean predicates may be `isX()` /
  `hasX()`. The setter parameter is named `value`.
- No friend classes. If a friend seems needed, the API is missing an operation;
  add the operation.
- Builders for incrementally-constructed objects (`PovRayMaterialBuilder`):
  parsers accumulate into a builder, and the product class can become immutable
  in Stage 6.
- Configuration objects for option clusters (`RendererConfiguration`): no
  method takes more than 15 parameters. Parameter objects are immutable
  snapshots where possible (`CameraSnapshot`).
- Statistics in dedicated classes passed explicitly (`GeometryStatistics`,
  `RenderRayStatistics`, ...), never global counters; logging through `Logger`,
  never `printf` scattered in model code.

### 10.2 Attribute naming (normative, from Vitral)

From `doc/attributesGettersAndSettersNames.md` of Vitral, enforced by an audit
script in the model of its `scripts/checkAttributeNames.py`:

- Semantic camelCase, no leading/trailing `_`, no snake_case, no 1-2 letter
  names (`height`, not `h`; `bottomRadius`, not `r1`).
- Accessor name matches attribute name (`bottomRadius` ↔
  `getBottomRadius()`/`setBottomRadius(value)`), because generic editors and
  control specifications derive accessors from attribute names. A pointer to
  memory of another owner ends in `Ref`; its accessor does not.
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

Value classes become immutable, family by family (`Vector3Dd`, `ColorRgb`,
`Ray`, `Material`, `CameraSnapshot` in Vitral):

- Attributes private, set only by constructors; no setters; operations are
  `const` and return new instances (`add`, `multiply`, `normalized`,
  `withX(...)` copiers, `copyOf(...)` factories).
- Equality and hashing where the class is used in containers
  (`equals`/`operator==`, `hashCode` with the 31-multiplier recipe),
  `toString()` returning `java::String` for diagnostics.
- Component expressions evaluated in a fixed left-to-right order so results
  are bit-identical across ports and compilers.
- Mutable classes that remain (scene containers, builders, statistics,
  caches) say so, and their mutation points are explicit methods.
- Immutability is what makes **thread-safety** possible. Remaining statics and
  globals are eliminated or made thread-local by design; geometry and model
  operations become reentrant; per-thread state lives in worker/context
  objects; shared caches are either immutable after construction, locked
  (`java::util::concurrent::locks`), or sharded. Only after this, and after the
  leak campaign, is parallel execution switched on (section 12.1).

Exit criteria: `publicAttributes = 0` outside recorded value-type
exceptions, `settersOnValueClasses = 0`, `globals = 0` mutable statics
outside recorded caches, naming audit green, gate green including a
parallel-run golden comparison where parallelism exists.

## 11. Stage 7: Vitral assimilation

Goal: everything Vitral already provides is used from Vitral, in Vitral
style; the local code keeps only what is specific to the migrated program.

### 11.1 The `java::` substrate replaces the STL and C library

Vitral's C++ port emulates the Java standard library in namespace `java`,
following the API of JDK 17. The reason is port parity: the same class and
method names exist in the Java, C++, Turbo C++ and TypeScript ports, so
knowledge moves between ports mechanically. Migrated code adopts it wholesale:

| Replace | With | Notes |
|---|---|---|
| `std::string`, `char*` text, `char[]` buffers | `java::String`, `java::StringBuilder` | `c_str()` only at C API boundaries. |
| `std::vector`, static arrays, linked lists | `java::ArrayList<T>` | `.txx` include rule, registry P-30. |
| `std::map` / `unordered_map` | `java::HashMap<K,V>`, `java::TreeMap<K,V>` | |
| `std::set` | `java::TreeSet`, `java::HashSet` or `java::ArrayList` | ArrayList where order and duplicates allow it. |
| `std::deque` | `java::ArrayDeque` | |
| `std::priority_queue` | `java::PriorityQueue` | |
| `<algorithm>` | `java::Collections`, `java::Math`, specific headers | |
| `std::thread`, raw pthreads | `java::Thread` + `java::Runnable`; `java::util::concurrent` `ExecutorService`, `Executors`, `Future`, `Callable`, `ConcurrentLinkedQueue`, `atomic::AtomicLong`, `locks::ReentrantLock`/`Condition` | pthreads live *inside* the layer, never in project code. |
| `rand()`/`srand()`, ad-hoc RNGs | `java::Random` | Same 48-bit LCG as Java: same seed, same sequence across ports. Replacing a different RNG changes stochastic goldens: section 3.4(4) + re-baseline protocol. Never seed from time in tests. |
| Raw sockets, `getaddrinfo` | `java::net::Socket`, `ServerSocket`, `DatagramSocket`/`DatagramPacket`, `InetAddress`, `InetSocketAddress`; `java::nio::channels` where non-blocking is needed | |
| `FILE*`, fds, `std::fstream` | `java::io` streams/readers/writers, `java::io::File`, `java::nio::file::Files`/`Path`, `java::nio::ByteBuffer` | `FileLocator` of Vitral finds the data files. |
| `printf` diagnostics | `Logger` (Vitral `common/logging`), `java::io::PrintStream`/`PrintWriter`, `java::util::Formatter` | Output contract changes are section 3.4(2); internal diagnostics are free. |
| Regex libraries | `java::util::regex::Pattern`/`Matcher` | |
| Hash/checksum code | `java::security::MessageDigest` | |
| Hand-rolled CLI parsing | Vitral `common/commandLineOptions` package | CLI surface itself unchanged unless decided. Rules: `doc/commandLineOptions.md` of Vitral. |
| Ad-hoc epsilon/format helpers | `VSDK::EPSILON`, `VSDK::formatDouble` | Epsilon as a parameter where algorithms need it, not a hidden global. |

Rules:

- Replacement is package by package, one substrate family per phase series,
  gated each time; counters `stlUses`, `cStringUses`, `pthreadUses`,
  `rawFileIo`, `randUses`, `socketUses` go to 0 in project code. (The
  `java::` layer itself, and thin platform adapters, are exempt and live
  outside the migrated packages.)
- If the `java::` layer lacks something, **extend the layer following the
  JDK API** (new class/method with Java name and semantics, in the matching
  `java/...` package, private helpers prefixed `_` as in
  `_HashMapEntry.h`) instead of falling back to the STL locally. The extension
  is a candidate contribution back to Vitral (section 12.2). Inventing a
  non-JDK API in the layer is a decision-log entry with rationale.
- Semantics first: where STL and `java::` semantics differ (iteration
  invalidation, hash ordering, exception vs status return), the phase brief
  states the difference and the equivalence test. Hash-order-dependent
  output is a determinism bug to fix, not to preserve.
- Exceptions: the layer throws `java::` exception types mirroring Java
  (`IOException`, `IllegalArgumentException`, ...); persistence checked
  operations return status instead (11.2). Project code does not invent its
  own exception hierarchy where a `java::` one fits.

### 11.2 Persistence through `PersistenceElement`

All binary/text format reading and writing goes through Vitral's class
`PersistenceElement` (header `vsdk/toolkit/io/PersistenceElement.h`):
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

Migration rules:

- Readers/writers depend on the model and on `PersistenceElement`, never on
  rendering/processing and never on `FILE*`. The model never depends on
  readers/writers.
- Byte order and width are explicit at every call; no `fread(&struct)`, no
  dumping in-memory layout, no assuming host endianness.
- Round-trip tests per format: read → write → byte-compare; read of golden
  files → model assertions. Format bytes are an external contract
  (section 3.4(2)).
- Error handling: checked operations return status; the caller decides.
  Readers do not call `exit`, do not print and continue silently, and report
  filename + offset on failure.

### 11.3 Domain reuse from Vitral

Inventory every local class against Vitral's packages (under `vsdk/toolkit`) and
adopt, in this order of increasing coupling:

- `common`: color `ColorRgb/Rgba` and tone mapping, data structures, logging,
  command-line options;
- `mathCore`: `linealAlgebra` (`Vector2Dd/3Dd/4Dd`, `Matrix4x4d`, `Quaternion`),
  `numericalAnalysis` (polynomial solvers, cubature rules, low-discrepancy
  sequences), `statistics`, `symbolicAlgebra`;
- `media`: images `RGBAImage...`, `IndexedColorImage...`, palettes, solid
  textures, sound, music;
- `environment`: geometry, scene, material, camera, light;
- `io`: image persistence, mesh and scene readers;
- `render` (raytracing contracts, shaders, global illumination), `processing`,
  `physics`, `animation`, and the adapters of `gui`.

Adoption pattern:

1. Align names and semantics locally first (rename local class/methods to the
   Vitral contract).
2. Switch the implementation to the Vitral class; delete the local one.
3. Gate: goldens AE = 0. If bits move, the cause is understood and recorded
   before proceeding.
4. Where the local class is *better* or more general, promote it into Vitral
   instead (section 12.2) and then consume it from there.

### 11.4 Architecture convergence and dead code

- Layer decoupling completed: `io` ↔ model ↔ processing/render separated;
  parser context separated from scene elements; material separated from
  geometry; statistics separated from algorithms. Each decoupling is a
  phase series with the dependency audit as its counter.
- Dead code removed with evidence: compiler unused warnings, coverage
  showing unreached code, link closure analysis. Removing code that is
  reachable but untested is not dead-code removal; it is a feature decision
  (section 3.4).
- Duplicated subsystems unified (two list implementations, two color types,
  two parsers for one format): one survives, chosen by gate + performance,
  the other is deleted.
- Algorithmic structure made explicit: hierarchies and interfaces where
  variation exists (`BoundingVolumeHierarchy` interface, intersector
  families, one class per shading step), prepared representations for hot
  loops where measurement justifies them (`PreparedScene`), with the
  preparation step itself a named, tested transformation.

### 11.5 Documentation and references

- README: what it is, compatibility guarantees, build, run, architecture
  summary with layer table, licence.
- `doc/`: design objectives, architecture notes, performance notes/analysis,
  plans for remaining work, references directory with the papers the
  algorithms implement, cited in code as `[PERL1985]`, `[ROTH1982]` style
  keys. Documents describe what exists and what remains, not how it was done.
- Comments: explain why, contracts, invariants, ownership, numerical
  caveats; remove the ones that restate the code. Class-level `/** ... */` doc
  comments in the Vitral style for public contracts.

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
  measure on the panel, keep or revert by the table (models: povCpp
  `doc/performanceAnalysis.md` and `performanceNotes.md`). Inlining hot
  value-class operations, prepared scenes, container choice, dispatch cost
  (virtual call vs tag vs table) are decided by measurement, with the losing
  alternatives recorded.
- Accepted architecture hits from earlier stages are recovered here or
  escalated (section 6.4).

### 12.2 Promotion into Vitral (assimilation proper)

For each generally useful package in the migrated project:

1. Decouple it from project-specific types: immutable snapshots, index
   identity instead of pointers, narrow interfaces; counters for coupling
   mentions go monotonically to 0.
2. Generalise names and contracts to Vitral style; add unit tests and
   examples in Vitral's testsuite form.
3. Move it into the matching Vitral package; the project then consumes it
   from the external Vitral checkout (`VITRAL_HOME`), and the local copy is
   deleted. Changes of the Vitral version are deliberate, gated like any phase.
4. Licence check before the move (section 3.4(1)); provenance and citations
   travel with the code; name equivalences to upstream recorded (model:
   `doc/cgalNameEquivalences.md` of Vitral).

At the end the program contains its specific application logic and consumes the
minimal part of Vitral that it needs, with goldens still AE = 0. Minimality is
auditable: removing any consumed Vitral module breaks the build or a test.

### 12.3 Multi-port note

If the migrated knowledge is promoted into Vitral, port parity (Java,
TypeScript, Turbo C++, future Rust) is Vitral's own process
([portAspectsPlan.md](portAspectsPlan.md)) and out of scope here, except that C++
code written in this migration must not make parity impossible: `java::`
substrate, Java-style names, deterministic evaluation order, no C++-only idioms
in promoted packages (no operator-overload-only APIs, no template
metaprogramming beyond the container style, no exceptions across the persistence
boundary).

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
- [ ] Package dependency graph acyclic, downward, documented, and simplified as
      section 16 tells.
- [ ] Vitral consumed externally at a pinned version; local duplicates
      deleted; promoted packages listed with their Vitral locations.
- [ ] README, `doc/`, references, licence, migration log complete;
      decisions and re-baselines all recorded.
- [ ] `status.md` final; blocking queue empty or explicitly handed over.

Only then does the orchestrator notify the user that the migration is done,
with the audit summary. That notification, stage-boundary summaries and
blocking decisions are the only unsolicited messages in the whole process.


## 14. Style and pattern registry

Phase briefs cite rules by id. The reference column names files and documents to
consult; without a project name they are of Vitral. Where the example projects
disagree with Vitral, the form of Vitral wins.

### 14.1 Files, modules, guards, includes

| Id | Rule | Reference |
|---|---|---|
| P-01 | One class or one enum per module; file name equals class/enum name (`PovRayMaterial.h/.cpp`, `GeometryContainment.h`). Template definitions in `.txx` beside the `.h` (`ArrayList.h` + `ArrayList.txx`). | the tree of Vitral |
| P-02 | Include guards are classic `#ifndef __CLASS_NAME__` / `#define __CLASS_NAME__` / `#endif`, guard = class name in upper snake case wrapped in double underscores; package prefix added only to disambiguate (`__JAVA_UTIL_RANDOM__`, `__POV_RAY_MATERIAL__`, `__VECTOR_3_DD__`). **Never `#pragma once`.** | headers of the four projects |
| P-03 | No two headers in the link closure share a guard; no class name is defined by two headers. Enforced by a class-audit script in the build with an allow-list that only shrinks. | rpkCpp `cpp/scripts/classAudit.py`, `classAudit.allow` |
| P-04 | Aggregator headers (only includes) and empty placeholder modules are transitional scaffolding with a removal phase. | §8 |
| P-05 | No class forward declarations to avoid includes; include what you use. Exceptions inside the `java::` emulation layer are recorded. | §8 |
| P-06 | Redundant includes removed; includes simplified by breaking cycles, not by hiding them. | §8 |
| P-07 | Include what you use, explicitly: `<cstring>` for `memcpy`, `<cmath>` for `std::sqrt`, etc. Never rely on transitive includes (libc++ vs libstdc++). | `doc/cppConsiderations.md` §8 |
| P-08 | Canonical include order: system/C++ headers, blank line, `java/...` headers, `vsdk/...` headers, project headers, each group alphabetical; own header first in `.cpp` files. | headers of Vitral |
| P-09 | Include paths are package paths from the source root (`#include "vsdk/toolkit/environment/material/Material.h"`, `#include "java/lang/String.h"`), never relative `../` paths. | headers of Vitral |
| P-10 | Packages are lowerCamelCase directories mirroring conceptual layers (`environment/material/povray`, `io/persistence/readers/rawloaders` style, `mathCore/linealAlgebra`); tests mirror main packages. | the tree of Vitral |
| P-11 | Private helper classes of a package/layer are prefixed `_` (`_HashMapEntry`, `_SocketInputStream`, `_PolyhedralBoundedSolidFace`) and are not public API. | `java/util`, `java/net` |

### 14.2 Formatting

| Id | Rule | Reference |
|---|---|---|
| P-12 | Formatter configuration committed (`.clang-format`: LLVM base, indent 4, tab width 4, never tabs, continuation indent 4, `AlignAfterOpenBracket: DontAlign`, return type on its own line for definitions, braces: after function on new line, after class/struct/enum/namespace on same line, control statements same line, `else`/`catch` same line).  | povCpp `.clang-format` |
| P-13 | Lint configuration committed (`.clang-tidy` with identifier-naming: variables, parameters, members, functions, methods all camelBack; `lint.sh --check/--fix` with conservative fix set, section 3.8). | povCpp `.clang-tidy`, `scripts/lint.sh` |
| P-14 | Braces at the end of the first line for control statements; function definitions open brace on its own line. | povCpp `.clang-format` |
| P-15 | One variable declaration per line. | |
| P-16 | Declarations merged with initialisations; no declare-then-assign rituals. | |
| P-17 | Access sections in a consistent order within a class (private state and helpers, then public API; or the `java::` layer's 2-space variant inside `java/...` only). Data members grouped with blank lines by role, trailing `//` comments only where they add information. | `java/lang/String.h` |
| P-18 | Formatting changes are their own commits/phases, never mixed with semantic change. | |

### 14.3 Naming

| Id | Rule | Reference |
|---|---|---|
| P-19 | Classes/enums PascalCase semantic nouns (`CameraImageInformation`, `GeometryContainment`); interfaces may carry `I` prefix where the family uses it (`ICheckerTextureSlot`); builders suffixed `Builder`, configurations `Configuration`, statistics `Statistics`, snapshots `Snapshot`, workers `Worker`. | the tree of Vitral |
| P-20 | Methods lowerCamelCase, verb-first, saying what they do (`doIntersectionFirstHit`, `obtainSphericalThetaAngle`, `epsilonEquals`, `copyOf`, `withX`). Accessors `getX`/`setX(value)`, predicates `isX`/`hasX`; value-type components `x()`, `r()`. | `doc/attributesGettersAndSettersNames.md` |
| P-21 | Attributes semantic camelCase, no `_` prefix/suffix, no snake_case, no 1-2 letter names; exceptions only as listed in section 10.2 (value-type storage `x_`/`r_`, established notation, third-party emulation, external formats). | the same, `scripts/checkAttributeNames.py` |
| P-22 | Constants `UPPER_SNAKE_CASE`, as `static constexpr` class attributes or a `Config` class; no macro constants. Enum values PascalCase for `enum class` (`GeometryContainment::Inside`), `UPPER_SNAKE_CASE` for C-style status enums (`PERSISTENCE_OK`). | `GeometryContainment.h`, `PersistenceElement.h` |
| P-23 | American spelling in code (`color`, not `colour`); external format spellings remain accepted on input. | |
| P-24 | No shouty global instance names (`OPTIONS_values`); no Hungarian notation; no abbreviations needing a glossary. Renames recorded as rename maps. | |
| P-25 | Scripts lowerCamelCase `.sh` (`testAgainstGoldenImages.sh`, `benchmarkPanel.sh`, `runCorpus.sh`); numbered corpus scripts keep their numbers (`01_runCubeJacobi.sh`); docs lowerCamelCase `.md` in `doc/` (`performanceNotes.md`, `cppConsiderations.md`); plans named `*Plan.md` (in Vitral, in `doc/agents/`). | `doc/`, `scripts/` |
| P-26 | Test classes/files mirror the class under test (`EarClippingTriangulatorTest`, `ArrayListTest`); golden data under `etc/goldenImagesForTests/` or `referenceTestImages/`; corpus entries named by output. | the tests of Vitral, corpus of rpkCpp |

### 14.4 Language and API patterns

| Id | Rule | Reference |
|---|---|---|
| P-27 | ISO C++11, extensions off, `-fno-fast-math -ffp-contract=off`; `bool`, `nullptr`, `constexpr`, `override` (consistent within a class), using-declarations to un-hide base overloads. | `cpp/base/CMakeLists.txt`; cppConsiderations §2-3 |
| P-28 | No `using namespace` in project code; `vsdk`/project classes live in the global namespace; only the emulation layers use namespaces (`java::`, `org::w3c::dom`, `javax::...`). | the tree of Vitral |
| P-29 | `const` correctness: const methods, const references for inputs, const locals; symbols made const wherever possible, in dedicated sweeps. | |
| P-30 | A `.cpp` that constructs/copies/destroys/calls a `java::` container includes its `.txx`; a header whose inline code instantiates container members includes the `.txx` itself. No `-Wundefined-func-template` warnings under clang. | cppConsiderations §1 |
| P-31 | No friend classes; no `void*` generic data; no variant unions; no type-tag dispatch; no global mutable state; no free functions except `main` and recorded utilities. | `AGENTS.md` |
| P-32 | Value classes immutable: private attributes, constructor-only initialisation, operations return new instances, `withX` copiers, `equals`/`hashCode`/`toString`, fixed left-to-right evaluation order. | `Vector3Dd.h`, `ColorRgb.h` |
| P-33 | Ownership stated where raw pointers remain (who deletes, lifetime); destructors release owned resources; leak counter 0 on corpus. Smart pointers are not the house style; explicit ownership + immutability + containers are. | `doc/agents/rustPreparationPlan.md` |
| P-34 | Methods take at most 15 parameters; clusters become configuration/context/parameter objects. | povCpp |
| P-35 | Epsilon and tolerances are parameters or named constants (`VSDK::EPSILON`), never magic literals scattered in algorithms. | `VSDK.h` |
| P-36 | `snprintf`, never `sprintf` (except recorded legacy-port exceptions); read-only text parameters are `const char*` at C boundaries, `java::String` elsewhere; no string literals converted to `char*`. | cppConsiderations §6, §8 |
| P-37 | Never pass `long double`/`long` to `double`/`int` C functions; use `std::` overloads; never assume type sizes. | cppConsiderations §5 |
| P-38 | Platform/API differences handled by feature tests or adapter types, not version macros; compiler/linker flags guarded by compiler and platform in CMake. | cppConsiderations §7-8 |
| P-39 | Errors: `java::` exceptions for API misuse and I/O in the substrate; `PersistenceStatus` returns for checked persistence; `Logger` for diagnostics; no `exit()` in library code; failures report filename/offset/context. | `PersistenceElement.h`, `Logger.h` |
| P-40 | Determinism: explicit seeds (`java::Random`), no time/PID/address-dependent behaviour in gated paths, hash-order independence, serial path always available and gated. | `java/util/Random.h` |

### 14.5 Build, scripts, verification

| Id | Rule | Reference |
|---|---|---|
| P-41 | Zero warnings is a build property, not an aspiration; warning suppressions are platform-scoped, commented with the reason, and counted. | cppConsiderations |
| P-42 | CMake with explicit source lists; OBJECT libraries per layer where practical; no output-directory overrides that make secondary build trees overwrite the primary binary; Vitral via external checkout (`VITRAL_HOME`, `cmake/Vitral.cmake`), never a copied mirror. | povCpp `CMakeLists.txt`, `cmake/Vitral.cmake` |
| P-43 | One script per repeatable operation in `scripts/`, `set -euo pipefail`, runnable from anywhere, non-zero exit on failure: compile, lint, golden test, corpus run/check, benchmark panel, coverage, clean. At least `clean.sh`, `compile.sh` and, where a launcher is missing, `run.sh`, at the root and in each port (section 5.3). | `scripts/`, `<port>/scripts/` |
| P-44 | Golden comparison AE = 0; tolerant entries named individually with measured bounds and reasons; re-baselines labelled in commit subjects. | povCpp `testAgainstGoldenImages.sh`, rpkCpp `corpus.sh` |
| P-45 | Performance baselines record machine, compiler, flags, commit and build configuration; comparisons are tables, entry by entry. | povCpp `benchmarkPanel.sh`, rpkCpp `perfBaseline.sh` |
| P-46 | Coverage reporting wired early and used for corpus adequacy and dead-code evidence. | povCpp `parseCoverage.sh` |

### 14.6 Comments and documentation

| Id | Rule | Reference |
|---|---|---|
| P-47 | Class/contract doc comments `/** ... */` stating purpose, invariants, ownership, numerical caveats; `//` for local explanation; no restating-the-code comments; no licence banners duplicated per file where the project licence file governs (original notices preserved, section 1.7). | headers of Vitral |
| P-48 | Algorithms cite their papers with `[KEYYEAR]` references in code and `doc/references/`. | `doc/references` |
| P-49 | Design decisions, plans and performance analyses live in `doc/*.md`, and plans in `doc/agents/` where the project has agents. They describe what exists and what remains, without the history of the work. | `doc/agents/*Plan.md` |

### 14.7 Commit and phase conventions

| Id | Rule | Reference |
|---|---|---|
| P-50 | Commit subject names the single concept changed, in English, imperative or noun phrase: "Moving macros to inline functions for colorAdd", "Refactor: making fields private (Material)", "Vitral alignment: Geometry::normal is private". Series numbered "(part N)". | |
| P-51 | Consequences annotated in the subject: "(performance hit)", "(Golden images re-baseline)", "bug fix ... scene recovered". | |
| P-52 | Reverts and rejected experiments are honest commits with the negative result recorded; never force-pushed away. | |
| P-53 | Sync/promotion commits name the direction: "Vitral sync", "Solid textures moved to vitral library", "Migration of geometry and scene to vitral, part N". | |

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
   dependency audit.
5. Stage 4: structs to classes, functions to methods by family, globals to
   attributes to context objects, hierarchies replacing tags, naming by
   package, big-class splits, leak campaign. (Usually the largest count.)
6. Stages 5-6: encapsulation by layer, builders/configurations, immutability
   by value-class family, thread-safety.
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

## 16. Last step: simplifying the architecture with the DAG tool

This step makes the whole system understandable from its *structure graph*:
the drawing of the DAG tool (dependencyGraphAnalyzer) with one node for each
group of modules and one arrow for each dependency that is left after the
transitive reduction. It comes after Stage 8 and before the final audit of
section 13, and it is repeated when the program has grown. Section 9.1 splits
classes; this step moves whole classes between packages, and splits only the
ones that tie two subjects together. It never changes behaviour.

The idea is that the packages of a well-divided system match its uses. A small
program that only shows a thing should need complete packages and no others. If
it needs a third of a package, that package holds more than one subject.

### 16.1 Create the project and the first groups

1. **Register the project** in the catalog of its language
   (`etc/projects/cppProjects.json` for C++), with its identifier, its name,
   its folder of groups and its input folders: the sources of each library and
   application of the project, those of the tools of section 16.2, and the
   ones of Vitral that it uses. The rules for groups are in the `AGENTS.md` of
   the DAG tool.
2. **Write one group per package**, in `etc/<project>/NNN_name.txt`. The number
   is the height of the layer, and a relation from a lower number to a higher
   one is a red line. Give each library or application its own range (100s,
   300s, 400s...), and leave gaps. Generate these files with a script of the
   project (`scripts/updateGroups.py`), because packages will move many times.
3. **Collapse what is not studied.** The system headers go in a few low
   groups, the `java::` layer in one, and all of Vitral in a single one. The
   drawing has to show the program, not its foundations.
4. **Start clean.** No orphans, no duplicates, no stale members, no cycles and
   no red lines (`analyze_grouping` of its MCP server tells them). Record the
   baseline of section 16.6.

### 16.2 Ask the user for small tools that show the basic layers

Flooding needs a good starting point, and the main program is the worst one:
it reaches everything. The best one is a small program that does a single
thing with the lower layers. **Ask the user to create, or to choose, some of
these tools under `testsuite/`** (see section 3.4: this is the only question
of this step, and the work that does not depend on it goes on meanwhile). The
user knows which parts of the system are worth seeing alone. Propose concrete
ones, from the domain of the program:

- a viewer of the static world, without the actors that move in it;
- a viewer of a single model, or of a single screen of the interface;
- a program without graphics that runs the simulation or the solver;
- a converter or a dump that only reads the formats.

Each tool is a real program: it is built with the rest, has a `README.md`, and
uses the libraries as they are, without copies of their code. It does not
include the application. Writing it already shows defects: what it has to
build but never uses is a coupling to cut. If the user does not want new
tools, use the unit tests of a package or an existing example as the seed, and
say so in the ledger.

### 16.3 Remove the unnecessary `#include` lines

An `#include` that is not needed is a false arrow, so this goes before any
decision about packages:

1. Remove the ones whose class is not named in the file, and the ones of the
   `.cpp` that its own `.h` already has.
2. Move to the `.cpp` the ones that the `.h` does not need.
3. Build. Each file that fails was living on what another one included: give
   it its own direct `#include`. Do not put the former one back.
4. Repeat until a pass removes nothing. Then build with every compiler, tests
   and tools included.

The number of relations can *grow* a little here, because hidden dependencies
become visible. That is a more truthful graph, not a worse one. Do not replace
an `#include` with a forward declaration: it hides the relation, and section
14 forbids it.

### 16.4 Flood, and split by what got wet

1. **Flood** the dependencies from the nodes of a tool: the set of all the
   modules that it reaches. The DAG tool shows it on the graph; a script that
   reads the `#include` lines gives the same set, and can be repeated.
2. **For each package, count the flooded classes over the total.** There are
   three cases:
   - *All of them*: the package is a unit for this use. Leave it.
   - *None*: it is foreign to this use, as it should be.
   - *Some*: the border of the flood crosses the package. It is a candidate.
3. **Look at each candidate in both directions:**
   - Why are the dry classes here? If they share a subject (the cars, in a
     package that paints the track), they are a package or a sub-package of
     their own.
   - Why did the wet ones get wet? Follow the chain of relations back to the
     tool. If a viewer of a city needs the cars, there is a class in the chain
     that knows both subjects. It is a **bridge**.
4. **Cut the bridges before moving anything.** They are usually few, and a few
   kinds:
   - a method that only one subject needs, in a class of another: it moves to
     a class of its subject;
   - a type used for a value that any caller could give: receive the value;
   - a general class in the package of its first user: it moves down;
   - a class that coordinates all the subjects: take out the part that serves
     only the basic one, and let the large class own it and use it.
5. **Then move the classes** to packages with the name of their subject. Use
   the same names in each layer (`environment/<subject>`, `io/<subject>`,
   `render/<subject>`), so that a subject can be followed through them.

The flood proposes and the meaning decides. A package is not "what the viewer
needs": it has a subject that can be said without naming the tool. Otherwise
the next tool will divide it again.

### 16.5 Repeat from other points of view

One flood shows one border. Repeat section 16.4 with each of these, and keep
the changes that are good for several of them:

- **Other seeds**: another tool, the simulation without graphics, the readers
  of the formats, each screen of the interface.
- **Flood backwards**: who depends on this package? Two disjoint sets of users
  mean two packages.
- **Weak arrows**: the ones between packages that exist for a single relation
  of a single class. One class in the wrong place can cause several of them.
- **Merging**: splitting alone makes the graph larger. Join the packages of
  one or two classes with the neighbour of the same subject, and the ones that
  are always used together.

**Simulate before touching the code.** A script that holds the graph, and
applies a text file of moves, merges and cuts, gives the measures of section
16.6 in seconds. It can also try every possible move and list the best ones.
Most of those lists are nonsense for a reader (they would put a mirror among
the hash functions): choose only the ones that have a meaning. Discard the
plans that create a cycle.

When a plan is chosen, apply it with a script: move the files with their
tests, rewrite the `#include` lines, update the CMake lists and generate the
groups again. Commit the moves apart from the changes of classes, each one
with its gate (section 6). A move alone must leave the output identical.

### 16.6 Measures and end

Write in the ledger, before and after each round:

| Measure | What it tells | Direction |
|---|---|---|
| Arrows of the structure graph, after the transitive reduction | What a reader sees | Down |
| Arrows for each group | The same, when the number of groups changes | Down |
| Dependencies between packages, without the reduction | The true coupling | Down |
| Classes flooded from each tool | What a simple use needs | Down |
| Cover: flooded classes over all those of the packages that they touch | How well the packages match the uses | Up, towards 100% |
| Cycles, red lines, orphans | Correctness of the layers | Always 0 |

These measures pull against each other: more packages raise the cover, and
also the number of arrows. Do not optimise a single one. Report the ones that
got worse together with the ones that improved, and never join unrelated
packages only to lower a number.

Stop when a round from a new point of view proposes no change that has a
meaning. The step is finished when:

- the flood of each tool covers complete packages, or the exceptions have
  their reason written in `decisions.md`;
- each package has a subject that can be said in one sentence, and the
  architecture document of the project has that table;
- there are no cycles, red lines or orphans, and the groups are updated;
- the full gate is green, with the same output as before the step.

Example: the port of Need for Speed Underground 2, about 1580 classes, with
`CityExplorer`, a tool that only shows the city. 374 classes changed of package.

| Measure | Before | After |
|---|---:|---:|
| Packages | 164 | 141 |
| Dependencies between packages | 1108 | 971 |
| Arrows of the structure graph | 338 | 268 |
| Classes flooded from `CityExplorer` | 293 | 197 |
| Cover of that flood | 74% | 80% |
| Cover of the flood of the physics | 72% | 84% |

Removing includes alone did not lower the number of arrows: it showed
dependencies that other headers were hiding. Splitting by the flood raised the
cover, and also the arrows (349); only the next round, joining small packages
that were always used together, lowered them. Both rounds are needed.

## Appendix A. State of the example projects

- **dcrawCpp**: Stages 0 to 3 mostly done, Stage 4 begun. It keeps globals,
  public attributes, mixed naming, C strings and aggregator headers.
- **povCpp**: Vitral as an external dependency, golden images with absolute
  error 0, parallel renderer. The example to follow for a complete migration.
- **rpkCpp**: several ports, golden corpus with a table, class audit, parallel
  solvers. Its linear algebra, image infrastructure, tone mapping, material
  model, MGF and WRL persistence, command-line options and Galerkin solver live
  in Vitral.
- **Vitral**: the target state of section 2.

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
