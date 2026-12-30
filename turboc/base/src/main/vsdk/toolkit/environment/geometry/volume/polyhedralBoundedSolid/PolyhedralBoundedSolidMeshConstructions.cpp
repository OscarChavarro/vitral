//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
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

/**
C++ port note: the solid is owned by the builder until `build` gives it,
so it is deleted when a malformed mesh throws an exception. The keys of the
directed edges are `long` (32 bits on Turbo C++ 3.0, enough for meshes of
some tens of thousands of vertices), and the sets of the Java code are maps
to a dummy value.
*/
// C++ port note: a top level class, named in PolyhedralBoundedSolidMeshConstructions by a typedef. Turbo C++ 3.0
// rejects a nested class defined outside its enclosing class.
class _PBSMeshBuilder {
private:
    /// BORROW: list of positions of the caller; valid during the call that makes this object; never
    /// deleted here.
    const ArrayList<Vector3Dd>& positions;
    /// BORROW: list of faces of the caller; valid during the call that makes this object; never
    /// deleted here.
    const ArrayList<ArrayList<int> >& faces;
    long numberOfVertices;
    /// OWN: returned by `build`; deleted in the destructor when `build` does not finish.
    PolyhedralBoundedSolid* solid;

    /// Mesh face of each directed edge
    HashMap<long, int> faceOfDirectedEdge;
    /// Half-edge of the solid along each directed edge already created
    /// ARENA: half-edge of `solid`; deleted with the solid.
    HashMap<long, _PolyhedralBoundedSolidHalfEdge*> halfEdges;
    /// Half-edges of the solid starting at each vertex
    /// ARENA: half-edge of `solid`; deleted with the solid.
    ArrayList<ArrayList<_PolyhedralBoundedSolidHalfEdge*> > outgoing;
    ArrayList<BOOLEAN> vertexCreated;
    /// ARENA: faces of `solid`; deleted with the solid.
    HashMap<_PolyhedralBoundedSolidFace*, int> builtFaces;
    long registeredEdges;

    long key(int from, int to) const;
    /// BORROW: `vertexRef`: valid during the call; never deleted here.
    static int meshIndex(_PolyhedralBoundedSolidVertex* vertexRef);
    void indexMesh();
    void registerNewEdges();
    /// ARENA: `heRef`: half-edge of `solid`; deleted with the solid.
    void registerHalfEdge(_PolyhedralBoundedSolidHalfEdge* heRef);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    BOOLEAN isOpen(_PolyhedralBoundedSolidFace* faceRef) const;
    /// BORROW: `heRef`: valid during the call; never deleted here.
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    static _PolyhedralBoundedSolidFace* faceOf(
        _PolyhedralBoundedSolidHalfEdge* heRef);
    void enqueueNeighbors(int f, ArrayList<BOOLEAN>& queued,
        ArrayDeque<int>& queue);
    void buildFirstFace(const ArrayList<int>& polygon);
    BOOLEAN edgeExists(int from, int to) const;
    void buildFace(int f);
    void buildRun(int f, int beforeA, int a, const ArrayList<int>& newVertices,
        int b, int afterB);
    /// ARENA: `cornerRef`, `targetRef`: half-edge of `solid`; deleted with the solid.
    void connect(_PolyhedralBoundedSolidHalfEdge* cornerRef,
        _PolyhedralBoundedSolidHalfEdge* targetRef);
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* findCorner(int x, int f);
    int nextInFace(int f, int x) const;
    void finishFace(const ArrayList<int>& polygon);

public:
    _PBSMeshBuilder(const ArrayList<Vector3Dd>& positions,
        const ArrayList<ArrayList<int> >& faces);
    ~_PBSMeshBuilder();
    /// OWN (return): the solid built, taken out of `solid`; the caller deletes it.
    PolyhedralBoundedSolid* build();
private:
    // Not copyable: declared and not defined
    _PBSMeshBuilder(const _PBSMeshBuilder&);
    _PBSMeshBuilder& operator=(const _PBSMeshBuilder&);
};

PolyhedralBoundedSolid* PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(
    const ArrayList<Vector3Dd>& positions,
    const ArrayList<ArrayList<int> >& faces)
{
    if ( faces.isEmpty() ) {
        return NULL;
    }
    /// OWN: new solid of `_PBSMeshBuilder::build`; returned to the caller.
    PolyhedralBoundedSolid* solid;
    {
        _MeshBuilder builder(positions, faces);
        solid = builder.build();
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, FALSE);
    return solid;
}

_PBSMeshBuilder::_PBSMeshBuilder(
    const ArrayList<Vector3Dd>& positions,
    const ArrayList<ArrayList<int> >& faces)
    : positions(positions), faces(faces),
      numberOfVertices(positions.size()), solid(NULL),
      faceOfDirectedEdge(), halfEdges(), outgoing(), vertexCreated(),
      builtFaces(), registeredEdges(0)
{
    long i;

    solid = new PolyhedralBoundedSolid();
    for ( i = 0; i < numberOfVertices; i++ ) {
        outgoing.add(ArrayList<_PolyhedralBoundedSolidHalfEdge*>());
        vertexCreated.add(FALSE);
    }
}

_PBSMeshBuilder::~_PBSMeshBuilder()
{
    if ( solid != NULL ) {
        delete solid;
    }
}

long _PBSMeshBuilder::key(
    int from, int to) const
{
    return ((long)from) * numberOfVertices + to;
}

int _PBSMeshBuilder::meshIndex(
    _PolyhedralBoundedSolidVertex* vertexRef)
{
    return vertexRef->getId() - 1;
}

//= Mesh checks =============================================================

void _PBSMeshBuilder::indexMesh()
{
    long f;
    long i;

    for ( f = 0; f < faces.size(); f++ ) {
        const ArrayList<int>& polygon = faces.get(f);
        if ( polygon.size() < 3 ) {
            throw IllegalArgumentException(
                String("Face ") + String::valueOf(f) +
                " has less than three vertices");
        }
        for ( i = 0; i < polygon.size(); i++ ) {
            int from = polygon.get(i);
            int to = polygon.get((i + 1) % polygon.size());
            if ( from < 0 || from >= numberOfVertices || from == to ) {
                throw IllegalArgumentException(
                    String("Face ") + String::valueOf(f) +
                    " has an invalid edge");
            }
            if ( faceOfDirectedEdge.containsKey(key(from, to)) ) {
                throw IllegalArgumentException(
                    String("Edge ") + String::valueOf(from) + "-" +
                    String::valueOf(to) +
                    " is used twice in the same direction");
            }
            faceOfDirectedEdge.put(key(from, to), (int)f);
        }
    }
    const ArrayList<long> directedEdges = faceOfDirectedEdge.keySet();
    for ( i = 0; i < directedEdges.size(); i++ ) {
        int from = (int)(directedEdges.get(i) / numberOfVertices);
        int to = (int)(directedEdges.get(i) % numberOfVertices);
        if ( !faceOfDirectedEdge.containsKey(key(to, from)) ) {
            throw IllegalArgumentException(
                String("Edge ") + String::valueOf(from) + "-" +
                String::valueOf(to) + " is on the border of the mesh");
        }
    }
}

//= Bookkeeping =============================================================

/**
Indexes the half-edges of the edges created since the last call.
*/
void _PBSMeshBuilder::registerNewEdges()
{
    CircularArrayList<_PolyhedralBoundedSolidEdge*>& edges = solid->getEdgesList();
    for ( ; registeredEdges < edges.size(); registeredEdges++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* edgeRef = edges.get(registeredEdges);
        registerHalfEdge(edgeRef->getRightHalf());
        registerHalfEdge(edgeRef->getLeftHalf());
    }
}

void _PBSMeshBuilder::registerHalfEdge(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    int from = meshIndex(heRef->getStartingVertex());
    int to = meshIndex(heRef->mirrorHalfEdge()->getStartingVertex());
    halfEdges.put(key(from, to), heRef);
    outgoing.get(from).add(heRef);
}

BOOLEAN _PBSMeshBuilder::isOpen(
    _PolyhedralBoundedSolidFace* faceRef) const
{
    return !builtFaces.containsKey(faceRef);
}

_PolyhedralBoundedSolidFace*
_PBSMeshBuilder::faceOf(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    return heRef->getParentLoop()->getParentFace();
}

//= Construction ============================================================

PolyhedralBoundedSolid* _PBSMeshBuilder::build()
{
    indexMesh();

    ArrayList<BOOLEAN> queued;
    ArrayDeque<int> queue;
    long first;

    for ( first = 0; first < faces.size(); first++ ) {
        queued.add(FALSE);
    }

    // Each connected component of the mesh is a shell
    for ( first = 0; first < faces.size(); first++ ) {
        if ( queued.get(first) ) {
            continue;
        }
        buildFirstFace(faces.get(first));
        queued.get(first) = TRUE;
        enqueueNeighbors((int)first, queued, queue);

        while ( !queue.isEmpty() ) {
            int f = queue.pollFirst();
            buildFace(f);
            enqueueNeighbors(f, queued, queue);
        }
    }

    if ( solid->getPolygonsList().size() != faces.size() ) {
        throw IllegalStateException(
            String("Mesh construction left ") +
            String::valueOf((long)(solid->getPolygonsList().size() - faces.size())) +
            " faces that are not part of the mesh");
    }
    /// OWN: the solid built, taken out of `solid`; returned to the caller.
    PolyhedralBoundedSolid* result = solid;
    solid = NULL;
    return result;
}

void _PBSMeshBuilder::enqueueNeighbors(
    int f, ArrayList<BOOLEAN>& queued, ArrayDeque<int>& queue)
{
    const ArrayList<int>& polygon = faces.get(f);
    long i;
    for ( i = 0; i < polygon.size(); i++ ) {
        int from = polygon.get(i);
        int to = polygon.get((i + 1) % polygon.size());
        int neighbor = *faceOfDirectedEdge.get(key(to, from));
        if ( !queued.get(neighbor) ) {
            queued.get(neighbor) = TRUE;
            queue.addLast(neighbor);
        }
    }
}

/**
[MANT1988].12.2: a lamina with the vertices of the polygon; its side
that follows the order of the polygon is the mesh face, the other one
is the first open face.
*/
void _PBSMeshBuilder::buildFirstFace(
    const ArrayList<int>& polygon)
{
    long n = polygon.size();
    int faceId = solid->getMaxFaceId() + 1;
    long i;

    PolyhedralBoundedSolidEulerOperators::mvfs(solid,
        positions.get(polygon.get(0)), polygon.get(0) + 1, faceId);
    vertexCreated.get(polygon.get(0)) = TRUE;
    for ( i = 1; i < n; i++ ) {
        PolyhedralBoundedSolidEulerOperators::smev(solid, faceId,
            polygon.get(i - 1) + 1, polygon.get(i) + 1, positions.get(polygon.get(i)));
        vertexCreated.get(polygon.get(i)) = TRUE;
    }
    PolyhedralBoundedSolidEulerOperators::smef(solid, faceId,
        polygon.get(n - 1) + 1, polygon.get(0) + 1, faceId + 1);
    registerNewEdges();
    finishFace(polygon);
}

BOOLEAN _PBSMeshBuilder::edgeExists(
    int from, int to) const
{
    return halfEdges.containsKey(key(from, to));
}

void _PBSMeshBuilder::buildFace(int f)
{
    const ArrayList<int>& polygon = faces.get(f);
    long n = polygon.size();
    long start = -1;
    long i;

    // A run of new edges that starts right after an existing one
    for ( i = 0; i < n; i++ ) {
        BOOLEAN previousExists = edgeExists(polygon.get((i + n - 1) % n), polygon.get(i));
        BOOLEAN currentExists = edgeExists(polygon.get(i), polygon.get((i + 1) % n));
        if ( previousExists && !currentExists ) {
            start = i;
            break;
        }
    }

    if ( start >= 0 ) {
        long processed = 0;
        i = start;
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
            ArrayList<int> newVertices;
            long j = (i + 1) % n;
            long steps = 1;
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
void _PBSMeshBuilder::buildRun(
    int f, int beforeA, int a, const ArrayList<int>& newVertices,
    int b, int afterB)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, element of a list; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* cornerRef =
        (*halfEdges.get(key(beforeA, a)))->next();
    /// BORROW: result of `_PBSMeshBuilder::findCorner`, element of a list; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidHalfEdge* targetRef;
    int last = a;
    long i;

    if ( edgeExists(b, afterB) ) {
        targetRef = *halfEdges.get(key(b, afterB));
    }
    else {
        targetRef = findCorner(b, f);
    }

    for ( i = 0; i < newVertices.size(); i++ ) {
        int w = newVertices.get(i);
        PolyhedralBoundedSolidEulerOperators::lmev(solid, cornerRef, cornerRef,
            w + 1, positions.get(w));
        vertexCreated.get(w) = TRUE;
        registerNewEdges();
        // The strut is last -> w -> last, before the corner: the
        // corner at w is its returning half-edge
        cornerRef = *halfEdges.get(key(w, last));
        last = w;
    }
    connect(cornerRef, targetRef);
    registerNewEdges();
}

/**
Adds the edge from the vertex of `cornerRef` to the vertex of `targetRef`,
before both half-edges.
*/
void _PBSMeshBuilder::connect(
    _PolyhedralBoundedSolidHalfEdge* cornerRef,
    _PolyhedralBoundedSolidHalfEdge* targetRef)
{
    if ( cornerRef->getParentLoop() == targetRef->getParentLoop() ) {
        // The new face is the one from target to corner
        PolyhedralBoundedSolidEulerOperators::lmef(solid, targetRef, cornerRef,
            solid->getMaxFaceId() + 1);
        return;
    }

    /// BORROW: result of `_PBSMeshBuilder::faceOf`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* cornerFaceRef = faceOf(cornerRef);
    /// BORROW: result of `_PBSMeshBuilder::faceOf`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* targetFaceRef = faceOf(targetRef);

    if ( cornerFaceRef != targetFaceRef ) {
        if ( !isOpen(cornerFaceRef) || !isOpen(targetFaceRef) ) {
            throw IllegalStateException(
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
                    targetFaceRef->getBoundariesList().get(1), cornerFaceRef, FALSE);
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
_PolyhedralBoundedSolidHalfEdge*
_PBSMeshBuilder::findCorner(int x, int f)
{
    ArrayList<_PolyhedralBoundedSolidHalfEdge*> candidates;
    ArrayList<_PolyhedralBoundedSolidHalfEdge*>& fromX = outgoing.get(x);
    long i;
    long steps;

    for ( i = 0; i < fromX.size(); i++ ) {
        /// BORROW: element of `fromX`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = fromX.get(i);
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
        int g = *faceOfDirectedEdge.get(key(incoming, x));
        int end = *faceOfDirectedEdge.get(key(x, outgoingTo));
        for ( steps = 0; steps <= faces.size(); steps++ ) {
            if ( g == f ) {
                return heRef;
            }
            if ( g == end ) {
                break;
            }
            g = *faceOfDirectedEdge.get(key(nextInFace(g, x), x));
        }
    }
    throw IllegalStateException(
        String("Mesh construction found no corner at vertex ") +
        String::valueOf(x) + " for face " + String::valueOf(f));
}

int _PBSMeshBuilder::nextInFace(
    int f, int x) const
{
    const ArrayList<int>& polygon = faces.get(f);
    long i;
    for ( i = 0; i < polygon.size(); i++ ) {
        if ( polygon.get(i) == x ) {
            return polygon.get((i + 1) % polygon.size());
        }
    }
    throw IllegalStateException(String("Vertex ") + String::valueOf(x) +
        " is not in face " + String::valueOf(f));
}

/**
Once all the edges of the polygon exist, its half-edges form a loop:
its face becomes a mesh face.
*/
void _PBSMeshBuilder::finishFace(
    const ArrayList<int>& polygon)
{
    /// BORROW: element of a list; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef =
        *halfEdges.get(key(polygon.get(0), polygon.get(1)));
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* loopRef = heRef->getParentLoop();
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* faceRef = loopRef->getParentFace();

    if ( loopRef->getHalfEdgesList().size() != polygon.size() || !isOpen(faceRef) ) {
        throw IllegalStateException(
            String("Mesh construction could not close a face of ") +
            String::valueOf(polygon.size()) + " vertices");
    }
    if ( faceRef->getBoundariesList().size() > 1 ) {
        faceRef = PolyhedralBoundedSolidEulerOperators::lmfkrh(solid, loopRef,
            solid->getMaxFaceId() + 1);
    }
    builtFaces.put(faceRef, 1);
}
