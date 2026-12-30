#ifndef __VITRAL_OPEN_GL_4_RAY_GIZMO_RENDERER__
#define __VITRAL_OPEN_GL_4_RAY_GIZMO_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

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
};

#endif
