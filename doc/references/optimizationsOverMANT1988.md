# Optimizations Over MANT1988

What the boolean set operations of Vitral answer for the solids of [MANT1988] and
other reference models, and how they differ from the algorithm of the book. The
kernel is described in `doc/agents/polyhedralBoundedSolid.md`.

# Differences with the book

- The section curve is explicit. The generate stage records which segment of the
  curve each ray of a contact belongs to, and the connect stage joins only
  neighbours along it. The book sorts the null edges by position, an order that
  is only enough when the curve is planar.
- One classifier of neighbourhoods answers every contact. It does the work of the
  case tables of Programs 15.8 to 15.11, whose answers can differ at the two ends
  of an edge.
- The rings of a divided face are redistributed on both solids, for every
  operation. A ring stays in the face whose outer loop clearly contains it.
- When there is no section curve, the shells are placed one by one: disjoint,
  contained, in contact or identical (Sec. 15.4).
- Operands closer than the tolerance are aligned before the operation: the second
  one is moved onto the planes of the first.
- The operands stay intact, and an operation without a correct answer throws a
  typed exception. There is no branch for the shape of an operand.

# Impact matrix

A green check means that the operation gives the correct solid. The result path is
what `PolyhedralBoundedSolidModeler.getLastSetOpResultPath()` reports with the
default strict validation, the same in the four ports: `normal-pipeline` is the
algorithm of Ch. 15, `no-intersection-after-classify` its case without a section
curve (Sec. 15.4), and `rejected-non-manifold-union` a typed rejection. The
topology of each answer is locked in `BooleansFromReferenceObjectPairsTest`.

| model name / operation | current logic | result path |
|---|:---:|---|
| MANT1986_2 + UNION | ✅ | `normal-pipeline` |
| MANT1986_2 + INTERSECTION | ✅ | `normal-pipeline` |
| MANT1986_2 + A-B | ✅ | `normal-pipeline` |
| MANT1986_2 + B-A | ✅ | `normal-pipeline` |
| STACKED_BLOCKS + UNION | ✅ | `normal-pipeline` |
| STACKED_BLOCKS + INTERSECTION | ✅ | `no-intersection-after-classify` |
| STACKED_BLOCKS + A-B | ✅ | `no-intersection-after-classify` |
| STACKED_BLOCKS + B-A | ✅ | `no-intersection-after-classify` |
| MOON_BLOCK + UNION | ✅ | `normal-pipeline` |
| MOON_BLOCK + INTERSECTION | ✅ | `normal-pipeline` |
| MOON_BLOCK + A-B | ✅ | `normal-pipeline` |
| MOON_BLOCK + B-A | ✅ | `normal-pipeline` |
| CROSS_PAIR + UNION | ✅ | `normal-pipeline` |
| CROSS_PAIR + INTERSECTION | ✅ | `normal-pipeline` |
| CROSS_PAIR + A-B | ⚠️ | `rejected-non-manifold-union`, with `NonManifoldBooleanResultException` (see below) |
| CROSS_PAIR + B-A | ✅ | `normal-pipeline` |
| HOLLOW_BRICK + UNION | ✅ | `normal-pipeline` |
| HOLLOW_BRICK + INTERSECTION | ✅ | `normal-pipeline` |
| HOLLOW_BRICK + A-B | ✅ | `normal-pipeline` |
| HOLLOW_BRICK + B-A | ✅ | `normal-pipeline` |
| MANT1988_6_13 + UNION | ✅ | `normal-pipeline` |
| MANT1988_6_13 + INTERSECTION | ✅ | `normal-pipeline` |
| MANT1988_6_13 + A-B | ✅ | `normal-pipeline` |
| MANT1988_6_13 + B-A | ✅ | `normal-pipeline` |
| MANT1988_15_1 + UNION | ✅ | `normal-pipeline` |
| MANT1988_15_1 + INTERSECTION | ✅ | `normal-pipeline` |
| MANT1988_15_1 + A-B | ✅ | `normal-pipeline` |
| MANT1988_15_1 + B-A | ✅ | `normal-pipeline` |
| MANT1988_3 + UNION | ✅ | `normal-pipeline` |
| MANT1988_3 + INTERSECTION | ✅ | `normal-pipeline` |
| MANT1988_3 + A-B | ✅ | `normal-pipeline` |
| MANT1988_3 + B-A | ✅ | `normal-pipeline` |
| MANT1988_15_2_HOLED + UNION | ✅ | `normal-pipeline` |
| MANT1988_15_2_HOLED + INTERSECTION | ✅ | `normal-pipeline` |
| MANT1988_15_2_HOLED + A-B | ✅ | `normal-pipeline` |
| MANT1988_15_2_HOLED + B-A | ✅ | `normal-pipeline` |
| CSG_LAMP_SHELL | ✅ | not measured (composite model) |
| FEATURED_OBJECT | ✅ | not measured (composite model) |
| CSG_KURLANDER_BOWL | ✅ | not measured (composite model: 82 booleans, one shell of genus 40; `CsgKurlanderBowlFullModelTest`, slow) |

⚠️ means that the operation has no manifold answer and `setOp` rejects it with
`NonManifoldBooleanResultException`. In `CROSS_PAIR` A−B, the two remaining pieces
of A touch along one edge. By decision, shells that touch are a non-manifold result.

# Gates

The matrix does not cover general position. These tests do; every one is at the
value of the table, which may only go up.

| Gate | Operands | Result |
|---|---|---:|
| `BooleanOracleFuzzGateTest` (slow) | Six families of box pairs | 560 / 560; 14 of them are rejected as non-manifold unions |
| `RigidMotionInvarianceGateTest` | The nine pairs of the matrix, turned | 36 / 36 |
| `BooleanCompositeOracleFuzzGateTest` | L, U, step and frame shapes: axis-aligned, rotated at 10⁻³, 1 and 10³, with coplanar bottoms, and chains of three operations | 72 / 72 in each of the five pair families, 36 / 36 chains |
| `BooleanVolumeIdentityFuzzGateTest` | Regular prisms and star prisms, rotated | 16 / 16 in each of the three families |
| `NearDegenerateBooleanFuzzGateTest` | Box pairs in contact, displaced by −100 to 100 tolerances | 422 of 432 answered, 0 wrong; the 10 rejected are unions in edge contact |
| `BooleanCellSolidsTest` | Solids made of cells of one grid, with every kind of contact; also turned, and one operand turned by a tiny angle | Exact volume, or rejected when the result is not a manifold; with tiny angles, 0 wrong and about 3% rejected |
| `BooleanContactPairsOracleTest` | 20 pairs of shapes made of boxes with many contacts | 20 / 20 |
