#ifndef __APPEL_RENDER_GENERATION__
#define __APPEL_RENDER_GENERATION__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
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
    SimpleBody* ownerBody;
    PolyhedralBoundedSolid* ownerSolid;
    _PolyhedralBoundedSolidFace* visibleEdgeForContourLine;
    SimpleBody* visibleEdgeBody;
    _PolyhedralBoundedSolidFace* leftFace;
    _PolyhedralBoundedSolidFace* rightFace;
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
          ownerBody(0),
          ownerSolid(0),
          visibleEdgeForContourLine(0),
          visibleEdgeBody(0),
          leftFace(0),
          rightFace(0),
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
    SimpleBody *getOwnerBody() const { return ownerBody; }
    void setOwnerBody(SimpleBody *value) { ownerBody = value; }
    PolyhedralBoundedSolid *getOwnerSolid() const { return ownerSolid; }
    void setOwnerSolid(PolyhedralBoundedSolid *value) { ownerSolid = value; }
    _PolyhedralBoundedSolidFace *getVisibleEdgeForContourLine() const { return visibleEdgeForContourLine; }
    void setVisibleEdgeForContourLine(_PolyhedralBoundedSolidFace *value) { visibleEdgeForContourLine = value; }
    SimpleBody *getVisibleEdgeBody() const { return visibleEdgeBody; }
    void setVisibleEdgeBody(SimpleBody *value) { visibleEdgeBody = value; }
    _PolyhedralBoundedSolidFace *getLeftFace() const { return leftFace; }
    void setLeftFace(_PolyhedralBoundedSolidFace *value) { leftFace = value; }
    _PolyhedralBoundedSolidFace *getRightFace() const { return rightFace; }
    void setRightFace(_PolyhedralBoundedSolidFace *value) { rightFace = value; }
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
exported for its bodies (`HiddenLineQuerySolid::ownsSolid`), and deletes them:
it must outlive every thread that processes its edges.
*/
class _AppelRenderGeneration {
private:
    // Owns its edges and solids: a copy would delete them twice
    _AppelRenderGeneration(const _AppelRenderGeneration& other);
    _AppelRenderGeneration& operator=(const _AppelRenderGeneration& other);

private:
    java::ArrayList<HiddenLineQuerySolid> solids;
    /// The edges, in the order of their `ordinal`
    java::ArrayList<_AppelEdgeCache*> cache;
    java::ArrayList<_AppelEdgeCache*> contourCache;
    const Camera* camera;
    /// Projection of `camera`, computed once for every segment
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
    const java::ArrayList<_AppelEdgeCache *> &getCache() const { return cache; }
    java::ArrayList<_AppelEdgeCache *> &getCache() { return cache; }
    const java::ArrayList<_AppelEdgeCache *> &getContourCache() const { return contourCache; }
    java::ArrayList<_AppelEdgeCache *> &getContourCache() { return contourCache; }
    const Camera *getCamera() const { return camera; }
    void setCamera(const Camera *value) { camera = value; }
    ClipSpaceLineProjector *getProjector() const { return projector; }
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
    Calligraphic2DBuffer* visibleContourLines;
    Calligraphic2DBuffer* visibleNonContourLines;
    Calligraphic2DBuffer* hiddenLines;
    /// Diagnostics of each processed edge, in order, or null to not collect
    /// them
    java::ArrayList<HiddenLineRenderer::AppelEdgeDump>* edgeDumps;
    /// Messages of the edge `debugEdgeIndex`, in order, or null to print
    /// them right away
    java::ArrayList<java::String>* debugMessages;

public:

    _AppelEdgeOutput(Calligraphic2DBuffer* visibleContourLines,
                     Calligraphic2DBuffer* visibleNonContourLines,
                     Calligraphic2DBuffer* hiddenLines)
        : visibleContourLines(visibleContourLines),
          visibleNonContourLines(visibleNonContourLines),
          hiddenLines(hiddenLines),
          edgeDumps(0),
          debugMessages(0)
    {
    }

    Calligraphic2DBuffer *getVisibleContourLines() const { return visibleContourLines; }
    Calligraphic2DBuffer *getVisibleNonContourLines() const { return visibleNonContourLines; }
    Calligraphic2DBuffer *getHiddenLines() const { return hiddenLines; }
    java::ArrayList<HiddenLineRenderer::AppelEdgeDump> *getEdgeDumps() const { return edgeDumps; }
    void setEdgeDumps(java::ArrayList<HiddenLineRenderer::AppelEdgeDump> *value) { edgeDumps = value; }
    java::ArrayList<java::String> *getDebugMessages() const { return debugMessages; }
    void setDebugMessages(java::ArrayList<java::String> *value) { debugMessages = value; }
};

#endif
