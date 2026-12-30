#ifndef __VTRL_OPN_GL_1_RY_GZM_RNDRR__
#define __VTRL_OPN_GL_1_RY_GZM_RNDRR__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

class Camera;
class Light;
class RayGizmo;
class RendererConfiguration;
class SimpleMaterial;

class OpenGL1RayGizmoRenderer {
public:
    static void draw(RayGizmo* gizmo, Camera* camera, const ArrayList<Light*>& lights);
    static void dispose();

private:
    static void drawIndicator(
        const Matrix4x4d& indicatorModelMatrix,
        const Matrix4x4d& projection,
        const Camera* camera,
        const ArrayList<Light*>& lights,
        const RendererConfiguration* quality);
};

#endif
