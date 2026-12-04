// Copyright (c) 2003-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Jane Tournois

import { _TriangulationVertexBase2 } from "./_TriangulationVertexBase2.js";

/** Final class of the vertices of the triangulations. */
export class _DelaunayMeshVertexBase2 extends _TriangulationVertexBase2 {
    protected sizingInfo = 0.0;

    public override construct(): void {
        super.construct();
        this.sizingInfo = 0.0;
    }

    public setSizingInfo(s: number): void {
        this.sizingInfo = s;
    }

    public getSizingInfo(): number {
        return this.sizingInfo;
    }
}
