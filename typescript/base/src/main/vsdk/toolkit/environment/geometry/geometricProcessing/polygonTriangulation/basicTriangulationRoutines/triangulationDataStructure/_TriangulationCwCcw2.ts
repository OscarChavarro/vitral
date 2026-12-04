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
// Author(s)     : Mariette Yvinec <Mariette.Yvinec@sophia.inria.fr>
//                 Sylvain Pion
//                 Andreas Fabri   <Andreas.Fabri@geometryfactory.com>

import { _TriangulationCwCcwStatic2 } from "./_TriangulationCwCcwStatic2.js";

export class _TriangulationCwCcw2 extends _TriangulationCwCcwStatic2 {
    public static ccw(i: number): number {
        return _TriangulationCwCcw2.ccwMap[i]!;
    }

    public static cw(i: number): number {
        return _TriangulationCwCcw2.cwMap[i]!;
    }
}
