#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/CameraVolumePainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb CameraVolumePainter::ORIGIN_COLOR(1.0, 0.5, 0.5);
const ColorRgb CameraVolumePainter::FRUSTUM_COLOR(0.0, 1.0, 1.0);
const double CameraVolumePainter::ORIGIN_LINE_WIDTH = 1.0;
const double CameraVolumePainter::FRUSTUM_LINE_WIDTH = 2.0;
const double CameraVolumePainter::ORIGIN_SIZE = 0.1;

void CameraVolumePainter::paint(GizmoPrimitiveSink* outRef, const Camera* camRef)
{
    if ( outRef == NULL || camRef == NULL ) {
        return;
    }
    double npd = camRef->getNearPlaneDistance();
    double fpd = camRef->getFarPlaneDistance();
    double xn;
    double yn;
    double xf;
    double yf;

    if ( camRef->getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        yn = 2 * npd * Math::tan(Math::toRadians(camRef->getFov()) / 2);
        xn = yn * (camRef->getViewportXSize() / camRef->getViewportYSize());
    }
    else {
        if ( camRef->getViewportXSize() > camRef->getViewportYSize() ) {
            xn = 1;
            yn = camRef->getViewportYSize() / camRef->getViewportXSize();
        }
        else {
            xn = camRef->getViewportXSize() / camRef->getViewportYSize();
            yn = 1;
        }
    }

    xf = xn;
    yf = yn;
    if ( camRef->getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        yf = 2 * fpd * Math::tan(Math::toRadians(camRef->getFov()) / 2);
        xf = yf * (camRef->getViewportXSize() / camRef->getViewportYSize());
    }

    double delta = ORIGIN_SIZE;
    double w = ORIGIN_LINE_WIDTH;
    addLine(outRef, 0, 0, 0, delta, 0, 0, ORIGIN_COLOR, w);
    addLine(outRef, 0, -delta, 0, 0, delta, 0, ORIGIN_COLOR, w);
    addLine(outRef, 0, 0, -delta, 0, 0, delta, ORIGIN_COLOR, w);

    addPlane(outRef, npd, xn, yn);
    addPlane(outRef, fpd, xf, yf);

    w = FRUSTUM_LINE_WIDTH;
    addLine(outRef, npd, -xn/2, -yn/2, fpd, -xf/2, -yf/2, FRUSTUM_COLOR, w);
    addLine(outRef, npd, xn/2, -yn/2, fpd, xf/2, -yf/2, FRUSTUM_COLOR, w);
    addLine(outRef, npd, xn/2, yn/2, fpd, xf/2, yf/2, FRUSTUM_COLOR, w);
    addLine(outRef, npd, -xn/2, yn/2, fpd, -xf/2, yf/2, FRUSTUM_COLOR, w);
}

/**
Adds the frame of a plane of the volume, with the cross at its center and
the arrow pointing up.
*/
void CameraVolumePainter::addPlane(GizmoPrimitiveSink* outRef, double x,
                                   double w, double h)
{
    double lw = FRUSTUM_LINE_WIDTH;
    const ColorRgb& c = FRUSTUM_COLOR;

    addLine(outRef, x, -w/2, -h/2, x, w/2, -h/2, c, lw);
    addLine(outRef, x, w/2, -h/2, x, w/2, h/2, c, lw);
    addLine(outRef, x, w/2, h/2, x, -w/2, h/2, c, lw);
    addLine(outRef, x, -w/2, h/2, x, -w/2, -h/2, c, lw);
    addLine(outRef, x, -w/10, -h/10, x, w/10, h/10, c, lw);
    addLine(outRef, x, w/10, -h/10, x, -w/10, h/10, c, lw);
    addLine(outRef, x, -w/10, h/2, x, 0, h/2 + h/10, c, lw);
    addLine(outRef, x, 0, h/2 + h/10, x, w/10, h/2, c, lw);
}

void CameraVolumePainter::addLine(GizmoPrimitiveSink* outRef, double x1,
                                  double y1, double z1, double x2, double y2,
                                  double z2, const ColorRgb& color,
                                  double lineWidth)
{
    outRef->addSegment(Vector3Dd(x1, y1, z1), Vector3Dd(x2, y2, z2), color,
        lineWidth, 0.0);
}
