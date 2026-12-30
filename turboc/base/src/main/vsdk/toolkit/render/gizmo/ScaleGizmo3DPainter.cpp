#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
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

/// BORROW: `verticesRef`: valid during the call; never deleted here.
static ArrayList<Vector3Dd> scale3DAsList(const Vector3Dd* verticesRef, int count)
{
    ArrayList<Vector3Dd> list;
    int i;

    for ( i = 0; i < count; i++ ) {
        list.add(verticesRef[i]);
    }
    return list;
}

ScaleGizmo3DPainter::ScaleGizmo3DPainter()
{
}

void ScaleGizmo3DPainter::paint(GizmoPrimitiveSink* outRef, ScaleGizmo* gizmoRef)
{
    if ( outRef == NULL || gizmoRef == NULL ) {
        return;
    }
    ArrayList<SimpleBody*>& elements = gizmoRef->getElements();
    long i;
    int k;
    int f;

    for ( i = 0; i < elements.size(); i++ ) {
        /// BORROW: element of `elements`; valid in this function; never deleted here.
        SimpleBody* elementRef = elements.get(i);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* gRef = elementRef->getGeometry();
        Matrix4x4d local = GizmoSolidTessellator::localTransform(elementRef);

        if ( gRef != NULL && gRef->instanceOf(Cone::CLASS) ) {
            /// BORROW: `gRef`; valid in this function; never deleted here.
            Cone* coneRef = (Cone*)gRef;
            outRef->addStrip(GizmoSolidTessellator::buildShaftStrip(local,
                coneRef->getBottomRadius(), coneRef->getTopRadius(),
                coneRef->getHeight()),
                elementRef->getMaterial()->getDiffuse(), 1.0);
        }
        else if ( gRef != NULL && gRef->instanceOf(Box::CLASS) ) {
            /// BORROW: `gRef`; valid in this function; never deleted here.
            Box* boxRef = (Box*)gRef;
            Vector3Dd faces[GizmoSolidTessellator::BOX_NUMBER_OF_FACES][4];
            GizmoSolidTessellator::buildBoxFaceStrips(local, boxRef->getSize(),
                                                      faces);
            for ( f = 0; f < GizmoSolidTessellator::BOX_NUMBER_OF_FACES;
                  f++ ) {
                outRef->addStrip(scale3DAsList(faces[f], 4),
                    elementRef->getMaterial()->getDiffuse(), 1.0);
            }
        }
    }

    ArrayList<ScaleGizmo::ContourSegment> segments =
        gizmoRef->buildContourSegments();
    for ( i = 0; i < segments.size(); i++ ) {
        const ScaleGizmo::ContourSegment& segment = segments.get(i);
        outRef->addSegment(segment.start(), segment.end(), segment.color(),
            gizmoRef->getLineWidth(), CONTOUR_DEPTH_BIAS);
    }

    //- Interior of the handle selected, translucent over everything ------
    for ( k = 0; k < ScaleGizmo::BAND_GROUPS_COUNT; k++ ) {
        int group = ScaleGizmo::BAND_GROUPS[k];
        if ( gizmoRef->isBandHighlighted(group) ) {
            Vector3Dd quad[4];
            gizmoRef->buildBandQuad(group, quad);
            outRef->addStrip(scale3DAsList(quad, 4),
                ScaleGizmo::HANDLE_FILL_COLOR, HANDLE_OPACITY);
        }
    }
    if ( gizmoRef->isUniformHighlighted() ) {
        outRef->addTriangles(gizmoRef->buildUniformTriangles(),
            ScaleGizmo::HANDLE_FILL_COLOR, HANDLE_OPACITY);
    }
}
