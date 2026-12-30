// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _Triangulation2 } from "../basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.js";
import { _EncroachedSubsegmentsLevelBase } from "../basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.js";
import type { _EncroachedSubsegmentsLevelWithClusters } from "../basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.js";
import type { _MeshVisitor } from "../basicTriangulationRoutines/mesherLevel/_MeshVisitor.js";
import type { _NullMeshVisitor } from "../basicTriangulationRoutines/mesherLevel/_NullMeshVisitor.js";
import type { _TriangulationMesherLevelTraits2 } from "../basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.js";
import type { _HandlePair } from "../basicTriangulationRoutines/triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../basicTriangulationRoutines/triangulationDataStructure/_TriangulationCwCcw2.js";
import type { _BadTrianglesLevel } from "./_BadTrianglesLevel.js";

type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Visitor of `_EncroachedSubsegmentsLevelBase` when it is called from `_BadTrianglesLevel`.

As described in section [RINE2007].3.2, when a level inserts a point, the sets of elements to be
refined of the other levels have to be updated, and the visitors do it. It is Visitor_for_edges
from figure [RINE2007].1: it updates the set of bad faces after the division of an edge. It is
also part of the subroutine NewVertex, lines 54 and 55 of figure [SHEW2002].39.

It also keeps the marks of the faces in the domain at each side of the edge, that the articles do
not have: they remove the triangles that are outside of the domain.
*/
export class _EncroachedSubsegmentsLevelVisitor implements _MeshVisitor<Edge> {
    private zoneFaces: readonly Face[] = [];
    private readonly facesMesher: _BadTrianglesLevel;
    private readonly edgesMesher: _EncroachedSubsegmentsLevelWithClusters;
    private readonly nullMeshVisitor: _NullMeshVisitor;

    public constructor(
        facesMesher: _BadTrianglesLevel,
        edgesMesher: _EncroachedSubsegmentsLevelWithClusters,
        nullMeshVisitor: _NullMeshVisitor,
    ) {
        this.facesMesher = facesMesher;
        this.edgesMesher = edgesMesher;
        this.nullMeshVisitor = nullMeshVisitor;
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _EncroachedSubsegmentsLevelVisitor {
        /// OWN: returned to the caller
        const result = new _EncroachedSubsegmentsLevelVisitor(this.facesMesher, this.edgesMesher, this.nullMeshVisitor);
        result.zoneFaces = this.zoneFaces;
        return result;
    }

    public previousLevel(): _NullMeshVisitor {
        return this.nullMeshVisitor;
    }

    /**
    Stores the vertices of the edge `e`, and whether the faces at its left and at its right are in
    the domain.
    */
    public beforeConflicts(e: Edge): void {
        const fh = e.getFirst()!;
        const edgeIndex = e.getSecond()!;

        const subsegment = new _EncroachedSubsegmentsLevelBase.SplitSubsegment();
        subsegment.setStartVertex(fh.vertex(cw(edgeIndex)));
        subsegment.setEndVertex(fh.vertex(ccw(edgeIndex)));
        subsegment.setRightInDomain(fh.isInDomain());
        subsegment.setLeftInDomain(fh.neighbor(edgeIndex).isInDomain());
        this.edgesMesher.setSplitSubsegment(subsegment);
    }

    public beforeInsertion(_e: Edge, p: Vector2Dd, zone: _TriangulationMesherLevelTraits2.Zone): void {
        this.facesMesher.beforeInsertionImpl(null, p, zone);
        if (zone.getPlace().getType() === _Triangulation2.LocateType.VERTEX) {
            this.zoneFaces = [...zone.getFaces()];
        } else {
            this.zoneFaces = [];
        }
    }

    /** Restore markers in the star of `v`, and adds its bad faces to the set of their level. */
    public afterInsertion(v: _DelaunayMeshVertexBase2): void {
        const tr = this.facesMesher.triangulationRefImpl();
        const subsegment = this.edgesMesher.getSplitSubsegment();

        // set fh to the face at the right of [va,v]
        const edge = tr.isEdge(subsegment.getStartVertex()!, v);
        const fh = edge === null ? null : edge.getFirst()!;

        const fc = tr.incidentFaces(v, fh);
        const fcbegin = fc.copy();
        // circulators are counterclockwise, so we start at the right of
        // [va,v]
        do {
            if (!tr.isInfinite(fc.get())) {
                fc.get().setInDomain(subsegment.isRightInDomain());
            }
            fc.increment();
        } while (fc.get().vertex(ccw(fc.get().index(v))) !== subsegment.getEndVertex());
        // we are now at the left of [va,vb]
        do {
            if (!tr.isInfinite(fc.get())) {
                fc.get().setInDomain(subsegment.isLeftInDomain());
            }
            fc.increment();
        } while (!fc.equals(fcbegin));

        // then let's update bad faces
        if (this.zoneFaces.length === 0) {
            this.facesMesher.computeNewBadTriangles(v);
        } else {
            this.facesMesher.computeNewBadTriangles(this.zoneFaces);
        }
    }

    public afterNoInsertion(): void {}
}
