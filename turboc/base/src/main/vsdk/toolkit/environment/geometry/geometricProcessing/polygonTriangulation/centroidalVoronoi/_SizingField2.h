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

#ifndef CGAL_SIZING_FIELD_2_H
#define CGAL_SIZING_FIELD_2_H

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

class _SizingField2 // pure virtual class
{
public:
  typedef Vector2Dd Point2;

public:
  _SizingField2()
  {
  }

  virtual ~_SizingField2()
  {
  }

  virtual double operator()(const Point2& p) const = 0;
};

#endif
