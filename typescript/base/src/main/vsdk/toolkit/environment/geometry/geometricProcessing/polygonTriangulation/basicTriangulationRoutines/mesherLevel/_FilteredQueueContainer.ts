// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

import { ArrayDeque } from "../../../../../../../../java/util/ArrayDeque.js";

/**
This container is a filtered queue: front() and empty() use an
object predicate to test if the element is ok.

It is the set to_be_refined of a mesher level, as described in section
[RINE2007].3.1, with its three primitive methods, without an order of
priority. The elements that disappear from the triangulation are not
searched in the queue. They are discarded when they arrive to the front,
as the encroached subsegments in line 38 of figure [SHEW2002].39.
*/
export class _FilteredQueueContainer<Element, ResultType> {
    // --- private data ---
    private readonly elements: ArrayDeque<Element> = new ArrayDeque<Element>();
    private readonly predicate: _FilteredQueueContainer.Predicate<Element, ResultType>;

    public constructor(p: _FilteredQueueContainer.Predicate<Element, ResultType>) {
        this.predicate = p;
    }

    public clear(): void {
        this.elements.clear();
    }

    public isToBeRefinedEmptyImpl(): boolean {
        if (this.elements.isEmpty()) {
            return true;
        }

        while (!this.predicate.test(this.elements.peekFirst()!)) {
            this.elements.removeFirst();
            if (this.elements.isEmpty()) {
                return true;
            }
        }

        return false;
    }

    public getNextElementImpl(): ResultType {
        while (!this.predicate.test(this.elements.peekFirst()!)) {
            this.elements.removeFirst();
        }
        return this.predicate.result();
    }

    public addBadElement(e: Element): void {
        this.elements.addLast(e);
    }

    public popNextElementImpl(): void {
        this.elements.removeFirst();
    }
}

export namespace _FilteredQueueContainer {
    export interface Predicate<Element, ResultType> {
        test(e: Element): boolean;

        /** Information about the last element that passed the test. */
        result(): ResultType;
    }
}
