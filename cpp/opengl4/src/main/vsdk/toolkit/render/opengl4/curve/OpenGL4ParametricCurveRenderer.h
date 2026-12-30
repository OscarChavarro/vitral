#ifndef __OPEN_GL_4_PARAMETRIC_CURVE_RENDERER__
#define __OPEN_GL_4_PARAMETRIC_CURVE_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Camera;
class ParametricCurve;
class RendererConfiguration;

/**
Renders a `ParametricCurve` with the GL4 pipeline. As in
`Jogl2ParametricCurveRenderer`, each segment of the curve (segments ending at
a `BREAK` point are skipped) is approximated by the polyline given by
`ParametricCurve::calculatePoints` and drawn, unlit, with the wire color of
the configuration, whatever its surface and wire bits are (a curve has no
surface). The points bit shows the vertices of the polylines, and the
bounding volume and selection corners bits are honored as for any geometry.

C++ counterpart of Java's `Jogl4ParametricCurveRenderer`.
*/
class OpenGL4ParametricCurveRenderer {
public:
    /**
    Draws the curve with the wire color of the configuration.

    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space
    */
    static void draw(ParametricCurve* curve, Camera* camera,
        const RendererConfiguration* quality, const Matrix4x4d& localTransform);

    /**
    Draws the curve.

    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space
    @param color color of the lines
    */
    static void draw(ParametricCurve* curve, Camera* camera,
        const RendererConfiguration* quality, const Matrix4x4d& localTransform,
        const ColorRgb& color);

private:
    OpenGL4ParametricCurveRenderer();
};

#endif
