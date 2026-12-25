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

#ifndef CGAL_MESH_2_TRIANGULATION_MESHER_LEVEL_TRAITS_2_H
#define CGAL_MESH_2_TRIANGULATION_MESHER_LEVEL_TRAITS_2_H

#include "java/util/ArrayList.txx"

template <typename Tr>
struct _TriangulationMesherLevelTraits2 :
    public _TriangulationRefImpl<Tr>
{
  typedef typename Tr::FaceHandle FaceHandle;
  typedef typename Tr::Edge Edge;

  _TriangulationMesherLevelTraits2(Tr& tr)
    : _TriangulationRefImpl<Tr>(tr)
  {
  }

  /**
   * Zone of conflicts of a point: the triangles that its insertion removes with the Bowyer-Watson
   * algorithm, and the boundary of the hole that they leave (section [SHEW2002].3.1).
   */
  struct Zone {
    typedef java::ArrayList<FaceHandle> Faces;
    typedef java::ArrayList<Edge> Edges;

  private:
    typename Tr::LocateType locateType;
    FaceHandle locatedFace;
    int locatedIndex;
    FaceHandle parentFace; // When the refinement point is the
                             // circumcenter of a face, that member stores
                             // the face.
    Faces faces;
    Edges boundaryEdges;
    Edges edgesToFlip;

  public:
    const typename Tr::LocateType &getLocateType() const { return locateType; }
    void setLocateType(const typename Tr::LocateType &value) { locateType = value; }
    const FaceHandle &getLocatedFace() const { return locatedFace; }
    void setLocatedFace(const FaceHandle &value) { locatedFace = value; }
    int getLocatedIndex() const { return locatedIndex; }
    void setLocatedIndex(int value) { locatedIndex = value; }
    const FaceHandle &getParentFace() const { return parentFace; }
    void setParentFace(const FaceHandle &value) { parentFace = value; }
    const Faces &getFaces() const { return faces; }
    Faces &getFaces() { return faces; }
    const Edges &getBoundaryEdges() const { return boundaryEdges; }
    Edges &getBoundaryEdges() { return boundaryEdges; }
    const Edges &getEdgesToFlip() const { return edgesToFlip; }
    Edges &getEdgesToFlip() { return edgesToFlip; }
  };
}; // end _TriangulationMesherLevelTraits2

#endif // CGAL_MESH_2_TRIANGULATION_MESHER_LEVEL_TRAITS_2_H
