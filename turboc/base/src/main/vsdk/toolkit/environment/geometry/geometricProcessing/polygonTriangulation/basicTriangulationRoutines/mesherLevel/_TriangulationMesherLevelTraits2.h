// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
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

// References:
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#ifndef CGAL_MESHER_LEVEL_TRAITS_2_H
#define CGAL_MESHER_LEVEL_TRAITS_2_H

#include <stddef.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationRefImpl.h"

class _TriangulationMesherLevelTraits2 :
    public _TriangulationRefImpl
{
public:
  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;

  _TriangulationMesherLevelTraits2(_ConstrainedMesh& tr)
    : _TriangulationRefImpl(tr)
  {
  }

  /**
   * Zone of conflicts of a point: the triangles that its insertion removes with the Bowyer-Watson
   * algorithm, and the boundary of the hole that they leave (section [SHEW2002].3.1).
   */
  class Zone {
  public:
    typedef ArrayList<_DelaunayMeshFaceBase2*> Faces;
    typedef ArrayList<_HandlePair<_DelaunayMeshFaceBase2*, int> > Edges;

    _Triangulation2::LocateType locateType;
    FaceHandle locatedFace;
    int locatedIndex;
    FaceHandle parentFace; // When the refinement point is the
                             // circumcenter of a face, that member stores
                             // the face.
    Faces faces;
    Edges boundaryEdges;
    Edges edgesToFlip;

    Zone()
      : locateType(_Triangulation2::VERTEX), locatedFace(NULL),
        locatedIndex(0), parentFace(NULL)
    {
    }
  };
}; // end _TriangulationMesherLevelTraits2

#endif // CGAL_MESHER_LEVEL_TRAITS_2_H
