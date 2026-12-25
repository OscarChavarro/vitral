// Copyright (c) 2022  GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Andreas Fabri

import { ArrayDeque } from "../../../../../../../../java/util/ArrayDeque.js";
import type { _ConstrainedMesh } from "../_ConstrainedMesh.js";
import { _HandleMap } from "../triangulationDataStructure/_HandleMap.js";
import { _HandlePair } from "../triangulationDataStructure/_HandlePair.js";
import { _ConstrainedEdgeBorder } from "./_ConstrainedEdgeBorder.js";
import type { _DelaunayMeshFaceBase2 } from "./_DelaunayMeshFaceBase2.js";

type Face = _DelaunayMeshFaceBase2;
type Edge = _HandlePair<Face, number>;

/** Tells whether an edge separates the domain from the outside, as `_ConstrainedEdgeBorder`. */
interface Border {
    isBorder(e: Edge): boolean;
}

export class _MarkDomainInTriangulation {
    private constructor() {}

    /// BORROW: `nestingLevelRef`, `borderRef`, `bordersRef`: valid during the call
    private static markNestingLevel(
        ct: _ConstrainedMesh,
        nestingLevelRef: _HandleMap<Face, number>,
        start: Face,
        index: number,
        borderRef: ArrayDeque<Edge>,
        bordersRef: Border,
    ): void {
        if (nestingLevelRef.get(start) !== -1) {
            return;
        }
        /// OWN: released at the end of this function
        const queue = new ArrayDeque<Face>();
        queue.addLast(start);

        while (!queue.isEmpty()) {
            const fh = queue.removeFirst();
            if (nestingLevelRef.get(fh) === -1) {
                nestingLevelRef.set(fh, index);
                if (index % 2 === 1) {
                    fh.setInDomain(true);
                }
                for (let i = 0; i < 3; i++) {
                    const e = new _HandlePair(fh, i);
                    const n = fh.neighbor(i);
                    if (nestingLevelRef.get(n) === -1) {
                        if (bordersRef.isBorder(e)) {
                            borderRef.addLast(e);
                        } else {
                            queue.addLast(n);
                        }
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

    Only the edges that `borders` tells are borders of the domain; without it, every constrained
    edge, as CGAL does. The predicate is not in CGAL: the triangulators use it when there are
    constrained edges inside of the domain.
    */
    public static markDomainInTriangulation(
        cdt: _ConstrainedMesh,
        borders: Border = new _ConstrainedEdgeBorder(cdt),
    ): void {
        const nestingLevel = new _HandleMap<Face, number>(() => -1);

        for (const f of cdt.allFaceHandles()) {
            f.setInDomain(false);
        }

        const border = new ArrayDeque<Edge>();
        _MarkDomainInTriangulation.markNestingLevel(cdt, nestingLevel, cdt.infiniteFace(), 0, border, borders);
        while (!border.isEmpty()) {
            const e = border.removeFirst();
            const n = e.getFirst()!.neighbor(e.getSecond()!);
            if (nestingLevel.get(n) === -1) {
                _MarkDomainInTriangulation.markNestingLevel(
                    cdt,
                    nestingLevel,
                    n,
                    nestingLevel.get(e.getFirst()!) + 1,
                    border,
                    borders,
                );
            }
        }
    }
}
