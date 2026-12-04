// Copyright (c) 2003-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

public class _DelaunayMeshFaceBase2 extends _ConstrainedDelaunayTriangulationFaceBase2 {
    protected boolean inDomain;

    public _DelaunayMeshFaceBase2() {
        inDomain = false;
    }

    @Override
    public void initialize() {
        super.initialize();
        inDomain = false;
    }

    public boolean isInDomain() {
        return inDomain;
    }

    public void setInDomain(boolean b) {
        inDomain = b;
    }
}
