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

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef CGAL_MESH_2_MESH_SIZING_FIELD_H
#define CGAL_MESH_2_MESH_SIZING_FIELD_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_SizingField2.h"

/**
 * Sizing function of a mesh, that keeps the size that it has at the beginning. The size of a
 * vertex is the mean length of its incident edges in the domain, and it is interpolated in the
 * faces. It has the role of the sizing function μ in section [TOUR2010b].3. The one that section
 * [TOUR2010b].4 uses is different: it is obtained from the sizes at the boundary of the domain.
 */
class _MeshSizingField
  : public _SizingField2
{
  // Types
  typedef Vector2Dd                Point2;

  typedef _DelaunayMeshVertexBase2* VertexHandle;
  typedef _DelaunayMeshFaceBase2*  FaceHandle;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;

public:
  /**
   * Constructor
   */
  _MeshSizingField(_ConstrainedMesh& tr)
  : triangulation(tr)
  , lastFaceRef(NULL)
  {
    init();
  }

  /**
   * Returns size at point `p`.
   */
  virtual double operator()(const Point2& p) const
  { return this->operator()(p, lastFaceRef); }

  /**
   * Returns size at point `p`.
   */
  /// ARENA: `cRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  double operator()(const Point2& p, const FaceHandle& cRef) const;

  /**
   * Fill sizing field with actual size inside the triangulation
   */
  void init();

private:
  /**
   * Returns size at point `p`, by interpolation inside facet.
   */
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  double interpolateOnFaceVertices(const Point2&
                                  , const FaceHandle& fRef) const;

  /**
   * Returns size at point `p`, by interpolation inside edge
   * (`fRef` is assumed to be an infinite face)
   */
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  double interpolateOnEdgeVertices(const Point2&
                                  , const FaceHandle& fRef) const;

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  double averageIncidentEdgeLength(const VertexHandle& vRef) const;

  double length(const Edge& e) const;

private:
  /// The triangulation
  /// BORROW: triangulation of the caller; must outlive this object; never deleted here.
  _ConstrainedMesh& triangulation;
  /// A face_handle that is used to accelerate location queries
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle lastFaceRef;
};

#endif // CGAL_MESH_2_MESH_SIZING_FIELD_H
