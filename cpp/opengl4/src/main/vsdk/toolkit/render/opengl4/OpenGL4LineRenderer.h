#ifndef __OPEN_GL_4_LINE_RENDERER__
#define __OPEN_GL_4_LINE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
/**
Draws sets of colored segments with the GL4 core pipeline. Lines wider than
one pixel are drawn as the triangles of `ThickLineTessellator`, as the core
profile only draws lines of one pixel.
*/
class OpenGL4LineRenderer {
public:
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
