//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisibility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,          =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

const int CameraControlGizmo2DPainter::COMPASS_SLICES =
    CameraControlGizmo::COMPASS_SLICES;
const int CameraControlGizmo2DPainter::BASE_LABEL_FONT_SIZE;
const double CameraControlGizmo2DPainter::MIN_LABEL_VISIBILITY = 0.3;

CameraControlGizmo2DPainter::CameraControlGizmo2DPainter()
{
    cachedGizmoRef = nullptr;
    hasCachedRotation = false;
    cachedSize = -1;
    contourLines = new Calligraphic2DBuffer();
    visibleLines = new Calligraphic2DBuffer();
}

CameraControlGizmo2DPainter::~CameraControlGizmo2DPainter()
{
    clearBreps();
    delete contourLines;
    delete visibleLines;
}

void
CameraControlGizmo2DPainter::reset()
{
    cachedGizmoRef = nullptr;
    hasCachedRotation = false;
    clearBreps();
}

void
CameraControlGizmo2DPainter::paint(Gizmo2DDrawList* listRef,
    CameraControlGizmo* gizmoRef, const ViewportElementScaler* scalerRef)
{
    if ( !gizmoRef->isVisible() ) {
        return;
    }
    prepareBreps(gizmoRef);
    updateHiddenLines(gizmoRef);

    /// BORROW: result of `CameraControlGizmo::getHudCamera`; valid in this function; never deleted
    /// here.
    Camera* hudRef = gizmoRef->getHudCamera();
    Matrix4x4d projection = hudRef->calculateProjectionMatrix();
    Vector3Dd viewDirection = hudRef->getFront();
    double opacity = gizmoRef->getOpacity();

    //- Faces, depth sorted ------------------------------------------
    for ( int r = 0; r < CameraControlGizmo::NUMBER_OF_PARTS; r++ ) {
        ColorRgb color = gizmoRef->getPartColor(r);
        if ( r == CameraControlGizmo::COMPASS_REGION ) {
            addCompassFaces(listRef, gizmoRef, projection, viewDirection, color,
                opacity);
        }
        else {
            addBrepFaces(listRef, gizmoRef, brepParts.get(r), projection,
                viewDirection, color, opacity);
        }
    }

    //- Visible lines from the hidden line removal --------------------
    double lineWidth = scalerRef != nullptr ? scalerRef->scaleLength(1.0) : 1.0;
    ColorRgb lineColor = gizmoRef->getLineColor();
    addLines(listRef, gizmoRef, visibleLines, lineColor, lineWidth);
    addLines(listRef, gizmoRef, contourLines, lineColor, 1.5 * lineWidth);

    paintLabels(listRef, gizmoRef, scalerRef);
}

void CameraControlGizmo2DPainter::paintLabels(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const ViewportElementScaler* scalerRef)
{
    if ( listRef == nullptr || gizmoRef == nullptr || !gizmoRef->isVisible() ) {
        return;
    }
    int fontSize = scalerRef != nullptr ?
        scalerRef->scaleSize(BASE_LABEL_FONT_SIZE) : BASE_LABEL_FONT_SIZE;
    int faces[6];
    gizmoRef->getFaceRegions(faces);
    for ( int i = 0; i < 6; i++ ) {
        int face = faces[i];
        if ( gizmoRef->faceVisibility(face) < MIN_LABEL_VISIBILITY ) {
            continue;
        }
        double p[2];
        gizmoRef->projectToViewport(gizmoRef->getFaceLabelPosition(face), p);
        listRef->addOverlayLabel(p[0], p[1], gizmoRef->getFaceLabel(face),
            gizmoRef->getLabelColor(), fontSize,
            Gizmo2DDrawList::Alignment::CENTER);
    }
}

//= Caches ================================================================

void
CameraControlGizmo2DPainter::clearBreps()
{
    for ( long i = 0; i < brepParts.size(); i++ ) {
        delete brepParts.get(i);
    }
    brepParts.clear();
}

void
CameraControlGizmo2DPainter::prepareBreps(CameraControlGizmo* gizmoRef)
{
    if ( cachedGizmoRef == gizmoRef ) {
        return;
    }
    cachedGizmoRef = gizmoRef;
    hasCachedRotation = false;
    clearBreps();
    for ( int p = 0; p < CameraControlGizmo::NUMBER_OF_PARTS; p++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        SimpleBody* partRef = gizmoRef->getParts().get(p);
        /// OWN: new solid; ownership passes to the new body, which deletes it.
        PolyhedralBoundedSolid* brep =
            gizmoRef->exportPartToPolyhedralBoundedSolid(p);
        /// OWN: handed to list `brepParts`.
        SimpleBody* body = new SimpleBody();
        body->setGeometry(brep);
        body->setPosition(partRef->getPosition());
        body->setRotation(Matrix4x4d());
        body->setRotationInverse(Matrix4x4d());
        body->setScale(Vector3Dd(1, 1, 1));
        // C++ port: a copy, as the gizmo replaces the materials of its parts
        body->setMaterial(new SimpleMaterial(*partRef->getMaterial()));
        brepParts.add(body);
    }
}

void
CameraControlGizmo2DPainter::updateHiddenLines(CameraControlGizmo* gizmoRef)
{
    /// BORROW: result of `CameraControlGizmo::getHudCamera`; valid in this function; never deleted
    /// here.
    Camera* hudRef = gizmoRef->getHudCamera();
    Matrix4x4d rotation = hudRef->getRotation();

    if ( hasCachedRotation && cachedSize == gizmoRef->getSizeInPixels() &&
         cachedRotation.epsilonEquals(rotation, 1e-9) ) {
        return;
    }
    hasCachedRotation = true;
    cachedRotation = rotation;
    cachedSize = gizmoRef->getSizeInPixels();
    delete contourLines;
    delete visibleLines;
    contourLines = new Calligraphic2DBuffer();
    visibleLines = new Calligraphic2DBuffer();
    Calligraphic2DBuffer hiddenLines;

    HiddenLineRenderer::executeAppelAlgorithm(brepParts, hudRef, contourLines,
        visibleLines, &hiddenLines);
}

//= Primitives ============================================================

void
CameraControlGizmo2DPainter::addLines(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const Calligraphic2DBuffer* linesRef,
    const ColorRgb& color, double width)
{
    double size = gizmoRef->getSizeInPixels();

    for ( int i = 0; i < linesRef->getNumLines(); i++ ) {
        double x0;
        double y0;
        double x1;
        double y1;
        if ( !linesRef->get2DLine(i, x0, y0, x1, y1) ) {
            continue;
        }
        listRef->addOverlayLine(
            gizmoRef->getHudX() + (x0 + 1.0) / 2.0 * size,
            gizmoRef->getHudY() + (1.0 - y0) / 2.0 * size,
            gizmoRef->getHudX() + (x1 + 1.0) / 2.0 * size,
            gizmoRef->getHudY() + (1.0 - y1) / 2.0 * size,
            color, width);
    }
}

double
CameraControlGizmo2DPainter::lambert(const Vector3Dd& normal,
    const Vector3Dd& viewDirection)
{
    double c = -normal.normalized().dotProduct(viewDirection.normalized());
    return 0.65 + 0.35 * java::Math::max(0.0, c);
}

void
CameraControlGizmo2DPainter::addPolygon(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const Matrix4x4d& projection,
    const Vector3Dd& viewDirection, const java::ArrayList<Vector3Dd>& vertices,
    const Vector3Dd& normal, const ColorRgb& color, double opacity)
{
    if ( normal.dotProduct(viewDirection) >= 0.0 ) {
        return;
    }
    long n = vertices.size();
    java::ArrayList<double> x;
    java::ArrayList<double> y;
    double depth = 0;
    double size = gizmoRef->getSizeInPixels();

    for ( long i = 0; i < n; i++ ) {
        Vector4Dd ndc = projection.multiply(Vector4Dd(vertices.get(i))).dividedByW();
        x.add(gizmoRef->getHudX() + (ndc.x() + 1.0) / 2.0 * size);
        y.add(gizmoRef->getHudY() + (1.0 - ndc.y()) / 2.0 * size);
        depth += ndc.z();
    }
    listRef->addPolygon(x, y, depth / n,
        color.multiply(lambert(normal, viewDirection)), opacity);
}

void
CameraControlGizmo2DPainter::addBrepFaces(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, SimpleBody* bodyRef,
    const Matrix4x4d& projection, const Vector3Dd& viewDirection,
    const ColorRgb& color, double opacity)
{
    /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
    PolyhedralBoundedSolid* solidRef =
        static_cast<PolyhedralBoundedSolid*>(bodyRef->getGeometry());
    Vector3Dd offset = bodyRef->getPosition();

    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( faceRef->getBoundariesList().size() != 1 ) {
            continue;
        }
        java::ArrayList<Vector3Dd> points;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef =
            faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
        do {
            points.add(heRef->getStartingVertex()->getPosition().add(offset));
            heRef = heRef->next();
        } while ( heRef != startRef );
        addPolygon(listRef, gizmoRef, projection, viewDirection, points,
            faceRef->containingPlaneNormal(), color, opacity);
    }
}

void
CameraControlGizmo2DPainter::addCompassFaces(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const Matrix4x4d& projection,
    const Vector3Dd& viewDirection, const ColorRgb& color, double opacity)
{
    /// BORROW: element of a list; valid in this function; never deleted here.
    SimpleBody* partRef = gizmoRef->getParts().get(CameraControlGizmo::COMPASS_REGION);
    /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
    Tube* tubeRef = static_cast<Tube*>(partRef->getGeometry());
    double ri = tubeRef->getInternalRadius();
    double re = tubeRef->getExternalRadius();
    double z0 = partRef->getPosition().z();
    double z1 = z0 + tubeRef->getHeight();

    for ( int i = 0; i < COMPASS_SLICES; i++ ) {
        double a0 = 2 * java::Math::PI * i / COMPASS_SLICES;
        double a1 = 2 * java::Math::PI * (i + 1) / COMPASS_SLICES;
        double c0 = java::Math::cos(a0);
        double s0 = java::Math::sin(a0);
        double c1 = java::Math::cos(a1);
        double s1 = java::Math::sin(a1);
        double cm = java::Math::cos((a0 + a1) / 2);
        double sm = java::Math::sin((a0 + a1) / 2);
        java::ArrayList<Vector3Dd> quad;

        // Caps
        quad.clear();
        quad.add(Vector3Dd(ri * c0, ri * s0, z1));
        quad.add(Vector3Dd(re * c0, re * s0, z1));
        quad.add(Vector3Dd(re * c1, re * s1, z1));
        quad.add(Vector3Dd(ri * c1, ri * s1, z1));
        addPolygon(listRef, gizmoRef, projection, viewDirection, quad,
            Vector3Dd(0, 0, 1), color, opacity);
        quad.clear();
        quad.add(Vector3Dd(ri * c0, ri * s0, z0));
        quad.add(Vector3Dd(ri * c1, ri * s1, z0));
        quad.add(Vector3Dd(re * c1, re * s1, z0));
        quad.add(Vector3Dd(re * c0, re * s0, z0));
        addPolygon(listRef, gizmoRef, projection, viewDirection, quad,
            Vector3Dd(0, 0, -1), color, opacity);
        // Walls
        quad.clear();
        quad.add(Vector3Dd(re * c0, re * s0, z0));
        quad.add(Vector3Dd(re * c1, re * s1, z0));
        quad.add(Vector3Dd(re * c1, re * s1, z1));
        quad.add(Vector3Dd(re * c0, re * s0, z1));
        addPolygon(listRef, gizmoRef, projection, viewDirection, quad,
            Vector3Dd(cm, sm, 0), color, opacity);
        quad.clear();
        quad.add(Vector3Dd(ri * c1, ri * s1, z0));
        quad.add(Vector3Dd(ri * c0, ri * s0, z0));
        quad.add(Vector3Dd(ri * c0, ri * s0, z1));
        quad.add(Vector3Dd(ri * c1, ri * s1, z1));
        addPolygon(listRef, gizmoRef, projection, viewDirection, quad,
            Vector3Dd(-cm, -sm, 0), color, opacity);
    }
}
