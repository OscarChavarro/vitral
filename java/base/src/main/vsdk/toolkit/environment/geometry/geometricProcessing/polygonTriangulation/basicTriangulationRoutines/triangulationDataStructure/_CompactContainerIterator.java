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

/**
Position of an element of a container. The handle of the element, valid until the element
is erased, is the element itself.
*/
public class _CompactContainerIterator<T extends _CompactContainerElement> implements _SequenceIterator<T> {
    private final _CompactContainer<T> container;
    private int position;

    _CompactContainerIterator(_CompactContainer<T> container, int position) {
        this.container = container;
        this.position = position;
    }

    /** Moves to the next element, or to the end of the container. */
    @Override
    public void increment() {
        do {
            ++position;
        } while (position < container.capacity() && container.type(position) == _CompactContainer.Type.FREE);
    }

    @Override
    public T get() {
        return container.place(position);
    }

    /**
    The order is the one in which the places of the elements were used for the
    first time. It does not depend on their addresses.
    */
    public static boolean isBefore(_CompactContainerElement element, _CompactContainerElement other) {
        if (element == null || other == null)
            return element == null && other != null;
        return element.getTimeStamp() < other.getTimeStamp();
    }

    @Override
    public boolean equals(_SequenceIterator<T> other) {
        return position == ((_CompactContainerIterator<T>) other).position;
    }

    @Override
    public _CompactContainerIterator<T> copy() {
        return new _CompactContainerIterator<>(container, position);
    }
}
