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
// Author(s)     : Laurent RINEAU

import { _ConstrainedDelaunayTriangulationFaceBase2 } from "./_ConstrainedDelaunayTriangulationFaceBase2.js";

/** Final class of the faces of the triangulations. */
export class _DelaunayMeshFaceBase2 extends _ConstrainedDelaunayTriangulationFaceBase2 {
    protected inDomain = false;

    public override construct(): void {
        super.construct();
        this.inDomain = false;
    }

    public isInDomain(): boolean {
        return this.inDomain;
    }

    public setInDomain(b: boolean): void {
        this.inDomain = b;
    }
}
