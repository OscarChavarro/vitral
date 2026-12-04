// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Mariette Yvinec

import { _TriangulationCwCcw2 } from "../triangulationDataStructure/_TriangulationCwCcw2.js";
import { _TriangulationDsFaceBase2 } from "../triangulationDataStructure/_TriangulationDsFaceBase2.js";

export class _TriangulationFaceBase2 extends _TriangulationDsFaceBase2 {
    public static ccw(i: number): number {
        return _TriangulationCwCcw2.ccw(i);
    }

    public static cw(i: number): number {
        return _TriangulationCwCcw2.cw(i);
    }
}
