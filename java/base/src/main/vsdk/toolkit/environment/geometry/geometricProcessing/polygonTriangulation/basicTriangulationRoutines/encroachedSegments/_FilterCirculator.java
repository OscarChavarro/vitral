// Copyright (c) 2003-2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.encroachedSegments;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._TriangulationDsEdgeCirculator2;

public class _FilterCirculator extends _TriangulationDsEdgeCirculator2 {
    private final boolean isNull;
    private final _IsEdgeConstrained test;

    public _FilterCirculator(_FilterCirculator c) {
        super(c);
        isNull = c.isNull;
        test = c.test;
    }

    public _FilterCirculator(_TriangulationDsEdgeCirculator2 c, _IsEdgeConstrained p) {
        super(c);
        test = p;
        if (test.test(this))
            isNull = false;
        else {
            _TriangulationDsEdgeCirculator2 end = new _TriangulationDsEdgeCirculator2(c);
            do {
                super.increment();
            } while (!test.test(this) && !end.equals(this));
            isNull = end.equals(this);
        }
    }

    public boolean isNull() {
        return isNull;
    }

    public boolean equals(_FilterCirculator c) {
        return isNull == c.isNull && super.equals(c);
    }

    @Override
    public void increment() {
        do {
            super.increment();
        } while (!test.test(this));
    }
}
