//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___PLYHDRL_BNDD_SLD_SPLTTR__
#define ___PLYHDRL_BNDD_SLD_SPLTTR__


#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidSectorClassification.h"

class InfinitePlane;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidVertex;

/**
This class is used to store vertex / halfedge neigborhood information, as presented
in section [MANT1988].14.5, and program [MANT1988].14.3.
*/
class _PBSSplitContext;

class _PolyhedralBoundedSolidSplitterSectorClassification
    : public _PolyhedralBoundedSolidSectorClassification {
public:
    _PolyhedralBoundedSolidSplitterSectorClassification();

    /**
    C++ port note: converts an entry made by
    `_PolyhedralBoundedSolidVertexNeighborhood::classify` (Java builds the
    entries of this type there through a factory).
    */
    explicit _PolyhedralBoundedSolidSplitterSectorClassification(
        const _PolyhedralBoundedSolidSectorClassification& other);

    String toString() const;
};

/**
Class `_PolyhedralBoundedSolidSplitterNullEdge` plays a role of a decorator
design patern for class `_PolyhedralBoundedSolidEdge`, and adds sort-ability.
*/
class _PolyhedralBoundedSolidSplitterNullEdge : public _PolyhedralBoundedSolidOperator {
private:
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext;

private:
    /// ARENA: edge of the solid's `edgesList`; deleted with the solid.
    _PolyhedralBoundedSolidEdge* eRef;

public:
    /// The default (null edge) is needed by the storage of `ArrayList`
    // Only used by ArrayList
    _PolyhedralBoundedSolidSplitterNullEdge();

    /**
    @param contextRef tolerances of the split, or null for the default ones
    */
    /// ARENA: `eRef`: edge of the solid's `edgesList`; deleted with the solid.
    /// BORROW: `contextRef`: valid during the call; never deleted here.
    _PolyhedralBoundedSolidSplitterNullEdge(_PolyhedralBoundedSolidEdge* eRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext* contextRef);

    /**
    As Java `compareTo`: orders by the position of the starting vertex of
    the right half edge. It never answers 0.
    */
    int compareTo(const _PolyhedralBoundedSolidSplitterNullEdge& other) const;

    /// ARENA (return): edge of the solid's `edgesList`; deleted with the solid.
    _PolyhedralBoundedSolidEdge *getE() const { return eRef; }
};

/**
This is a utility class containing operations for implementing the boundary
representation split methods over winged-edge data structures, as presented
at chapter [MANT1988].14.

This class offers just one public method, which is supposed to be called
from GeometricModeler class.

C++ counterpart of Java's `_PolyhedralBoundedSolidSplitter`.
*/
class _PolyhedralBoundedSolidSplitter : public _PolyhedralBoundedSolidOperator {
public:
    /**
    Given the input `inSolidRef` and the cutting plane `inSplittingPlane`,
    this method appends to the `outSolidsAbove` list the solids resulting
    from cutting the solid with the plane and resulting above the plane
    (positive signed distance, on the side the plane normal points to),
    similarly, `outSolidsBelow` will be appended with solid pieces
    resulting below the plane.

    At least one solid is appended to each list. Disjoint pieces on one
    side stay together as shells of one solid; pieces that touch at a
    vertex or along an edge come out as separate solids. When the plane
    does not cut the solid (it misses it, touches it, or contains one of
    its faces), a copy of the solid goes to the list of its side and an
    empty solid to the other one.

    `inSolidRef` is not modified: the algorithm runs on a structural copy
    (Fable5.2Analysis.md Stage E), and the output lists never receive the
    input object.

    Current macro-algorithm follows the strategy outlined on sections
    [MANT1988].14.1, [MANT1988].14.2 and [MANT1988].14.3 and program
    [MANT1988].14.1.

    C++ port note: the caller owns the solids appended to the lists.
    */
    /// BORROW: `inSolidRef`: valid during the call; never deleted here.
    static void split(PolyhedralBoundedSolid* inSolidRef,
                      const InfinitePlane& inSplittingPlane,
                      ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
                      ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow);

private:
    typedef _PolyhedralBoundedSolidSplitterSectorClassification SectorClassification;

    /**
    Working state of one split call. The global variables of program
    [MANT1988].14.1 live here instead of in static fields, so that split is
    reentrant and leaves nothing behind (Fable5.2Analysis.md Stage E).
    */
    typedef _PBSSplitContext _SplitContext;

    static int compareToZero(double value);
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    static void addsoov(_SplitContext& ctx, _PolyhedralBoundedSolidVertex* vRef);
    /// BORROW: `inSolidRef`: valid during the call; never deleted here.
    static void splitGenerate(_SplitContext& ctx,
                              PolyhedralBoundedSolid* inSolidRef,
                              const InfinitePlane& inSplittingPlane);
    /// BORROW: `vtxRef`: valid during the call; never deleted here.
    static ArrayList<SectorClassification> getNeighborhood(
        _PolyhedralBoundedSolidVertex* vtxRef,
        const InfinitePlane& inSplittingPlane);
    static void reclassifyOnSectors(ArrayList<SectorClassification>& nbr,
                                    const InfinitePlane& inSplittingPlane);
    static void reclassifyOnEdges(ArrayList<SectorClassification>& nbr);
    /// BORROW: `heRef`: valid during the call; never deleted here.
    static BOOLEAN isConvexEdge(_PolyhedralBoundedSolidHalfEdge* heRef);
    /// BORROW: `inSolidRef`: valid during the call; never deleted here.
    static void insertNullEdges(_SplitContext& ctx,
                                ArrayList<SectorClassification>& nbr,
                                PolyhedralBoundedSolid* inSolidRef,
                                const InfinitePlane& inSplittingPlane);
    /// BORROW: `inSolidRef`: valid during the call; never deleted here.
    static void splitClassify(_SplitContext& ctx,
                              PolyhedralBoundedSolid* inSolidRef,
                              const InfinitePlane& inSplittingPlane);
    /// ARENA: `heRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    static _PolyhedralBoundedSolidHalfEdge* canJoin(_SplitContext& ctx,
        _PolyhedralBoundedSolidHalfEdge* heRef);
    /// BORROW: `heRef`: valid during the call; never deleted here.
    static void cut(_SplitContext& ctx, _PolyhedralBoundedSolidHalfEdge* heRef);
    /// BORROW: `heRef`: valid during the call; never deleted here.
    static BOOLEAN isLoose(_SplitContext& ctx,
                           _PolyhedralBoundedSolidHalfEdge* heRef);
    static void splitConnect(_SplitContext& ctx);
    /// BORROW: `strutRef`: valid during the call; never deleted here.
    static void orientStrut(_SplitContext& ctx,
                            _PolyhedralBoundedSolidEdge* strutRef);
    static double ccwAngle(const Vector3Dd& a, const Vector3Dd& b,
                           const Vector3Dd& n);
    /// BORROW: `aboveRef`, `belowRef`: solid of the caller, read or edited in place; never deleted
    /// here.
    static void classify(_SplitContext& ctx,
                         PolyhedralBoundedSolid* aboveRef,
                         PolyhedralBoundedSolid* belowRef);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static BOOLEAN faceInsideFace(_PolyhedralBoundedSolidFace* aRef,
                               _PolyhedralBoundedSolidFace* bRef);
    static void fixNullFaces(ArrayList<_PolyhedralBoundedSolidFace*>& l);
    /// BORROW: `inSolidRef`: solid of the caller, read or edited in place; never deleted here.
    static void splitFinish(_SplitContext& ctx,
                            PolyhedralBoundedSolid* inSolidRef,
                            const InfinitePlane& inSplittingPlane,
                            ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
                            ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow);
    /// BORROW: `pieceRef`: solid of the caller, read or edited in place; never deleted here.
    static void resolvePinchedLoops(PolyhedralBoundedSolid* pieceRef);
    /// BORROW: `pieceRef`: solid of the caller, read or edited in place; never deleted here.
    /// BORROW: `loopRef`: valid during the call; never deleted here.
    static BOOLEAN resolveOnePinch(PolyhedralBoundedSolid* pieceRef,
                                   _PolyhedralBoundedSolidLoop* loopRef);
    /// BORROW: `fromRef`, `toRef`: valid during the call; never deleted here.
    static BOOLEAN rotatesInto(_PolyhedralBoundedSolidHalfEdge* fromRef,
                               _PolyhedralBoundedSolidHalfEdge* toRef);
    /**
    Adds to `outShells` the solids of the shells of the piece: the piece
    itself when no shell touches another one. Each new solid is added as soon
    as it exists, so the caller can release it when this method throws.
    */
    /// BORROW: `pieceRef`: solid of the caller, which can be the one added; never deleted here.
    static void separateShells(PolyhedralBoundedSolid* pieceRef,
        ArrayList<PolyhedralBoundedSolid*>& outShells);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN hasTouchingShells(PolyhedralBoundedSolid* solidRef);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static void updateMaximumIds(PolyhedralBoundedSolid* solidRef);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN straddles(PolyhedralBoundedSolid* solidRef,
                             const InfinitePlane& plane);
    /// BORROW: `pieceRef`: valid during the call; never deleted here.
    static int sideOf(PolyhedralBoundedSolid* pieceRef,
                      const InfinitePlane& plane);

    /**
    C++ port note, no Java counterpart: frees the intermediate solid
    `s` (the working copy, or a piece that `separateShells` emptied) as the
    Java garbage collector does. Nodes that a solid of `results` holds are
    kept; the others are deleted.
    */
    /// OWN: `s`: deleted by the callee.
    static void releaseIntermediate(PolyhedralBoundedSolid* s,
        const ArrayList<PolyhedralBoundedSolid*>& results);

    /**
    C++ port note, no Java counterpart: deletes the working copy, the pieces
    and their shells when a phase of the split throws.
    */
    /// OWN: `work`: deleted by the callee.
    static void releaseAfterFailure(_SplitContext& ctx, PolyhedralBoundedSolid* work);

    /**
    C++ port note, no Java counterpart: after `classify`, drops from the
    lists of the working copy the edges and vertices that `cleanup` listed
    in the pieces, so that no list keeps a node another solid may delete.
    */
    /// BORROW: `sRef`: valid during the call; never deleted here.
    static void forgetMovedNodes(PolyhedralBoundedSolid* sRef);
};

#endif
