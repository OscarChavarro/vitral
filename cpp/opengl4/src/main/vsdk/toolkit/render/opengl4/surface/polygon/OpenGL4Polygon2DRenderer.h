#ifndef __OPEN_GL_4_POLYGON_2_D_RENDERER__
#define __OPEN_GL_4_POLYGON_2_D_RENDERER__

#include "java/util/ArrayList.h"
#include <glad/gl.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
class OpenGL4Polygon2DRenderer {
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
        float lineB,
        GLuint lineProgramId,
        GLuint constantProgramId,
        GLuint vaoId,
        GLuint positionVboId,
        GLuint colorVboId);

private:
    struct TessCollector {
        java::ArrayList<float>* out;
        java::ArrayList<double*> allocs;
        GLenum mode;
        java::ArrayList<float> pending;

        TessCollector() : out(0), mode(GL_TRIANGLES) {}
    };

    static void drawLines(const Matrix4x4d& mvp,
                          const java::ArrayList<float>& positions,
                          const java::ArrayList<float>& colors,
                          float lineWidth, GLuint lineProgramId,
                          GLuint vaoId, GLuint positionVboId,
                          GLuint colorVboId);
    static void drawPoints(const Matrix4x4d& mvp,
                           const java::ArrayList<float>& positions,
                           const java::ArrayList<float>& colors,
                           float pointSize, GLuint lineProgramId,
                           GLuint vaoId, GLuint positionVboId,
                           GLuint colorVboId);
    static void bindLineAttributes(const Matrix4x4d& mvp,
                                   const java::ArrayList<float>& positions,
                                   const java::ArrayList<float>& colors,
                                   GLuint lineProgramId, GLuint vaoId,
                                   GLuint positionVboId, GLuint colorVboId);
    static void unbind();
    static void push4(java::ArrayList<float>& a, float x, float y, float z, float w);
    static void toColumnMajor(const Matrix4x4d& m, float out[16]);
    static void tessBegin(GLenum which, void* userData);
    static void tessVertex(void* vertexData, void* userData);
    static void tessEnd(void* userData);
    static void tessCombine(GLdouble coords[3], void* inData[4], GLfloat weights[4], void** outData, void* userData);
    static void tessError(GLenum errorCode, void* userData);
    static void tessellatePolygonToTriangles(Polygon2D* polygon, java::ArrayList<float>& out);
};

#endif
