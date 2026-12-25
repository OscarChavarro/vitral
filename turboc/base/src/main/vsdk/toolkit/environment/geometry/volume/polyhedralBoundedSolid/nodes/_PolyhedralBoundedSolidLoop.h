#ifndef __PLYHDRL_BNDD_SLD_LP__
#define __PLYHDRL_BNDD_SLD_LP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"
// The half-edge list needs the half-edge class complete (see CircularArrayList)
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidLoop : public ArrayLinkable {
private:
    _PolyhedralBoundedSolidFace* parentFace;
    _PolyhedralBoundedSolidHalfEdge* boundaryStartHalfEdge;
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> halfEdgesList;

public:
    explicit _PolyhedralBoundedSolidLoop(_PolyhedralBoundedSolidFace* parent);
    ~_PolyhedralBoundedSolidLoop();

    void unlistHalfEdge(_PolyhedralBoundedSolidHalfEdge* he);
    _PolyhedralBoundedSolidHalfEdge* halfEdgeVertices(int a, int b);
    _PolyhedralBoundedSolidHalfEdge* firstHalfEdgeAtVertex(int a);
    void revert();


    /**
    @return a description of the node, as Java `toString`
    */
    String toString() const;

    _PolyhedralBoundedSolidFace *getParentFace() const { return parentFace; }
    void setParentFace(_PolyhedralBoundedSolidFace *value) { parentFace = value; }
    _PolyhedralBoundedSolidHalfEdge *getBoundaryStartHalfEdge() const { return boundaryStartHalfEdge; }
    void setBoundaryStartHalfEdge(_PolyhedralBoundedSolidHalfEdge *value) { boundaryStartHalfEdge = value; }
    const CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> &getHalfEdgesList() const { return halfEdgesList; }
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> &getHalfEdgesList() { return halfEdgesList; }
};

#endif
