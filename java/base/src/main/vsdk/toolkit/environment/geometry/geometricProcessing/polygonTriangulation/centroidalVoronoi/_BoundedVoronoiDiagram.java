// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos, Pierre Alliez
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.centroidalVoronoi;

import java.util.ArrayDeque;
import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Sign;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarConstructions;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarLine;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarSegment;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarTriangle;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._CompactContainerIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Bounded Voronoi diagram of a constrained Delaunay triangulation, as described in section
[TOUR2010b].2. The cell of a vertex has the points that are closer to it than to any other
vertex, where the distance is infinite when a constrained edge hides the point. The cells are
the ones of the ordinary diagram, clipped by the constrained edges, so they are convex and
simply connected, as the Lloyd iteration needs.

It is the pseudo-dual of the triangulation: the vertex of the diagram that corresponds to a
triangle is its circumcenter, unless the triangle is blind. From definition [TOUR2010b].2.1, a
triangle is blind when a constrained edge separates it from its circumcenter. See figures
[TOUR2010b].4 and [TOUR2010b].5.

Correspondence with [TOUR2010b]:
- algorithm [TOUR2010b].1, "Tag blind triangles": `tagFacesBlind`, with its inner loops in
  `tagNeighborsBlind` and `pushUnvisitedNeighbors`.
- predicate P of section [TOUR2010b].2: `segmentHidesCircumcenter`.
- algorithm [TOUR2010b].2, "Construct a BVD cell": `boundedCell`.
- not in the article: the test of flat triangles, and the cells that are not bounded, which
  are returned empty.
*/
public class _BoundedVoronoiDiagram {
    protected final _ConstrainedMesh cdt;

    public _BoundedVoronoiDiagram(_ConstrainedMesh cdt) {
        this.cdt = cdt;
    }

    //----------------------------------------------------------------
    //--------------------ABOUT FACES SIGHT---------------------------
    //----------------------------------------------------------------

    /**
    First step of algorithm [TOUR2010b].1, "Tag all triangles non-blind by default".
    blind = false IFF each face sees its circumcenter
    */
    public void tagAllFacesBlind(boolean blind) {
        _CompactContainerIterator<_DelaunayMeshFaceBase2> end = cdt.allFacesEnd();
        for (_CompactContainerIterator<_DelaunayMeshFaceBase2> f = cdt.allFacesBegin(); !f.equals(end);
             f.increment())
            f.get().setBlind(blind);
    }

    /**
    Finds the blind triangles, and the constrained edge that blinds each of them, following
    algorithm [TOUR2010b].1. Only the constrained edges are visited, because the triangles that
    an edge blinds are a connected component that is incident to it (section [TOUR2010b].2).
    The two calls of the loop are the ones "for both adjacent triangles f_e to e" of the
    algorithm.
    */
    public void tagFacesBlind() {
        if (cdt.dimension() < 2)
            return;

        tagAllFacesBlind(false);

        // for each constrained edge, mark blinded triangles
        _FilterIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> end = cdt.finiteEdgesEnd();
        for (_FilterIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> e = cdt.finiteEdgesBegin();
             !e.equals(end); e.increment()) {
            _HandlePair<_DelaunayMeshFaceBase2, Integer> edge = e.get();
            if (cdt.isConstrained(edge)) {
                tagNeighborsBlind(edge);
                tagNeighborsBlind(cdt.mirrorEdge(edge));
            }
        }
    }

    /**
    Innermost step of algorithm [TOUR2010b].1, "if f is blinded by e (use P) then tag f as
    blinded by e".
    */
    private void tagFaceBlind(
        _DelaunayMeshFaceBase2 f, _HandlePair<_DelaunayMeshFaceBase2, Integer> constraint) {
        if (segmentHidesCircumcenter(cdt.segment(constraint), cdt.triangle(f))) {
            f.setBlind(true);
            f.setBlindingConstraint(constraint);
        }
    }

    /**
    Predicate P from section [TOUR2010b].2, in the opposite sense: returns true if the triangle
    tr and its circumcenter are on the opposite side of the segment seg. As in the article, the
    circumcenter is never constructed. A circumcenter that is on the line of the segment is
    hidden too.
    */
    private boolean segmentHidesCircumcenter(_PlanarSegment seg, _PlanarTriangle tr) {
        return _PlanarPredicates.sideOfCircumcenter(seg, tr) <= 0;
    }

    /**
    Tags the triangles that are blinded by the constraint, at the side of its face: a traversal
    from that face, with a stack. It follows the loop "while triangles is non-empty" of algorithm
    [TOUR2010b].1, where `seed` is f_e, `constraint` is e and `faces` is the stack "triangles".
    With respect to the original algorithm, current implementation adds an extra check: the flat
    triangles do not start a traversal.
    */
    private void tagNeighborsBlind(_HandlePair<_DelaunayMeshFaceBase2, Integer> constraint) {
        _DelaunayMeshFaceBase2 seed = constraint.getFirst();

        if (!cdt.isInfinite(seed) && !seed.isBlind() &&
            cdt.orientation(seed.vertex(0).point(), seed.vertex(1).point(), seed.vertex(2).point()) !=
                _Sign.COLLINEAR)
        // to avoid flat triangles outside the domain
        {
            ArrayDeque<_DelaunayMeshFaceBase2> faces = new ArrayDeque<>();
            faces.push(seed);

            while (!faces.isEmpty()) {
                _DelaunayMeshFaceBase2 f = faces.pop();
                tagFaceBlind(f, constraint);
                if (f.isBlind())
                    pushUnvisitedNeighbors(f, faces);
            }
        }
    }

    /**
    Last loop of algorithm [TOUR2010b].1: puts in the stack the neighbors f' of f that are
    finite, are not tagged as blind, and share with f an edge that is not constrained.
    */
    private void pushUnvisitedNeighbors(_DelaunayMeshFaceBase2 f, ArrayDeque<_DelaunayMeshFaceBase2> faces) {
        for (int i = 0; i < 3; ++i) {
            _DelaunayMeshFaceBase2 fi = f.neighbor(i);
            _HandlePair<_DelaunayMeshFaceBase2, Integer> edgeI =
                new _HandlePair<_DelaunayMeshFaceBase2, Integer>(f, i);
            if (!cdt.isConstrained(edgeI) && !fi.isBlind() && !cdt.isInfinite(fi))
                faces.push(fi);
        }
    }

    /*--------------------------------------------------------------
    ---------------------- BVD CONSTRUCTION ------------------------
    --------------------------------------------------------------*/

    /**
    Vertices of the cell of v, in counterclockwise order, following algorithm [TOUR2010b].2:
    a turn around the vertex that adds circumcenters, or intersections of the edges of the
    ordinary diagram with the constrained edges (figure [TOUR2010b].5).

    Variables follow the ones of the algorithm: `polygon` is P, `face` is f, `next` is f_next,
    `line` is L_(f,f_next), and the results of `getBlindingConstraint` are S_f and S_f_next. The
    order of the cases is the same.

    There are two differences. The same constraint can be stored from each one of its two
    faces, so S_f is also compared with the mirror edge of S_f_next. There are not any vertices
    for the cells that are not bounded, which the article does not mention: it only builds the
    cells of the vertices without constraints, that are the ones that the Lloyd iteration moves.
    */
    public ArrayList<Vector2Dd> boundedCell(_DelaunayMeshVertexBase2 v) {
        ArrayList<Vector2Dd> polygon = new ArrayList<>();
        if (isCellUnbounded(v))
            return polygon;

        _TriangulationDsFaceCirculator2 face = cdt.incidentFaces(v);
        _TriangulationDsFaceCirculator2 end = new _TriangulationDsFaceCirculator2(face);
        _TriangulationDsFaceCirculator2 next = new _TriangulationDsFaceCirculator2(face);

        do {
            next.increment();
            _PlanarLine line =
                new _PlanarLine(cdt.circumcenter(face.handle()), cdt.circumcenter(next.handle()));

            if (!face.handle().isBlind()) { // face sees
                polygon.add(cdt.circumcenter(face.handle()));
                if (next.handle().isBlind()) { // next doesn't
                    polygon.add(intersect(line, next.handle().getBlindingConstraint()));
                }
            } else { // face doesn't see
                if (!next.handle().isBlind()) { // next sees
                    polygon.add(intersect(line, face.handle().getBlindingConstraint()));
                } else { // next doesn't
                    if (!face.handle().getBlindingConstraint().equals(
                            next.handle().getBlindingConstraint()) &&
                        !face.handle().getBlindingConstraint().equals(
                            cdt.mirrorEdge(next.handle().getBlindingConstraint())))
                    // the 2 blinding_constraints are different
                    {
                        polygon.add(intersect(line, face.handle().getBlindingConstraint()));

                        polygon.add(intersect(line, next.handle().getBlindingConstraint()));
                    }
                }
            }
            face.increment();
        } while (!face.equals(end));

        return polygon;
    }

    /** Point L_(f,f_next) ∩ S of algorithm [TOUR2010b].2. */
    private Vector2Dd intersect(_PlanarLine line, _HandlePair<_DelaunayMeshFaceBase2, Integer> constraint) {
        _PlanarSegment segment = cdt.segment(constraint);
        Vector2Dd point = new Vector2Dd();
        _PlanarConstructions.intersect(line, new _PlanarLine(segment.getSource(), segment.getTarget()), point);
        return point;
    }

    /** Returns true iff the generator's cell is on the convex hull. */
    private boolean isCellUnbounded(_DelaunayMeshVertexBase2 generator) {
        _TriangulationDsFaceCirculator2 face = cdt.incidentFaces(generator);
        _TriangulationDsFaceCirculator2 begin = new _TriangulationDsFaceCirculator2(face);
        do {
            if (cdt.isInfinite(face.handle()))
                return true;
            face.increment();
        } while (!face.equals(begin));
        return false;
    }
}
