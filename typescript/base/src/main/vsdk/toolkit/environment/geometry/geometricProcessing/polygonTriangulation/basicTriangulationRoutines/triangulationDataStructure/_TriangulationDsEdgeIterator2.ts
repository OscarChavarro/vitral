// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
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

import type { _DelaunayMeshFaceBase2 } from "../constrainedDelaunay/_DelaunayMeshFaceBase2.js";
import { _CompactContainerIterator } from "./_CompactContainerIterator.js";
import type { _SequenceIterator } from "./_SequenceIterator.js";
import { _HandlePair } from "./_HandlePair.js";
import type { _TriangulationDataStructure2 } from "./_TriangulationDataStructure2.js";

type Edge = _HandlePair<_DelaunayMeshFaceBase2, number>;

export class _TriangulationDsEdgeIterator2 implements _SequenceIterator<Edge> {
    /// BORROW: triangulation of the caller; must outlive this object
    private readonly dataStructureRef: _TriangulationDataStructure2;
    private readonly pos: _CompactContainerIterator<_DelaunayMeshFaceBase2>;
    private edgeIndex: number;

    /// BORROW: `dataStructureRef`: kept in attribute `dataStructureRef`
    /// BORROW: `posRef`: kept in attribute `pos`; must outlive this object
    private constructor(
        dataStructureRef: _TriangulationDataStructure2,
        posRef: _CompactContainerIterator<_DelaunayMeshFaceBase2>,
        edgeIndex: number,
    ) {
        this.dataStructureRef = dataStructureRef;
        this.pos = posRef;
        this.edgeIndex = edgeIndex;
    }

    /// BORROW: `dataStructureRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static begin(dataStructureRef: _TriangulationDataStructure2): _TriangulationDsEdgeIterator2 {
        if (dataStructureRef.dimension() <= 0) {
            // there is no edge
            return new _TriangulationDsEdgeIterator2(dataStructureRef, dataStructureRef.faces().end(), 0);
        }
        /// OWN: returned to the caller
        const first = new _TriangulationDsEdgeIterator2(
            dataStructureRef,
            dataStructureRef.faces().begin(),
            dataStructureRef.dimension() === 1 ? 2 : 0,
        );
        while (!first.pos.equals(dataStructureRef.faces().end()) && !first.associatedEdge()) {
            first.advance();
        }
        return first;
    }

    /// BORROW: `dataStructureRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static end(dataStructureRef: _TriangulationDataStructure2): _TriangulationDsEdgeIterator2 {
        return new _TriangulationDsEdgeIterator2(
            dataStructureRef,
            dataStructureRef.faces().end(),
            dataStructureRef.dimension() === 1 ? 2 : 0,
        );
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _TriangulationDsEdgeIterator2 {
        return new _TriangulationDsEdgeIterator2(this.dataStructureRef, this.pos.copy(), this.edgeIndex);
    }

    /// BORROW: `otherRef`: valid during the call
    public equals(otherRef: _TriangulationDsEdgeIterator2): boolean {
        return (
            this.dataStructureRef === otherRef.dataStructureRef &&
            this.pos.equals(otherRef.pos) &&
            this.edgeIndex === otherRef.edgeIndex
        );
    }

    private advance(): void {
        if (this.dataStructureRef.dimension() === 1) {
            this.pos.increment();
        } else if (this.edgeIndex === 2) {
            this.edgeIndex = 0;
            this.pos.increment();
        } else {
            this.edgeIndex += 1;
        }
    }

    private associatedEdge(): boolean {
        if (this.dataStructureRef.dimension() === 1) {
            return true;
        }
        const face = this.pos.get();
        return _CompactContainerIterator.isBefore(face, face.neighbor(this.edgeIndex));
    }

    public increment(): void {
        do {
            this.advance();
        } while (!this.pos.equals(this.dataStructureRef.faces().end()) && !this.associatedEdge());
    }

    /** A new object each time. */
    public get(): Edge {
        return new _HandlePair(this.pos.get(), this.edgeIndex);
    }
}
