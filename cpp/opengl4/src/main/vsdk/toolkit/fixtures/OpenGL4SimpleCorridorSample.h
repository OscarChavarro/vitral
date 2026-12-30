#ifndef __OPEN_GL_4_SIMPLE_CORRIDOR_SAMPLE__
#define __OPEN_GL_4_SIMPLE_CORRIDOR_SAMPLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/fixtures/SimpleCorridorSample.h"
class OpenGL4SimpleCorridorSample {
public:
    OpenGL4SimpleCorridorSample();
    ~OpenGL4SimpleCorridorSample();

    void drawGL(const float* mvpColumnMajor16, const Matrix4x4d& modelViewProjection);
    void dispose();

private:
    SimpleCorridorSample corridor;

    bool initialized;
    unsigned int shaderProgramId;
    unsigned int vertexArrayId;
    unsigned int positionBufferId;
    unsigned int colorBufferId;
    int modelViewProjectionLocalLoc;
    int withTextureLoc;
    int withVertexColorsLoc;
    int diffuseColorLoc;
    int vertexCount;

    void initialize();
    void buildGeometry(java::ArrayList<float>& positions, java::ArrayList<float>& colors);

    unsigned int compileShaders();
    java::String readShaderFile(const java::String& filename);
    unsigned int compileShader(const java::String& source, int type);
};

#endif
