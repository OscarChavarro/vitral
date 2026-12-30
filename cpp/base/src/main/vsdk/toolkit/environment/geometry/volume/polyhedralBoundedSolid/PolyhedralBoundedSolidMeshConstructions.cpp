//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

namespace {

class _MeshBuilder
{
private:
    /// BORROW: list of positions of the caller; valid during the call that makes this object; never
    /// deleted here.
    const java::ArrayList<Vector3Dd>& positions;
    /// BORROW: list of faces of the caller; valid during the call that makes this object; never
    /// deleted here.
    const java::ArrayList<java::ArrayList<int> >& faces;
    int numberOfVertices;
    /// Owned until `build` gives it away
    /// OWN: returned by `build`; deleted in the destructor when `build` does not finish.
    PolyhedralBoundedSolid* solid;

    /// Mesh face of each directed edge (kept in key order, as the keys are
    /// iterated)
    java::TreeMap<long, int> faceOfDirectedEdge;
    /// Half-edge of the solid along each directed edge already created
    /// ARENA: half-edge of `solid`; deleted with the solid.
    java::HashMap<long, _PolyhedralBoundedSolidHalfEdge*> halfEdges;
    /// Half-edges of the solid starting at each vertex
    /// ARENA: half-edge of `solid`; deleted with the solid.
    java::ArrayList<java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> > outgoing;
    java::ArrayList<bool> vertexCreated;
    /// ARENA: faces of `solid`; deleted with the solid.
    java::HashMap<_PolyhedralBoundedSolidFace*, bool> builtFaces;
    int registeredEdges;

    long key(int from, int to) const
    {
        return ((long)from) * numberOfVertices + to;
    }

    /// BORROW: `vertexRef`: valid during the call; never deleted here.
    static int meshIndex(_PolyhedralBoundedSolidVertex* vertexRef)
    {
        return vertexRef->getId() - 1;
    }

    //= Mesh checks =====================================================

    void indexMesh()
    {
        for ( int f = 0; f < faces.size(); f++ ) {
            const java::ArrayList<int>& polygon = faces.get(f);
            if ( polygon.size() < 3 ) {
                throw java::IllegalArgumentException(
                    "Face " + java::String::valueOf(f) +
                    " has less than three vertices");
            }
            for ( int i = 0; i < polygon.size(); i++ ) {
                int from = polygon.get(i);
                int to = polygon.get((i + 1) % polygon.size());
                if ( from < 0 || from >= numberOfVertices || from == to ) {
                    throw java::IllegalArgumentException(
                        "Face " + java::String::valueOf(f) +
                        " has an invalid edge");
                }
                if ( faceOfDirectedEdge.put(key(from, to), f).isPresent() ) {
                    throw java::IllegalArgumentException(
                        "Edge " + java::String::valueOf(from) + "-" +
                        java::String::valueOf(to) +
                        " is used twice in the same direction");
                }
            }
        }
        const java::TreeSet<long> directedEdges = faceOfDirectedEdge.keySet();
        java::Iterator<long> directedEdge = directedEdges.iterator();
        while ( directedEdge.hasNext() ) {
            long directed = directedEdge.next();
            int from = (int)(directed / numberOfVertices);
            int to = (int)(directed % numberOfVertices);
            if ( !faceOfDirectedEdge.containsKey(key(to, from)) ) {
                throw java::IllegalArgumentException(
                    "Edge " + java::String::valueOf(from) + "-" +
                    java::String::valueOf(to) +
                    " is on the border of the mesh");
            }
        }
    }

    //= Bookkeeping =====================================================

    /**
    Indexes the half-edges of the edges created since the last call.
    */
    void registerNewEdges()
    {
        CircularArrayList<_PolyhedralBoundedSolidEdge*>& edges =
            solid->getEdgesList();
        for ( ; registeredEdges < edges.size(); registeredEdges++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidEdge* edgeRef = edges.get(registeredEdges);
            registerHalfEdge(edgeRef->getRightHalf());
            registerHalfEdge(edgeRef->getLeftHalf());
        }
    }

    /// ARENA: `heRef`: half-edge of `solid`; deleted with the solid.
    void registerHalfEdge(_PolyhedralBoundedSolidHalfEdge* heRef)
    {
        int from = meshIndex(heRef->getStartingVertex());
        int to = meshIndex(heRef->mirrorHalfEdge()->getStartingVertex());
        halfEdges.put(key(from, to), heRef);
        outgoing.get(from).add(heRef);
    }

    /// BORROW: `faceRef`: valid during the call; never deleted here.
    bool isOpen(_PolyhedralBoundedSolidFace* faceRef) const
    {
        return !builtFaces.containsKey(faceRef);
    }

    /// BORROW: `heRef`: valid during the call; never deleted here.
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    static _PolyhedralBoundedSolidFace* faceOf(
        _PolyhedralBoundedSolidHalfEdge* heRef)
    {
        return heRef->getParentLoop()->getParentFace();
    }

    int faceOfEdge(long directed) const
    {
        return *faceOfDirectedEdge.get(directed);
    }

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* halfEdgeOf(long directed)
    {
        return *halfEdges.get(directed);
    }

public:
    _MeshBuilder(const java::ArrayList<Vector3Dd>& inPositions,
        const java::ArrayList<java::ArrayList<int> >& inFaces) :
        positions(inPositions), faces(inFaces)
    {
        int i;
        numberOfVertices = (int)positions.size();
        solid = new PolyhedralBoundedSolid();
        registeredEdges = 0;
        for ( i = 0; i < numberOfVertices; i++ ) {
            outgoing.add(java::ArrayList<_PolyhedralBoundedSolidHalfEdge*>());
            vertexCreated.add(false);
        }
    }

    _MeshBuilder(const _MeshBuilder&) = delete;
    _MeshBuilder& operator=(const _MeshBuilder&) = delete;
    ~_MeshBuilder()
    {
        delete solid;
    }

    //= Construction ====================================================

    /// OWN (return): the solid built, taken out of `solid`; the caller deletes it.
    PolyhedralBoundedSolid* build()
    {
        int first;

        indexMesh();

        java::ArrayList<bool> queued;
        for ( first = 0; first < faces.size(); first++ ) {
            queued.add(false);
        }
        java::ArrayDeque<int> queue;

        // Each connected component of the mesh is a shell
        for ( first = 0; first < faces.size(); first++ ) {
            if ( queued.get(first) ) {
                continue;
            }
            buildFirstFace(faces.get(first));
            queued.get(first) = true;
            enqueueNeighbors(first, queued, queue);

            while ( !queue.isEmpty() ) {
                int f = queue.pollFirst();
                buildFace(f);
                enqueueNeighbors(f, queued, queue);
            }
        }

        if ( solid->getPolygonsList().size() != faces.size() ) {
            throw java::IllegalStateException(
                "Mesh construction left " +
                java::String::valueOf(
                    (long)(solid->getPolygonsList().size() - faces.size())) +
                " faces that are not part of the mesh");
        }
        /// BORROW: `solid`; valid in this function; never deleted here.
        PolyhedralBoundedSolid* resultRef = solid;
        solid = nullptr;
        return resultRef;
    }

private:
    void enqueueNeighbors(int f, java::ArrayList<bool>& queued,
        java::ArrayDeque<int>& queue)
    {
        const java::ArrayList<int>& polygon = faces.get(f);
        for ( int i = 0; i < polygon.size(); i++ ) {
            int from = polygon.get(i);
            int to = polygon.get((i + 1) % polygon.size());
            int neighbor = faceOfEdge(key(to, from));
            if ( !queued.get(neighbor) ) {
                queued.get(neighbor) = true;
                queue.addLast(neighbor);
            }
        }
    }

    /**
    [MANT1988].12.2: a lamina with the vertices of the polygon; its side
    that follows the order of the polygon is the mesh face, the other one
    is the first open face.
    */
    void buildFirstFace(const java::ArrayList<int>& polygon)
    {
        int n = (int)polygon.size();
        int faceId = solid->getMaxFaceId() + 1;

        PolyhedralBoundedSolidEulerOperators::mvfs(solid,
            positions.get(polygon.get(0)), polygon.get(0) + 1, faceId);
        vertexCreated.get(polygon.get(0)) = true;
        for ( int i = 1; i < n; i++ ) {
            PolyhedralBoundedSolidEulerOperators::smev(solid, faceId,
                polygon.get(i - 1) + 1, polygon.get(i) + 1, positions.get(polygon.get(i)));
            vertexCreated.get(polygon.get(i)) = true;
        }
        PolyhedralBoundedSolidEulerOperators::smef(solid, faceId,
            polygon.get(n - 1) + 1, polygon.get(0) + 1, faceId + 1);
        registerNewEdges();
        finishFace(polygon);
    }

    bool edgeExists(int from, int to) const
    {
        return halfEdges.containsKey(key(from, to));
    }

    void buildFace(int f)
    {
        const java::ArrayList<int>& polygon = faces.get(f);
        int n = (int)polygon.size();
        int start = -1;

        // A run of new edges that starts right after an existing one
        for ( int i = 0; i < n; i++ ) {
            bool previousExists = edgeExists(polygon.get((i + n - 1) % n), polygon.get(i));
            bool currentExists = edgeExists(polygon.get(i), polygon.get((i + 1) % n));
            if ( previousExists && !currentExists ) {
                start = i;
                break;
            }
        }

        if ( start >= 0 ) {
            int processed = 0;
            int i = start;
            while ( processed < n ) {
                int from = polygon.get(i);
                int to = polygon.get((i + 1) % n);
                if ( edgeExists(from, to) ) {
                    i = (i + 1) % n;
                    processed++;
                    continue;
                }
                // New run: from polygon[i] through new vertices up to
                // the first vertex that already exists
                java::ArrayList<int> newVertices;
                int j = (i + 1) % n;
                int steps = 1;
                while ( !vertexCreated.get(polygon.get(j)) ) {
                    newVertices.add(polygon.get(j));
                    j = (j + 1) % n;
                    steps++;
                }
                buildRun(f, polygon.get((i + n - 1) % n), polygon.get(i), newVertices,
                    polygon.get(j), polygon.get((j + 1) % n));
                i = j;
                processed += steps;
            }
        }
        finishFace(polygon);
    }

    /**
    Adds a run of new edges of mesh face `f`, from vertex `a` (whose
    previous edge in the face, from `beforeA`, already exists) through the
    new vertices to vertex `b` (followed in the face by `afterB`).
    */
    void buildRun(int f, int beforeA, int a,
        const java::ArrayList<int>& newVertices, int b, int afterB)
    {
        /// BORROW: result of `_MeshBuilder::halfEdgeOf`, result of
        /// `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* cornerRef =
            halfEdgeOf(key(beforeA, a))->next();
        /// BORROW: result of `_MeshBuilder::findCorner`, result of `_MeshBuilder::halfEdgeOf`;
        /// valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* targetRef;
        int last = a;

        if ( edgeExists(b, afterB) ) {
            targetRef = halfEdgeOf(key(b, afterB));
        }
        else {
            targetRef = findCorner(b, f);
        }

        for ( long k = 0; k < newVertices.size(); k++ ) {
            int w = newVertices.get(k);
            PolyhedralBoundedSolidEulerOperators::lmev(solid, cornerRef, cornerRef,
                w + 1, positions.get(w));
            vertexCreated.get(w) = true;
            registerNewEdges();
            // The strut is last -> w -> last, before the corner: the
            // corner at w is its returning half-edge
            cornerRef = halfEdgeOf(key(w, last));
            last = w;
        }
        connect(cornerRef, targetRef);
        registerNewEdges();
    }

    /**
    Adds the edge from the vertex of `cornerRef` to the vertex of `targetRef`,
    before both half-edges.
    */
    /// ARENA: `cornerRef`, `targetRef`: half-edge of `solid`; deleted with the solid.
    void connect(_PolyhedralBoundedSolidHalfEdge* cornerRef,
        _PolyhedralBoundedSolidHalfEdge* targetRef)
    {
        if ( cornerRef->getParentLoop() == targetRef->getParentLoop() ) {
            // The new face is the one from target to corner
            PolyhedralBoundedSolidEulerOperators::lmef(solid, targetRef, cornerRef,
                solid->getMaxFaceId() + 1);
            return;
        }

        /// BORROW: result of `_MeshBuilder::faceOf`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* cornerFaceRef = faceOf(cornerRef);
        /// BORROW: result of `_MeshBuilder::faceOf`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* targetFaceRef = faceOf(targetRef);

        if ( cornerFaceRef != targetFaceRef ) {
            if ( !isOpen(cornerFaceRef) || !isOpen(targetFaceRef) ) {
                throw java::IllegalStateException(
                    "Mesh construction tried to merge a finished face");
            }
            // Both loops in one face: a ring of the other one
            if ( targetFaceRef->getBoundariesList().size() == 1 ) {
                PolyhedralBoundedSolidEulerOperators::lkfmrh(solid, cornerFaceRef, targetFaceRef);
            }
            else if ( cornerFaceRef->getBoundariesList().size() == 1 ) {
                PolyhedralBoundedSolidEulerOperators::lkfmrh(solid, targetFaceRef, cornerFaceRef);
            }
            else {
                while ( targetFaceRef->getBoundariesList().size() > 1 ) {
                    PolyhedralBoundedSolidEulerOperators::lringmv(solid,
                        targetFaceRef->getBoundariesList().get(1), cornerFaceRef, false);
                }
                PolyhedralBoundedSolidEulerOperators::lkfmrh(solid, cornerFaceRef, targetFaceRef);
            }
        }
        PolyhedralBoundedSolidEulerOperators::lmekr(solid, cornerRef, targetRef);
    }

    /**
    Finds, among the open corners of vertex `x` (the open half-edges that
    start at it), the one where mesh face `f` goes: the one whose gap
    between its previous edge and its own edge contains `f` in the star of
    `x`.
    */
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* findCorner(int x, int f)
    {
        java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> candidates;
        long i;

        for ( i = 0; i < outgoing.get(x).size(); i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = outgoing.get(x).get(i);
            if ( isOpen(faceOf(heRef)) ) {
                candidates.add(heRef);
            }
        }
        if ( candidates.size() == 1 ) {
            return candidates.get(0);
        }
        for ( i = 0; i < candidates.size(); i++ ) {
            /// BORROW: element of `candidates`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = candidates.get(i);
            int incoming = meshIndex(heRef->previous()->getStartingVertex());
            int outgoingTo = meshIndex(heRef->mirrorHalfEdge()->getStartingVertex());
            int g = faceOfEdge(key(incoming, x));
            int end = faceOfEdge(key(x, outgoingTo));
            for ( int steps = 0; steps <= faces.size(); steps++ ) {
                if ( g == f ) {
                    return heRef;
                }
                if ( g == end ) {
                    break;
                }
                g = faceOfEdge(key(nextInFace(g, x), x));
            }
        }
        throw java::IllegalStateException(
            "Mesh construction found no corner at vertex " +
            java::String::valueOf(x) + " for face " + java::String::valueOf(f));
    }

    int nextInFace(int f, int x) const
    {
        const java::ArrayList<int>& polygon = faces.get(f);
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i) == x ) {
                return polygon.get((i + 1) % polygon.size());
            }
        }
        throw java::IllegalStateException("Vertex " + java::String::valueOf(x) +
            " is not in face " + java::String::valueOf(f));
    }

    /**
    Once all the edges of the polygon exist, its half-edges form a loop:
    its face becomes a mesh face.
    */
    void finishFace(const java::ArrayList<int>& polygon)
    {
        /// BORROW: result of `_MeshBuilder::halfEdgeOf`; valid in this function; never deleted
        /// here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            halfEdgeOf(key(polygon.get(0), polygon.get(1)));
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = heRef->getParentLoop();
        /// ARENA: face of `solid`; deleted with the solid.
        _PolyhedralBoundedSolidFace* faceRef = loopRef->getParentFace();

        if ( loopRef->getHalfEdgesList().size() != polygon.size() || !isOpen(faceRef) ) {
            throw java::IllegalStateException(
                "Mesh construction could not close a face of " +
                java::String::valueOf((long)polygon.size()) + " vertices");
        }
        if ( faceRef->getBoundariesList().size() > 1 ) {
            faceRef = PolyhedralBoundedSolidEulerOperators::lmfkrh(solid, loopRef,
                solid->getMaxFaceId() + 1);
        }
        builtFaces.put(faceRef, true);
    }
};

}

PolyhedralBoundedSolid*
PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(
    const java::ArrayList<Vector3Dd>& positions,
    const java::ArrayList<java::ArrayList<int> >& faces)
{
    if ( faces.isEmpty() ) {
        return nullptr;
    }
    /// OWN: new solid of `_MeshBuilder::build`; handed over to the caller.
    PolyhedralBoundedSolid* solid = _MeshBuilder(positions, faces).build();
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);
    return solid;
}
