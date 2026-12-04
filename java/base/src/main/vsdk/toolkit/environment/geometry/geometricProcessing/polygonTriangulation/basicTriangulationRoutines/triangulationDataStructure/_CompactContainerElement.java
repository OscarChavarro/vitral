// Copyright (c) 2003,2004,2007-2010  INRIA Sophia-Antipolis (France).
// Copyright (c) 2014  GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Sylvain Pion

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure;

/** What a `_CompactContainer` needs from its elements. */
public interface _CompactContainerElement {
    int getTimeStamp();

    void setTimeStamp(int stamp);

    /**
    Gives to the element the state of a new one, except for its time stamp. The element that
    occupied a place is also the one that occupies it later.
    */
    void initialize();
}
