//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/BoundingBoxPainter.h"
#include "vsdk/toolkit/render/CurvedArrowOverPlaneBuilder.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

constexpr double PolyhedralBoundedSolidDebugPainter::WIREFRAME_DEPTH_BIAS;
constexpr double PolyhedralBoundedSolidDebugPainter::POINTS_DEPTH_BIAS;
constexpr double PolyhedralBoundedSolidDebugPainter::HIGHLIGHT_DEPTH_BIAS;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::MARKED_EDGE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::VERTEX_POINT_SIZE;
constexpr double PolyhedralBoundedSolidDebugPainter::MARKED_VERTEX_POINT_SIZE;
constexpr double PolyhedralBoundedSolidDebugPainter::NORMAL_LINE_LENGTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::NORMAL_COLOR(1, 1, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::DEGENERATE_FACE_LINE_WIDTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::DEGENERATE_FACE_COLOR(1, 1, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::SELECTED_FACE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::FACE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_ARROW_SIZE;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_ARROW_CURVE_OFFSET;
const ColorRgb PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_COLOR(0, 0, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_LINE_WIDTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::CONTOUR_EDGE_COLOR(1, 0, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::CONTOUR_EDGE_LINE_WIDTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::VISIBLE_EDGE_COLOR(0.8, 0, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::VISIBLE_EDGE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_FACE_NORMAL_LENGTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::EDGE_FACE1_NORMAL_COLOR(1, 1, 0);
const ColorRgb PolyhedralBoundedSolidDebugPainter::EDGE_FACE2_NORMAL_COLOR(0, 1, 1);
constexpr int PolyhedralBoundedSolidDebugPainter::EDGE_SAMPLES;
const ColorRgb PolyhedralBoundedSolidDebugPainter::VISIBLE_SAMPLE_COLOR(0, 1, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::VISIBLE_SAMPLE_SIZE;
const ColorRgb PolyhedralBoundedSolidDebugPainter::HIDDEN_SAMPLE_COLOR(0, 0, 1);
constexpr double PolyhedralBoundedSolidDebugPainter::HIDDEN_SAMPLE_SIZE;

void PolyhedralBoundedSolidDebugPainter::paint(Gizmo3DDrawList* outRef,
    PolyhedralBoundedSolid* solidRef, const RendererConfiguration* qualityRef)
{
    if ( outRef == nullptr || solidRef == nullptr || qualityRef == nullptr ) {
        return;
    }
    if ( qualityRef->isWiresSet() ) {
        paintEdges(outRef, solidRef);
    }
    if ( qualityRef->isPointsSet() ) {
        paintVertices(outRef, solidRef);
    }
    if ( qualityRef->isNormalsSet() ) {
        paintVertexNormals(outRef, solidRef);
    }
    if ( qualityRef->isBoundingVolumeSet() ) {
        /// OWN: deleted in this function.
        double* minmax = solidRef->getMinMax();
        BoundingBoxPainter::paintEdges(outRef, minmax,
            qualityRef->getBoundingVolumeColor(), HIGHLIGHT_DEPTH_BIAS);
        delete[] minmax;
    }
    if ( qualityRef->isSelectionCornersSet() ) {
        /// OWN: deleted in this function.
        double* minmax = solidRef->getMinMax();
        BoundingBoxPainter::paintSelectionCorners(outRef, minmax,
            HIGHLIGHT_DEPTH_BIAS);
        delete[] minmax;
    }
    paintDegenerateFaces(outRef, solidRef);
}

void PolyhedralBoundedSolidDebugPainter::paintEdges(Gizmo3DDrawList* outRef,
    PolyhedralBoundedSolid* solidRef)
{
    for ( long i = 0; i < solidRef->getEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* edgeRef = solidRef->getEdgesList().get(i);
        if ( edgeRef->getRightHalf() == nullptr || edgeRef->getLeftHalf() == nullptr ) {
            continue;
        }
        if ( edgeRef->getRightHalf()->getStartingVertex() == nullptr ||
             edgeRef->getLeftHalf()->getStartingVertex() == nullptr ) {
            continue;
        }
        const Vector3Dd& start = edgeRef->getRightHalf()->getStartingVertex()->getPosition();
        const Vector3Dd& end = edgeRef->getLeftHalf()->getStartingVertex()->getPosition();
        const ColorRgb& c = edgeRef->getDebugColor();
        bool white = c.r() >= 1 - VSDK::EPSILON &&
            c.g() >= 1 - VSDK::EPSILON && c.b() >= 1 - VSDK::EPSILON;
        outRef->addSegment(start, end, c,
            white ? EDGE_LINE_WIDTH : MARKED_EDGE_LINE_WIDTH,
            WIREFRAME_DEPTH_BIAS);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintVertices(Gizmo3DDrawList* outRef,
    PolyhedralBoundedSolid* solidRef)
{
    for ( long i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vertexRef =
            solidRef->getVerticesList().get(i);
        const ColorRgb& c = vertexRef->getDebugColor();
        bool red = c.r() >= 1 - VSDK::EPSILON && c.g() <= VSDK::EPSILON &&
            c.b() <= VSDK::EPSILON;
        outRef->addPoint(vertexRef->getPosition(), c,
            red ? VERTEX_POINT_SIZE : MARKED_VERTEX_POINT_SIZE,
            POINTS_DEPTH_BIAS);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintVertexNormals(
    Gizmo3DDrawList* outRef, PolyhedralBoundedSolid* solidRef)
{
    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// OWN: deleted in this function.
        InfinitePlane* plane = faceRef->getContainingPlane();
        if ( plane == nullptr ) {
            continue;
        }
        Vector3Dd normal = plane->getNormal().normalized();
        delete plane;

        for ( long j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            if ( loopRef == nullptr || loopRef->getBoundaryStartHalfEdge() == nullptr ) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
            do {
                heRef = heRef->next();
                if ( heRef == nullptr ) {
                    break;
                }
                const Vector3Dd& p = heRef->getStartingVertex()->getPosition();
                outRef->addSegment(
                    p.add(normal.multiply(NORMAL_LINE_LENGTH / 100.0)),
                    p.add(normal.multiply(NORMAL_LINE_LENGTH)),
                    NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
            } while ( heRef != startRef );
        }
    }
}

bool PolyhedralBoundedSolidDebugPainter::isDrawnAsBoundaryOnly(
    _PolyhedralBoundedSolidFace* faceRef)
{
    return _PolyhedralBoundedSolidFaceValidator::isSurfaceDegenerate(faceRef);
}

void PolyhedralBoundedSolidDebugPainter::paintDegenerateFaces(
    Gizmo3DDrawList* outRef, PolyhedralBoundedSolid* solidRef)
{
    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( isDrawnAsBoundaryOnly(faceRef) ) {
            paintFaceBoundary(outRef, faceRef);
        }
    }
}

void PolyhedralBoundedSolidDebugPainter::paintFaceBoundary(
    Gizmo3DDrawList* outRef, _PolyhedralBoundedSolidFace* faceRef)
{
    if ( faceRef == nullptr ) {
        return;
    }
    for ( long j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
        if ( loopRef == nullptr || loopRef->getBoundaryStartHalfEdge() == nullptr ) {
            continue;
        }
        /// BORROW: `nextRef`, result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`;
        /// valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
            if ( nextRef == nullptr ) {
                break;
            }
            outRef->addSegment(heRef->getStartingVertex()->getPosition(),
                nextRef->getStartingVertex()->getPosition(), DEGENERATE_FACE_COLOR,
                DEGENERATE_FACE_LINE_WIDTH, HIGHLIGHT_DEPTH_BIAS);
            heRef = nextRef;
        } while ( heRef != startRef );
    }
}

ColorRgb PolyhedralBoundedSolidDebugPainter::colorForFaceIndex(int index)
{
    switch ( index % 8 ) {
      case 0: return ColorRgb(1, 0, 0);
      case 1: return ColorRgb(0, 1, 0);
      case 2: return ColorRgb(0, 0, 1);
      case 3: return ColorRgb(0, 1, 1);
      case 4: return ColorRgb(1, 0, 1);
      case 5: return ColorRgb(0.5, 0, 0);
      case 6: return ColorRgb(0, 0.5, 0);
      default: return ColorRgb(0.6, 0.5, 0.4);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintFaceBoundaries(
    Gizmo3DDrawList* outRef, PolyhedralBoundedSolid* solidRef, int faceIndex)
{
    if ( solidRef == nullptr || faceIndex < -1 ) {
        return;
    }
    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        if ( faceIndex > -1 && i != faceIndex ) {
            continue;
        }
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        double width = (i == faceIndex) ? SELECTED_FACE_LINE_WIDTH :
            FACE_LINE_WIDTH;
        ColorRgb color = colorForFaceIndex((int)i);

        for ( long j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            if ( loopRef == nullptr || loopRef->getBoundaryStartHalfEdge() == nullptr ) {
                continue;
            }
            /// BORROW: `nextRef`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
                /// function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
                if ( nextRef == nullptr ) {
                    break;
                }
                addHalfEdgeArrow(outRef, heRef, nextRef, j == 0 ? 1.0 : -1.0,
                    color, width);
                heRef = nextRef;
            } while ( heRef != startRef );
        }
    }
}

/**
Adds the arrow from the start of a half edge to the start of the next
one, curved over the plane of the half edge and the next two vertices
(or of the face, when those are aligned); a straight segment when there
is no such plane.
*/
void PolyhedralBoundedSolidDebugPainter::addHalfEdgeArrow(
    Gizmo3DDrawList* outRef, _PolyhedralBoundedSolidHalfEdge* heRef,
    _PolyhedralBoundedSolidHalfEdge* nextRef, double invert,
    const ColorRgb& color, double width)
{
    if ( heRef->getStartingVertex() == nullptr || nextRef->getStartingVertex() == nullptr ) {
        return;
    }
    Vector3Dd startPoint = heRef->getStartingVertex()->getPosition();
    Vector3Dd endPoint = nextRef->getStartingVertex()->getPosition();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* nextNextRef = nextRef->next();

    if ( nextNextRef == nullptr || nextNextRef->getStartingVertex() == nullptr ) {
        outRef->addSegment(startPoint, endPoint, color, width,
            HIGHLIGHT_DEPTH_BIAS);
        return;
    }
    Vector3Dd thirdPoint = nextNextRef->getStartingVertex()->getPosition();
    Vector3Dd a = endPoint.subtract(startPoint);
    Vector3Dd b = thirdPoint.subtract(startPoint);
    if ( a.length() <= VSDK::EPSILON || b.length() <= VSDK::EPSILON ) {
        outRef->addSegment(startPoint, endPoint, color, width,
            HIGHLIGHT_DEPTH_BIAS);
        return;
    }

    Vector3Dd planeNormal = a.normalized().crossProduct(b.normalized());
    if ( planeNormal.length() <= VSDK::EPSILON ) {
        /// OWN: deleted in this function.
        InfinitePlane* containingPlane = heRef->getParentLoop() != nullptr &&
            heRef->getParentLoop()->getParentFace() != nullptr
            ? heRef->getParentLoop()->getParentFace()->getContainingPlane()
            : nullptr;
        if ( containingPlane == nullptr ||
             containingPlane->getNormal().length() <= VSDK::EPSILON ) {
            delete containingPlane;
            outRef->addSegment(startPoint, endPoint, color, width,
                HIGHLIGHT_DEPTH_BIAS);
            return;
        }
        planeNormal = containingPlane->getNormal();
        delete containingPlane;
    }

    java::ArrayList<Vector3Dd> segments =
        CurvedArrowOverPlaneBuilder::buildSegments(startPoint, endPoint,
            planeNormal.normalized(), invert, EDGE_ARROW_SIZE,
            EDGE_ARROW_CURVE_OFFSET);

    for ( long i = 0; i + 1 < segments.size(); i += 2 ) {
        outRef->addSegment(segments.get(i), segments.get(i + 1), color, width,
            HIGHLIGHT_DEPTH_BIAS);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility(
    Gizmo3DDrawList* outRef, PolyhedralBoundedSolid* solidRef,
    const Camera* cameraRef, int edgeIndex)
{
    for ( long i = 0; edgeIndex >= -1 && i < solidRef->getEdgesList().size();
          i++ ) {
        if ( i != edgeIndex && edgeIndex > -1 ) {
            continue;
        }

        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* edgeRef = solidRef->getEdgesList().get(i);
        if ( edgeRef->getLeftHalf() == nullptr || edgeRef->getRightHalf() == nullptr ) {
            continue;
        }
        if ( edgeRef->getRightHalf()->getStartingVertex() == nullptr ||
             edgeRef->getLeftHalf()->getStartingVertex() == nullptr ) {
            continue;
        }
        Vector3Dd start = edgeRef->getRightHalf()->getStartingVertex()->getPosition();
        Vector3Dd end = edgeRef->getLeftHalf()->getStartingVertex()->getPosition();
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidFace* face1Ref =
            edgeRef->getLeftHalf()->getParentLoop()->getParentFace();
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidFace* face2Ref =
            edgeRef->getRightHalf()->getParentLoop()->getParentFace();

        ColorRgb color = VISIBLE_EDGE_COLOR;
        double width = VISIBLE_EDGE_LINE_WIDTH;
        bool visible = true;
        if ( cameraRef != nullptr ) {
            bool f1 = HiddenLineRenderer::isFaceVisibleFromCamera(face1Ref,
                cameraRef) >= 0;
            bool f2 = HiddenLineRenderer::isFaceVisibleFromCamera(face2Ref,
                cameraRef) >= 0;
            if ( !f1 && !f2 ) {
                color = HIDDEN_EDGE_COLOR;
                width = HIDDEN_EDGE_LINE_WIDTH;
                visible = false;
            }
            else if ( f1 != f2 ) {
                color = CONTOUR_EDGE_COLOR;
                width = CONTOUR_EDGE_LINE_WIDTH;
            }
        }
        outRef->addSegment(start, end, color, width, HIGHLIGHT_DEPTH_BIAS);

        if ( edgeIndex > -1 && cameraRef != nullptr ) {
            Vector3Dd middle = start.add(end).multiply(0.5);
            // C++ port note: the planes returned are owned by the caller
            Vector3Dd n1 = face1Ref->containingPlaneNormal();
            Vector3Dd n2 = face2Ref->containingPlaneNormal();
            outRef->addSegment(middle,
                middle.add(n1.multiply(EDGE_FACE_NORMAL_LENGTH)),
                EDGE_FACE1_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
            outRef->addSegment(middle,
                middle.add(n2.multiply(EDGE_FACE_NORMAL_LENGTH)),
                EDGE_FACE2_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);

            Vector3Dd d = end.subtract(start);
            double length = d.length();
            if ( visible && length > VSDK::EPSILON ) {
                d = d.normalized();
                for ( double t = VSDK::EPSILON; t < length;
                      t += (length / EDGE_SAMPLES) ) {
                    Vector3Dd p = start.add(d.multiply(t));
                    int qi = solidRef->computeQuantitativeInvisibility(
                        cameraRef->getPosition(), p);
                    if ( qi == 0 ) {
                        outRef->addPoint(p, VISIBLE_SAMPLE_COLOR,
                            VISIBLE_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                    }
                    else {
                        outRef->addPoint(p, HIDDEN_SAMPLE_COLOR,
                            HIDDEN_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                    }
                }
            }
        }
    }
}
