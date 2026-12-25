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

#ifndef CGAL_TRIANGULATION_DS_ITERATORS_2_H
#define CGAL_TRIANGULATION_DS_ITERATORS_2_H

template <class Tds>
class _TriangulationDsEdgeIterator2
{
public:
  typedef typename Tds::Edge           Edge;
  typedef typename Tds::FaceIterator  FaceIterator;
  typedef typename Tds::FaceHandle    FaceHandle;

  typedef _TriangulationDsEdgeIterator2<Tds>  EdgeIterator;

private:
/// BORROW: triangulation of the caller; must outlive this object; never deleted here.
const Tds* dataStructureRef;
FaceIterator pos;
mutable Edge edge;

public:
  /// BORROW: `tdsRef`: kept in attribute `dataStructureRef` (see its owner); never deleted here.
  _TriangulationDsEdgeIterator2(const Tds * tdsRef);
  /// BORROW: `tdsRef`: kept in attribute `dataStructureRef` (see its owner); never deleted here.
  _TriangulationDsEdgeIterator2(const Tds* tdsRef, int );

  bool  operator==(const EdgeIterator& fi) const ;
  bool  operator!=(const EdgeIterator& fi) const {return !(*this== fi);}
  EdgeIterator&    operator++();
  Edge&     operator*() const ;

private:
  void increment();
  bool associatedEdge();
};

// Edge iterator implementation

template<class Tds>
_TriangulationDsEdgeIterator2<Tds>::
_TriangulationDsEdgeIterator2(const Tds * tdsRef)
 :  dataStructureRef(tdsRef)
{
  edge.setSecond(0);
  if (dataStructureRef->dimension()<= 0) {
    pos = dataStructureRef->faces().end();       // there is no edge
    return;
  }
  pos = dataStructureRef->faces().begin();
  if (dataStructureRef->dimension() == 1) edge.setSecond(2);
    while ( pos != dataStructureRef->faces().end() && !associatedEdge())
      increment();
}

template<class Tds>
_TriangulationDsEdgeIterator2<Tds>::
_TriangulationDsEdgeIterator2(const Tds * tdsRef, int )
  : dataStructureRef(tdsRef)
{
  pos = tdsRef->faces().end();
  edge.setSecond(0);
  if (dataStructureRef->dimension() == 1) {edge.setSecond(2);}
}

template<class Tds>
inline
bool
_TriangulationDsEdgeIterator2<Tds>::
operator==(const EdgeIterator& fi) const
{
  return dataStructureRef == fi.dataStructureRef  && pos == fi.pos  && edge.getSecond() == fi.edge.getSecond();
}

template<class Tds>
inline
void
_TriangulationDsEdgeIterator2<Tds>::
increment()
{
  if (dataStructureRef->dimension() == 1) ++pos;
  else  if (edge.getSecond() == 2) {edge.setSecond(0); ++pos;}
  else       edge.setSecond(edge.getSecond() + 1);
  return;
}

template<class Tds>
inline
bool
_TriangulationDsEdgeIterator2<Tds>::
associatedEdge()
{
  if (dataStructureRef->dimension() == 1) {return true;}
  return FaceHandle(pos) < pos->neighbor(edge.getSecond());
}

template<class Tds>
inline
_TriangulationDsEdgeIterator2<Tds>&
_TriangulationDsEdgeIterator2<Tds>::
operator++()
{
  do     increment();
  while( pos != dataStructureRef->faces().end() && !associatedEdge());
  return *this;
}

template<class Tds>
inline
typename _TriangulationDsEdgeIterator2<Tds>::Edge&
_TriangulationDsEdgeIterator2<Tds>::
operator*() const
{
  edge.setFirst(pos);
  return edge;
}

#endif //CGAL_TRIANGULATION_DS_ITERATORS_2_H
