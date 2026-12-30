#ifndef __OPEN_GL_1_LINE_RENDERER__
#define __OPEN_GL_1_LINE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

class Gizmo3DDrawList;
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
class OpenGL1LineRenderer {
public:
    /**
    Draws the line and point primitives of a list (as the painters of
    `vsdk/toolkit/render` build them), each with its width (or size) and
    depth bias, in the order they were added; its other primitives are
    ignored. No other state is changed.
    @param modelViewProjection matrix that takes the lines to clip space
    @param lines the list
    */
    static void drawLineList(
        const Matrix4x4d& modelViewProjection,
        const Gizmo3DDrawList& lines);

    /**
    Draws a set of colored points.
    @param modelViewProjection matrix that takes the points to clip space
    @param positions x, y, z of each point
    @param colors r, g, b of each point
    @param pointSize size, in pixels
    @param depthBiasNdc depth bias, in normalized device coordinates
    */
    static void drawPoints(
        const Matrix4x4d& modelViewProjection,
        const java::ArrayList<float>& positions,
        const java::ArrayList<float>& colors,
        float pointSize,
        float depthBiasNdc);

    static void drawLines(
        const Matrix4x4d& modelViewProjection,
        const java::ArrayList<float>& positions,
        const java::ArrayList<float>& colors,
        float lineWidth);

    static void drawLines(
        const Matrix4x4d& modelViewProjection,
        const java::ArrayList<float>& positions,
        const java::ArrayList<float>& colors,
        float lineWidth,
        float depthBiasNdc);

    static void release();

private:
    static double evaluateClipPlane(const double plane[4], const Vector4Dd& point);
    static Vector4Dd interpolate(const Vector4Dd& start, const Vector4Dd& end, double t);
    static bool clipLineToClipVolume(
        const Vector4Dd& start,
        const Vector4Dd& end,
        Vector4Dd& outStart,
        Vector4Dd& outEnd);
    static void addVertex(
        java::ArrayList<float>& positions,
        java::ArrayList<float>& colors,
        const float point[3],
        const float color[3]);
    static void drawThinLines(
        const Matrix4x4d& modelViewProjection,
        const java::ArrayList<float>& positions,
        const java::ArrayList<float>& colors,
        float lineWidth,
        float depthBiasNdc);
    static void drawPrimitives(
        const Matrix4x4d& modelViewProjection,
        const java::ArrayList<float>& positions,
        const java::ArrayList<float>& colors,
        unsigned int primitiveType,
        float depthBiasNdc,
        float lineWidth);
    static void buildThickLineMesh(
        const Matrix4x4d& modelViewProjection,
        const java::ArrayList<float>& positions,
        const java::ArrayList<float>& colors,
        float lineWidth,
        java::ArrayList<float>& trianglePositions,
        java::ArrayList<float>& triangleColors);
};

#endif
