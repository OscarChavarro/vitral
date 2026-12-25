#ifndef __HIDDEN_LINE_RENDERER__
#define __HIDDEN_LINE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/RenderingElement.h"
class Camera;
class Calligraphic2DBuffer;
class Calligraphic3DBuffer;
class SimpleBody;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _AppelRenderGeneration;
class _AppelEdgeOutput;

class HiddenLineQuerySolid {
private:
    SimpleBody* body;
    PolyhedralBoundedSolid* solid;
    bool ownsSolid;

public:

    HiddenLineQuerySolid()
        : body(0), solid(0), ownsSolid(false)
    {
    }

    SimpleBody *getBody() const { return body; }
    void setBody(SimpleBody *value) { body = value; }
    PolyhedralBoundedSolid *getSolid() const { return solid; }
    void setSolid(PolyhedralBoundedSolid *value) { solid = value; }
    bool isOwnsSolid() const { return ownsSolid; }
    void setOwnsSolid(bool value) { ownsSolid = value; }
};

/**
This class implements the Appel's algorithm for hidden line rendering. :)

Its methods run on the calling thread; `ParallelHiddenLineRenderer` does the
same work with several threads, with the same results. Both prepare a
"render generation" (`prepareGeneration`) and process its edges with the
same code (`processEdgeRange`).

While a rendering runs, the visibility-query caches of its solids are in use
(see `PolyhedralBoundedSolid::beginVisibilityQueries`): renderings that share
a solid wait for each other, and the solids must not be edited until they
end (see `isQueryingSolid`).
*/
class HiddenLineRenderer : public RenderingElement {
public:
    static const int HIDDEN_LINE = 0;
    static const int VISIBLE_LINE = 1;
    static const int CONTOUR_LINE = 2;

    /// Diagnostic: when >= 0, processLineToBeDrawn logs the contour-crossing /
    /// segment-splitting decisions for the cached edge with this edgeIndex.
    static int debugEdgeIndex;

    class AppelSegmentDump : public RenderingElement {
    private:
        double tStart;
        double tEnd;
        Vector3Dd start;
        Vector3Dd end;
        Vector3Dd midpoint;
        int midpointQuantitativeInvisibility;
        java::ArrayList<int> midpointContributorFaceIds;
        java::String classification;

    public:

        AppelSegmentDump()
            : tStart(0), tEnd(0), midpointQuantitativeInvisibility(0)
        {
        }

        double getTStart() const { return tStart; }
        void setTStart(double value) { tStart = value; }
        double getTEnd() const { return tEnd; }
        void setTEnd(double value) { tEnd = value; }
        const Vector3Dd &getStart() const { return start; }
        void setStart(const Vector3Dd &value) { start = value; }
        const Vector3Dd &getEnd() const { return end; }
        void setEnd(const Vector3Dd &value) { end = value; }
        const Vector3Dd &getMidpoint() const { return midpoint; }
        void setMidpoint(const Vector3Dd &value) { midpoint = value; }
        int getMidpointQuantitativeInvisibility() const { return midpointQuantitativeInvisibility; }
        void setMidpointQuantitativeInvisibility(int value) { midpointQuantitativeInvisibility = value; }
        const java::ArrayList<int> &getMidpointContributorFaceIds() const { return midpointContributorFaceIds; }
        const java::String &getClassification() const { return classification; }
        void setClassification(const java::String &value) { classification = value; }
    };

    class AppelEventDump : public RenderingElement {
    private:
        double lineParameter;
        int deltaQI;
        int contourEdgeIndex;
        int visibleFaceId;

    public:

        // Only used by ArrayList
        AppelEventDump()
            : lineParameter(0), deltaQI(0), contourEdgeIndex(0),
              visibleFaceId(0)
        {
        }

        double getLineParameter() const { return lineParameter; }
        int getDeltaQI() const { return deltaQI; }
        int getContourEdgeIndex() const { return contourEdgeIndex; }
        int getVisibleFaceId() const { return visibleFaceId; }
    };

    class AppelEdgeDump : public RenderingElement {
    private:
        int edgeIndex;
        int edgeType;
        java::String edgeTypeName;
        int face1Id;
        int face2Id;
        Vector3Dd start;
        Vector3Dd end;
        int initialQuantitativeInvisibility;
        java::ArrayList<AppelSegmentDump> segments;
        java::ArrayList<AppelEventDump> events;

    public:

        AppelEdgeDump()
            : edgeIndex(0), edgeType(0), face1Id(0), face2Id(0),
              initialQuantitativeInvisibility(0)
        {
        }

        int getEdgeIndex() const { return edgeIndex; }
        void setEdgeIndex(int value) { edgeIndex = value; }
        int getEdgeType() const { return edgeType; }
        void setEdgeType(int value) { edgeType = value; }
        const java::String &getEdgeTypeName() const { return edgeTypeName; }
        void setEdgeTypeName(const java::String &value) { edgeTypeName = value; }
        int getFace1Id() const { return face1Id; }
        void setFace1Id(int value) { face1Id = value; }
        int getFace2Id() const { return face2Id; }
        void setFace2Id(int value) { face2Id = value; }
        const Vector3Dd &getStart() const { return start; }
        void setStart(const Vector3Dd &value) { start = value; }
        const Vector3Dd &getEnd() const { return end; }
        void setEnd(const Vector3Dd &value) { end = value; }
        int getInitialQuantitativeInvisibility() const { return initialQuantitativeInvisibility; }
        const java::ArrayList<AppelSegmentDump> &getSegments() const { return segments; }
        java::ArrayList<AppelSegmentDump> &getSegments() { return segments; }
        const java::ArrayList<AppelEventDump> &getEvents() const { return events; }
    };

    class AppelAlgorithmDump : public RenderingElement {
    private:
        java::ArrayList<AppelEdgeDump> edges;

    public:
        const java::ArrayList<AppelEdgeDump> &getEdges() const { return edges; }
        java::ArrayList<AppelEdgeDump> &getEdges() { return edges; }
    };

    static int isFaceVisibleFromCamera(
        _PolyhedralBoundedSolidFace* face,
        const Camera* camera);

    static void executeAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet);

    /**
    As `executeAppelAlgorithm`, also presenting sets of free lines: lines
    that are not edges of the solids (i.e. curves, or a reference grid), given
    in world coordinates, which are hidden by the solids but do not hide
    anything. The visible and hidden parts of the lines of
    `inFreeLineSets[i]` are reported in `outVisibleFreeLineSets[i]` and
    `outHiddenFreeLineSets[i]`, so each set can be drawn with its own
    style.
    */
    static void executeAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets);

    /**
    As `executeAppelAlgorithm`, also collecting for each edge its
    sub-segments and their classification.
    @param outDump diagnostics (C++ port: an output parameter instead of the
    return value)
    */
    static void executeAppelAlgorithmWithDiagnostics(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        AppelAlgorithmDump& outDump);

    static java::String edgeTypeName(int edgeType);

    /**
    @param solid a boundary representation
    @return true while a rendering (serial or parallel) is querying the
    solid, whose visibility-query caches are then in use: the solid must not
    be edited until it ends
    */
    static bool isQueryingSolid(const PolyhedralBoundedSolid* solid);

    // The steps of a rendering, shared with `ParallelHiddenLineRenderer`
    // (Java package methods)

    /**
    Prepares a rendering: builds the edge cache and the contour cache of the
    given bodies as seen by the given camera, and the projection of the
    camera.
    @param inSimpleBodyArray bodies to draw; those whose geometry is not a
    volume exported to a boundary representation are left out
    @param inCamera camera of the view; the generation keeps it, so it must
    stay unchanged while the generation is used
    @param collectDiagnostics true to collect the dump of each edge
    @param outGeneration the generation to prepare (a new one)
    */
    static void prepareGeneration(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        bool collectDiagnostics,
        _AppelRenderGeneration& outGeneration);

    /**
    Snapshots each solid's face planes and tolerance once (a solid shared by
    several bodies is prepared once), waiting while another rendering
    queries any of them.
    @param generation prepared rendering
    @param owner the rendering that takes the caches
    @param outQuerySolids the solids whose caches were begun, for
    `endVisibilityQueries`
    */
    static void beginVisibilityQueries(
        _AppelRenderGeneration& generation,
        const void* owner,
        java::ArrayList<PolyhedralBoundedSolid*>& outQuerySolids);

    /**
    Releases the caches taken by `beginVisibilityQueries`; nobody may be
    querying the solids any more.
    */
    static void endVisibilityQueries(
        java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
        const void* owner);

    /**
    Processes the edges of a prepared rendering whose ordinals are in
    [`firstEdge`, `endEdge`), in order, reporting their segments (and
    diagnostics) in `output`. It only reads the generation and the solids,
    so disjoint ranges can be processed at the same time by several threads,
    each one with its own output.
    */
    static void processEdgeRange(
        _AppelRenderGeneration& generation,
        int firstEdge,
        int endEdge,
        _AppelEdgeOutput& output);

    /**
    Processes the free lines (see `executeAppelAlgorithm`) of a prepared
    rendering, on the calling thread.
    */
    static void processFreeLineSets(
        _AppelRenderGeneration& generation,
        const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets);

private:
    static void runAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        bool collectDiagnostics,
        AppelAlgorithmDump& outDump,
        const java::ArrayList<Calligraphic3DBuffer*>* inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSets);
};

#endif
