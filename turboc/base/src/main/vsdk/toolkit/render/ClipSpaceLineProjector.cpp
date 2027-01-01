#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/ClipSpaceLineProjector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/homogeneousPolygonClipper/HomogeneousPolygonClipper.h"

ClipSpaceLineProjector::ClipSpaceLineProjector(const Camera* cameraRef)
    : projection(cameraRef->calculateProjectionMatrix())
{
}

BOOLEAN ClipSpaceLineProjector::addSegment(Calligraphic2DBuffer* outRef,
    const Vector3Dd& p0, const Vector3Dd& p1) const
{
    Vector4Dd clipped0;
    Vector4Dd clipped1;

    if ( !HomogeneousPolygonClipper::clipSegment(projection.multiply(Vector4Dd(p0)),
             projection.multiply(Vector4Dd(p1)), clipped0, clipped1) ) {
        return FALSE;
    }
    Vector4Dd ndc0 = clipped0.dividedByW();
    Vector4Dd ndc1 = clipped1.dividedByW();
    outRef->add2DLine(ndc0.x(), ndc0.y(), ndc1.x(), ndc1.y());
    return TRUE;
}

BOOLEAN ClipSpaceLineProjector::addSegment(Calligraphic2DBuffer* outRef,
    const Matrix4x4d& transform, const Vector3Dd& p0,
    const Vector3Dd& p1) const
{
    return addSegment(outRef, transform.multiply(p0), transform.multiply(p1));
}

BOOLEAN ClipSpaceLineProjector::addPoint(Calligraphic2DBuffer* outRef,
                                      const Vector3Dd& p) const
{
    Vector4Dd clip = projection.multiply(Vector4Dd(p));

    if ( !HomogeneousPolygonClipper::contains(clip) ) {
        return FALSE;
    }
    Vector4Dd ndc = clip.dividedByW();
    outRef->add2DLine(ndc.x(), ndc.y(), ndc.x(), ndc.y());
    return TRUE;
}
