#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/GizmoSolidTessellator.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.h"

const double ScaleGizmo3DPainter::HANDLE_OPACITY = 0.55;
const double ScaleGizmo3DPainter::CONTOUR_DEPTH_BIAS = -0.0002;

static ArrayList<Vector3Dd> scale3DAsList(const Vector3Dd* vertices, int count)
{
    ArrayList<Vector3Dd> list;
    int i;

    for ( i = 0; i < count; i++ ) {
        list.add(vertices[i]);
    }
    return list;
}

ScaleGizmo3DPainter::ScaleGizmo3DPainter()
{
}

void ScaleGizmo3DPainter::paint(GizmoPrimitiveSink* out, ScaleGizmo* gizmo)
{
    if ( out == NULL || gizmo == NULL ) {
        return;
    }
    ArrayList<SimpleBody*>& elements = gizmo->getElements();
    long i;
    int k;
    int f;

    for ( i = 0; i < elements.size(); i++ ) {
        SimpleBody* element = elements.get(i);
        Geometry* g = element->getGeometry();
        Matrix4x4d local = GizmoSolidTessellator::localTransform(element);

        if ( g != NULL && g->instanceOf(Cone::CLASS) ) {
            Cone* cone = (Cone*)g;
            out->addStrip(GizmoSolidTessellator::buildShaftStrip(local,
                cone->getBottomRadius(), cone->getTopRadius(),
                cone->getHeight()),
                element->getMaterial()->getDiffuse(), 1.0);
        }
        else if ( g != NULL && g->instanceOf(Box::CLASS) ) {
            Box* box = (Box*)g;
            Vector3Dd faces[GizmoSolidTessellator::BOX_NUMBER_OF_FACES][4];
            GizmoSolidTessellator::buildBoxFaceStrips(local, box->getSize(),
                                                      faces);
            for ( f = 0; f < GizmoSolidTessellator::BOX_NUMBER_OF_FACES;
                  f++ ) {
                out->addStrip(scale3DAsList(faces[f], 4),
                    element->getMaterial()->getDiffuse(), 1.0);
            }
        }
    }

    ArrayList<ScaleGizmo::ContourSegment> segments =
        gizmo->buildContourSegments();
    for ( i = 0; i < segments.size(); i++ ) {
        const ScaleGizmo::ContourSegment& segment = segments.get(i);
        out->addSegment(segment.start(), segment.end(), segment.color(),
            gizmo->getLineWidth(), CONTOUR_DEPTH_BIAS);
    }

    //- Interior of the handle selected, translucent over everything ------
    for ( k = 0; k < ScaleGizmo::BAND_GROUPS_COUNT; k++ ) {
        int group = ScaleGizmo::BAND_GROUPS[k];
        if ( gizmo->isBandHighlighted(group) ) {
            Vector3Dd quad[4];
            gizmo->buildBandQuad(group, quad);
            out->addStrip(scale3DAsList(quad, 4),
                ScaleGizmo::HANDLE_FILL_COLOR, HANDLE_OPACITY);
        }
    }
    if ( gizmo->isUniformHighlighted() ) {
        out->addTriangles(gizmo->buildUniformTriangles(),
            ScaleGizmo::HANDLE_FILL_COLOR, HANDLE_OPACITY);
    }
}
