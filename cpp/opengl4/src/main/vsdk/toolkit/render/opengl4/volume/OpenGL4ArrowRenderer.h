#ifndef __VITRAL_OPEN_GL_4_ARROW_RENDERER__
#define __VITRAL_OPEN_GL_4_ARROW_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshRenderer.h"

class Arrow;
class Camera;
class Light;
class RendererConfiguration;
class SimpleMaterial;

/**
Renders an `Arrow` with the GL4 pipeline, in two ways: `draw` with its own
mesh of `SLICES` divisions (as needed by the gizmos, see
`GeometryTessellator::tessellateArrow`), and, through
`OpenGL4GeometryRenderer`, from the mesh built by `GeometryTessellator`
(cached by its parameters), that honors every bit of the
`RendererConfiguration` as the other geometries.
*/
class OpenGL4ArrowRenderer {
public:
    static void draw(
        const Arrow* arrow,
        const Matrix4x4d& modelMatrix,
        const Matrix4x4d& projection,
        const Camera* camera,
        const java::ArrayList<Light*>& lights,
        const SimpleMaterial* material,
        const RendererConfiguration* quality);

    static void dispose();

private:
    static const int SLICES;
    static unsigned int vao;
    static unsigned int vboPositions;
    static unsigned int vboNormals;
    static unsigned int vboUvs;
    static unsigned int program;
    static int vertexCount;
    static bool initialized;

    static bool ensureProgram();
    static bool ensureMesh(const Arrow* arrow);
    static void uploadMesh(const TriangleArrayBuilder::TriangleArrays& mesh);
    static unsigned int buildProgram(const char* vsFile, const char* fsFile);
    static unsigned int compileShader(unsigned int type, const char* source);
    static java::String readTextFile(const java::String& path);
    static java::String findShaderSource(const java::String& shaderFileName);
    static void uploadBuffer(unsigned int bufferId, int attrib, int size, const java::ArrayList<float>& data);
};

#endif
