#ifndef __APPEL_RENDER_GENERATION__
#define __APPEL_RENDER_GENERATION__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

class Calligraphic2DBuffer;
class Camera;
class ClipSpaceLineProjector;
class PolyhedralBoundedSolid;
class SimpleBody;
class _PolyhedralBoundedSolidFace;

/**
An edge of a solid (or a free line), as the Appel algorithm processes it
(C++ port of the Java package class `_AppelEdgeCache`).
*/
class _AppelEdgeCache {
public:
    static const int HIDDEN_LINE = 0;
    static const int VISIBLE_LINE = 1;
    static const int CONTOUR_LINE = 2;

private:
    int edgeType;
    bool onSequence;
    Vector3Dd start;
    Vector3Dd end;
    Vector3Dd direction;
    /// BORROW: body of the scene of the caller; must outlive the rendering; never deleted here.
    SimpleBody* ownerBodyRef;
    /// BORROW: solid of the `solids` of the generation; valid while the generation lives; never
    /// deleted here.
    PolyhedralBoundedSolid* ownerSolidRef;
    /// ARENA: face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace* visibleEdgeForContourLineRef;
    /// BORROW: body of the scene of the caller; must outlive the rendering; never deleted here.
    SimpleBody* visibleEdgeBodyRef;
    /// ARENA: face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace* leftFaceRef;
    /// ARENA: face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace* rightFaceRef;
    int edgeIndex;
    /// Position of the edge in the edge cache of its rendering: unlike
    /// `edgeIndex`, which counts the edges of one body, it is unique in the
    /// rendering, and the edge blocks of `ParallelHiddenLineRenderer` are
    /// ranges of it
    int ordinal;

public:

    _AppelEdgeCache()
        : edgeType(VISIBLE_LINE),
          onSequence(false),
          start(),
          end(),
          direction(),
          ownerBodyRef(0),
          ownerSolidRef(0),
          visibleEdgeForContourLineRef(0),
          visibleEdgeBodyRef(0),
          leftFaceRef(0),
          rightFaceRef(0),
          edgeIndex(-1),
          ordinal(-1)
    {
    }

    void setStart(const Vector3Dd& s) { start = Vector3Dd(s); }
    void setEnd(const Vector3Dd& e) { end = Vector3Dd(e); }

    int getEdgeType() const { return edgeType; }
    void setEdgeType(int value) { edgeType = value; }
    bool isOnSequence() const { return onSequence; }
    void setOnSequence(bool value) { onSequence = value; }
    const Vector3Dd &getStart() const { return start; }
    const Vector3Dd &getEnd() const { return end; }
    const Vector3Dd &getDirection() const { return direction; }
    void setDirection(const Vector3Dd &value) { direction = value; }
    /// BORROW (return): attribute `ownerBodyRef`; never deleted by the caller.
    SimpleBody *getOwnerBody() const { return ownerBodyRef; }
    /// BORROW: `valueRef`: kept in attribute `ownerBodyRef` (see its owner); never deleted here.
    void setOwnerBody(SimpleBody *valueRef) { ownerBodyRef = valueRef; }
    /// BORROW (return): attribute `ownerSolidRef`; never deleted by the caller.
    PolyhedralBoundedSolid *getOwnerSolid() const { return ownerSolidRef; }
    /// BORROW: `valueRef`: kept in attribute `ownerSolidRef` (see its owner); never deleted here.
    void setOwnerSolid(PolyhedralBoundedSolid *valueRef) { ownerSolidRef = valueRef; }
    /// ARENA (return): face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace *getVisibleEdgeForContourLine() const { return visibleEdgeForContourLineRef; }
    /// ARENA: `valueRef`: face of the B-rep solid of its body; deleted with the solid.
    void setVisibleEdgeForContourLine(_PolyhedralBoundedSolidFace *valueRef) { visibleEdgeForContourLineRef = valueRef; }
    /// BORROW (return): attribute `visibleEdgeBodyRef`; never deleted by the caller.
    SimpleBody *getVisibleEdgeBody() const { return visibleEdgeBodyRef; }
    /// BORROW: `valueRef`: kept in attribute `visibleEdgeBodyRef` (see its owner); never deleted
    /// here.
    void setVisibleEdgeBody(SimpleBody *valueRef) { visibleEdgeBodyRef = valueRef; }
    /// ARENA (return): face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace *getLeftFace() const { return leftFaceRef; }
    /// ARENA: `valueRef`: face of the B-rep solid of its body; deleted with the solid.
    void setLeftFace(_PolyhedralBoundedSolidFace *valueRef) { leftFaceRef = valueRef; }
    /// ARENA (return): face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace *getRightFace() const { return rightFaceRef; }
    /// ARENA: `valueRef`: face of the B-rep solid of its body; deleted with the solid.
    void setRightFace(_PolyhedralBoundedSolidFace *valueRef) { rightFaceRef = valueRef; }
    int getEdgeIndex() const { return edgeIndex; }
    void setEdgeIndex(int value) { edgeIndex = value; }
    int getOrdinal() const { return ordinal; }
    void setOrdinal(int value) { ordinal = value; }
};

/**
What one rendering of the Appel algorithm prepares before processing its
edges (a "render generation"): the bodies with a boundary representation,
the edge cache and the contour cache, the camera and its projection. Once
prepared, the edges only read it, so several threads may process disjoint
ranges of edges over one generation (see `ParallelHiddenLineRenderer`).

It owns its cached edges, its projection and the boundary representations
exported for its bodies (`ownedSolids`), and deletes them:
it must outlive every thread that processes its edges.
*/
class _AppelRenderGeneration {
private:
    // Owns its edges and solids: a copy would delete them twice
    _AppelRenderGeneration(const _AppelRenderGeneration& other);
    _AppelRenderGeneration& operator=(const _AppelRenderGeneration& other);

private:
    java::ArrayList<HiddenLineQuerySolid> solids;
    /// The solids exported for the bodies whose geometry is not a B-rep
    /// OWN: elements deleted in `_AppelRenderGeneration::~_AppelRenderGeneration`.
    java::ArrayList<PolyhedralBoundedSolid*> ownedSolids;
    /// The edges, in the order of their `ordinal`
    /// OWN: elements deleted in `_AppelRenderGeneration::~_AppelRenderGeneration`.
    java::ArrayList<_AppelEdgeCache*> cache;
    /// ARENA: edges of `cache` that are contours; deleted with `cache`.
    java::ArrayList<_AppelEdgeCache*> contourCache;
    /// BORROW: camera of the caller; must stay unchanged while this generation is used; never
    /// deleted here.
    const Camera* cameraRef;
    /// Projection of `camera`, computed once for every segment
    /// OWN: deleted in `_AppelRenderGeneration::~_AppelRenderGeneration`.
    ClipSpaceLineProjector* projector;
    bool collectDiagnostics;
    /// `HiddenLineRenderer::debugEdgeIndex` when the generation was prepared
    int debugEdgeIndex;
    /// False when a body has a geometry other than a
    /// `PolyhedralBoundedSolid` (i.e. a `Box`, whose quantitative
    /// invisibility is not answered by its exported boundary representation)
    bool onlyPolyhedralBoundedSolids;

public:

    _AppelRenderGeneration();
    ~_AppelRenderGeneration();

    const java::ArrayList<HiddenLineQuerySolid> &getSolids() const { return solids; }
    java::ArrayList<HiddenLineQuerySolid> &getSolids() { return solids; }
    /// OWN: `solid`: kept in `ownedSolids`; deleted in the destructor.
    void ownSolid(PolyhedralBoundedSolid *solid) { ownedSolids.add(solid); }
    const java::ArrayList<_AppelEdgeCache *> &getCache() const { return cache; }
    java::ArrayList<_AppelEdgeCache *> &getCache() { return cache; }
    const java::ArrayList<_AppelEdgeCache *> &getContourCache() const { return contourCache; }
    java::ArrayList<_AppelEdgeCache *> &getContourCache() { return contourCache; }
    /// BORROW (return): attribute `cameraRef`; never deleted by the caller.
    const Camera *getCamera() const { return cameraRef; }
    /// BORROW: `valueRef`: kept in attribute `cameraRef` (see its owner); never deleted here.
    void setCamera(const Camera *valueRef) { cameraRef = valueRef; }
    /// BORROW (return): attribute `projector`; never deleted by the caller.
    ClipSpaceLineProjector *getProjector() const { return projector; }
    /// OWN: `value`: ownership passes to `projector`; deleted in the destructor.
    void setProjector(ClipSpaceLineProjector *value) { projector = value; }
    bool isCollectDiagnostics() const { return collectDiagnostics; }
    void setCollectDiagnostics(bool value) { collectDiagnostics = value; }
    int getDebugEdgeIndex() const { return debugEdgeIndex; }
    void setDebugEdgeIndex(int value) { debugEdgeIndex = value; }
    bool isOnlyPolyhedralBoundedSolids() const { return onlyPolyhedralBoundedSolids; }
    void setOnlyPolyhedralBoundedSolids(bool value) { onlyPolyhedralBoundedSolids = value; }
};

/**
Where the processing of a range of edges reports its results: the three
sets of segments and, optionally, the diagnostics of each edge and the
messages of `HiddenLineRenderer::debugEdgeIndex`. It does not own them.
*/
class _AppelEdgeOutput {
private:
    /// BORROW: line set of the caller or of a block; must outlive this output; never deleted here.
    Calligraphic2DBuffer* visibleContourLinesRef;
    /// BORROW: line set of the caller or of a block; must outlive this output; never deleted here.
    Calligraphic2DBuffer* visibleNonContourLinesRef;
    /// BORROW: line set of the caller or of a block; must outlive this output; never deleted here.
    Calligraphic2DBuffer* hiddenLinesRef;
    /// Diagnostics of each processed edge, in order, or null to not collect
    /// them
    /// BORROW: list of the caller or of a block, or null; must outlive this output; never deleted
    /// here.
    java::ArrayList<HiddenLineRenderer::AppelEdgeDump>* edgeDumpsRef;
    /// Messages of the edge `debugEdgeIndex`, in order, or null to print
    /// them right away
    /// BORROW: list of the caller or of a block, or null; must outlive this output; never deleted
    /// here.
    java::ArrayList<java::String>* debugMessagesRef;

public:

    /// BORROW: `visibleContourLinesRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner); never deleted here.
    /// BORROW: `visibleNonContourLinesRef`: kept in attribute `visibleNonContourLinesRef` (see its
    /// owner); never deleted here.
    /// BORROW: `hiddenLinesRef`: kept in attribute `hiddenLinesRef` (see its owner); never deleted
    /// here.
    _AppelEdgeOutput(Calligraphic2DBuffer* visibleContourLinesRef,
                     Calligraphic2DBuffer* visibleNonContourLinesRef,
                     Calligraphic2DBuffer* hiddenLinesRef)
        : visibleContourLinesRef(visibleContourLinesRef),
          visibleNonContourLinesRef(visibleNonContourLinesRef),
          hiddenLinesRef(hiddenLinesRef),
          edgeDumpsRef(0),
          debugMessagesRef(0)
    {
    }

    /// BORROW (return): attribute `visibleContourLinesRef`; never deleted by the caller.
    Calligraphic2DBuffer *getVisibleContourLines() const { return visibleContourLinesRef; }
    /// BORROW (return): attribute `visibleNonContourLinesRef`; never deleted by the caller.
    Calligraphic2DBuffer *getVisibleNonContourLines() const { return visibleNonContourLinesRef; }
    /// BORROW (return): attribute `hiddenLinesRef`; never deleted by the caller.
    Calligraphic2DBuffer *getHiddenLines() const { return hiddenLinesRef; }
    /// BORROW (return): attribute `edgeDumpsRef`; never deleted by the caller.
    java::ArrayList<HiddenLineRenderer::AppelEdgeDump> *getEdgeDumps() const { return edgeDumpsRef; }
    /// BORROW: `valueRef`: kept in attribute `edgeDumpsRef` (see its owner); never deleted here.
    void setEdgeDumps(java::ArrayList<HiddenLineRenderer::AppelEdgeDump> *valueRef) { edgeDumpsRef = valueRef; }
    /// BORROW (return): attribute `debugMessagesRef`; never deleted by the caller.
    java::ArrayList<java::String> *getDebugMessages() const { return debugMessagesRef; }
    /// BORROW: `valueRef`: kept in attribute `debugMessagesRef` (see its owner); never deleted
    /// here.
    void setDebugMessages(java::ArrayList<java::String> *valueRef) { debugMessagesRef = valueRef; }
};

#endif
