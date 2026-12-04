// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

import { _TriangulationMesherLevelTraits2 } from "../basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.js";

/** This class implements an empty afterNoInsertionImpl() function. */
export abstract class _NoAfterNoInsertion<
    Element,
    Geometry extends { equals(other: Geometry): boolean },
> extends _TriangulationMesherLevelTraits2<Element, Geometry> {
    public override afterNoInsertionImpl(): void {}
}
