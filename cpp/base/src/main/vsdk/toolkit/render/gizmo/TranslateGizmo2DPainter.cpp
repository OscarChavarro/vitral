#include <cmath>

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

namespace {
const ColorRgb HIGHLIGHT_COLOR(1, 1, 0);
// Sizes, in pixels, designed for legacy resolutions
const int BASE_LABEL_FONT_SIZE = 14;
const int BASE_LABEL_OFFSET_X = -3;
const int BASE_LABEL_OFFSET_Y = 12;

const ReferenceFrameGizmo& axes()
{
    static const ReferenceFrameGizmo AXES;
    return AXES;
}
}

TranslateGizmo2DPainter::TranslateGizmo2DPainter()
{
}

void TranslateGizmo2DPainter::paint(Gizmo2DDrawList* outRef,
    TranslateGizmo* gizmoRef, const Camera* cameraRef,
    const ViewportElementScaler* scalerRef)
{
    if ( outRef == nullptr || gizmoRef == nullptr || cameraRef == nullptr ) {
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
    if ( outRef == nullptr || gizmoRef == nullptr || cameraRef == nullptr ) {
        return;
    }
    Gizmo2DProjector projector(cameraRef, outRef);
    paintLabels(projector, gizmoRef, scalerRef);
}

void TranslateGizmo2DPainter::paintLabels(Gizmo2DProjector& projector,
    TranslateGizmo* gizmoRef, const ViewportElementScaler* scalerRef)
{
    int fontSize = scalerRef->scaleSize(BASE_LABEL_FONT_SIZE);
    double offsetX = std::floor(scalerRef->scaleLength(BASE_LABEL_OFFSET_X) + 0.5);
    double offsetY = std::floor(scalerRef->scaleLength(BASE_LABEL_OFFSET_Y) + 0.5);
    java::ArrayList<SimpleBody*>& things = gizmoRef->getElements();

    for ( int i = 0; i < things.size() &&
              i < ReferenceFrameGizmo::NUMBER_OF_AXES; i++ ) {
        /// BORROW: element of `things`; valid in this function; never deleted here.
        SimpleBody* rRef = things.get(i);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* gRef = rRef->getGeometry();

        if ( gRef == nullptr ) {
            continue;
        }
        double tip = 1;
        /// BORROW: `gRef`; valid in this function; never deleted here.
        Arrow* aRef = dynamic_cast<Arrow*>(gRef);
        if ( aRef != nullptr ) {
            tip = (aRef->getHeadLength() + aRef->getBaseLength()) * 1.1;
        }
        Matrix4x4d R = Matrix4x4d().translation(rRef->getPosition())
            .multiply(rRef->getRotation());
        double p[2];

        if ( projector.projectPoint(R.multiply(Vector3Dd(0, 0, tip)), p) ) {
            bool highlighted = HIGHLIGHT_COLOR.distance(
                rRef->getMaterial()->getDiffuse()) < VSDK::EPSILON;
            ColorRgb color = axes().getAxisColor(i);
            if ( highlighted ) {
                color = HIGHLIGHT_COLOR;
            }

            projector.getGizmo2DDrawList()->addOverlayLabel(
                (int)p[0] + offsetX, (int)p[1] + offsetY,
                axes().getAxisLabel(i), color, fontSize,
                Gizmo2DDrawList::Alignment::LOWER_LEFT);
        }
    }
}
