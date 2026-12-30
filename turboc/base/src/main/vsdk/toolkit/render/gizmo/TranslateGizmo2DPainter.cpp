#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.h"

// Sizes, in pixels, designed for legacy resolutions
enum {
    BASE_LABEL_FONT_SIZE = 14,
    BASE_LABEL_OFFSET_X = -3,
    BASE_LABEL_OFFSET_Y = 12
};

/// Axis colors and labels, created on first use
/// OWN: made on first use; lives until the program ends.
static ReferenceFrameGizmo* translateAxes = NULL;

static const ReferenceFrameGizmo& axes()
{
    if ( translateAxes == NULL ) {
        translateAxes = new ReferenceFrameGizmo();
    }
    return *translateAxes;
}

TranslateGizmo2DPainter::TranslateGizmo2DPainter()
{
}

void TranslateGizmo2DPainter::paint(Gizmo2DDrawList* outRef,
    TranslateGizmo* gizmoRef, const Camera* cameraRef,
    const ViewportElementScaler* scalerRef)
{
    if ( outRef == NULL || gizmoRef == NULL || cameraRef == NULL ) {
        return;
    }
    Gizmo2DProjector projector(cameraRef, outRef);
    TranslateGizmo3DPainter::paint(&projector, gizmoRef);
    paintLabels(projector, gizmoRef, scalerRef);
}

void TranslateGizmo2DPainter::paintLabels(Gizmo2DDrawList* outRef,
    TranslateGizmo* gizmoRef, const Camera* cameraRef,
    const ViewportElementScaler* scalerRef)
{
    if ( outRef == NULL || gizmoRef == NULL || cameraRef == NULL ) {
        return;
    }
    Gizmo2DProjector projector(cameraRef, outRef);
    paintLabels(projector, gizmoRef, scalerRef);
}

void TranslateGizmo2DPainter::paintLabels(Gizmo2DProjector& projector,
    TranslateGizmo* gizmoRef, const ViewportElementScaler* scalerRef)
{
    int fontSize = scalerRef->scaleSize(BASE_LABEL_FONT_SIZE);
    double offsetX = floor(scalerRef->scaleLength(BASE_LABEL_OFFSET_X) + 0.5);
    double offsetY = floor(scalerRef->scaleLength(BASE_LABEL_OFFSET_Y) + 0.5);
    ArrayList<SimpleBody*>& things = gizmoRef->getElements();
    ColorRgb highlightColor(1, 1, 0);
    int i;

    for ( i = 0; i < things.size() &&
              i < ReferenceFrameGizmo::NUMBER_OF_AXES; i++ ) {
        /// BORROW: element of `things`; valid in this function; never deleted here.
        SimpleBody* rRef = things.get(i);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* gRef = rRef->getGeometry();

        if ( gRef == NULL ) {
            continue;
        }
        double tip = 1;
        if ( gRef->instanceOf(Arrow::CLASS) ) {
            /// BORROW: `gRef`; valid in this function; never deleted here.
            Arrow* aRef = (Arrow*)gRef;
            tip = (aRef->getHeadLength() + aRef->getBaseLength()) * 1.1;
        }
        Matrix4x4d R = Matrix4x4d().translation(rRef->getPosition())
            .multiply(rRef->getRotation());
        double p[2];

        if ( projector.projectPoint(R.multiply(Vector3Dd(0, 0, tip)), p) ) {
            BOOLEAN highlighted = highlightColor.distance(
                rRef->getMaterial()->getDiffuse()) < VSDK::EPSILON;
            ColorRgb color = axes().getAxisColor(i);
            if ( highlighted ) {
                color = highlightColor;
            }

            projector.getGizmo2DDrawList()->addOverlayLabel(
                (int)p[0] + offsetX, (int)p[1] + offsetY,
                axes().getAxisLabel(i), color, fontSize,
                Gizmo2DDrawList::Alignment::LOWER_LEFT);
        }
    }
}
