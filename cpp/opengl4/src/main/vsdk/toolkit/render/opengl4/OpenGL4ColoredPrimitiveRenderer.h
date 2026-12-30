#ifndef __OPEN_GL_4_COLORED_PRIMITIVE_RENDERER__
#define __OPEN_GL_4_COLORED_PRIMITIVE_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

/**
Draws batches of primitives (triangles, triangle strips and fans, lines,
points) with a color (and transparency) per vertex and no lighting: the GL4
replacement of immediate mode (`glBegin`, `glColor`, `glVertex`, `glEnd`)
used to draw gizmos, grids, borders and overlays.

The caller sets the depth test, blending, culling and polygon mode; this
class only binds its program and vertex buffers. The batch is uploaded on each
call, so it is meant for small amounts of geometry.
*/
class OpenGL4ColoredPrimitiveRenderer {
public:
    /**
    @param mvp matrix that takes the positions to clip space
    @param primitiveType `GL_TRIANGLES`, `GL_TRIANGLE_STRIP`,
    `GL_TRIANGLE_FAN`, `GL_LINES`, `GL_LINE_LOOP`, `GL_POINTS`...
    @param positions x, y, z of each vertex
    @param colors r, g, b, a of each vertex
    */
    static void draw(const Matrix4x4d& mvp, unsigned int primitiveType,
                     const java::ArrayList<float>& positions,
                     const java::ArrayList<float>& colors);

    /**
    Draws a batch of primitives, moving it towards (negative) or away from
    (positive) the viewer by a bias in normalized device coordinates.
    @param depthBiasNdc depth bias, in normalized device coordinates
    */
    static void draw(const Matrix4x4d& mvp, unsigned int primitiveType,
                     const java::ArrayList<float>& positions,
                     const java::ArrayList<float>& colors,
                     float depthBiasNdc);

    static void release();

private:
    static unsigned int vao, positionVbo, colorVbo, program;
    static int mvpLocation, depthBiasLocation;
    static bool initializeIfNeeded();
};

#endif
