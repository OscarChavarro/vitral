#ifndef __VITRAL_OPEN_GL_4_RAY_GIZMO_RENDERER__
#define __VITRAL_OPEN_GL_4_RAY_GIZMO_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Camera;
class Light;
class RayGizmo;
class RendererConfiguration;
class SimpleMaterial;

class OpenGL4RayGizmoRenderer {
public:
    static void draw(RayGizmo* gizmo, Camera* camera, const java::ArrayList<Light*>& lights);
    static void dispose();

private:
    static unsigned int indicatorVao;
    static unsigned int indicatorPositionVbo;
    static unsigned int indicatorNormalVbo;
    static unsigned int indicatorUvVbo;
    static unsigned int indicatorProgram;
    static bool initialized;

    static bool ensureIndicatorMesh();
    static bool ensureIndicatorProgram();
    static void uploadIndicatorMesh();
    static void drawIndicator(
        const Matrix4x4d& indicatorModelMatrix,
        const Matrix4x4d& projection,
        const Camera* camera,
        const java::ArrayList<Light*>& lights);
    static void uploadBuffer(unsigned int bufferId, int attrib, int size, const float* data, int count);
    static unsigned int buildProgram(const char* vsFile, const char* fsFile);
    static unsigned int compileShader(unsigned int type, const char* source);
    static java::String readTextFile(const java::String& path);
    static java::String findShaderSource(const java::String& shaderFileName);
};

#endif
