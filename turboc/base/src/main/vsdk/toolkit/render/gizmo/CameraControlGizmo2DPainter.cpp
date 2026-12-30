//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisibility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,          =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

#include <stddef.h>
#include <math.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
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
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

const double CameraControlGizmo2DPainter::MIN_LABEL_VISIBILITY = 0.3;

CameraControlGizmo2DPainter::CameraControlGizmo2DPainter()
{
    cachedGizmoRef = NULL;
    hasCachedRotation = FALSE;
    cachedSize = -1;
}

CameraControlGizmo2DPainter::~CameraControlGizmo2DPainter()
{
    clearBrepParts();
}

void CameraControlGizmo2DPainter::clearBrepParts()
{
    for ( long i = 0; i < brepParts.size(); i++ ) {
        delete brepParts.get(i);
    }
    brepParts.clear();
}

void CameraControlGizmo2DPainter::reset()
{
    cachedGizmoRef = NULL;
    hasCachedRotation = FALSE;
    clearBrepParts();
}

void
CameraControlGizmo2DPainter::paint(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const ViewportElementScaler* scalerRef)
{
    if ( !gizmoRef->isVisible() ) {
        return;
    }
    prepareBreps(gizmoRef);
    updateHiddenLines(gizmoRef);

    /// BORROW: result of `CameraControlGizmo::getHudCamera`; valid in this function; never deleted
    /// here.
    const Camera* hudRef = gizmoRef->getHudCamera();
    Matrix4x4d projection = hudRef->calculateProjectionMatrix();
    Vector3Dd viewDirection = hudRef->getFront();
    double opacity = gizmoRef->getOpacity();

    //- Faces, depth sorted ----------------------------------------------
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

    //- Visible lines from the hidden line removal -----------------------
    double lineWidth = scalerRef != NULL ? scalerRef->scaleLength(1.0) : 1.0;
    ColorRgb lineColor = gizmoRef->getLineColor();
    addLines(listRef, gizmoRef, visibleLines, lineColor, lineWidth);
    addLines(listRef, gizmoRef, contourLines, lineColor, 1.5 * lineWidth);

    paintLabels(listRef, gizmoRef, scalerRef);
}

void CameraControlGizmo2DPainter::paintLabels(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const ViewportElementScaler* scalerRef)
{
    if ( listRef == NULL || gizmoRef == NULL || !gizmoRef->isVisible() ) {
        return;
    }
    int fontSize = scalerRef != NULL ? scalerRef->scaleSize(BASE_LABEL_FONT_SIZE) :
        (int)BASE_LABEL_FONT_SIZE;
    ArrayList<int> faces = gizmoRef->getFaceRegions();
    for ( long i = 0; i < faces.size(); i++ ) {
        int face = faces.get(i);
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

void CameraControlGizmo2DPainter::prepareBreps(const CameraControlGizmo* gizmoRef)
{
    if ( cachedGizmoRef == gizmoRef ) {
        return;
    }
    cachedGizmoRef = gizmoRef;
    hasCachedRotation = FALSE;
    clearBrepParts();
    for ( int p = 0; p < CameraControlGizmo::NUMBER_OF_PARTS; p++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        SimpleBody* partRef = gizmoRef->getParts().get(p);
        /// OWN: new solid; ownership passes to the new body, which deletes it.
        PolyhedralBoundedSolid* brep = gizmoRef->exportPartToPolyhedralBoundedSolid(p);
        /// OWN: handed to list `brepParts`.
        SimpleBody* body = new SimpleBody();
        body->setGeometry(brep);
        body->setPosition(partRef->getPosition());
        body->setRotation(Matrix4x4d());
        body->setRotationInverse(Matrix4x4d());
        body->setScale(Vector3Dd(1, 1, 1));
        // C++ port note: a copy, as the gizmo replaces the materials of its
        // parts when its state changes
        body->setMaterial(new SimpleMaterial(*partRef->getMaterial()));
        brepParts.add(body);
    }
}

void CameraControlGizmo2DPainter::updateHiddenLines(
    const CameraControlGizmo* gizmoRef)
{
    /// BORROW: result of `CameraControlGizmo::getHudCamera`; valid in this function; never deleted
    /// here.
    const Camera* hudRef = gizmoRef->getHudCamera();
    Matrix4x4d rotation = hudRef->getRotation();

    if ( hasCachedRotation && cachedSize == gizmoRef->getSizeInPixels() &&
         cachedRotation.epsilonEquals(rotation, 1e-9) ) {
        return;
    }
    hasCachedRotation = TRUE;
    cachedRotation = rotation;
    cachedSize = gizmoRef->getSizeInPixels();
    contourLines.init();
    visibleLines.init();
    Calligraphic2DBuffer hiddenLines;

    HiddenLineRenderer::executeAppelAlgorithm(brepParts, hudRef, &contourLines,
        &visibleLines, &hiddenLines);
}

//= Primitives ============================================================

void CameraControlGizmo2DPainter::addLines(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const Calligraphic2DBuffer& lines,
    const ColorRgb& color, double width)
{
    double size = gizmoRef->getSizeInPixels();

    for ( int i = 0; i < lines.getNumLines(); i++ ) {
        /// OWN: deleted in this function.
        Vector3Dd* p0 = lines.get2DLinePoint0(i);
        /// OWN: deleted in this function.
        Vector3Dd* p1 = lines.get2DLinePoint1(i);
        listRef->addOverlayLine(
            gizmoRef->getHudX() + (p0->x() + 1.0) / 2.0 * size,
            gizmoRef->getHudY() + (1.0 - p0->y()) / 2.0 * size,
            gizmoRef->getHudX() + (p1->x() + 1.0) / 2.0 * size,
            gizmoRef->getHudY() + (1.0 - p1->y()) / 2.0 * size,
            color, width);
        delete p0;
        delete p1;
    }
}

double CameraControlGizmo2DPainter::lambert(const Vector3Dd& normal,
    const Vector3Dd& viewDirection)
{
    double c = -normal.normalized().dotProduct(viewDirection.normalized());
    return 0.65 + 0.35 * Math::max(0.0, c);
}

void CameraControlGizmo2DPainter::addPolygon(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const Matrix4x4d& projection,
    const Vector3Dd& viewDirection, const Vector3Dd* verticesRef, int n,
    const Vector3Dd& normal, const ColorRgb& color, double opacity)
{
    if ( normal.dotProduct(viewDirection) >= 0.0 ) {
        return;
    }
    ArrayList<double> x;
    ArrayList<double> y;
    double depth = 0;
    double size = gizmoRef->getSizeInPixels();

    for ( int i = 0; i < n; i++ ) {
        Vector4Dd ndc = projection.multiply(Vector4Dd(verticesRef[i])).dividedByW();
        x.add(gizmoRef->getHudX() + (ndc.x() + 1.0) / 2.0 * size);
        y.add(gizmoRef->getHudY() + (1.0 - ndc.y()) / 2.0 * size);
        depth += ndc.z();
    }
    listRef->addPolygon(x, y, depth / n,
        color.multiply(lambert(normal, viewDirection)), opacity);
}

void CameraControlGizmo2DPainter::addBrepFaces(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, SimpleBody* bodyRef,
    const Matrix4x4d& projection, const Vector3Dd& viewDirection,
    const ColorRgb& color, double opacity)
{
    /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
    PolyhedralBoundedSolid* solidRef = (PolyhedralBoundedSolid*)bodyRef->getGeometry();
    Vector3Dd offset = bodyRef->getPosition();

    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( faceRef->getBoundariesList().size() != 1 ) {
            continue;
        }
        ArrayList<Vector3Dd> points;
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
        addPolygon(listRef, gizmoRef, projection, viewDirection,
            ArrayListStorage<Vector3Dd>::data(points), (int)points.size(),
            faceRef->containingPlaneNormal(), color, opacity);
    }
}

void CameraControlGizmo2DPainter::addCompassFaces(Gizmo2DDrawList* listRef,
    const CameraControlGizmo* gizmoRef, const Matrix4x4d& projection,
    const Vector3Dd& viewDirection, const ColorRgb& color, double opacity)
{
    const int slices = CameraControlGizmo::COMPASS_SLICES;
    /// BORROW: element of a list; valid in this function; never deleted here.
    SimpleBody* partRef = gizmoRef->getParts().get(CameraControlGizmo::COMPASS_REGION);
    /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
    Tube* tubeRef = (Tube*)partRef->getGeometry();
    double ri = tubeRef->getInternalRadius();
    double re = tubeRef->getExternalRadius();
    double z0 = partRef->getPosition().z();
    double z1 = z0 + tubeRef->getHeight();

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2 * Math::PI * i / slices;
        double a1 = 2 * Math::PI * (i + 1) / slices;
        double c0 = Math::cos(a0), s0 = Math::sin(a0);
        double c1 = Math::cos(a1), s1 = Math::sin(a1);
        double cm = Math::cos((a0 + a1) / 2), sm = Math::sin((a0 + a1) / 2);
        Vector3Dd q[4];

        // Caps
        q[0] = Vector3Dd(ri * c0, ri * s0, z1);
        q[1] = Vector3Dd(re * c0, re * s0, z1);
        q[2] = Vector3Dd(re * c1, re * s1, z1);
        q[3] = Vector3Dd(ri * c1, ri * s1, z1);
        addPolygon(listRef, gizmoRef, projection, viewDirection, q, 4,
            Vector3Dd(0, 0, 1), color, opacity);
        q[0] = Vector3Dd(ri * c0, ri * s0, z0);
        q[1] = Vector3Dd(ri * c1, ri * s1, z0);
        q[2] = Vector3Dd(re * c1, re * s1, z0);
        q[3] = Vector3Dd(re * c0, re * s0, z0);
        addPolygon(listRef, gizmoRef, projection, viewDirection, q, 4,
            Vector3Dd(0, 0, -1), color, opacity);
        // Walls
        q[0] = Vector3Dd(re * c0, re * s0, z0);
        q[1] = Vector3Dd(re * c1, re * s1, z0);
        q[2] = Vector3Dd(re * c1, re * s1, z1);
        q[3] = Vector3Dd(re * c0, re * s0, z1);
        addPolygon(listRef, gizmoRef, projection, viewDirection, q, 4,
            Vector3Dd(cm, sm, 0), color, opacity);
        q[0] = Vector3Dd(ri * c1, ri * s1, z0);
        q[1] = Vector3Dd(ri * c0, ri * s0, z0);
        q[2] = Vector3Dd(ri * c0, ri * s0, z1);
        q[3] = Vector3Dd(ri * c1, ri * s1, z1);
        addPolygon(listRef, gizmoRef, projection, viewDirection, q, 4,
            Vector3Dd(-cm, -sm, 0), color, opacity);
    }
}
