#ifndef __OPEN_GL_4_LINE_RENDERER__
#define __OPEN_GL_4_LINE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

class Gizmo3DDrawList;
/**
Draws sets of colored segments (and points) with the GL4 core pipeline. Lines wider than
one pixel are drawn as the triangles of `ThickLineTessellator`, as the core
profile only draws lines of one pixel.
*/
class OpenGL4LineRenderer {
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
    static unsigned int vao;
    static unsigned int positionVbo;
    static unsigned int colorVbo;
    static unsigned int program;
    static bool initialized;

    static bool initializeIfNeeded();
    static java::String readShaderFile(const java::String& filename);
    static unsigned int compileShader(const java::String& source, unsigned int type);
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
};

#endif
