#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.h"

ScaleGizmo2DPainter::ScaleGizmo2DPainter()
{
}

void ScaleGizmo2DPainter::paint(Gizmo2DDrawList* out, ScaleGizmo* gizmo,
                                const Camera* camera)
{
    if ( out == NULL || gizmo == NULL || camera == NULL ) {
        return;
    }
    Gizmo2DProjector projector(camera, out);
    ScaleGizmo3DPainter::paint(&projector, gizmo);
}
