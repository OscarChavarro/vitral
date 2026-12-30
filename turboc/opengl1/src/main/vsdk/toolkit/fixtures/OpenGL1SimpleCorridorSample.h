#ifndef __OPN_GL_1_SMPL_CRRDR_SMPL__
#define __OPN_GL_1_SMPL_CRRDR_SMPL__

#include "vsdk/toolkit/common/VSDK.h"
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

    BOOLEAN initialized;
    unsigned int displayListId;
    int vertexCount;

    void initialize();
    void buildGeometry(ArrayList<float>& positions, ArrayList<float>& colors);
};

#endif
