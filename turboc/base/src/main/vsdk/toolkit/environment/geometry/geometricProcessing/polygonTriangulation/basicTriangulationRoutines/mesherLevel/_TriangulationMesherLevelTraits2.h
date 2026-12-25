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

/**
 * Zone of conflicts of a point: the triangles that its insertion removes with the Bowyer-Watson
 * algorithm, and the boundary of the hole that they leave (section [SHEW2002].3.1).
 *
 * The Zone of the mesher levels (their typedef). It is not nested in
 * _TriangulationMesherLevelTraits2: gcc 2.7.2 finds a member Zone in both
 * _MesherLevel and the traits, which the mesher levels inherit together, and
 * reports it ambiguous even when qualified.
 */
class _TriangulationMesherZone2 {
public:
  typedef ArrayList<_DelaunayMeshFaceBase2*> Faces;
  typedef ArrayList<_HandlePair<_DelaunayMeshFaceBase2*, int> > Edges;

private:
  _Triangulation2::LocateType locateType;
  _DelaunayMeshFaceBase2* locatedFace;
  int locatedIndex;
  _DelaunayMeshFaceBase2* parentFace; // When the refinement point is the
                                       // circumcenter of a face, that member stores
                                       // the face.
  Faces faces;
  Edges boundaryEdges;
  Edges edgesToFlip;

public:
  _TriangulationMesherZone2()
    : locateType(_Triangulation2::VERTEX), locatedFace(NULL),
      locatedIndex(0), parentFace(NULL)
  {
  }

  const _Triangulation2::LocateType &getLocateType() const { return locateType; }
  void setLocateType(const _Triangulation2::LocateType &value) { locateType = value; }
  _DelaunayMeshFaceBase2 *getLocatedFace() const { return locatedFace; }
  void setLocatedFace(_DelaunayMeshFaceBase2 *value) { locatedFace = value; }
  int getLocatedIndex() const { return locatedIndex; }
  void setLocatedIndex(int value) { locatedIndex = value; }
  _DelaunayMeshFaceBase2 *getParentFace() const { return parentFace; }
  void setParentFace(_DelaunayMeshFaceBase2 *value) { parentFace = value; }
  const Faces &getFaces() const { return faces; }
  Faces &getFaces() { return faces; }
  const Edges &getBoundaryEdges() const { return boundaryEdges; }
  Edges &getBoundaryEdges() { return boundaryEdges; }
  const Edges &getEdgesToFlip() const { return edgesToFlip; }
  Edges &getEdgesToFlip() { return edgesToFlip; }
};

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
}; // end _TriangulationMesherLevelTraits2

#endif // CGAL_MESHER_LEVEL_TRAITS_2_H
