# Interior constraints for the polygon triangulators

Status: done (2026-12-12, revision 9779681f6). To be executed by an agent
working in this repository, in the four ports, cpp first. The progress
table is at the end.

## Motivation

RenderPark's discontinuity meshing radiosity (RenderPark
`doc/discontinuityMeshing.md`, after [LISC1993]) triangulates every patch
with its discontinuity segments as constraints: lines that must appear as
edges of the mesh, inside the polygon, without changing its interior. It
also needs some interior points to be vertices of the mesh (the corners of
the leaves of a hierarchical solution). The triangulators of
`environment/geometry/geometricProcessing/polygonTriangulation` cannot do
either today. This plan adds both, to the seven methods, in the four ports,
with unit tests and new cases in the `PolygonTriangulation` offline example.
It is a generic capability: nothing of radiosity enters VITRAL.

[LISC1993] Lischinski, D., Tampieri, F., Greenberg, D. P. "Combining
Hierarchical Radiosity and Discontinuity Meshing". SIGGRAPH 93, pp. 199-208.

## Current state (verified in cpp, 2026-12-12)

- `PolygonTriangulator::triangulate(const Polygon2D&)` is the only entry
  point. The interior of the polygon is defined by the even-odd rule.
- In the CGAL-based methods (`delaunay`, `conforming`, `gabriel`, `refined`,
  `optimized`), `_BoundaryExtractor::extract` inserts every loop edge as a
  constraint of an arrangement (`_ConstrainedTriangulationPlus2`, which
  counts the constraints that cover each edge) and keeps only the edges
  covered an odd number of times. A segment written as a two-vertex loop
  (A, B) is covered twice (A→B and B→A) and disappears; an isolated point
  (one-vertex loop) is inserted in the arrangement but never reaches the
  mesh. So there is no way to express an interior constraint, even if the
  internal `_ConstrainedTriangulation2::insertConstraint` supports it.
- `markDomainInTriangulation` decides the domain from the constrained
  edges: each one toggles the nesting level. Interior constraints inserted
  as they are would be taken as domain borders and break that marking.
- `optimized` does not move the vertices with incident constraints
  (`_LloydIteration`); an isolated vertex would move.
- `earclipping` and `monotone` take simple contours only; the examples with
  contours that touch, cross or overlap are listed in
  `etc/polygons/monotoneExclusions.txt`, skipped by the tests and by
  `runAll.sh`, and shown by `index.html` as "This method does not support
  this polygon".
- `PolygonTriangulation` gives vertices (input ones first, then added ones)
  and triangles. It does not tell which triangle edges lie on the boundary
  or on a constraint.
- There are 86 examples (`etc/polygons/example01.polygon` to
  `example86.polygon`). The text output of `runAll.sh`
  (`output/<method>/*.txt`, 590 files) is identical in cpp, Java and Turbo
  C++ (checked 2026-12-12).

## Contract (additive; existing behavior unchanged)

1. New class `TriangulationConstraints` in package `polygonTriangulation`:
   an ordered list of segments and an ordered list of points, in the
   coordinates of the polygon. `addSegment(x0, y0, x1, y1)` and
   `addPoint(x, y)` return the index of what they add; getters give the
   counts and the values. Private attributes, getters, no `friend`
   (`AGENTS.md`).
2. `PolygonTriangulator` gets
   `triangulate(const Polygon2D& polygon, const TriangulationConstraints& constraints) const`.
   The existing `triangulate(polygon)` gives, with no constraints, exactly
   the result it gives today, vertex for vertex and triangle for triangle,
   in every method and every existing example (this is a gate, see below).
   The new entry point with empty constraints gives the same result.
3. Semantics, the same for all the methods that support a case:
   - The domain is still the even-odd interior of the polygon. Constraints
     never change it: a closed loop of segments inside the domain does not
     make a hole.
   - The parts of a segment outside the domain are ignored; points outside
     the domain are ignored. A segment is clipped where it crosses the
     boundary.
   - Every part of a segment inside the domain is a union of edges of the
     result. Segments that cross each other, or cross or touch the boundary,
     get a vertex at the crossing (an added vertex). Overlapping collinear
     segments share their edges. A zero-length segment is a point.
   - Every point inside the domain, or on its boundary, is a vertex of the
     result. A point on a segment or on the boundary splits it.
   - The methods that add vertices (`conforming`, `gabriel`, `refined`,
     `optimized`) may split a constraint segment, never cross it.
     `optimized` (Lloyd smoothing) does not move the vertices that lie on a
     constraint segment, nor the constraint points.
4. Coverage gaps are allowed, as `monotoneExclusions.txt` already does for
   `monotone` and `earclipping`. A method that can not support a kind of
   constraint (for example a segment that does not split a face, an
   isolated point, or closed loops inside the domain, as holes together
   with constraints or a closed loop of segments) still returns a valid
   triangulation of the domain, ignoring what it does not support, and
   documents it in its class comment. Not every method has to support
   polygons with interior loops. The examples that a method does not
   support are listed in a new `etc/polygons/constraintExclusions.txt`,
   one line per example: `exampleNN method[,method...] reason`. The tests
   and `runAll.sh` skip them for those methods, and `index.html` shows
   them as not supported, as it does today. `monotoneExclusions.txt` does
   not change.
5. `PolygonTriangulation` additions:
   - Vertex order: the polygon vertices, loop by loop (unchanged), then the
     endpoints of the segments (2 per segment, in segment order) and the
     points (in order) that lie in the domain or on its boundary, then the
     added vertices. A constraint vertex at the position of an earlier
     vertex takes its index, as input vertices do today.
     `getInputVertexCount()` keeps counting the polygon vertices only, so
     that the output of the existing examples does not change;
     `getConstraintVertexCount()` gives the number of the second group.
     `getSegmentVertexIndex(segment, end)` and
     `getPointVertexIndex(point)` give the index, or -1 for what lies
     outside the domain. A constraint vertex that a method does not support
     keeps its index, but no triangle uses it.
   - Edge provenance: `isTriangleEdgeOnBoundary(triangle, corner)` and
     `getTriangleEdgeSegment(triangle, corner)` (the edge from corner `i`
     to corner `i + 1`); the latter gives the index of the constraint
     segment the edge lies on, the lowest one when several overlap, or -1.
     Without this a caller cannot tell constraint edges apart (RenderPark
     needs it to keep value discontinuities along some of them). They are
     computed in the same way for all the methods (`_TriangulationBuilder`):
     an edge of a single triangle is on the boundary; an edge is on a segment
     when both of its vertices lie on one of the clipped parts of that
     segment (relative tolerance 1e-12). In the CGAL-based methods only the
     constrained edges of the mesh are candidates, so that the vertices that
     the refinement puts very close to a segment are not taken as on it.
6. Robustness: the CGAL-derived methods keep their exact predicates.
   `earclipping` and `monotone` keep their tolerances; nearly collinear and
   nearly coincident cases are part of the new examples.

## Implementation guidance (the agent decides the details)

- **Extraction (shared).** `_BoundaryExtractor` gets a second entry point
  that inserts, in the same arrangement, the contours, the segments and the
  points. `_ConstrainedTriangulationPlus2` keeps, besides the number of
  contour constraints that cover each subconstraint, the lowest segment
  that covers it, and keeps both when a subconstraint is split. The
  boundary is still the set of subconstraints covered an odd number of
  times by contours; the domain of the arrangement is marked with only
  those as borders. The result is the boundary (now also split where
  segments cross it or points lie on it), the clipped parts of the
  segments that lie in the closure of the domain with their lowest segment,
  and the points and segment endpoints that lie in it. Without constraints
  nothing of this runs: the existing path is kept as it is.
- **CGAL-based methods.** `buildMesh` receives the clipped parts and the
  points and inserts them after the boundary (`refined` and `optimized`
  divide them as they divide the boundary). The domain is then marked from
  the boundary only: the faces are grouped in regions separated by
  constrained edges, and each region is classified with one interior point
  against the boundary (even-odd, exact orientation predicate). The
  refinement keeps the marks of the faces it creates, as today.
  `conforming` and `gabriel` treat interior constraints as subsegments for
  their splitting rules; `refined` treats them as subsegments for
  encroachment; `optimized` does not move the vertices with incident
  constraints (as today) nor the constraint points (new). Follow the CGAL
  6.3-beta1 behavior wherever CGAL already has it, and record new names in
  `doc/cgalNameEquivalences.md`.
- **`earclipping` and `monotone`.** A shared preprocessing (in
  `basicTriangulationRoutines`, so that both use it) splits the domain into
  faces along the clipped segments, with the arrangement of the extraction:
  each face is a polygon (with its holes, if it has any) that the method
  triangulates as today, and the results are joined by vertex position.
  A part of a segment that does not separate two faces (dangling or
  floating) and an isolated point inside a face are coverage gaps for these
  two methods, unless the agent finds a simple way to support them (for
  example slits with bridges, as ear clipping already does for holes).
  Faces whose contours touch are subject to the same limits as today.
- C++ code must keep compiling in `cpp/x86_64_smp_kernel` (no STL, the
  `java::` layer; see `AGENTS.md`).

## Example file format and new examples

Extend the `.polygon` format, backwards compatible: after the contours, two
optional sections,

```
segments N
x0 y0 x1 y1        (N lines)
points M
x y                (M lines)
```

in this order, each optional. Readers: the example's `PolygonReader`, the
tests' `PolygonTestFiles`, in all four ports. Existing files do not change.

New examples, numbered on from the last one (86), from `example87`, with
their line in the README table of each port:

| Case | Content |
|---|---|
| (87) Crossing segment | Square split in two by a segment from side to side |
| (88) Dangling segment | Segment from a side to the interior |
| (89) Floating segment | Segment entirely inside |
| (90) Crossing pair | Two segments crossing in an X |
| (91) Partly outside | Segments that leave the polygon, one entirely outside |
| (92) On the boundary | Segment overlapping a side, and one ending on a vertex |
| (93) Points | Grid of interior points, one point on a side, one outside, one on a segment |
| (94) Hole and segments | Polygon with a hole, segments ending on the hole and crossing it |
| (95) Closed loop | Square of segments inside: it must not become a hole |
| (96) T-junctions | Segment ending on another segment; repeated and zero-length segments |
| (97) Fan | Many segments from one interior point (small angles) |
| (98) Near degenerate | Nearly collinear segments, endpoints 1e-9 apart (not parallel segments 1e-9 apart along their length: `gabriel`, `refined` and `optimized` would need edges of that size, which never ends) |
| (99) Shadow pattern | Triangle with the umbra and penumbra lines of a box lit by a square source (a realistic discontinuity mesh, many crossings) |

`etc/polygons/constraintExclusions.txt` lists, for `monotone` and
`earclipping`, the examples 88, 89, 91, 92, 93, 96, 97 and 98 (dangling or
floating segments, isolated points). Examples 87, 90, 94, 95 and 99 are
supported by all seven methods.

Drawing: both panels show the segments and points in a distinct color; the
right panel highlights the constraint edges of the result. The text output
adds the constraint edges (`constrained edge #<triangle>.<corner>: <segment>`)
before the quality summary, only when the example has constraints, so the
output of the existing examples does not change.

The four examples (`cpp`, `java`, `typescript` and `turboc`
`testsuite/OfflineExamples/PolygonTriangulation`) must:

- Give, for examples 01 to 86 and every method, the same text output as
  before the change (`output/<method>/*.txt`, captured before touching the
  code) and the same images.
- Run the new examples with every method, except the ones listed in
  `constraintExclusions.txt`; `runAll.sh` skips those, as it does with
  `monotoneExclusions.txt`.
- Give, for the new examples, the same text output as cpp.
- Have an updated `index.html`, the same in the four ports (the TypeScript
  one in its Prettier format): it shows the description of each example
  when there is one (the README table), says in the legend how the
  constraints and the constraint edges are drawn, and keeps showing "This
  method does not support this polygon" for the excluded pairs.
- Have their README updated: the file format, the new rows of the example
  table, the exclusions and the new output lines. Regenerate the usage
  section with `scripts/usageDocs.sh --refresh` only if an option is added.

## Unit tests (all four ports)

For every method and every constraint example (minus documented
exclusions):

1. Valid triangulation: counterclockwise triangles, no repeated edges, total
   area equal to the domain area (`PolygonMeasurer`).
2. Every part of every segment inside the domain is covered by result edges
   that report that segment; no triangle interior crosses a segment.
3. Every constraint point inside the domain is a vertex;
   `getPointVertexIndex` and `getSegmentVertexIndex` agree with positions.
4. `delaunay`: every edge that is neither boundary nor constraint is locally
   Delaunay. `refined`: its angle bound, except near small input angles and
   near constraint junctions with small angles. `optimized`: constraint
   vertices did not move.
5. Regression: for every existing example and method, the old entry point
   and the new one with empty constraints give identical vertices and
   triangles. That they equal the output before the change is checked with
   the example's `output/<method>/*.txt` files, captured before the change
   and compared after it.

## Order and gates

Run the gates using the execution protocol below. Completion recorded in this
document is evidence for the revision named in the progress section; do not
repeat a completed gate merely because an agent session ended. Run any gate
that was not completed, or whose evidence does not apply to the revision under
review. In particular, the usage documentation check remains open for the
recorded revision.

1. Baseline: run `runAll.sh` in the four examples before any change and
   keep a copy of `output/<method>/*.txt` outside the repository.
2. cpp (reference): contract, extraction, CGAL-based methods, shared
   preprocessing, `earclipping`, `monotone`, example, tests. Gate:
   `./scripts/compile.sh` (with the kernel), the unit tests, `runAll.sh` of
   the example with no failure, the regression of examples 01 to 86 against
   the baseline, `scripts/usageDocs.sh --check`.
3. Java, then TypeScript, then Turbo C++, each from cpp: same files, same
   tests, same example cases. Gate per port: its build and test suite
   (`compile.sh` without warnings or errors), the regression against its
   baseline, and the text output of the new examples identical to the cpp
   one. Turbo C++: C++98, 8.3 file names (`turboc/scripts/map_to_83.py`
   and `turboc/scripts/mappings_83.csv`), include guards of at most 31
   characters (`turboc/scripts/checkIncludeGuards.py`), no exceptions.
4. Dependency groups: with the analyzer of
   `/paradigmas/master/VSDK/dependencyGraphAnalyzer/` (its `AGENTS.md`),
   refresh the groups of the four vitral ports (`etc/vitralCpp`,
   `vitralJava`, `vitralTypescript`, `vitralTurboC`; only `src/main`
   code) so that the new classes are in their groups, there are no
   orphans and no new backward (red) edges.
5. Record completion here with the VITRAL revision. RenderPark takes the
   package into its VITRAL subset (`cpp/scripts/vitralSubset.txt`) from that
   revision.

## Execution protocol for long checks

The goal is to finish the gates with the existing checks, not to shorten them
by omitting cases. Keep full output on disk and exchange only gate identifiers,
state, exit codes and a short diagnosis in agent messages. Do not stream a
build or `runAll.sh` into the conversation, poll its output repeatedly, or
stop a healthy process when a session is near its limit.

1. Before launching anything, inventory the existing evidence and running
   jobs. Choose a persistent directory outside all worktrees, for example
   `/tmp/vitral-triangulation-checks/<run-id>` (use a persistent filesystem
   instead of `/tmp` if it can be cleared between sessions). Record the
   absolute path in the handoff and in the progress record. Give each gate a
   unique identifier, such as `cpp-compile`, `java-runall`, or
   `usage-check`, and identify its log and status paths before launch. Never
   overwrite an earlier attempt: use a new identifier for a retry.
2. Record the exact revision, worktree path, command, relevant input and
   baseline paths, and whether the worktree has uncommitted changes. Preserve
   a diff or equivalent identifier for those changes; a commit hash alone
   does not identify a dirty tree. Keep baseline and reference output copies
   immutable and identify their originating revision. Reuse a result only when
   its inputs, command and revision still apply.
3. Launch each long gate detached from the agent session, with both streams
   redirected to its predetermined log. The following Bash pattern records
   the command, PID and exit status; substitute the run directory, gate ID,
   worktree and command before launching. The command should run in the same
   directory it normally requires (use an explicit `cd` in a wrapper if
   needed). The exit status is published only after the command finishes.

   ```bash
   run_dir=/absolute/path/to/run
   gate=cpp-compile
   worktree=/absolute/path/to/worktree
   mkdir -p "$run_dir"
   mkdir "$run_dir/$gate"  # Fails rather than overwriting an attempt.
   printf '%s\n' "$worktree" > "$run_dir/$gate/worktree"
   git -C "$worktree" rev-parse HEAD > "$run_dir/$gate/revision"
   git -C "$worktree" status --short > "$run_dir/$gate/git-status"
   git -C "$worktree" diff HEAD --binary > "$run_dir/$gate/tracked.diff"
   # Save any untracked inputs separately, too.
   nohup bash -c '
       gate_dir=$1; worktree=$2; shift 2
       cd "$worktree" || exit 125
       printf "%q " "$@" > "$gate_dir/command"
       printf "\n" >> "$gate_dir/command"
       "$@"
       result=$?
       printf "%s\n" "$result" > "$gate_dir/status.tmp"
       mv "$gate_dir/status.tmp" "$gate_dir/status"
       exit "$result"
   ' _ "$run_dir/$gate" "$worktree" ./cpp/scripts/compile.sh \
       > "$run_dir/$gate/output.log" 2>&1 < /dev/null &
   echo "$!" > "$run_dir/$gate/pid"
   ```

   Start commands from the correct working directory for that command, and
   verify their prerequisites before launch. This example does not capture
   untracked files. A missing status is not a pass: check the PID and command,
   accounting for PID reuse, and inspect the log if the job is no longer
   running. A killed wrapper or failed setup may leave no status; record that
   attempt as interrupted and start a new one only after establishing that it
   is no longer running. Some execution sandboxes terminate detached children
   when the launching command exits; verify that the job survives launch. If
   it does not, use a supervised persistent process session and keep it open
   until the command finishes. Do not impose a short timeout on a healthy gate.
4. Independent ports and independent checks may run concurrently in separate
   Git worktrees at the intended revision. Build and generated output must be
   isolated per worktree; do not run two writers against the same build,
   output, baseline, dependency-group files or other shared resource. Verify
   toolchain and resource availability first, limit concurrency to available
   CPU, memory and disk, and serialize jobs that use a shared resource. Respect
   prerequisites: cpp reference outputs must be complete before comparing the
   other ports against them, and each port's build must precede checks that
   require its binaries. Collect changes from worktrees deliberately and run
   final gates on the actual revision to be delivered.
5. Check only status files and whether unfinished processes are alive at
   sensible intervals. A zero exit code is a pass only when the command itself
   checks the gate's required results; log comparisons and image comparisons
   as separate commands with their own statuses. On failure, inspect a bounded
   excerpt of the relevant log, diagnose it, and rerun only the affected gate
   with more detailed logging if needed. Keep the original failed log and
   status. Do not rerun successful gates unless their inputs changed.
6. On handoff, record each gate's revision and input identity, worktree,
   command, log, PID if still running, status or exit code, and remaining
   prerequisites. A subsequent session first checks these records and existing
   processes, waits for jobs still running, and resumes only the missing or
   invalidated work. Report a gate as complete only after its final status and
   required comparisons are known.

## Progress

| Step | cpp | Java | TypeScript | Turbo C++ |
|---|---|---|---|---|
| Baseline of examples 01-86 | done | done | done | done |
| Contract and extraction | done | done | done | done |
| CGAL-based methods | done | done | done | done |
| `earclipping` and `monotone` | done (gaps listed) | done | done | done |
| Example: reader, drawing, output, new cases | done | done | done | done |
| `index.html` and README | done | done | done | done |
| Unit tests | done | done | done | done |
| Regression 01-86 (590 texts, 590 images) | identical | identical | identical | identical |
| New examples 87-99 (75 texts) | reference | identical to cpp | identical to cpp | identical to cpp |
| Dependency groups | done | done | done | done |

Implemented in VITRAL revision 9779681f6 (2026-12-12), with the rename of
the attribute of `_ConstrainedEdgeBorder` in the same revision.
`scripts/usageDocs.sh --check` passed on 2026-12-13 at revision
`8e2f4d8f1d7007130a921e84cc4ff932fb130240`, with only this plan modified.
The missing `xaw_opengl1` Scene Editor variant was built for the check; the
other required executables already existed and their build revisions were not
verified. Logs and statuses are in `/tmp/vitral-triangulation-checks/20261213-usage`
(temporary storage). This check therefore documents the observed result,
not a clean rebuild of all programs at that revision.
