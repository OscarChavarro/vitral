# Names of CGAL and names of the polygon triangulation

The algorithms of the package `polygonTriangulation` come from CGAL 6.3-beta1, except the monotone
decomposition and the ear clipping. Their names are the ones of the articles that describe the algorithms, so that the
concepts can be found in the code. This is the way back to the names of CGAL. The keys, such as
[SHEW2002], are described in
[references/polygonTriangulation.md](references/polygonTriangulation.md).

Besides the changes listed here, every name follows these rules:

- Variables, attributes, functions and methods are in camel case, with a lowercase initial:
  `insert_in_edge` is `insertInEdge`. The `m_` prefixes and the `_` at the beginning or at the end
  were removed.
- Classes and other types begin with an uppercase letter, and with `_` when they only exist to
  support others: `Constrained_triangulation_2` is `_ConstrainedTriangulation2`.
- Constants and enumerators are in uppercase: `ON_POSITIVE_SIDE`.

When an attribute and the method that returns it had the same name after these rules, the method has
the prefix `get`, or the attribute has a longer name.

## Packages

| CGAL | This library | Concept |
|---|---|---|
| `TDS_2` | `basicTriangulationRoutines/triangulationDataStructure` | Bottom layer of section [BOIS2002].4.2 |
| `Triangulation_2` | `basicTriangulationRoutines/constrainedDelaunay` | Constrained Delaunay triangulation, [CHEW1987] |
| `Triangulation_2` | `basicTriangulationRoutines/pointLocation` | Walks, [DEVI2002], and structural filtering, [FUNK2005] |
| `Triangulation_2` | `basicTriangulationRoutines/holeFilling` | Deletion of a vertex, [DEVI1999] |
| `Mesher_level` | `basicTriangulationRoutines/mesherLevel` | Mesher levels, [RINE2007] |
| `Mesh_2` | `basicTriangulationRoutines/encroachedSegments` | First rule of the refinement: encroached subsegments, [RUPP1995] |
| `Mesh_2` | `delaunayRefinement` | Second rule, the bad triangles, and the whole algorithm, [RUPP1995] and [SHEW2000] |
| `Mesh_2` | `centroidalVoronoi` | Lloyd's method, [LLOY1982], [DU1999] and [TOUR2010b] |

## Classes

| CGAL | This library | Concept |
|---|---|---|
| `Triangulation_2` (point location) | `_PointLocator` | [DEVI2002], [FUNK2005] |
| `Triangulation_2` (`make_hole`, `fill_hole_delaunay`) | `_DelaunayHoleFiller` | [DEVI1999] |
| `Mesher_level_conflict_status` | `_RefinementPointStatus` | Section [RINE2007].4.1 |
| `NO_CONFLICT` | `PERMITTED` | Same |
| `CONFLICT_BUT_ELEMENT_CAN_BE_RECONSIDERED` | `REJECTED` | Same |
| `CONFLICT_AND_ELEMENT_SHOULD_BE_DROPPED` | `REJECTED_FOREVER` | Same |
| `No_private_test_point_conflict` | `_NoOwnRefinementPointCheck` | Section [RINE2007].3.1 |
| `Is_locally_conforming_Gabriel` | `_DiametralCircleCriterion` | Encroachment, section [RUPP1995].2 |
| `Is_locally_conforming_Delaunay` | `_CircleTestCriterion` | Circle test, section [GUIB1985].8 |
| `Clusters` | `_SubsegmentClusters` | Section [SHEW2000].6 |
| `Refine_edges_base` | `_EncroachedSubsegmentsLevelBase` | Edges_level, section [RINE2007].3.2 |
| `Refine_edges_base_with_clusters` | `_EncroachedSubsegmentsLevelBaseWithClusters` | Edges_level_2, section [RINE2007].4.1 |
| `Refine_edges_with_clusters` | `_EncroachedSubsegmentsLevelWithClusters` | Same |
| `Refine_edges_visitor` | `_EncroachedSubsegmentsLevelVisitor` | Visitor_for_edges, figure [RINE2007].1 |
| `Refine_edges_visitor_from_faces` | `_BadTrianglesLevelVisitor` | Section [RINE2007].3.2 |
| `Refine_faces_base`, `Refine_faces` | `_BadTrianglesLevelBase`, `_BadTrianglesLevel` | Section [RINE2007].3.2 |
| `Face_badness` | `_TriangleBadness` | Section [SHEW2002].6.3 |
| `NOT_BAD`, `BAD`, `IMPERATIVELY_BAD` | `GOOD`, `SKINNY`, `OVERSIZED` | Same |
| `Double_map` | `_BadTriangleQueue` | Queue of bad triangles, figure [SHEW2002].38 |
| `Delaunay_mesher_2` | `_DelaunayTerminator` | The algorithm "Terminator", section [SHEW2000].6 |
| `Constrained_voronoi_diagram_2` | `_BoundedVoronoiDiagram` | Section [TOUR2010b].2 |
| `Mesh_global_optimizer_2` | `_LloydIteration` | Section [DU1999].5.2 |
| `Lloyd_move_2` | `_CentroidRelocation` | Section [TOUR2010b].3 |

## Functions and methods

| CGAL | This library | Concept |
|---|---|---|
| `march_locate_2D` | `walkIn2D` | Stochastic walk, section [DEVI2002].5.1 |
| `march_locate_1D` | `locateIn1D` | |
| `fill_hole_delaunay` | `fillHole` | Edge completion, section [DEVI1999].4.1 |
| `propagating_flip` (face, index) | `flipSuspectEdge` | Suspect edges, section [GUIB1985].10 |
| `non_recursive_propagating_flip` | `flipSuspectEdgesWithStack` | Same |
| `propagating_flip` (list of edges) | `optimizeLocally` | Local optimization, [LAWS1977] |
| `test_point_conflict` | `checkRefinementPointByAllLevels` | Appendix [RINE2007].A |
| `test_point_conflict_from_superior` | `checkRefinementPoint` | Same |
| `private_test_point_conflict` | `checkOwnRefinementPoint` | Same |
| `no_longer_element_to_refine` | `isToBeRefinedEmpty` | Same |
| `is_algorithm_done` | `areListsEmpty` | Same |
| `operator()` of `Is_locally_conforming_*` | `isEncroached`, with the opposite result | Section [RUPP1995].2 |
| `scan_constrained_edges` | `scanSubsegments` | |
| `add_constrained_edge_to_be_conformed` | `addEncroachedSubsegment` | |
| `split_cluster_point` | `splitAtConcentricShell` | Section [RUPP1995].6, and figure [SHEW2000].11 |
| Conditions inside of `test_point_conflict_from_superior_impl` | `isSplitPermitted` | SplitPermitted, figure [SHEW2002].38 |
| `compute_new_bad_faces` | `computeNewBadTriangles` | NewVertex, figure [SHEW2002].39 |
| `cvd_cell` | `boundedCell` | Algorithm [TOUR2010b].2 |
| `density_2d` | `rho` | ρ, section [TOUR2010b].3 |
| `lloyd_optimize_mesh_2` | `optimizeWithLloydMethod` | Section [DU1999].5.2 |
| `insert_constraint` of `Constrained_triangulation_plus_2`, with its `Constraint_id` | `insertSegmentConstraint`, with the index of the segment | Interior constraints of the triangulators |
| `contexts` of `Constrained_triangulation_plus_2` (the constraints that enclose a subconstraint) | `lowestEnclosingSegment` (only the lowest segment) | Same |
| `mark_domain_in_triangulation`, with every constrained edge as a border | `markDomainInTriangulation(ct, borders)`, with the borders of `_ConstrainedEdgeBorder` or another predicate | Domain marking when there are constrained edges inside of it |
| (none: the vertices with incident constraints are the only ones that do not move) | `setFrozenPoints` of `_LloydIteration` | Constraint points that Lloyd's method does not move |

## Variables

The symbols of an article are only used in the functions that evaluate its formulas.

| CGAL | This library | Symbol |
|---|---|---|
| `v0`, `v1`, `v2` of `fill_hole_delaunay` | `q0`, `q1`, `qi` | q0, q1, q_i of section [DEVI1999].4.1 |
| `prev` of the walks | `previous` | Appendix of [DEVI2002] |
| `next_sq_insertion_radius` | `squaredRmin` | r_min², section [SHEW2002].6.3 |
| `sq_r_of_p_parent` | `squaredRg` | r_g², section [SHEW2002].6.3 |
| `imperatively` | `isTriangleOversized` | Condition B, section [SHEW2002].6.3 |
| `i`, `i2`, `v` of `split_cluster_point` | `innerShellPoint`, `outerShellPoint`, `shellRadiusVector` | |
| `B` of the criteria | `minimumSquaredSine` | 1 / (4 B²), with the B of section [SHEW2000].4 |
| `move` and `sum_masses` of `Lloyd_move_2` | `integralOfYRho` and `integralOfRho` | Integrals of y ρ(y) and of ρ(y), section [TOUR2010b].3 |
| `s` of `density_2d` | `mu` | μ, section [TOUR2010b].3 |
| `V`, `N`, `C` of the faces | `vertices`, `neighbors`, `constrainedEdges` | Section [BOIS2002].3 |
