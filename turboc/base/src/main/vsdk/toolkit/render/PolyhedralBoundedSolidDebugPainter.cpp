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

const double PolyhedralBoundedSolidDebugPainter::WIREFRAME_DEPTH_BIAS = -1.0e-4;
const double PolyhedralBoundedSolidDebugPainter::POINTS_DEPTH_BIAS = -2.0e-4;
const double PolyhedralBoundedSolidDebugPainter::HIGHLIGHT_DEPTH_BIAS = -3.0e-4;
const double PolyhedralBoundedSolidDebugPainter::EDGE_LINE_WIDTH = 1.0;
const double PolyhedralBoundedSolidDebugPainter::MARKED_EDGE_LINE_WIDTH = 6.0;
const double PolyhedralBoundedSolidDebugPainter::VERTEX_POINT_SIZE = 5.0;
const double PolyhedralBoundedSolidDebugPainter::MARKED_VERTEX_POINT_SIZE = 15.0;
const double PolyhedralBoundedSolidDebugPainter::NORMAL_LINE_LENGTH = 0.2;
const ColorRgb PolyhedralBoundedSolidDebugPainter::NORMAL_COLOR(1, 1, 0);
const double PolyhedralBoundedSolidDebugPainter::DEGENERATE_FACE_LINE_WIDTH = 5.0;
const ColorRgb PolyhedralBoundedSolidDebugPainter::DEGENERATE_FACE_COLOR(1, 1, 0);
const double PolyhedralBoundedSolidDebugPainter::SELECTED_FACE_LINE_WIDTH = 2.0;
const double PolyhedralBoundedSolidDebugPainter::FACE_LINE_WIDTH = 1.0;
const double PolyhedralBoundedSolidDebugPainter::EDGE_ARROW_SIZE = 0.5;
const double PolyhedralBoundedSolidDebugPainter::EDGE_ARROW_CURVE_OFFSET = 0.1;
const ColorRgb PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_COLOR(0, 0, 0);
const double PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_LINE_WIDTH = 1.0;
const ColorRgb PolyhedralBoundedSolidDebugPainter::CONTOUR_EDGE_COLOR(1, 0, 0);
const double PolyhedralBoundedSolidDebugPainter::CONTOUR_EDGE_LINE_WIDTH = 4.0;
const ColorRgb PolyhedralBoundedSolidDebugPainter::VISIBLE_EDGE_COLOR(0.8, 0, 0);
const double PolyhedralBoundedSolidDebugPainter::VISIBLE_EDGE_LINE_WIDTH = 2.0;
const double PolyhedralBoundedSolidDebugPainter::EDGE_FACE_NORMAL_LENGTH = 0.1;
const ColorRgb PolyhedralBoundedSolidDebugPainter::EDGE_FACE1_NORMAL_COLOR(1, 1, 0);
const ColorRgb PolyhedralBoundedSolidDebugPainter::EDGE_FACE2_NORMAL_COLOR(0, 1, 1);
const ColorRgb PolyhedralBoundedSolidDebugPainter::VISIBLE_SAMPLE_COLOR(0, 1, 0);
const double PolyhedralBoundedSolidDebugPainter::VISIBLE_SAMPLE_SIZE = 4.0;
const ColorRgb PolyhedralBoundedSolidDebugPainter::HIDDEN_SAMPLE_COLOR(0, 0, 1);
const double PolyhedralBoundedSolidDebugPainter::HIDDEN_SAMPLE_SIZE = 2.0;

void PolyhedralBoundedSolidDebugPainter::paint(Gizmo3DDrawList* outRef,
    PolyhedralBoundedSolid* solidRef, const RendererConfiguration* qualityRef)
{
    if ( outRef == NULL || solidRef == NULL || qualityRef == NULL ) {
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
        if ( edgeRef->getRightHalf() == NULL || edgeRef->getLeftHalf() == NULL ) {
            continue;
        }
        if ( edgeRef->getRightHalf()->getStartingVertex() == NULL ||
             edgeRef->getLeftHalf()->getStartingVertex() == NULL ) {
            continue;
        }
        const Vector3Dd& start = edgeRef->getRightHalf()->getStartingVertex()->getPosition();
        const Vector3Dd& end = edgeRef->getLeftHalf()->getStartingVertex()->getPosition();
        const ColorRgb& c = edgeRef->getDebugColor();
        BOOLEAN white = c.r() >= 1 - VSDK::EPSILON &&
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
        BOOLEAN red = c.r() >= 1 - VSDK::EPSILON && c.g() <= VSDK::EPSILON &&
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
        if ( plane == NULL ) {
            continue;
        }
        Vector3Dd normal = plane->getNormal().normalized();
        delete plane;

        for ( long j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            if ( loopRef == NULL || loopRef->getBoundaryStartHalfEdge() == NULL ) {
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
                if ( heRef == NULL ) {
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

BOOLEAN PolyhedralBoundedSolidDebugPainter::isDrawnAsBoundaryOnly(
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
    if ( faceRef == NULL ) {
        return;
    }
    for ( long j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
        if ( loopRef == NULL || loopRef->getBoundaryStartHalfEdge() == NULL ) {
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
            if ( nextRef == NULL ) {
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
    if ( solidRef == NULL || faceIndex < -1 ) {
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
            if ( loopRef == NULL || loopRef->getBoundaryStartHalfEdge() == NULL ) {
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
                if ( nextRef == NULL ) {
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
    if ( heRef->getStartingVertex() == NULL || nextRef->getStartingVertex() == NULL ) {
        return;
    }
    Vector3Dd startPoint = heRef->getStartingVertex()->getPosition();
    Vector3Dd endPoint = nextRef->getStartingVertex()->getPosition();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* nextNextRef = nextRef->next();

    if ( nextNextRef == NULL || nextNextRef->getStartingVertex() == NULL ) {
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
        InfinitePlane* containingPlane = heRef->getParentLoop() != NULL &&
            heRef->getParentLoop()->getParentFace() != NULL
            ? heRef->getParentLoop()->getParentFace()->getContainingPlane()
            : (InfinitePlane *)NULL;
        if ( containingPlane == NULL ||
             containingPlane->getNormal().length() <= VSDK::EPSILON ) {
            delete containingPlane;
            outRef->addSegment(startPoint, endPoint, color, width,
                HIGHLIGHT_DEPTH_BIAS);
            return;
        }
        planeNormal = containingPlane->getNormal();
        delete containingPlane;
    }

    ArrayList<Vector3Dd> segments =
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
        if ( edgeRef->getLeftHalf() == NULL || edgeRef->getRightHalf() == NULL ) {
            continue;
        }
        if ( edgeRef->getRightHalf()->getStartingVertex() == NULL ||
             edgeRef->getLeftHalf()->getStartingVertex() == NULL ) {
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
        BOOLEAN visible = TRUE;
        if ( cameraRef != NULL ) {
            BOOLEAN f1 = HiddenLineRenderer::isFaceVisibleFromCamera(face1Ref,
                cameraRef) >= 0;
            BOOLEAN f2 = HiddenLineRenderer::isFaceVisibleFromCamera(face2Ref,
                cameraRef) >= 0;
            if ( !f1 && !f2 ) {
                color = HIDDEN_EDGE_COLOR;
                width = HIDDEN_EDGE_LINE_WIDTH;
                visible = FALSE;
            }
            else if ( f1 != f2 ) {
                color = CONTOUR_EDGE_COLOR;
                width = CONTOUR_EDGE_LINE_WIDTH;
            }
        }
        outRef->addSegment(start, end, color, width, HIGHLIGHT_DEPTH_BIAS);

        if ( edgeIndex > -1 && cameraRef != NULL ) {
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
