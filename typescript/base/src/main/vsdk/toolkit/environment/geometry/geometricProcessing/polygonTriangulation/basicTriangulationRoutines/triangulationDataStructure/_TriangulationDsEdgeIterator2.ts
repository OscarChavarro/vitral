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
    private readonly dataStructure: _TriangulationDataStructure2;
    private readonly pos: _CompactContainerIterator<_DelaunayMeshFaceBase2>;
    private edgeIndex: number;

    private constructor(
        dataStructure: _TriangulationDataStructure2,
        pos: _CompactContainerIterator<_DelaunayMeshFaceBase2>,
        edgeIndex: number,
    ) {
        this.dataStructure = dataStructure;
        this.pos = pos;
        this.edgeIndex = edgeIndex;
    }

    public static begin(dataStructure: _TriangulationDataStructure2): _TriangulationDsEdgeIterator2 {
        if (dataStructure.dimension() <= 0) {
            // there is no edge
            return new _TriangulationDsEdgeIterator2(dataStructure, dataStructure.faces().end(), 0);
        }
        const first = new _TriangulationDsEdgeIterator2(
            dataStructure,
            dataStructure.faces().begin(),
            dataStructure.dimension() === 1 ? 2 : 0,
        );
        while (!first.pos.equals(dataStructure.faces().end()) && !first.associatedEdge()) {
            first.advance();
        }
        return first;
    }

    public static end(dataStructure: _TriangulationDataStructure2): _TriangulationDsEdgeIterator2 {
        return new _TriangulationDsEdgeIterator2(
            dataStructure,
            dataStructure.faces().end(),
            dataStructure.dimension() === 1 ? 2 : 0,
        );
    }

    public copy(): _TriangulationDsEdgeIterator2 {
        return new _TriangulationDsEdgeIterator2(this.dataStructure, this.pos.copy(), this.edgeIndex);
    }

    public equals(other: _TriangulationDsEdgeIterator2): boolean {
        return (
            this.dataStructure === other.dataStructure &&
            this.pos.equals(other.pos) &&
            this.edgeIndex === other.edgeIndex
        );
    }

    private advance(): void {
        if (this.dataStructure.dimension() === 1) {
            this.pos.increment();
        } else if (this.edgeIndex === 2) {
            this.edgeIndex = 0;
            this.pos.increment();
        } else {
            this.edgeIndex += 1;
        }
    }

    private associatedEdge(): boolean {
        if (this.dataStructure.dimension() === 1) {
            return true;
        }
        const face = this.pos.get();
        return _CompactContainerIterator.isBefore(face, face.neighbor(this.edgeIndex));
    }

    public increment(): void {
        do {
            this.advance();
        } while (!this.pos.equals(this.dataStructure.faces().end()) && !this.associatedEdge());
    }

    /** A new object each time. */
    public get(): Edge {
        return new _HandlePair(this.pos.get(), this.edgeIndex);
    }
}
