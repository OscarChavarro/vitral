// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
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
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _Triangulation2 } from "../constrainedDelaunay/_Triangulation2.js";
import type { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _TriangulationRefImpl } from "./_TriangulationRefImpl.js";

export abstract class _TriangulationMesherLevelTraits2<
    Element,
    Geometry extends { equals(other: Geometry): boolean },
> extends _TriangulationRefImpl<Element, Geometry> {}

export namespace _TriangulationMesherLevelTraits2 {
    /**
    Zone of conflicts of a point: the triangles that its insertion removes with the Bowyer-Watson
    algorithm, and the boundary of the hole that they leave (section [SHEW2002].3.1).
    */
    export class Zone {
        /** Type of the place of the point in the located face, and its index. */
        public readonly place: _Triangulation2.LocatePlace = new _Triangulation2.LocatePlace();
        public locatedFace: _DelaunayMeshFaceBase2 | null = null;

        /**
        When the refinement point is the circumcenter of a face, that member stores
        the face.
        */
        public parentFace: _DelaunayMeshFaceBase2 | null = null;
        public readonly faces: _DelaunayMeshFaceBase2[] = [];
        public readonly boundaryEdges: _HandlePair<_DelaunayMeshFaceBase2, number>[] = [];
        public readonly edgesToFlip: _HandlePair<_DelaunayMeshFaceBase2, number>[] = [];
    }
}
