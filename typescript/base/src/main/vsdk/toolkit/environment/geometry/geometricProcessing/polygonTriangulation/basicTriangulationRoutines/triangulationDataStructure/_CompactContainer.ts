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

import type { _CompactContainerElement } from "./_CompactContainerElement.js";
import { _CompactContainerIterator } from "./_CompactContainerIterator.js";

/**
Elements that never move. The places of the erased elements are the first ones to be used again,
from the last one that was erased.

A place is represented by its object, that all the elements that occupy it share. So the object is
the handle of the element, and a handle of an erased element is the same as the one of the element
that occupies its place later. The container keeps the state of an erased element until then.

In C++ the places are in blocks of increasing size. The order of the places, that is the one of
the iteration and also the one of their time stamps, does not depend on the blocks.
*/
export class _CompactContainer<T extends _CompactContainerElement> {
    /** It is still the end when there are more places, as in C++ inside of a block. */
    private static readonly END_POSITION: number = Number.MAX_SAFE_INTEGER;

    private readonly newPlace: () => T;
    /// OWN: elements are part of this container, in use or free; released with it
    private places: T[] = [];
    private freePlaces: boolean[] = [];

    /** The last one is the next one to be used. */
    /// ARENA: free elements of `places`; released with the container
    private freeListRef: T[] = [];

    /** @param newPlace creates the object of a place that is used for the first time */
    public constructor(newPlace: () => T) {
        this.newPlace = newPlace;
    }

    public begin(): _CompactContainerIterator<T> {
        if (this.empty()) {
            return this.end();
        }
        const first = new _CompactContainerIterator<T>(this, -1);
        first.increment();
        return first;
    }

    public end(): _CompactContainerIterator<T> {
        return new _CompactContainerIterator<T>(this, _CompactContainer.END_POSITION);
    }

    public size(): number {
        return this.places.length - this.freeListRef.length;
    }

    public empty(): boolean {
        return this.size() === 0;
    }

    /** Constructs a new element in place. */
    public emplace(): T {
        /// ARENA: element of `places`, taken out of `freeListRef`; released with the container
        const placeRef = this.freeListRef.pop();
        if (placeRef !== undefined) {
            this.freePlaces[placeRef.getTimeStamp()] = false;
            placeRef.construct();
            return placeRef;
        }
        const element = this.newPlace();
        element.setTimeStamp(this.places.length);
        this.places.push(element);
        this.freePlaces.push(false);
        return element;
    }

    public erase(element: T): void {
        this.freePlaces[element.getTimeStamp()] = true;
        this.freeListRef.push(element);
    }

    /** For the iterators: position of the next element that is in use, or the end. */
    public nextPosition(position: number): number {
        do {
            ++position;
        } while (position < this.places.length && this.freePlaces[position]!);
        return position < this.places.length ? position : _CompactContainer.END_POSITION;
    }

    /** For the iterators. */
    public elementAt(position: number): T {
        return this.places[position]!;
    }
}
