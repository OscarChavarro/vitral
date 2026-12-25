// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Mariette Yvinec

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay._DelaunayMeshFaceBase2;

/** Iterator over the edges. Each one of them is only visited from one of its two faces. */
public class _TriangulationDsEdgeIterator2
    implements _SequenceIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> {
    /// BORROW: triangulation of the caller; must outlive this object.
    private final _TriangulationDataStructure2 dataStructureRef;
    private final _CompactContainerIterator<_DelaunayMeshFaceBase2> pos;
    private int edgeIndex;

    /// BORROW: `tdsRef`: kept in attribute `dataStructureRef` (see its owner).
    public _TriangulationDsEdgeIterator2(_TriangulationDataStructure2 tdsRef) {
        dataStructureRef = tdsRef;
        edgeIndex = 0;
        if (dataStructureRef.dimension() <= 0) {
            pos = dataStructureRef.faces().end(); // there is no edge
            return;
        }
        pos = dataStructureRef.faces().begin();
        if (dataStructureRef.dimension() == 1)
            edgeIndex = 2;
        while (!pos.equals(dataStructureRef.faces().end()) && !associatedEdge())
            advance();
    }

    /** Iterator at the end. The value of the second parameter is not used. */
    /// BORROW: `tdsRef`: kept in attribute `dataStructureRef` (see its owner).
    public _TriangulationDsEdgeIterator2(_TriangulationDataStructure2 tdsRef, int end) {
        dataStructureRef = tdsRef;
        pos = tdsRef.faces().end();
        edgeIndex = 0;
        if (dataStructureRef.dimension() == 1) {
            edgeIndex = 2;
        }
    }

    private _TriangulationDsEdgeIterator2(_TriangulationDsEdgeIterator2 other) {
        dataStructureRef = other.dataStructureRef;
        pos = other.pos.copy();
        edgeIndex = other.edgeIndex;
    }

    @Override
    public _TriangulationDsEdgeIterator2 copy() {
        return new _TriangulationDsEdgeIterator2(this);
    }

    @Override
    public boolean equals(_SequenceIterator<_HandlePair<_DelaunayMeshFaceBase2, Integer>> other) {
        _TriangulationDsEdgeIterator2 fi = (_TriangulationDsEdgeIterator2) other;
        return dataStructureRef == fi.dataStructureRef && pos.equals(fi.pos) && edgeIndex == fi.edgeIndex;
    }

    private void advance() {
        if (dataStructureRef.dimension() == 1)
            pos.increment();
        else if (edgeIndex == 2) {
            edgeIndex = 0;
            pos.increment();
        } else
            edgeIndex += 1;
    }

    private boolean associatedEdge() {
        if (dataStructureRef.dimension() == 1) {
            return true;
        }
        return _CompactContainerIterator.isBefore(pos.get(), pos.get().neighbor(edgeIndex));
    }

    @Override
    public void increment() {
        do
            advance();
        while (!pos.equals(dataStructureRef.faces().end()) && !associatedEdge());
    }

    @Override
    public _HandlePair<_DelaunayMeshFaceBase2, Integer> get() {
        return new _HandlePair<_DelaunayMeshFaceBase2, Integer>(pos.get(), edgeIndex);
    }
}
