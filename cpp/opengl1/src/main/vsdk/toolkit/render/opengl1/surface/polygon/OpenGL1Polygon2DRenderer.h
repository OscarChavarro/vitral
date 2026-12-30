#ifndef __OPEN_GL_1_POLYGON_2_D_RENDERER__
#define __OPEN_GL_1_POLYGON_2_D_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
class OpenGL1Polygon2DRenderer {
public:
    static void draw(
        const Matrix4x4d& mvp,
        Polygon2D* polygon,
        RendererConfiguration* quality,
        float fillR,
        float fillG,
        float fillB,
        float lineR,
        float lineG,
        float lineB);

private:
    struct TessCollector {
        java::ArrayList<float>* out;
        java::ArrayList<double*> allocs;
        GLenum mode;
        java::ArrayList<float> pending;

        TessCollector() : out(0), mode(GL_TRIANGLES) {}
    };

    static void drawVertices(const Gizmo3DDrawList::Primitive& p,
                             GLenum primitiveType);
    static void tessBegin(GLenum which, void* userData);
    static void tessVertex(void* vertexData, void* userData);
    static void tessEnd(void* userData);
    static void tessCombine(GLdouble coords[3], void* inData[4], GLfloat weights[4], void** outData, void* userData);
    static void tessError(GLenum errorCode, void* userData);
    static void tessellatePolygonToTriangles(Polygon2D* polygon, java::ArrayList<float>& out);
};

#endif
