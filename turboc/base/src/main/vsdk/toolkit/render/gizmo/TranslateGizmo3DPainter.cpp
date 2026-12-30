#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/GizmoSolidTessellator.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmoLineSegment.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.h"

const double TranslateGizmo3DPainter::CONE_BASE_SHADE = 0.5;

/// BORROW: `verticesRef`: valid during the call; never deleted here.
static ArrayList<Vector3Dd> translate3DAsList(const Vector3Dd* verticesRef, int count)
{
    ArrayList<Vector3Dd> list;
    int i;

    for ( i = 0; i < count; i++ ) {
        list.add(verticesRef[i]);
    }
    return list;
}

TranslateGizmo3DPainter::TranslateGizmo3DPainter()
{
}

void TranslateGizmo3DPainter::paint(GizmoPrimitiveSink* outRef,
                                    TranslateGizmo* gizmoRef)
{
    if ( outRef == NULL || gizmoRef == NULL ) {
        return;
    }
    ArrayList<SimpleBody*>& elements = gizmoRef->getElements3dsmax();
    long i;

    //- Opaque elements ---------------------------------------------------
    ArrayList<TranslateGizmoLineSegment> segments =
        gizmoRef->getLineSegments();
    for ( i = 0; i < segments.size(); i++ ) {
        Vector3Dd strip[4];

        if ( gizmoRef->buildLineStrip(segments.get(i), strip) ) {
            outRef->addStrip(translate3DAsList(strip, 4),
                          segments.get(i).color(), 1.0);
        }
    }
    for ( i = 0; i < elements.size(); i++ ) {
        /// BORROW: element of `elements`; valid in this function; never deleted here.
        SimpleBody* elementRef = elements.get(i);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* gRef = elementRef->getGeometry();

        if ( gRef != NULL && gRef->instanceOf(Cone::CLASS) ) {
            addCone(outRef, elementRef, (Cone*)gRef);
        }
    }

    //- Translucent elements ----------------------------------------------
    for ( i = 0; i < elements.size(); i++ ) {
        /// BORROW: element of `elements`; valid in this function; never deleted here.
        SimpleBody* elementRef = elements.get(i);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* gRef = elementRef->getGeometry();

        if ( gRef != NULL && gRef->instanceOf(Box::CLASS) ) {
            /// BORROW: `gRef`; valid in this function; never deleted here.
            Box* boxRef = (Box*)gRef;
            outRef->addStrip(GizmoSolidTessellator::buildPlaneQuad(
                GizmoSolidTessellator::localTransform(elementRef),
                boxRef->getSize().x(), boxRef->getSize().y()),
                elementRef->getMaterial()->getDiffuse(),
                elementRef->getMaterial()->getOpacity());
        }
    }
}

void TranslateGizmo3DPainter::addCone(GizmoPrimitiveSink* outRef,
    const SimpleBody* elementRef, const Cone* coneRef)
{
    double radius = coneRef->getBottomRadius();
    ColorRgb c = elementRef->getMaterial()->getDiffuse();
    Matrix4x4d local = GizmoSolidTessellator::localTransform(elementRef);
    ColorRgb dark(c.r()*CONE_BASE_SHADE, c.g()*CONE_BASE_SHADE,
                  c.b()*CONE_BASE_SHADE);
    ArrayList<Vector3Dd> baseFan =
        GizmoSolidTessellator::buildConeBaseFan(local, radius);
    ArrayList<Vector3Dd> perimeter;

    for ( long i = 1; i < baseFan.size(); i++ ) {
        perimeter.add(baseFan.get(i));
    }
    outRef->addFanTriangles(GizmoSolidTessellator::buildConeSideFan(
        local, radius, coneRef->getHeight()), c, 1.0);
    outRef->addPolygon(perimeter, dark, 1.0);
}
