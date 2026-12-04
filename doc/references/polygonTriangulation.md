# References of the polygon triangulation

Primary sources of the algorithms of the package `polygonTriangulation`. The files are named
`[KEY]_Title.pdf`, where the key is the one that the comments of the code use.
In the comments, `[KEY].2.1` is section 2.1 of the article, and `figure [KEY].3` and
`algorithm [KEY].1` are its figure 3 and its algorithm 1. The sections are the ones of
the copies of this directory. The comments also say where the code differs from the
article. A key without a section refers to the whole article, or to one that does not
have numbered sections.

## Algorithms

| Algorithm | References |
|---|---|
| `monotoneDecomposition` | [SEID1991] |
| `earClipping` | [MEIS1975]; its bridges to the holes, [EBER2002] |
| `delaunay` | [LEE1986], [CHEW1987], [BOIS2002], [SHEW2015] |
| `conforming` | [SHEW2000], [SHEW2002], [LAWS1977], [GUIB1985] |
| `gabriel` | [RUPP1995], [SHEW2000], [SHEW2002] |
| `delaunayRefinement` | [RUPP1995], [SHEW2000], [SHEW2002]; its queue of faces, [SEID1996] |
| `centroidalVoronoi` | The ones of `delaunayRefinement`, [LLOY1982], [DU1999], [TOUR2010b] |

| Shared by the algorithms | References |
|---|---|
| Data structure with an infinite vertex | [BOIS2002] |
| Point location | [DEVI2002], [LAWS1977], [FUNK2005] |
| Delaunay criterion and edge flips | [LAWS1977], [GUIB1985] |
| Insertion of constrained edges | [SHEW2015] |
| Removal of vertices | [DEVI1999] |
| Points on the same circle | [DEVI2011] |
| Exact predicates | [MELQ2007], [BRON2001] |
| Stacked mesher levels | [RINE2007] |

## Available

| Key | Article | Copy |
|---|---|---|
| [BOIS2002] | Boissonnat, Devillers, Pion, Teillaud, Yvinec. Triangulations in CGAL. Computational Geometry 22(1-3), 2002, pp. 5-19 | [HAL](https://inria.hal.science/inria-00167199) |
| [BRON2001] | Brönnimann, Burnikel, Pion. Interval arithmetic yields efficient dynamic filters for computational geometry. Discrete Applied Mathematics 109(1-2), 2001, pp. 25-47 | [HAL](https://inria.hal.science/inria-00344281) |
| [CHEW1987] | Chew. Constrained Delaunay Triangulations. SoCG 1987, pp. 215-222 | [ACM](https://doi.org/10.1145/41958.41981) |
| [DEVI1999] | Devillers. On Deletion in Delaunay Triangulations. SoCG 1999, pp. 181-188 | [arXiv](https://arxiv.org/abs/cs/9907023) |
| [DEVI2002] | Devillers, Pion, Teillaud. Walking in a Triangulation. Int. J. Foundations of Computer Science 13(2), 2002, pp. 181-199 | [HAL](https://inria.hal.science/inria-00102194) |
| [DEVI2011] | Devillers, Teillaud. Perturbations for Delaunay and weighted Delaunay 3D triangulations. Computational Geometry 44(3), 2011, pp. 160-168 | [HAL](https://inria.hal.science/inria-00560388) |
| [DU1999] | Du, Faber, Gunzburger. Centroidal Voronoi Tessellations: Applications and Algorithms. SIAM Review 41(4), 1999, pp. 637-676 | Page of an author |
| [FUNK2005] | Funke, Mehlhorn, Näher. Structural filtering: a paradigm for efficient and exact geometric programs. Computational Geometry 31(3), 2005, pp. 179-194 | [Elsevier](https://doi.org/10.1016/j.comgeo.2004.12.007), preprint of 2002 |
| [GUIB1985] | Guibas, Stolfi. Primitives for the Manipulation of General Subdivisions and the Computation of Voronoi Diagrams. ACM TOG 4(2), 1985, pp. 74-123 | ACM |
| [LAWS1977] | Lawson. Software for C1 Surface Interpolation. JPL Publication 77-30, 1977. Also in Mathematical Software III, pp. 161-194 | [NASA](https://ntrs.nasa.gov/citations/19770025881), the report |
| [LEE1986] | Lee, Lin. Generalized Delaunay Triangulation for Planar Graphs. Discrete & Computational Geometry 1, 1986, pp. 201-217 | [Springer](https://doi.org/10.1007/BF02187695) |
| [LLOY1982] | Lloyd. Least Squares Quantization in PCM. IEEE Trans. Information Theory 28(2), 1982, pp. 129-137 | HAL, of the [IEEE](https://doi.org/10.1109/TIT.1982.1056489) article |
| [MELQ2007] | Melquiond, Pion. Formally certified floating-point filters for homogeneous geometric predicates. RAIRO Theor. Inform. Appl. 41(1), 2007, pp. 57-69 | [Numdam](https://doi.org/10.1051/ita:2007005) |
| [RINE2007] | Rineau, Yvinec. A generic software design for Delaunay refinement meshing. Computational Geometry 38(1-2), 2007, pp. 100-110 | [HAL](https://inria.hal.science/inria-00097697), the research report RR-5983 of INRIA, 2006 |
| [RUPP1995] | Ruppert. A Delaunay Refinement Algorithm for Quality 2-Dimensional Mesh Generation. J. Algorithms 18(3), 1995, pp. 548-585 | Manuscript sent to the journal, 1994 |
| [SEID1991] | Seidel. A simple and fast incremental randomized algorithm for computing trapezoidal decompositions and for triangulating polygons. Computational Geometry 1(1), 1991, pp. 51-64 | |
| [SEID1996] | Seidel, Aragon. Randomized Search Trees. Algorithmica 16(4/5), 1996, pp. 464-497 | Page of an author |
| [SHEW2000] | Shewchuk. Mesh Generation for Domains with Small Angles. SoCG 2000, pp. 1-10 | Page of the author |
| [SHEW2002] | Shewchuk. Delaunay Refinement Algorithms for Triangular Mesh Generation. Computational Geometry 22(1-3), 2002, pp. 21-74 | Page of the author, manuscript of 2001 |
| [SHEW2015] | Shewchuk, Brown. Fast Segment Insertion and Incremental Construction of Constrained Delaunay Triangulations. Computational Geometry 48(8), 2015, pp. 554-574 | Page of an author, preprint |
| [TOUR2010b] | Tournois, Alliez, Devillers. 2D Centroidal Voronoi Tessellations with Constraints. Numer. Math. Theor. Meth. Appl. 3(2), 2010, pp. 212-222 | [HAL](https://inria.hal.science/inria-00523812) |

## Without a copy here

| Key | Article |
|---|---|
| [EBER2002] | Eberly. Triangulation by Ear Clipping. Geometric Tools, 2002 |
| [MEIS1975] | Meisters. Polygons Have Ears. The American Mathematical Monthly 82(6), 1975, pp. 648-651 |
