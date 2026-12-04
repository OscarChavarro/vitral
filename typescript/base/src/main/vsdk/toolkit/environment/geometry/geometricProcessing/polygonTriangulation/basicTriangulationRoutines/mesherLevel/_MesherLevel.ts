// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.

import { VSDKFatalException } from "../../../../../../common/VSDKFatalException.js";
import type { Vector2Dd } from "../../../../../../common/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import type { _DelaunayMeshVertexBase2 } from "../constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import type { _MeshVisitor } from "./_MeshVisitor.js";
import type { _PreviousMesherLevel } from "./_PreviousMesherLevel.js";
import { _RefinementPointStatus } from "./_RefinementPointStatus.js";
import type { _TriangulationMesherLevelTraits2 } from "./_TriangulationMesherLevelTraits2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Zone = _TriangulationMesherLevelTraits2.Zone;

/**
Generic mesher level, as described in section [RINE2007].3.1. A Delaunay refinement is a set of
rules with an order of priority, and each level is responsible for one rule and for one type of
elements. It has the set to_be_refined of the elements that do not satisfy the rule. The levels
are stacked: each one knows the previous one, that has a higher priority (section
[RINE2007].3.2).

It is the class Mesher_level_base whose pseudo-code is in appendix [RINE2007].A. Its methods have
the names of the pseudo-code, and are in two groups:
- Frame methods, that are common for all the levels: `refine`, `processOneElement`,
  `areListsEmpty` and `checkRefinementPointByAllLevels`.
- Primitive methods, that each level implements in a derived class, with the suffix `Impl`:
  `scanTriangulation`, `isToBeRefinedEmpty`, `getNextElement`, `popNextElement`,
  `refinementPoint` and `afterInsertion`. The method check_refinement_point of the article is
  divided in `checkRefinementPoint`, for the points of the levels with less priority, and
  `checkOwnRefinementPoint`, for its own ones.

In the article and in the C++ version, the primitive methods are not virtual: they are resolved
with the curiously recurring template pattern. Here they are abstract methods.

With respect to the article, the zone of conflicts of a point (`conflictsZone`), that is the set
of the triangles that it would remove, is found before testing it, and is shared by all the
steps.

@param Element type of elements that this level refines
@param Geometry segment or triangle that is the geometry of an element
*/
export abstract class _MesherLevel<
    Element,
    Geometry extends { equals(other: Geometry): boolean },
> implements _PreviousMesherLevel {
    /** The previous level of the refinement process. */
    private readonly previousLevel: _PreviousMesherLevel;

    public constructor(previous: _PreviousMesherLevel) {
        this.previousLevel = previous;
    }

    // FUNCTIONS IMPLEMENTED IN THE DERIVED CLASS

    public abstract triangulationRefImpl(): _ConstrainedMesh;

    protected abstract geometryImpl(e: Element): Geometry;

    public abstract insertImpl(p: Vector2Dd, zone: Zone): Vertex;

    public abstract conflictsZoneImpl(p: Vector2Dd, e: Element): Zone;

    public abstract scanTriangulationImpl(): void;

    public abstract isToBeRefinedEmptyImpl(): boolean;

    public abstract getNextElementImpl(): Element;

    public abstract popNextElementImpl(): void;

    public abstract refinementPointImpl(e: Element): Vector2Dd;

    public abstract beforeConflictsImpl(e: Element, p: Vector2Dd): void;

    public abstract checkOwnRefinementPointImpl(p: Vector2Dd, zone: Zone): _RefinementPointStatus;

    /** Only the levels that are the previous one of another level implement it. */
    public checkRefinementPointImpl(_p: Vector2Dd, _zone: Zone): _RefinementPointStatus {
        throw new VSDKFatalException("_MesherLevel::checkRefinementPointImpl(): not implemented by this level");
    }

    public abstract beforeInsertionImpl(e: Element | null, p: Vector2Dd, zone: Zone): void;

    public abstract afterInsertionImpl(vh: Vertex): void;

    public abstract afterNoInsertionImpl(e: Element, p: Vector2Dd, zone: Zone): void;

    /** Access to the triangulation */
    public triangulation(): _ConstrainedMesh {
        return this.triangulationRefImpl();
    }

    public insert(p: Vector2Dd, zone: Zone): Vertex {
        return this.insertImpl(p, zone);
    }

    public conflictsZone(p: Vector2Dd, e: Element): Zone {
        return this.conflictsZoneImpl(p, e);
    }

    /** Called before the first refinement, to initialized the queue of elements that should be refined. */
    public scanTriangulation(): void {
        this.scanTriangulationImpl();
    }

    /** Tells if, as regards the elements of type `Element`, the refinement is done. */
    public isToBeRefinedEmpty(): boolean {
        return this.isToBeRefinedEmptyImpl();
    }

    /** Retrieves the next element that could be refined. */
    public getNextElement(): Element {
        return this.getNextElementImpl();
    }

    /** Remove from the list the next element that could be refined. */
    public popNextElement(): void {
        this.popNextElementImpl();
    }

    /** Gives the point that should be inserted to refine the element `e` */
    public refinementPoint(e: Element): Vector2Dd {
        return this.refinementPointImpl(e);
    }

    /** Actions before testing conflicts for point `p` and element `e` */
    public beforeConflicts(e: Element, p: Vector2Dd, visitor: _MeshVisitor<Element>): void {
        visitor.copy().beforeConflicts(e, p);
        this.beforeConflictsImpl(e, p);
    }

    /**
    Tells if, as regards this level of the refinement process, if the
    point conflicts with something, and do what is needed. The return
    type is made of two booleans:
    - the first one tells if the point can be inserted,
    - in case of, the first one is `false`, the second one tells if
      the tested element should be reconsidered latter.
    */
    public checkOwnRefinementPoint(p: Vector2Dd, zone: Zone): _RefinementPointStatus {
        return this.checkOwnRefinementPointImpl(p, zone);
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
    public checkRefinementPoint(p: Vector2Dd, zone: Zone): _RefinementPointStatus {
        return this.checkRefinementPointImpl(p, zone);
    }

    /**
    Actions before inserting the point `p` in order to refine the
    element `e`. The zone of conflicts is `zone`.
    */
    public beforeInsertion(e: Element, p: Vector2Dd, zone: Zone, visitor: _MeshVisitor<Element>): void {
        visitor.copy().beforeInsertion(e, p, zone);
        this.beforeInsertionImpl(e, p, zone);
    }

    /**
    Actions after having inserted the point.
    @param vh is the vertex handle of the inserted point,
    @param visitor is the visitor.
    */
    public afterInsertion(vh: Vertex, visitor: _MeshVisitor<Element>): void {
        this.afterInsertionImpl(vh);
        visitor.copy().afterInsertion(vh);
    }

    /** Actions after testing conflicts for point `p` and element `e` if no point is inserted. */
    public afterNoInsertion(e: Element, p: Vector2Dd, zone: Zone, visitor: _MeshVisitor<Element>): void {
        this.afterNoInsertionImpl(e, p, zone);
        visitor.copy().afterNoInsertion(e, p, zone);
    }

    // MESHING PROCESS
    //
    // The following functions use the functions that are implemented in the
    // derived classes.

    /**
    Tells it the algorithm is done, regarding elements of type `Element`
    or elements of previous levels.
    */
    public areListsEmpty(): boolean {
        return this.previousLevel.areListsEmpty() && this.isToBeRefinedEmpty();
    }

    /**
    Refines elements of this level and previous levels.

    It follows the method refine of appendix [RINE2007].A: before each element of this level, the
    previous ones are refined until they do not have any. For the two levels of a planar mesh, it
    is the main loop of DelaunayRefine in section [RUPP1995].2, where the encroached segments are
    split before any skinny triangle.
    */
    public refine(visitor: _MeshVisitor<Element>): void {
        const ownVisitor = visitor.copy();
        while (!this.areListsEmpty()) {
            this.previousLevel.refine(ownVisitor.previousLevel());
            if (!this.isToBeRefinedEmpty()) {
                this.processOneElement(ownVisitor);
            }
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
    public processOneElement(visitor: _MeshVisitor<Element>): boolean {
        const e = this.getNextElement();

        const result = this.tryToRefineElement(e, visitor);

        if (result === _RefinementPointStatus.REJECTED_FOREVER) {
            this.popNextElement();
        }
        return result === _RefinementPointStatus.PERMITTED;
    }

    /**
    Finds the refinement point of an element, and inserts it if no level rejects it. With respect
    to the article, current implementation adds an extra check: the process is stopped if the
    element survives its own refinement point, which can only be caused by the rounding errors.
    */
    public tryToRefineElement(e: Element, visitor: _MeshVisitor<Element>): _RefinementPointStatus {
        const p = this.refinementPoint(e);

        this.beforeConflicts(e, p, visitor);

        const zone = this.conflictsZone(p, e);

        const result = this.checkRefinementPointByAllLevels(p, zone);

        if (result === _RefinementPointStatus.PERMITTED) {
            const geom = this.geometryImpl(e);

            this.beforeInsertion(e, p, zone, visitor);

            const v = this.insert(p, zone);

            this.afterInsertion(v, visitor);

            if (!this.isToBeRefinedEmpty() && geom.equals(this.geometryImpl(this.getNextElement()))) {
                const next = this.refinementPoint(this.getNextElement());
                if (p.x === next.x && p.y === next.y) {
                    // Stop to avoid an infinite loop
                    throw new VSDKFatalException(
                        "_MesherLevel::tryToRefineElement(): " +
                            "the element is not in conflict with its refinement point!",
                    );
                }
            }

            return _RefinementPointStatus.PERMITTED;
        } else {
            this.afterNoInsertion(e, p, zone, visitor);
        }
        return result;
    }

    /**
    Tells if the point can be inserted, as regards this level and the previous ones.

    It is the method check_refinement_point_by_all_levels of appendix [RINE2007].A: the levels with
    higher priority are the first ones to accept the point.
    */
    public checkRefinementPointByAllLevels(p: Vector2Dd, zone: Zone): _RefinementPointStatus {
        const result = this.previousLevel.checkRefinementPoint(p, zone);

        if (result !== _RefinementPointStatus.PERMITTED) {
            return result;
        }
        return this.checkOwnRefinementPoint(p, zone);
    }
}
