#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/RuntimeException.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelBackend.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelFrame.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidConverter.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidProjection.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadViewCamera.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer.h"

typedef SketchpadSolidLineClass L;

SketchpadAppelBackend::SketchpadAppelBackend() : parallelRenderer(nullptr), milliseconds(0.0)
{
}

SketchpadAppelBackend::~SketchpadAppelBackend()
{
    delete parallelRenderer;
}

void
SketchpadAppelBackend::setNumberOfThreads(int count)
{
    delete parallelRenderer;
    parallelRenderer = nullptr;
    if ( count <= 0 ) {
        parallelRenderer = new ParallelHiddenLineRenderer();
    }
    else if ( count > 1 ) {
        parallelRenderer = new ParallelHiddenLineRenderer(count);
    }
}

int
SketchpadAppelBackend::getNumberOfThreads() const
{
    return parallelRenderer == nullptr ? 1 : parallelRenderer->getNumberOfThreads();
}

/** Parts of an edge shorter than this are nothing for the renderer */
static const double CUT_EPSILON = 1e-6;

namespace {

/** A part of an edge between two points where it goes through other solids */
class Piece {
  private:
    int place;
    double start;
    double end;
    // Weights of the frame in its ends
    double startWeight;
    double endWeight;

  public:
    Piece() : place(0), start(0.0), end(1.0), startWeight(1.0), endWeight(1.0) {}
    Piece(int inPlace, double inStart, double inEnd, double inStartWeight, double inEndWeight)
        : place(inPlace), start(inStart), end(inEnd), startWeight(inStartWeight), endWeight(inEndWeight)
    {
    }

    /** @return the place of its edge in the result */
    int getPlace() const { return place; }
    Piece turn() const { return Piece(place, end, start, endWeight, startWeight); }
    /** @return the parameter in the whole edge */
    double getParameter(double t) const
    {
        return start + (end - start) * SketchpadAppelFrame::getParameter(t, startWeight, endWeight);
    }
};

/** The bodies of a computation and, for each edge that the renderer sees, what it is */
class Bodies {
  private:
    /// OWN: deleted in the destructor.
    java::ArrayList<SimpleBody *> bodies;
    java::ArrayList<Piece> pieces;
    double reach;

    Bodies(const Bodies &);
    Bodies &operator=(const Bodies &);

    static void addCuts(const SketchpadPolyhedron &other, const Vector3Dd &start, const Vector3Dd &end,
        java::ArrayList<double> &inOutCuts);

  public:
    Bodies() : reach(0.0) {}
    ~Bodies()
    {
        for ( long i = 0; i < bodies.size(); i++ ) {
            delete bodies.get(i);
        }
    }

    java::ArrayList<SimpleBody *> &getBodies() { return bodies; }
    const java::ArrayList<Piece> &getPieces() const { return pieces; }
    /** @return the distance from the eye to the last point */
    double getReach() const { return reach; }
    bool add(const java::ArrayList<SketchpadPolyhedron> &solids, long index, const SketchpadAppelFrame &frame,
        int firstPlace, java::String &outProblem);
};

/**
Parameters where a segment can go through a face of other solid. The face is
only taken by its box: a cut too many changes nothing.
*/
void
Bodies::addCuts(const SketchpadPolyhedron &other, const Vector3Dd &start, const Vector3Dd &end,
    java::ArrayList<double> &inOutCuts)
{
    const double margin = 1e-6 * other.getScale();
    if ( !other.isNear(start, end, margin) ) {
        return;
    }
    for ( long i = 0; i < other.getFaces().size(); i++ ) {
        const double atStart = other.getDistance(static_cast<int>(i), start);
        const double atEnd = other.getDistance(static_cast<int>(i), end);
        if ( (atStart > 0.0) == (atEnd > 0.0) ) {
            continue;
        }
        const double t = atStart / (atStart - atEnd);
        const Vector3Dd p = start.add(end.subtract(start).multiply(t));
        bool inBox = t > CUT_EPSILON && t < 1.0 - CUT_EPSILON;
        const java::ArrayList<int> &loop = other.getFaces().get(i);
        for ( int axis = 0; axis < 3 && inBox; axis++ ) {
            double low = java::Double::MAX_VALUE;
            double high = -java::Double::MAX_VALUE;
            for ( long j = 0; j < loop.size(); j++ ) {
                low = java::Math::min(low, other.getPositions().get(loop.get(j)).component(axis));
                high = java::Math::max(high, other.getPositions().get(loop.get(j)).component(axis));
            }
            inBox = p.component(axis) >= low - margin && p.component(axis) <= high + margin;
        }
        if ( inBox ) {
            inOutCuts.add(t);
        }
    }
}

/**
The renderer supposes that no edge goes through a face of other solid: it would
not divide it there. So those edges are given to it already divided.
*/
bool
Bodies::add(const java::ArrayList<SketchpadPolyhedron> &solids, long index, const SketchpadAppelFrame &frame,
    int firstPlace, java::String &outProblem)
{
    const SketchpadPolyhedron &solid = solids.get(index);
    java::ArrayList<Vector3Dd> points = solid.getPositions();
    java::ArrayList<java::ArrayList<int> > faces = solid.getFaces();
    const long long base = 1LL << 31;
    java::HashMap<long long, Piece> pieceOfEdge;
    for ( long i = 0; i < solid.getEdges().size(); i++ ) {
        const SketchpadSolidEdge &edge = solid.getEdges().get(i);
        const Vector3Dd &start = solid.getStart(edge);
        const Vector3Dd &end = solid.getEnd(edge);
        java::ArrayList<double> cuts;
        for ( long j = 0; j < solids.size(); j++ ) {
            if ( j != index ) {
                addCuts(solids.get(j), start, end, cuts);
            }
        }
        cuts.sort(nullptr);
        cuts.add(1.0);
        java::ArrayList<int> added;
        int from = edge.getStart();
        double last = 0.0;
        for ( long j = 0; j < cuts.size(); j++ ) {
            const double cut = cuts.get(j);
            const bool isEnd = j == cuts.size() - 1;
            if ( !isEnd && cut - last < CUT_EPSILON ) {
                continue;
            }
            int to = edge.getEnd();
            if ( !isEnd ) {
                to = static_cast<int>(points.size());
                points.add(start.add(end.subtract(start).multiply(cut)));
                added.add(to);
            }
            pieceOfEdge.put(from * base + to, Piece(firstPlace + static_cast<int>(i), last, cut,
                frame.getWeight(points.get(from)), frame.getWeight(points.get(to))));
            from = to;
            last = cut;
        }
        for ( int side = 0; side < 2 && !added.isEmpty(); side++ ) {
            java::ArrayList<int> &loop = faces.get(side == 0 ? edge.getFace() : edge.getOtherFace());
            java::ArrayList<int> longer;
            for ( long j = 0; j < loop.size(); j++ ) {
                const int next = loop.get((j + 1) % loop.size());
                longer.add(loop.get(j));
                if ( loop.get(j) == edge.getStart() && next == edge.getEnd() ) {
                    for ( long k = 0; k < added.size(); k++ ) {
                        longer.add(added.get(k));
                    }
                }
                else if ( loop.get(j) == edge.getEnd() && next == edge.getStart() ) {
                    for ( long k = added.size() - 1; k >= 0; k-- ) {
                        longer.add(added.get(k));
                    }
                }
            }
            loop = longer;
        }
    }

    for ( long i = 0; i < points.size(); i++ ) {
        points.set(i, frame.transform(points.get(i)));
        reach = java::Math::max(reach, points.get(i).length());
    }
    /// OWN: given to its body.
    PolyhedralBoundedSolid *geometry = SketchpadSolidConverter::toBoundedSolid(points, faces, outProblem);
    if ( geometry == nullptr ) {
        return false;
    }
    /// OWN: given to `bodies`.
    SimpleBody *body = new SimpleBody();
    body->setGeometry(geometry);
    bodies.add(body);
    for ( long i = 0; i < geometry->getEdgesList().size(); i++ ) {
        /// BORROW: edge of `geometry`; never deleted here.
        const _PolyhedralBoundedSolidEdge *edgeRef = geometry->getEdgesList().get(i);
        const long from = edgeRef->getLeftHalf()->getStartingVertex()->getId() - 1;
        const long to = edgeRef->getRightHalf()->getStartingVertex()->getId() - 1;
        const Piece *pieceRef = pieceOfEdge.get(from * base + to);
        if ( pieceRef != nullptr ) {
            pieces.add(*pieceRef);
            continue;
        }
        pieceRef = pieceOfEdge.get(to * base + from);
        if ( pieceRef == nullptr ) {
            outProblem = "the solid of the renderer has other edges";
            return false;
        }
        pieces.add(pieceRef->turn());
    }
    return true;
}

}

SketchpadResult
SketchpadAppelBackend::compute(const java::ArrayList<SketchpadPolyhedron> &solids, const SketchpadView3 &view,
    java::ArrayList<SketchpadEdgeVisibility> &outEdges, bool raw)
{
    const long long begin = java::System::nanoTime();
    outEdges.clear();
    const SketchpadSolidProjection projection(view);
    const SketchpadAppelFrame frame(view, solids);
    Bodies bodies;
    for ( long i = 0; i < solids.size(); i++ ) {
        const SketchpadPolyhedron &solid = solids.get(i);
        java::String problem;
        if ( !bodies.add(solids, i, frame, static_cast<int>(outEdges.size()), problem) ) {
            outEdges.clear();
            return SketchpadResult::failure(SketchpadResult::NOT_A_SOLID, java::String("the solid ") +
                java::String::valueOf(solid.getSolidId()) + ": " + problem);
        }
        for ( long j = 0; j < solid.getEdges().size(); j++ ) {
            outEdges.add(SketchpadEdgeVisibility(static_cast<int>(i), static_cast<int>(j),
                projection.getLineClass(solid, solid.getEdges().get(j))));
        }
    }

    Camera camera;
    SketchpadViewCamera::configure(frame.getView(),
        2.0 * java::Math::max(bodies.getReach(), SketchpadAppelFrame::DISTANCE), camera);
    Calligraphic2DBuffer contour;
    Calligraphic2DBuffer visible;
    Calligraphic2DBuffer hidden;
    HiddenLineRenderer::AppelAlgorithmDump dump;
    try {
        if ( parallelRenderer != nullptr ) {
            parallelRenderer->executeAppelAlgorithmWithDiagnostics(bodies.getBodies(), &camera, &contour, &visible,
                &hidden, dump);
        }
        else {
            HiddenLineRenderer::executeAppelAlgorithmWithDiagnostics(bodies.getBodies(), &camera, &contour,
                &visible, &hidden, dump);
        }
    }
    catch ( const java::RuntimeException &problem ) {
        outEdges.clear();
        return SketchpadResult::failure(SketchpadResult::NOT_A_SOLID, problem.getMessage());
    }
    if ( dump.getEdges().size() != bodies.getPieces().size() ) {
        outEdges.clear();
        return SketchpadResult::failure(SketchpadResult::NOT_A_SOLID, "the renderer left out some edges");
    }

    for ( long i = 0; i < dump.getEdges().size(); i++ ) {
        const HiddenLineRenderer::AppelEdgeDump &source = dump.getEdges().get(i);
        const Piece &piece = bodies.getPieces().get(i);
        SketchpadEdgeVisibility &target = outEdges.get(piece.getPlace());
        if ( !raw && target.getLineClass() == L::HIDDEN ) {
            target.getHidden().add(0.0, 1.0);
            continue;
        }
        bool seen = false;
        for ( long j = 0; j < source.getSegments().size(); j++ ) {
            const HiddenLineRenderer::AppelSegmentDump &part = source.getSegments().get(j);
            if ( part.getMidpointQuantitativeInvisibility() == 0 ) {
                seen = true;
                continue;
            }
            const double from = piece.getParameter(part.getTStart());
            const double to = piece.getParameter(part.getTEnd());
            target.getHidden().add(java::Math::min(from, to), java::Math::max(from, to));
        }
        if ( raw && seen ) {
            // The renderer draws as visible, not contour, what it sees of an
            // edge whose two faces look away
            target.setLineClass(source.getEdgeType() == HiddenLineRenderer::CONTOUR_LINE ? L::CONTOUR : L::VISIBLE);
        }
    }
    milliseconds = (java::System::nanoTime() - begin) * 1e-6;
    return SketchpadResult::success();
}
