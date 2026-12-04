// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshVertexBase2;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel._TriangulationMesherLevelTraits2.Zone;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

/**
Generic mesher level, as described in section [RINE2007].3.1. A Delaunay refinement is a set of
rules with an order of priority, and each level is responsible for one rule and for one type of
elements. It has the set to_be_refined of the elements that do not satisfy the rule. The levels
are stacked: each one knows the previous one, that has a higher priority (section
[RINE2007].3.2).

It is the class Mesher_level_base whose pseudo-code is in appendix [RINE2007].A, without its
template parameters. Its methods have the names of the pseudo-code, and are in two groups:
- Frame methods, that are common for all the levels: `refine`, `processOneElement`,
  `areListsEmpty` and `checkRefinementPointByAllLevels`.
- Primitive methods, that each level implements, with the suffix `Impl`:
  `scanTriangulation`, `isToBeRefinedEmpty`, `getNextElement`, `popNextElement`,
  `refinementPoint` and `afterInsertion`. The method check_refinement_point of the article is
  divided in `checkRefinementPoint`, for the points of the levels with less priority, and
  `checkOwnRefinementPoint`, for its own ones.

As opposed to the article, where they are resolved with the curiously recurring template pattern,
the primitive methods are abstract.

With respect to the article, the zone of conflicts of a point (`conflictsZone`), that is the set
of the triangles that it would remove, is found before testing it, and is shared by all the
steps.
*/
public interface _MesherLevel<Element, Geometry> extends _PreviousMesherLevel<Element> {
    // FUNCTIONS IMPLEMENTED BY EACH LEVEL

    _ConstrainedMesh triangulationRefImpl();

    _DelaunayMeshVertexBase2 insertImpl(Vector2Dd p, Zone zone);

    Zone conflictsZoneImpl(Vector2Dd p, Element e);

    void scanTriangulationImpl();

    boolean isToBeRefinedEmptyImpl();

    Element getNextElementImpl();

    void popNextElementImpl();

    Vector2Dd refinementPointImpl(Element e);

    void beforeConflictsImpl(Element e, Vector2Dd p);

    _RefinementPointStatus checkOwnRefinementPointImpl(Vector2Dd p, Zone zone);

    /** Only the levels that are the previous one of another level have it. */
    default _RefinementPointStatus checkRefinementPointImpl(Vector2Dd p, Zone zone) {
        throw new UnsupportedOperationException("_MesherLevel.checkRefinementPointImpl()");
    }

    void beforeInsertionImpl(Element e, Vector2Dd p, Zone zone);

    void afterInsertionImpl(_DelaunayMeshVertexBase2 v);

    void afterNoInsertionImpl(Element e, Vector2Dd p, Zone zone);

    /** The segment or the triangle of the element, with a copy of its points. */
    Geometry geometryImpl(Element e);

    boolean areGeometriesEqualImpl(Geometry geometry, Geometry other);

    /** The previous level of the refinement process. */
    _PreviousMesherLevel<_HandlePair<_DelaunayMeshFaceBase2, Integer>> getPreviousLevel();

    // FUNCTIONS THAT CALL THE ONES OF EACH LEVEL

    /** Access to the triangulation */
    default _ConstrainedMesh triangulation() {
        return triangulationRefImpl();
    }

    default _DelaunayMeshVertexBase2 insert(Vector2Dd p, Zone z) {
        return insertImpl(p, z);
    }

    default Zone conflictsZone(Vector2Dd p, Element e) {
        return conflictsZoneImpl(p, e);
    }

    /**
     Called before the first refinement, to initialized the queue of
          elements that should be refined.
    */
    default void scanTriangulation() {
        scanTriangulationImpl();
    }

    /**
     Tells if, as regards the elements of type `Element`, the refinement is
          done.
    */
    default boolean isToBeRefinedEmpty() {
        return isToBeRefinedEmptyImpl();
    }

    /** Retrieves the next element that could be refined. */
    default Element getNextElement() {
        return getNextElementImpl();
    }

    /** Remove from the list the next element that could be refined. */
    default void popNextElement() {
        popNextElementImpl();
    }

    /** Gives the point that should be inserted to refine the element `e` */
    default Vector2Dd refinementPoint(Element e) {
        return refinementPointImpl(e);
    }

    /** Actions before testing conflicts for point `p` and element `e` */
    default void beforeConflicts(Element e, Vector2Dd p, _MeshVisitor<Element> visitor) {
        visitor.beforeConflicts(e, p);
        beforeConflictsImpl(e, p);
    }

    /**
     Tells if, as regards this level of the refinement process, if the
          point conflicts with something, and do what is needed. The return
          type is made of two booleans:
            - the first one tells if the point can be inserted,
            - in case of, the first one is `false`, the second one tells if
            the tested element should be reconsidered latter.
    */
    default _RefinementPointStatus checkOwnRefinementPoint(Vector2Dd p, Zone zone) {
        return checkOwnRefinementPointImpl(p, zone);
    }

    /**
     Tells if, as regards this level of the refinement process, the
          point can be inserted, and does what is needed. If it can not, the result
          also tells if the tested element should be reconsidered later.
          This function is called by the superior level, if any.
          From section [RINE2007].3.1, "if p has been computed by a lower priority level and encroaches
          some constrained element e handled by this level, p is rejected and e is added in the
          to_be_refined set".
    */
    @Override
    default _RefinementPointStatus checkRefinementPoint(Vector2Dd p, Zone zone) {
        return checkRefinementPointImpl(p, zone);
    }

    /**
    Actions before inserting the point `p` in order to refine the
    element `e`. The zone of conflicts is `zone`.
    */
    default void beforeInsertion(Element e, Vector2Dd p, Zone zone, _MeshVisitor<Element> visitor) {
        visitor.beforeInsertion(e, p, zone);
        beforeInsertionImpl(e, p, zone);
    }

    /**
     Actions after having inserted the point.
     @param vh is the vertex handle of the inserted point,
     @param visitor is the visitor.
    */
    default void afterInsertion(_DelaunayMeshVertexBase2 vh, _MeshVisitor<Element> visitor) {
        afterInsertionImpl(vh);
        visitor.afterInsertion(vh);
    }

    /**
     Actions after testing conflicts for point `p` and element `e`
     if no point is inserted.
    */
    default void afterNoInsertion(Element e, Vector2Dd p, Zone zone, _MeshVisitor<Element> visitor) {
        afterNoInsertionImpl(e, p, zone);
        visitor.afterNoInsertion(e, p, zone);
    }

    // MESHING PROCESS
    //
    // The following functions use the functions that are implemented in the derived classes.

    /**
    Tells it the algorithm is done, regarding elements of type `Element`
    or elements of previous levels.
    */
    @Override
    default boolean areListsEmpty() {
        return (getPreviousLevel().areListsEmpty() && isToBeRefinedEmpty());
    }

    /**
     Refines elements of this level and previous levels.

     It follows the method refine of appendix [RINE2007].A: before each element of this level, the
     previous ones are refined until they do not have any. For the two levels of a planar mesh, it
     is the main loop of DelaunayRefine in section [RUPP1995].2, where the encroached segments are
     split before any skinny triangle.

    The visitors are passed by value, as in `tryToRefineElement`: each call gets a copy.
    */
    @Override
    default void refine(_MeshVisitor<Element> visitor) {
        while (!areListsEmpty()) {
            getPreviousLevel().refine(visitor.previousLevel().copy());
            if (!isToBeRefinedEmpty())
                processOneElement(visitor);
        }
    }

    /**
    This function takes one element from the queue, and try to refine
    it. It returns `true` if one point has been inserted.

    Together with `tryToRefineElement`, it follows the method process_one_element of appendix
    [RINE2007].A. In the article, the element is also removed from the set after a successful
    insertion. Here it is not necessary, because it disappears from the triangulation, and the
    primitive methods of each level discard it.
    @todo Merge with tryToRefineElement().
    */
    default boolean processOneElement(_MeshVisitor<Element> visitor) {
        Element e = getNextElement();

        _RefinementPointStatus result = tryToRefineElement(e, visitor);

        if (result == _RefinementPointStatus.REJECTED_FOREVER)
            popNextElement();
        return result == _RefinementPointStatus.PERMITTED;
    }

    /**
    Finds the refinement point of an element, and inserts it if no level rejects it. With respect
    to the article, current implementation adds an extra check: the process is stopped if the
    element survives its own refinement point, which can only be caused by the rounding errors.
    */
    default _RefinementPointStatus tryToRefineElement(Element e, _MeshVisitor<Element> visitor) {
        Vector2Dd p = refinementPoint(e);

        beforeConflicts(e, p, visitor.copy());

        Zone zone = conflictsZone(p, e);

        _RefinementPointStatus result = checkRefinementPointByAllLevels(p, zone);

        if (result == _RefinementPointStatus.PERMITTED) {
            Geometry geom = geometryImpl(e);

            beforeInsertion(e, p, zone, visitor.copy());

            _DelaunayMeshVertexBase2 v = insert(p, zone);

            afterInsertion(v, visitor.copy());

            if (!isToBeRefinedEmpty() && areGeometriesEqualImpl(geom, geometryImpl(getNextElement())) &&
                _PlanarPredicates.areEqual(p, refinementPoint(getNextElement()))) {
                // Stop to avoid an infinite loop
                throw new VSDKFatalException("_MesherLevel::tryToRefineElement(): "
                    + "the element is not in conflict with its refinement point!");
            }

            return _RefinementPointStatus.PERMITTED;
        } else
            afterNoInsertion(e, p, zone, visitor.copy());
        return result;
    }

    /**
    Tells if the point can be inserted, as regards this level and the previous ones.

    It is the method check_refinement_point_by_all_levels of appendix [RINE2007].A: the levels with
    higher priority are the first ones to accept the point.
    */
    default _RefinementPointStatus checkRefinementPointByAllLevels(Vector2Dd p, Zone zone) {
        _RefinementPointStatus result = getPreviousLevel().checkRefinementPoint(p, zone);

        if (result != _RefinementPointStatus.PERMITTED)
            return result;
        return checkOwnRefinementPoint(p, zone);
    }
}
