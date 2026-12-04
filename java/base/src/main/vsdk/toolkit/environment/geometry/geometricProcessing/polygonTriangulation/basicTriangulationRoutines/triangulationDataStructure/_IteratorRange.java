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

import java.util.Iterator;

/** Sequence that can be traversed with a for-each loop. */
public class _IteratorRange<Element> implements Iterable<Element> {
    private final _SequenceIterator<Element> first;
    private final _SequenceIterator<Element> pastTheEnd;

    public _IteratorRange(_SequenceIterator<Element> begin, _SequenceIterator<Element> end) {
        first = begin;
        pastTheEnd = end;
    }

    public _SequenceIterator<Element> begin() {
        return first.copy();
    }

    public _SequenceIterator<Element> end() {
        return pastTheEnd.copy();
    }

    @Override
    public Iterator<Element> iterator() {
        _SequenceIterator<Element> position = begin();
        return new Iterator<>() {
            private boolean isStarted = false;

            // The position moves when the next element is requested, and not before: the body
            // of the loop can change the current element.
            private void advance() {
                if (isStarted) {
                    position.increment();
                    isStarted = false;
                }
            }

            @Override
            public boolean hasNext() {
                advance();
                return !position.equals(pastTheEnd);
            }

            @Override
            public Element next() {
                advance();
                isStarted = true;
                return position.get();
            }
        };
    }
}
