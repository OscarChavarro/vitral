#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/Collections.h"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

namespace {

/// BORROW: `halfEdgeRef`: valid during the call; never deleted here.
/// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
_PolyhedralBoundedSolidFace* faceOf(_PolyhedralBoundedSolidHalfEdge* halfEdgeRef)
{
    if ( halfEdgeRef == nullptr || halfEdgeRef->getParentLoop() == nullptr ) {
        return nullptr;
    }
    return halfEdgeRef->getParentLoop()->getParentFace();
}

/// BORROW: `halfEdgeRef`: valid during the call; never deleted here.
void collectVertex(_PolyhedralBoundedSolidHalfEdge* halfEdgeRef,
                   java::TreeSet<_PolyhedralBoundedSolidVertex*>& vertices)
{
    if ( halfEdgeRef != nullptr && halfEdgeRef->getStartingVertex() != nullptr ) {
        vertices.add(halfEdgeRef->getStartingVertex());
    }
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
void collectFaceVertices(_PolyhedralBoundedSolidFace* faceRef,
                         java::TreeSet<_PolyhedralBoundedSolidVertex*>& vertices)
{
    long i;
    long j;
    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        for ( j = 0;
              j < faceRef->getBoundariesList().get(i)->getHalfEdgesList().size();
              j++ ) {
            collectVertex(
                faceRef->getBoundariesList().get(i)->getHalfEdgesList().get(j),
                vertices);
        }
    }
}

int floorMod(int value, int modulus)
{
    int result = value % modulus;
    return result < 0 ? result + modulus : result;
}

/// BORROW (return): string constant; never deleted by the caller.
const char* booleanName(bool value)
{
    return value ? "true" : "false";
}

class DisjointSet {
private:
    java::ArrayList<int> parent;
    java::ArrayList<unsigned char> rank;

public:
    explicit DisjointSet(int size)
        : parent(java::Collections::nCopies<int>(size, 0)),
          rank(java::Collections::nCopies<unsigned char>(size, 0))
    {
        for ( int i = 0; i < size; i++ ) {
            parent.get((size_t)i) = i;
        }
    }

    int find(int value)
    {
        if ( parent.get((size_t)value) != value ) {
            parent.get((size_t)value) = find(parent.get((size_t)value));
        }
        return parent.get((size_t)value);
    }

    void unite(int first, int second)
    {
        int firstRoot = find(first);
        int secondRoot = find(second);
        if ( firstRoot == secondRoot ) {
            return;
        }
        if ( rank.get((size_t)firstRoot) < rank.get((size_t)secondRoot) ) {
            parent.get((size_t)firstRoot) = secondRoot;
        }
        else if ( rank.get((size_t)firstRoot) > rank.get((size_t)secondRoot) ) {
            parent.get((size_t)secondRoot) = firstRoot;
        }
        else {
            parent.get((size_t)secondRoot) = firstRoot;
            rank.get((size_t)firstRoot)++;
        }
    }
};

}

//= Shell =================================================================

PolyhedralBoundedSolidTopologySummary::Shell::Shell(int faceCount,
    int edgeCount, int vertexCount, int adjustedEulerCharacteristic,
    bool closed)
    : faceCount(faceCount), edgeCount(edgeCount), vertexCount(vertexCount),
      adjustedEulerCharacteristic(adjustedEulerCharacteristic),
      closed(closed),
      closedOrientableEulerCompatible(closed &&
          adjustedEulerCharacteristic <= 2 &&
          floorMod(adjustedEulerCharacteristic, 2) == 0)
{
}

int PolyhedralBoundedSolidTopologySummary::Shell::getFaceCount() const { return faceCount; }
int PolyhedralBoundedSolidTopologySummary::Shell::getEdgeCount() const { return edgeCount; }
int PolyhedralBoundedSolidTopologySummary::Shell::getVertexCount() const { return vertexCount; }
int PolyhedralBoundedSolidTopologySummary::Shell::getAdjustedEulerCharacteristic() const { return adjustedEulerCharacteristic; }
bool PolyhedralBoundedSolidTopologySummary::Shell::isClosed() const { return closed; }
bool PolyhedralBoundedSolidTopologySummary::Shell::isClosedOrientableEulerCompatible() const { return closedOrientableEulerCompatible; }

java::String PolyhedralBoundedSolidTopologySummary::Shell::toString() const
{
    java::String msg = "Shell{faces=" + java::String::valueOf(faceCount) +
        ", edges=" + java::String::valueOf(edgeCount) +
        ", vertices=" + java::String::valueOf(vertexCount) +
        ", adjustedEuler=" + java::String::valueOf(adjustedEulerCharacteristic) +
        ", closed=" + booleanName(closed) +
        ", closedOrientableEulerCompatible=" +
        booleanName(closedOrientableEulerCompatible) + "}";
    return java::String(msg.c_str());
}

//= Summary ===============================================================

PolyhedralBoundedSolidTopologySummary::PolyhedralBoundedSolidTopologySummary(
    PolyhedralBoundedSolid* solidRef)
{
    faceCount = (int)solidRef->getPolygonsList().size();
    edgeCount = (int)solidRef->getEdgesList().size();
    vertexCount = (int)solidRef->getVerticesList().size();

    java::TreeMap<_PolyhedralBoundedSolidFace*, int> faceIndexes;
    int i;
    for ( i = 0; i < faceCount; i++ ) {
        faceIndexes.put(solidRef->getPolygonsList().get(i), i);
    }

    DisjointSet components(faceCount);
    int invalidAdjacencies = 0;
    for ( i = 0; i < edgeCount; i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* edgeRef = solidRef->getEdgesList().get(i);
        /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
        const int* leftIndexRef = faceIndexes.get(faceOf(edgeRef->getLeftHalf()));
        /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
        const int* rightIndexRef = faceIndexes.get(faceOf(edgeRef->getRightHalf()));
        if ( leftIndexRef == nullptr || rightIndexRef == nullptr ) {
            invalidAdjacencies++;
            continue;
        }
        components.unite(*leftIndexRef, *rightIndexRef);
    }
    invalidEdgeAdjacencyCount = invalidAdjacencies;

    // Ordered by component root, as the Java `TreeMap`
    java::TreeMap<int, java::ArrayList<_PolyhedralBoundedSolidFace*> > componentFaces;
    int reachedFaces = 0;
    for ( i = 0; i < faceCount; i++ ) {
        int root = components.find(i);
        componentFaces.putIfAbsent(root,
            java::ArrayList<_PolyhedralBoundedSolidFace*>());
        componentFaces.get(root)->add(solidRef->getPolygonsList().get(i));
        reachedFaces++;
    }
    int componentFaceTotal = 0;
    const java::ArrayList<java::ArrayList<_PolyhedralBoundedSolidFace*> > componentFaceLists =
        componentFaces.values();
    long c;
    for ( c = 0; c < componentFaceLists.size(); c++ ) {
        componentFaceTotal += (int)componentFaceLists.get(c).size();
    }
    everyFaceReachedExactlyOnce =
        (int)faceIndexes.size() == faceCount &&
        reachedFaces == faceCount && componentFaceTotal == faceCount;

    int totalAdjustedFaceTerm = 0;
    for ( c = 0; c < componentFaceLists.size(); c++ ) {
        const java::ArrayList<_PolyhedralBoundedSolidFace*>& faces =
            componentFaceLists.get(c);
        java::TreeSet<_PolyhedralBoundedSolidFace*> faceSet;
        for ( long f = 0; f < faces.size(); f++ ) {
            faceSet.add(faces.get(f));
        }
        java::TreeSet<_PolyhedralBoundedSolidEdge*> shellEdges;
        java::TreeSet<_PolyhedralBoundedSolidVertex*> shellVertices;
        int adjustedFaceTerm = 0;
        bool closed = true;

        for ( long int f = 0; f < faces.size(); f++ ) {
            adjustedFaceTerm += 2 - (int)faces.get(f)->getBoundariesList().size();
            collectFaceVertices(faces.get(f), shellVertices);
        }
        totalAdjustedFaceTerm += adjustedFaceTerm;

        for ( i = 0; i < (int)solidRef->getEdgesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidEdge* edgeRef = solidRef->getEdgesList().get(i);
            /// BORROW: result of `faceOf`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidFace* leftFaceRef = faceOf(edgeRef->getLeftHalf());
            /// BORROW: result of `faceOf`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidFace* rightFaceRef = faceOf(edgeRef->getRightHalf());
            bool touchesShell = faceSet.contains(leftFaceRef) ||
                faceSet.contains(rightFaceRef);
            if ( !touchesShell ) {
                continue;
            }
            shellEdges.add(edgeRef);
            if ( leftFaceRef == nullptr || rightFaceRef == nullptr ||
                 !faceSet.contains(leftFaceRef) ||
                 !faceSet.contains(rightFaceRef) ) {
                closed = false;
            }
            collectVertex(edgeRef->getLeftHalf(), shellVertices);
            collectVertex(edgeRef->getRightHalf(), shellVertices);
        }

        int chi = (int)shellVertices.size() - (int)shellEdges.size() +
            adjustedFaceTerm;
        shells.add(Shell((int)faces.size(), (int)shellEdges.size(),
            (int)shellVertices.size(), chi, closed));
    }
    adjustedEulerCharacteristic =
        vertexCount - edgeCount + totalAdjustedFaceTerm;
}

PolyhedralBoundedSolidTopologySummary PolyhedralBoundedSolidTopologySummary::from(
    PolyhedralBoundedSolid* solidRef)
{
    if ( solidRef == nullptr ) {
        throw java::IllegalArgumentException("solid must not be null");
    }
    return PolyhedralBoundedSolidTopologySummary(solidRef);
}

int PolyhedralBoundedSolidTopologySummary::getFaceCount() const { return faceCount; }
int PolyhedralBoundedSolidTopologySummary::getEdgeCount() const { return edgeCount; }
int PolyhedralBoundedSolidTopologySummary::getVertexCount() const { return vertexCount; }
int PolyhedralBoundedSolidTopologySummary::getShellCount() const { return (int)shells.size(); }
int PolyhedralBoundedSolidTopologySummary::getAdjustedEulerCharacteristic() const { return adjustedEulerCharacteristic; }
bool PolyhedralBoundedSolidTopologySummary::isEveryFaceReachedExactlyOnce() const { return everyFaceReachedExactlyOnce; }
int PolyhedralBoundedSolidTopologySummary::getInvalidEdgeAdjacencyCount() const { return invalidEdgeAdjacencyCount; }

const java::ArrayList<PolyhedralBoundedSolidTopologySummary::Shell>&
PolyhedralBoundedSolidTopologySummary::getShells() const
{
    return shells;
}

bool PolyhedralBoundedSolidTopologySummary::hasUniversalContradiction() const
{
    if ( !everyFaceReachedExactlyOnce || invalidEdgeAdjacencyCount > 0 ) {
        return true;
    }
    for ( long int i = 0; i < shells.size(); i++ ) {
        if ( !shells.get(i).isClosedOrientableEulerCompatible() ) {
            return true;
        }
    }
    return false;
}

java::String PolyhedralBoundedSolidTopologySummary::toString() const
{
    java::String perShell = "[";
    for ( long int i = 0; i < shells.size(); i++ ) {
        if ( i > 0 ) {
            perShell += ", ";
        }
        perShell += shells.get(i).toString().c_str();
    }
    perShell += "]";
    java::String msg = "TopologySummary{faces=" + java::String::valueOf(faceCount) +
        ", edges=" + java::String::valueOf(edgeCount) +
        ", vertices=" + java::String::valueOf(vertexCount) +
        ", shells=" + java::String::valueOf(shells.size()) +
        ", adjustedEuler=" + java::String::valueOf(adjustedEulerCharacteristic) +
        ", everyFaceReachedExactlyOnce=" +
        booleanName(everyFaceReachedExactlyOnce) +
        ", invalidEdgeAdjacencies=" + java::String::valueOf(invalidEdgeAdjacencyCount) +
        ", perShell=" + perShell + "}";
    return java::String(msg.c_str());
}
