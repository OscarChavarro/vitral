// Copyright (c) 2003-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Jane Tournois

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

public class _DelaunayMeshVertexBase2 extends _TriangulationVertexBase2 {
    protected double sizingInfo;

    public _DelaunayMeshVertexBase2() {
        sizingInfo = 0.;
    }

    @Override
    public void initialize() {
        super.initialize();
        sizingInfo = 0.;
    }

    public void setSizingInfo(double s) {
        sizingInfo = s;
    }

    public double getSizingInfo() {
        return sizingInfo;
    }
}
