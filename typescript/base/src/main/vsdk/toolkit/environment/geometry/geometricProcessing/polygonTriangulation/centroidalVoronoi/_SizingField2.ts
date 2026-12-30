// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s) : Jane Tournois, Pierre Alliez
//

import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";

/** pure virtual class */
export abstract class _SizingField2 {
    public abstract sizeAt(p: Vector2Dd): number;
}
