// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.mesherLevel;

import java.util.ArrayDeque;

/**
 This container is a filtered queue: front() and empty() use an
    object predicate to test if the element is ok.

    It is the set to_be_refined of a mesher level, as described in section
    [RINE2007].3.1, with its three primitive methods, without an order of
    priority. The elements that disappear from the triangulation are not
    searched in the queue. They are discarded when they arrive to the front,
    as the encroached subsegments in line 38 of figure [SHEW2002].39.
*/
public class _FilteredQueueContainer<Element, Result> {
    /** Says whether an element is still valid. It also gives what the queue returns for it. */
    public interface FilterPredicate<Element, Result> {
        boolean test(Element element);

        /** For the last element that was tested. */
        Result result();
    }

    // --- private data ---
    private final ArrayDeque<Element> elements;
    private final FilterPredicate<Element, Result> test;

    public _FilteredQueueContainer(FilterPredicate<Element, Result> p) {
        elements = new ArrayDeque<>();
        test = p;
    }

    public void clear() {
        elements.clear();
    }

    public boolean isToBeRefinedEmptyImpl() {
        if (elements.isEmpty())
            return true;

        while (!test.test(elements.peekFirst())) {
            elements.removeFirst();
            if (elements.isEmpty())
                return true;
        }

        return false;
    }

    public Result getNextElementImpl() {
        while (!test.test(elements.peekFirst()))
            elements.removeFirst();
        return test.result();
    }

    public void addBadElement(Element e) {
        elements.addLast(e);
    }

    public void popNextElementImpl() {
        elements.removeFirst();
    }
}
