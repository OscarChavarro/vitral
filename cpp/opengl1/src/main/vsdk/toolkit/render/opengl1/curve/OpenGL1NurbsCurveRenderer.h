#ifndef __OPEN_GL_1_NURBS_CURVE_RENDERER__
#define __OPEN_GL_1_NURBS_CURVE_RENDERER__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

class Camera;
class NurbsCurve;
class RendererConfiguration;

/**
Renders a `NurbsCurve` with the OpenGL 1.2 pipeline. The segments of
`NurbsCurve::exportToCalligraphic3DBuffer` are drawn, unlit, with the wire
color of the configuration, whatever its surface and wire bits are (a curve
has no surface). The bounding volume and selection corners bits are honored
as for any geometry.
*/
class OpenGL1NurbsCurveRenderer {
public:
    /**
    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space
    */
    static void draw(NurbsCurve* curve, Camera* camera,
        const RendererConfiguration* quality, const Matrix4x4d& localTransform);

private:
    OpenGL1NurbsCurveRenderer();
};

#endif
