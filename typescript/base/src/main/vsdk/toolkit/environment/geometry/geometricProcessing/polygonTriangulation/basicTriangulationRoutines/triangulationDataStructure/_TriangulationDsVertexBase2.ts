// Copyright (c) 1999,2000,2001,2002,2003  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import type { _CompactContainerElement } from "./_CompactContainerElement.js";

/**
Vertex as described in section [BOIS2002].3, with the pointer to one of its incident faces. It is
part of the bottom layer of section [BOIS2002].4.2.

The base classes know the final class of the faces and the vertices of the data structure, that is
the last one of their hierarchy.
*/
export class _TriangulationDsVertexBase2 implements _CompactContainerElement {
    private incidentFace: _DelaunayMeshFaceBase2 | null = null;
    private timeStamp = -1;

    public construct(): void {
        this.incidentFace = null;
    }

    /** It is null when the vertex does not have any face yet. */
    public face(): _DelaunayMeshFaceBase2 {
        return this.incidentFace!;
    }

    public setFace(f: _DelaunayMeshFaceBase2 | null): void {
        this.incidentFace = f;
    }

    /** For use by the _CompactContainer. */
    public getTimeStamp(): number {
        return this.timeStamp;
    }

    public setTimeStamp(stamp: number): void {
        this.timeStamp = stamp;
    }
}
