#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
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

static ArrayList<Vector3Dd> translate3DAsList(const Vector3Dd* vertices, int count)
{
    ArrayList<Vector3Dd> list;
    int i;

    for ( i = 0; i < count; i++ ) {
        list.add(vertices[i]);
    }
    return list;
}

TranslateGizmo3DPainter::TranslateGizmo3DPainter()
{
}

void TranslateGizmo3DPainter::paint(GizmoPrimitiveSink* out,
                                    TranslateGizmo* gizmo)
{
    if ( out == NULL || gizmo == NULL ) {
        return;
    }
    ArrayList<SimpleBody*>& elements = gizmo->getElements3dsmax();
    long i;

    //- Opaque elements ---------------------------------------------------
    ArrayList<TranslateGizmoLineSegment> segments =
        gizmo->getLineSegments();
    for ( i = 0; i < segments.size(); i++ ) {
        Vector3Dd strip[4];

        if ( gizmo->buildLineStrip(segments.get(i), strip) ) {
            out->addStrip(translate3DAsList(strip, 4),
                          segments.get(i).color(), 1.0);
        }
    }
    for ( i = 0; i < elements.size(); i++ ) {
        SimpleBody* element = elements.get(i);
        Geometry* g = element->getGeometry();

        if ( g != NULL && g->instanceOf(Cone::CLASS) ) {
            addCone(out, element, (Cone*)g);
        }
    }

    //- Translucent elements ----------------------------------------------
    for ( i = 0; i < elements.size(); i++ ) {
        SimpleBody* element = elements.get(i);
        Geometry* g = element->getGeometry();

        if ( g != NULL && g->instanceOf(Box::CLASS) ) {
            Box* box = (Box*)g;
            out->addStrip(GizmoSolidTessellator::buildPlaneQuad(
                GizmoSolidTessellator::localTransform(element),
                box->getSize().x(), box->getSize().y()),
                element->getMaterial()->getDiffuse(),
                element->getMaterial()->getOpacity());
        }
    }
}

void TranslateGizmo3DPainter::addCone(GizmoPrimitiveSink* out,
    const SimpleBody* element, const Cone* cone)
{
    double radius = cone->getBottomRadius();
    ColorRgb c = element->getMaterial()->getDiffuse();
    Matrix4x4d local = GizmoSolidTessellator::localTransform(element);
    ColorRgb dark(c.r()*CONE_BASE_SHADE, c.g()*CONE_BASE_SHADE,
                  c.b()*CONE_BASE_SHADE);
    ArrayList<Vector3Dd> baseFan =
        GizmoSolidTessellator::buildConeBaseFan(local, radius);
    ArrayList<Vector3Dd> perimeter;

    for ( long i = 1; i < baseFan.size(); i++ ) {
        perimeter.add(baseFan.get(i));
    }
    out->addFanTriangles(GizmoSolidTessellator::buildConeSideFan(
        local, radius, cone->getHeight()), c, 1.0);
    out->addPolygon(perimeter, dark, 1.0);
}
