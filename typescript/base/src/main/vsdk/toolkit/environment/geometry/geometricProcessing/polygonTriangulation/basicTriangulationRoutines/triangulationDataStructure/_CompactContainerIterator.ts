// Copyright (c) 2003,2004,2007-2010  INRIA Sophia-Antipolis (France).
// Copyright (c) 2014  GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Sylvain Pion

import type { _CompactContainer } from "./_CompactContainer.js";
import type { _CompactContainerElement } from "./_CompactContainerElement.js";
import type { _SequenceIterator } from "./_SequenceIterator.js";

/** Position of an element of a container. */
export class _CompactContainerIterator<T extends _CompactContainerElement> implements _SequenceIterator<T> {
    /// BORROW: container of the caller; must outlive this iterator
    private readonly containerRef: _CompactContainer<T>;
    private position: number;

    /// BORROW: `containerRef`: kept in attribute `containerRef`
    public constructor(containerRef: _CompactContainer<T>, position: number) {
        this.containerRef = containerRef;
        this.position = position;
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _CompactContainerIterator<T> {
        return new _CompactContainerIterator<T>(this.containerRef, this.position);
    }

    /** Moves to the next element, or to the end of the container. */
    public increment(): void {
        this.position = this.containerRef.nextPosition(this.position);
    }

    /** The element, that is also its own handle. */
    public get(): T {
        return this.containerRef.elementAt(this.position);
    }

    /// BORROW: `otherRef`: valid during the call
    public equals(otherRef: _CompactContainerIterator<T>): boolean {
        return this.position === otherRef.position;
    }

    /**
    Order of two handles. It is the one in which the places of the elements were used for the
    first time. It does not depend on their addresses. A null handle is before the others.
    */
    public static isBefore<T extends _CompactContainerElement>(element: T | null, other: T | null): boolean {
        if (element === null || other === null) {
            return element === null && other !== null;
        }
        return element.getTimeStamp() < other.getTimeStamp();
    }
}
