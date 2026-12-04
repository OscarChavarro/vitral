// Copyright (c) 2022  GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Andreas Fabri

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.constrainedDelaunay;

import java.util.ArrayDeque;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines._ConstrainedMesh;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandleMap;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.triangulationDataStructure._HandlePair;

public class _MarkDomainInTriangulation {
    private static void markDomainInTriangulation(_ConstrainedMesh ct,
        _HandleMap<_DelaunayMeshFaceBase2, Integer> nestingLevel, _DelaunayMeshFaceBase2 start, int index,
        ArrayDeque<_HandlePair<_DelaunayMeshFaceBase2, Integer>> border) {
        if (nestingLevel.get(start) != -1) {
            return;
        }
        ArrayDeque<_DelaunayMeshFaceBase2> queue = new ArrayDeque<>();
        queue.addLast(start);

        while (!queue.isEmpty()) {
            _DelaunayMeshFaceBase2 fh = queue.removeFirst();
            if (nestingLevel.get(fh) == -1) {
                nestingLevel.set(fh, index);
                if (index % 2 == 1) {
                    fh.setInDomain(true);
                }
                for (int i = 0; i < 3; i++) {
                    _HandlePair<_DelaunayMeshFaceBase2, Integer> e =
                        new _HandlePair<_DelaunayMeshFaceBase2, Integer>(fh, i);
                    _DelaunayMeshFaceBase2 n = fh.neighbor(i);
                    if (nestingLevel.get(n) == -1) {
                        if (ct.isConstrained(e))
                            border.addLast(e);
                        else
                            queue.addLast(n);
                    }
                }
            }
        }
    }

    /**
    explore set of facets connected with non constrained edges,
    and attribute to each such set a nesting level.
    We start from facets incident to the infinite vertex, with a nesting
    level of 0. Then we recursively consider the non-explored facets incident
    to constrained edges bounding the former set and increase the nesting level by 1.
    Facets in the domain are those with an odd nesting level.
    */
    public static void markDomainInTriangulation(_ConstrainedMesh cdt) {
        _HandleMap<_DelaunayMeshFaceBase2, Integer> nestingLevel = new _HandleMap<>(() -> - 1);

        for (_DelaunayMeshFaceBase2 f : cdt.allFaceHandles()) {
            f.setInDomain(false);
        }

        ArrayDeque<_HandlePair<_DelaunayMeshFaceBase2, Integer>> border = new ArrayDeque<>();
        markDomainInTriangulation(cdt, nestingLevel, cdt.infiniteFace(), 0, border);
        while (!border.isEmpty()) {
            _HandlePair<_DelaunayMeshFaceBase2, Integer> e = border.removeFirst();
            _DelaunayMeshFaceBase2 n = e.first.neighbor(e.second);
            if (nestingLevel.get(n) == -1) {
                markDomainInTriangulation(cdt, nestingLevel, n, nestingLevel.get(e.first) + 1, border);
            }
        }
    }
}
