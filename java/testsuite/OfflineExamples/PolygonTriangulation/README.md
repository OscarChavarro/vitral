# PolygonTriangulation

Triangulates the polygon of a `.polygon` file with one of the algorithms of the package
`vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation`, and draws the
result.

```
./run.sh ../../../../etc/polygons/example08.polygon
./run.sh ../../../../etc/polygons/example08.polygon --algorithm refined --triangles 500
./run.sh ../../../../etc/polygons/example08.polygon --output-dir output/optimized
./runAll.sh
```

`run.sh` and `runAll.sh` build the program first, with Gradle. Its option `--help` lists the
others. The default paths are relative to this directory. Images are written to `output`, unless
`--output-dir` or an output file is given. They are PNG files.

Each image shows the polygon on the left and its triangulation on the right. The interior of a
polygon is defined by the even-odd rule.

`runAll.sh` creates the images of all the examples with all the algorithms, and `index.html`
shows them. Open it with a browser, as a local file: the left and right arrow keys go through
the examples, and each one is shown with all the algorithms.

To add an algorithm, `options/TriangulatorFactory` creates the triangulator from its name. Its
name must also be added to `runAll.sh` and to `index.html`.

## Usage

<!-- Generated from the help of the program (--help): do not edit by hand -->

```text
Usage: PolygonTriangulation [options] [INPUT.polygon]

Triangulates the polygon of INPUT.polygon (by default
etc/polygons/example01.polygon) and draws the triangles in a PNG image.

Help options:
  -h, --help
      Print this help and exit.
  --print-configuration
      Print the value of every option, as a command line that gives the same
      configuration, and exit.

Triangulation options:
  -o, --output FILE
      PNG output file; without it, output<N>.png for an input
      example<N>.polygon.
  --output-dir DIR
      Directory of the output file, created if needed (output, unless an output
      file is given).
  --zone-width PIXELS
      Width of each image zone. Default: 512.
        Minimum: 1.
  --zone-height PIXELS
      Height of each image zone. Default: 512.
        Minimum: 1.
  --algorithm NAME
      Triangulation method. Default: optimized.
        monotone     Seidel's monotone decomposition
        earclipping  Bridges to the holes, and then ear clipping
        delaunay     Constrained Delaunay triangulation
        conforming   Splits boundary edges until all triangles are Delaunay
        gabriel      Splits boundary edges until their diametral circles are
                     empty
        refined      Splits boundary edges evenly, then Delaunay refinement
        optimized    refined followed by Lloyd smoothing
  --triangles COUNT
      Approximate triangle count for refined and optimized. Default: 150.
        Minimum: 1.
  --edge-length LENGTH
      Desired edge length, instead of a triangle count (0 uses --triangles).
      Default: 0.0.
        Minimum: 0.0.
```

<!-- End of the generated part -->

## Algorithms

| `--algorithm` | Method | Added vertices |
|---|---|---|
| `monotone` | Seidel's monotone decomposition | None |
| `earclipping` | Bridges to the holes, and then ear clipping | None |
| `delaunay` | Constrained Delaunay triangulation | None (only where contours cross) |
| `conforming` | Splits boundary edges until all triangles are Delaunay | On the boundary |
| `gabriel` | Splits boundary edges until their diametral circles are empty | On the boundary |
| `refined` | Splits boundary edges evenly, then Delaunay refinement | Boundary and interior |
| `optimized` (default) | `refined` followed by Lloyd smoothing | Boundary and interior |

`monotone` and `earclipping` do not support contours that cross, overlap or touch. The examples
that have them are in `etc/polygons/monotoneExclusions.txt`: `runAll.sh` and the tests skip them.
The other algorithms support any polygon.

With many vertices `monotone` is much faster than `earclipping`, which is simpler.

`refined` and `optimized` choose the triangle size from the polygon area and
`--triangles` (150 by default), or from `--edge-length`. Polygons with details
smaller than that size get more, smaller triangles around them.

`refined` guarantees angles of at least 20.7 degrees, except near sharp angles
(less than 60 degrees) of the polygon itself. `optimized` improves the angles in
general, but does not keep that bound strictly.

The code of all the algorithms except `monotone` and `earclipping` comes from CGAL 6.3-beta1.
[doc/cgalNameEquivalences.md](../../../../doc/cgalNameEquivalences.md) has the original names,
and [doc/references/polygonTriangulation.md](../../../../doc/references/polygonTriangulation.md)
the articles that describe them.

## Output

Input vertices keep their index, in reading order. Added vertices are printed as
`added vertex #<index>: <x> <y>` and triangles as `triangle #<index>: <a> <b> <c>`.
The last lines summarize the quality of the result:

- Regularity: 1 for an equilateral triangle, 0 for a degenerate one.
- Area variation: standard deviation of the areas over their mean, 0 when all
  triangles have the same size.

## Example polygons

They are in `etc/polygons`. From the example 61 on, they are:

| Example | Description |
|---|---|
| 61 | CGAL `star.poly`: star with sharp tips |
| 62 | CGAL `A.poly`: letter A |
| 63 | CGAL `inputG.poly`: ornate letter with 6 holes |
| 64 | CGAL `inputP.poly`: ornate letter with 5 holes |
| 65 | CGAL `input_K.poly`: ornate letter with curved outline |
| 66 | CGAL `many_holes.poly`: 8 holes, some very thin |
| 67 | CGAL `7-SPOKE.poly`: wheel with 7 spokes |
| 68 | CGAL `wheel_128_spokes.poly`: wheel with 128 spokes |
| 69 | CGAL `double_edge_2.poly`: edges traversed twice |
| 70 | CGAL `consecutive_coincident_vertices_2.poly`: repeated consecutive vertices |
| 71 | CGAL `nearly_collinear.poly`: nearly collinear vertices |
| 72 | CGAL `poly6.poly`: deviations of 1e-8 along the sides |
| 73 | CGAL `issue5177.poly`: thin frame with needles |
| 74 | CGAL `sample_102.poly`: irregular outline with 781 vertices |
| 75 | CGAL `large_1.poly`: insect, 21 contours and 1766 vertices |
| 76 | CGAL `fish.poly`: fish |
| 77 | Strip of 100 by 1 |
| 78 | Triangle with an angle of 0.3 degrees |
| 79 | Contour that crosses itself (bow tie) |
| 80 | Pentagram: its center is outside by the even-odd rule |
| 81 | Two contours that share part of a side |
| 82 | Two overlapping squares |
| 83 | Disk with an eccentric hole |
| 84 | Comb with 11 long teeth |
| 85 | Unit square far from the origin |
| 86 | Duplicated contour: the interior is empty |
