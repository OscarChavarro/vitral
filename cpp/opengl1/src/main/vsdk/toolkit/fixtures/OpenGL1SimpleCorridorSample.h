#ifndef __OPEN_GL_1_SIMPLE_CORRIDOR_SAMPLE__
#define __OPEN_GL_1_SIMPLE_CORRIDOR_SAMPLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/fixtures/SimpleCorridorSample.h"
class OpenGL1SimpleCorridorSample {
public:
    OpenGL1SimpleCorridorSample();
    ~OpenGL1SimpleCorridorSample();

    void drawGL(const float* mvpColumnMajor16, const Matrix4x4d& modelViewProjection);
    void dispose();

private:
    SimpleCorridorSample corridor;

    bool initialized;
    unsigned int displayListId;
    int vertexCount;

    void initialize();
    void buildGeometry(java::ArrayList<float>& positions, java::ArrayList<float>& colors);
};

#endif
