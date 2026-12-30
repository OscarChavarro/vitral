// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._Triangulation2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments._EncroachedSubsegmentsLevelWithClusters;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._NoOwnRefinementPointCheck;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._RefinementPointStatus;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarBox;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarTriangle;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._FilterIterator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsFaceCirculator2;

/**
Base of the second level of the refinement: the faces that do not satisfy the criteria. It is the
level Facets_level_2 of section [RINE2007].4.1, with the primitive methods of section
[RINE2007].3.1 (see `_MesherLevel`).

It is the rule that splits the skinny triangles in the algorithm DelaunayRefine of section
[RUPP1995].2: the triangle is split at its circumcenter (SplitTri), unless that point encroaches
upon some segments, and then they are split instead. The test of the circumcenter is in the level
of the edges (`_EncroachedSubsegmentsLevelBaseWithClusters.checkRefinementPointImpl`).

The faces that are large are also split, as proposed in section [RUPP1995].6.
*/
public class _BadTrianglesLevelBase
    extends _TriangulationMesherLevelTraits2 implements _NoOwnRefinementPointCheck, _NoAfterNoInsertion {
    // --- PROTECTED MEMBER DATA ---

    /** The meshing criteria */
    protected final _DelaunayMeshSizeCriteria2 criteria;

    /** It is the whole previous level, the one of the edges. */
    protected final _EncroachedSubsegmentsLevelWithClusters previous;

    /** List of bad finite faces */
    protected final _BadTriangleQueue badTriangles;

    protected _TriangleBadness currentBadness;

    public _BadTrianglesLevelBase(_ConstrainedMesh t, _DelaunayMeshSizeCriteria2 initialCriteria,
        _EncroachedSubsegmentsLevelWithClusters prev) {
        super(t);
        criteria = initialCriteria;
        previous = prev;
        badTriangles = new _BadTriangleQueue();
    }

    // MESHER_LEVEL FUNCTIONS

    /**
     Scans all faces in domain and put them in the map if they are
          bad. It is the primitive scan_triangulation of section [RINE2007].3.1,
          and lines 7 to 9 of figure [SHEW2002].38. With respect to that figure,
          the skinny triangles whose small angle separates two input segments
          are not excluded: it is the decision of the Terminator that drops them.
    */
    public void scanTriangulationImpl() {
        badTriangles.clear();

        _FilterIterator<_DelaunayMeshFaceBase2> end = triangulationRefImpl().finiteFacesEnd();
        for (_FilterIterator<_DelaunayMeshFaceBase2> fit = triangulationRefImpl().finiteFacesBegin();
             !fit.equals(end); fit.increment()) {
            if (fit.get().isInDomain()) {
                _DelaunayMeshSizeCriteria2.Quality q = new _DelaunayMeshSizeCriteria2.Quality();
                _TriangleBadness badness = isBad(fit.get(), q);
                if (badness != _TriangleBadness.GOOD)
                    pushInBadTriangles(fit.get(), q);
            }
        }
    }

    /**
    Triangles that the circumcenter p of the face will remove, with the Bowyer-Watson algorithm for
    constrained triangulations (section [SHEW2002].3.1). The search of p begins at the face, as
    proposed in section [RUPP1995].6. When there are not encroached edges, p is always inside of
    the triangulation (lemma 1 of section [SHEW2002].3.1).
    */
    public Zone conflictsZoneImpl(Vector2Dd p, _DelaunayMeshFaceBase2 fh) {
        Zone zone = new Zone();

        _Triangulation2.LocateType[] locateType = new _Triangulation2.LocateType[1];
        int[] locatedIndex = new int[1];
        zone.setLocatedFace(triangulationRefImpl().locate(p, locateType, locatedIndex, fh));
        zone.setLocateType(locateType[0]);
        zone.setLocatedIndex(locatedIndex[0]);

        zone.setParentFace(fh);

        triangulationRefImpl().getConflictsAndBoundary(p, zone.getFaces(), zone.getBoundaryEdges(), fh);
        return zone;
    }

    /** Tells if the queue of bad triangles is empty or not. */
    public boolean isToBeRefinedEmptyImpl() {
        return badTriangles.empty();
    }

    /** Get the next bad triangle. */
    public _DelaunayMeshFaceBase2 getNextElementImpl() {
        _DelaunayMeshFaceBase2 fh = badTriangles.front();
        currentBadness = isBad(badTriangles.frontQuality());

        return fh;
    }

    /** Pop the first face of the map. */
    public void popNextElementImpl() {
        badTriangles.popFront();
    }

    /**
     Returns the circumcenter of the face, as in the subroutine SplitTri of section
          [RUPP1995].2.
    */
    public Vector2Dd refinementPointImpl(_DelaunayMeshFaceBase2 f) {
        Vector2Dd p = triangulationRefImpl().circumcenter(f);

        return p;
    }

    /**
    Says to the level of the edges whether the face is too large, that is
    condition B of section [SHEW2002].6.3.
    */
    public void beforeConflictsImpl(_DelaunayMeshFaceBase2 f, Vector2Dd p) { // @todo modularize
        previous.setTriangleOversized(currentBadness == _TriangleBadness.OVERSIZED);
    }

    /** Remove the conflicting faces from the bad faces map. */
    public void beforeInsertionImpl(_DelaunayMeshFaceBase2 f, Vector2Dd p, Zone zone) {
        // @todo Perhaps this function is useless.
        for (int i = 0; i < zone.getFaces().size(); ++i) {
            _DelaunayMeshFaceBase2 fh = zone.getFaces().get(i);
            if (fh.isInDomain())
                removeBadTriangle(fh);
            if (zone.getLocateType() != _Triangulation2.LocateType.VERTEX) {
                fh.setInDomain(false);
            }
        }
    }

    /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
    public _DelaunayMeshVertexBase2 insertImpl(Vector2Dd p, Zone zone) {
        if (zone.getLocateType() == _Triangulation2.LocateType.VERTEX)
            return zone.getLocatedFace().vertex(zone.getLocatedIndex());
        _DelaunayMeshVertexBase2 v = triangulationRefImpl().starHole(p, zone.getBoundaryEdges(), zone.getFaces());
        return v;
    }

    /**
     Restore markers in the star of `v`. It is the primitive after_insertion of section
          [RINE2007].3.1.
    */
    public void afterInsertionImpl(_DelaunayMeshVertexBase2 v) {
        _TriangulationDsFaceCirculator2 fc = triangulationRefImpl().incidentFaces(v);
        _TriangulationDsFaceCirculator2 fcbegin = new _TriangulationDsFaceCirculator2(fc);
        do {
            fc.handle().setInDomain(true);
            fc.increment();
        } while (!fc.equals(fcbegin));
        computeNewBadTriangles(v);
    }

    @Override
    public _RefinementPointStatus checkOwnRefinementPointImpl(Vector2Dd p, Zone zone) {
        return _NoOwnRefinementPointCheck.super.checkOwnRefinementPointImpl(p, zone);
    }

    @Override
    public void afterNoInsertionImpl(_DelaunayMeshFaceBase2 f, Vector2Dd p, Zone zone) {
        _NoAfterNoInsertion.super.afterNoInsertionImpl(f, p, zone);
    }

    public _PlanarTriangle geometryImpl(_DelaunayMeshFaceBase2 f) {
        return triangulationRefImpl().geometry(f);
    }

    public boolean areGeometriesEqualImpl(_PlanarTriangle geometry, _PlanarTriangle other) {
        return geometry.equals(other);
    }

    // AUXILIARY FUNCTIONS

    /** Auxiliary function called to put a new face in the map. */
    private void pushInBadTriangles(_DelaunayMeshFaceBase2 fh, _DelaunayMeshSizeCriteria2.Quality q) {
        badTriangles.insert(fh, q);
    }

    // Functions that maintain the map of bad faces.

    /**
    Updates the map with faces incident to the vertex `v`. It is public because the visitor of the
    edges calls it.

    Tests the new triangles, that are the ones incident to the new vertex: lines 50, 54 and 55 of the
    subroutine NewVertex in figure [SHEW2002].39. With respect to the article, current implementation
    adds an extra check: the triangles that are as small as the rounding errors are accepted.
    */
    public void computeNewBadTriangles(_DelaunayMeshVertexBase2 v) {
        _TriangulationDsFaceCirculator2 fc = triangulationRefImpl().incidentFaces(v);
        _TriangulationDsFaceCirculator2 fcbegin = new _TriangulationDsFaceCirculator2(fc);
        do {
            _DelaunayMeshFaceBase2 face = fc.handle();
            if (!triangulationRefImpl().isInfinite(face))
                if (face.isInDomain()) {
                    _DelaunayMeshSizeCriteria2.Quality q = new _DelaunayMeshSizeCriteria2.Quality();
                    _TriangleBadness badness = isBad(face, q);
                    if (badness != _TriangleBadness.GOOD) {
                        _PlanarBox box = new _PlanarBox(face.vertex(0).point());
                        box.include(face.vertex(1).point());
                        box.include(face.vertex(2).point());
                        if (box.isWithin(4)) {
                            fc.increment();
                            continue;
                        }
                        pushInBadTriangles(face, q);
                    }
                }
            fc.increment();
        } while (!fc.equals(fcbegin));
    }

    /** In the case of locateType == VERTEX */
    public void computeNewBadTriangles(ArrayList<_DelaunayMeshFaceBase2> faces) {
        for (int i = 0; i < faces.size(); ++i) {
            _DelaunayMeshFaceBase2 fh = faces.get(i);
            if (!triangulationRefImpl().isInfinite(fh)) {
                if (fh.isInDomain()) {
                    _DelaunayMeshSizeCriteria2.Quality q = new _DelaunayMeshSizeCriteria2.Quality();
                    _TriangleBadness badness = isBad(fh, q);
                    if (badness != _TriangleBadness.GOOD)
                        pushInBadTriangles(fh, q);
                }
            }
        }
    }

    /** Auxiliary function called to erase a face handle from the map. */
    public void removeBadTriangle(_DelaunayMeshFaceBase2 fh) {
        badTriangles.erase(fh);
    }

    // ACCESS FUNCTION

    public _TriangleBadness isBad(_DelaunayMeshFaceBase2 f, _DelaunayMeshSizeCriteria2.Quality q) {
        return criteria.isBadObject().test(f, q);
    }

    public _TriangleBadness isBad(_DelaunayMeshSizeCriteria2.Quality q) {
        return criteria.isBadObject().test(q);
    }
}
