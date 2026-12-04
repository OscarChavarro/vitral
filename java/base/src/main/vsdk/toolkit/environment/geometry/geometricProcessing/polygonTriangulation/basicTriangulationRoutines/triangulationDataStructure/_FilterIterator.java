// Copyright (c) 2003
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Michael Hoffmann <hoffmann@inf.ethz.ch>
//                 Lutz Kettner <kettner@mpi-sb.mpg.de>
//                 Sylvain Pion

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure;

import java.util.function.Predicate;

/** Iterator that leaves out the positions for which the predicate holds. */
public class _FilterIterator<Element> implements _SequenceIterator<Element> {
    private final _SequenceIterator<Element> pastTheEnd;
    private final _SequenceIterator<Element> position;
    private final Predicate<Element> isAccepted;

    public _FilterIterator(_SequenceIterator<Element> end, Predicate<Element> predicate) {
        pastTheEnd = end;
        position = end.copy();
        isAccepted = predicate;
    }

    public _FilterIterator(
        _SequenceIterator<Element> end, Predicate<Element> predicate, _SequenceIterator<Element> start) {
        pastTheEnd = end;
        position = start;
        isAccepted = predicate;
        while (!position.equals(pastTheEnd) && isAccepted.test(position.get()))
            position.increment();
    }

    @Override
    public void increment() {
        do {
            position.increment();
        } while (!position.equals(pastTheEnd) && isAccepted.test(position.get()));
    }

    @Override
    public Element get() {
        return position.get();
    }

    @Override
    public boolean equals(_SequenceIterator<Element> other) {
        return position.equals(((_FilterIterator<Element>) other).position);
    }

    @Override
    public _FilterIterator<Element> copy() {
        return new _FilterIterator<>(pastTheEnd, isAccepted, position.copy());
    }

    public _SequenceIterator<Element> base() {
        return position;
    }
}
