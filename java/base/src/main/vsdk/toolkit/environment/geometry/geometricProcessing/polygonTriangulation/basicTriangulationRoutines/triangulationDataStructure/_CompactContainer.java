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

import java.util.ArrayList;
import java.util.function.Supplier;

/**
Elements in blocks of increasing size. The places of the erased elements are the first
ones to be used again.

The elements have a time stamp that belongs to the place: the container gives it when the
place is used for the first time, and it is the same for all the elements that occupy the
place. So the time stamps are consecutive numbers from zero, and they are also the position
of the place.
*/
public class _CompactContainer<T extends _CompactContainerElement> {
    /** State of each place. */
    public enum Type { USED, FREE }

    private static final int UNUSED_PLACE = -1;
    private static final int FIRST_BLOCK_SIZE = 14;
    private static final int BLOCK_SIZE_INCREMENT = 16;

    private final Supplier<T> constructor;

    // Places of all the blocks, one block after the other.
    private final ArrayList<T> places;
    private final ArrayList<Type> types;
    private int blockSize;
    private int numberOfElements;
    private int placesUsed;

    // The last one is the first to be used.
    private final ArrayList<T> freeList;

    public _CompactContainer(Supplier<T> constructor) {
        this.constructor = constructor;
        places = new ArrayList<>();
        types = new ArrayList<>();
        freeList = new ArrayList<>();
        init();
    }

    public _CompactContainerIterator<T> begin() {
        if (empty())
            return end();
        _CompactContainerIterator<T> first = new _CompactContainerIterator<>(this, -1);
        first.increment();
        return first;
    }

    public _CompactContainerIterator<T> end() {
        return new _CompactContainerIterator<>(this, places.size());
    }

    public int size() {
        return numberOfElements;
    }

    public boolean empty() {
        return numberOfElements == 0;
    }

    /** Constructs a new element in place. */
    public T emplace() {
        if (freeList.isEmpty())
            allocateNewBlock();

        T place = freeList.remove(freeList.size() - 1);

        place.initialize();
        if (place.getTimeStamp() == UNUSED_PLACE) {
            place.setTimeStamp(placesUsed++);
        }
        types.set(place.getTimeStamp(), Type.USED);
        ++numberOfElements;
        return place;
    }

    public void erase(T place) {
        putOnFreeList(place);
        types.set(place.getTimeStamp(), Type.FREE);
        --numberOfElements;
    }

    public void clear() {
        init();
    }

    Type type(int position) {
        return types.get(position);
    }

    T place(int position) {
        return places.get(position);
    }

    int capacity() {
        return places.size();
    }

    private void init() {
        places.clear();
        types.clear();
        blockSize = FIRST_BLOCK_SIZE;
        numberOfElements = 0;
        placesUsed = 0;
        freeList.clear();
    }

    private void putOnFreeList(T place) {
        freeList.add(place);
    }

    private void allocateNewBlock() {
        int start = places.size();
        for (int i = 0; i < blockSize; ++i) {
            places.add(constructor.get());
            types.add(Type.FREE);
        }

        // In reverse order, so that the order of insertion is the one of iteration.
        for (int i = blockSize - 1; i >= 0; --i) {
            T place = places.get(start + i);
            place.setTimeStamp(UNUSED_PLACE);
            putOnFreeList(place);
        }
        blockSize += BLOCK_SIZE_INCREMENT;
    }
}
