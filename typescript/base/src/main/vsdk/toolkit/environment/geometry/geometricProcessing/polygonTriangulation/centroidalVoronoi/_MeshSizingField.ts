// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s) : Jane Tournois, Pierre Alliez
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

import { Math } from "../../../../../../../java/lang/Math.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _ConstrainedMesh } from "../basicTriangulationRoutines/_ConstrainedMesh.js";
import type { _DelaunayMeshFaceBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _DelaunayMeshVertexBase2 } from "../basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.js";
import { _PlanarConstructions } from "../basicTriangulationRoutines/planar/_PlanarConstructions.js";
import type { _HandlePair } from "../basicTriangulationRoutines/triangulationDataStructure/_HandlePair.js";
import { _TriangulationCwCcw2 } from "../basicTriangulationRoutines/triangulationDataStructure/_TriangulationCwCcw2.js";
import { _SizingField2 } from "./_SizingField2.js";

type Vertex = _DelaunayMeshVertexBase2;
type Face = _DelaunayMeshFaceBase2;

const ccw = _TriangulationCwCcw2.ccw;
const cw = _TriangulationCwCcw2.cw;

/**
Sizing function of a mesh, that keeps the size that it has at the beginning. The size of a
vertex is the mean length of its incident edges in the domain, and it is interpolated in the
faces. It has the role of the sizing function μ in section [TOUR2010b].3. The one that section
[TOUR2010b].4 uses is different: it is obtained from the sizes at the boundary of the domain.
*/
export class _MeshSizingField extends _SizingField2 {
    /** The triangulation */
    private readonly triangulation: _ConstrainedMesh;

    /** A face_handle that is used to accelerate location queries */
    private lastFace: Face | null = null;

    /** Constructor */
    public constructor(triangulation: _ConstrainedMesh) {
        super();
        this.triangulation = triangulation;
        this.init();
    }

    /** Returns size at point `p`. The search of the point begins at the face `c`. */
    public override sizeAt(p: Vector2Dd, c: Face | null = this.lastFace): number {
        const fh = this.triangulation.locate(p, c)!;
        this.lastFace = fh;

        if (!this.triangulation.isInfinite(fh)) {
            return this.interpolateOnFaceVertices(p, fh);
        } else {
            return this.interpolateOnEdgeVertices(p, fh);
        }
    }

    /** Fill sizing field with actual size inside the triangulation */
    public init(): void {
        const vit = this.triangulation.finiteVerticesBegin();
        for (; !vit.equals(this.triangulation.finiteVerticesEnd()); vit.increment()) {
            vit.get().setSizingInfo(this.averageIncidentEdgeLength(vit.get()));
        }
    }

    /** Returns size at point `p`, by interpolation inside facet. */
    private interpolateOnFaceVertices(_p: Vector2Dd, f: Face): number {
        // Interpolate value using tet vertices values
        const sa = f.vertex(0).getSizingInfo();
        const sb = f.vertex(1).getSizingInfo();
        const sc = f.vertex(2).getSizingInfo();

        return (sa + sb + sc) / 3;
    }

    /**
    Returns size at point `p`, by interpolation inside edge
    (`f` is assumed to be an infinite face)
    */
    private interpolateOnEdgeVertices(_p: Vector2Dd, f: Face): number {
        let finiteI = -1;
        for (let i = 0; i < 3; ++i) {
            if (!this.triangulation.isInfinite(f, i)) {
                finiteI = i;
            }
        }

        const sa = f.vertex(cw(finiteI)).getSizingInfo();
        const sb = f.vertex(ccw(finiteI)).getSizingInfo();

        return 0.5 * (sa + sb);
    }

    private averageIncidentEdgeLength(v: Vertex): number {
        const ec = this.triangulation.incidentEdges(v);
        const end = ec.copy();

        let sumOfLengths = 0;
        let nb = 0;
        do {
            const e = ec.get();
            ec.increment();
            if (this.triangulation.isInfinite(e)) {
                continue;
            }

            const f1 = e.getFirst()!;
            const f2 = e.getFirst()!.neighbor(e.getSecond()!);
            if (f1.isInDomain() || f2.isInDomain()) {
                sumOfLengths += this.length(e);
                ++nb;
            }
        } while (!ec.equals(end));
        // nb == 0 could happen if there is an isolated point.
        if (nb !== 0) {
            return sumOfLengths / nb;
        } else {
            // Use outside faces to compute size of point
            return 1; //todo
        }
    }

    private length(e: _HandlePair<Face, number>): number {
        const p1 = e.getFirst()!.vertex(cw(e.getSecond()!)).point();
        const p2 = e.getFirst()!.vertex(ccw(e.getSecond()!)).point();
        return Math.sqrt(_PlanarConstructions.squaredDistance(p1, p2));
    }
}
