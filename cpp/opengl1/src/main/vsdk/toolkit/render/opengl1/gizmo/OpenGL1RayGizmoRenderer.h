#ifndef __VITRAL_OPEN_GL_1_RAY_GIZMO_RENDERER__
#define __VITRAL_OPEN_GL_1_RAY_GIZMO_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

class Camera;
class Light;
class RayGizmo;
class RendererConfiguration;
class SimpleMaterial;

class OpenGL1RayGizmoRenderer {
public:
    static void draw(RayGizmo* gizmo, Camera* camera, const java::ArrayList<Light*>& lights);
    static void dispose();

private:
    static void drawIndicator(
        const Matrix4x4d& indicatorModelMatrix,
        const Matrix4x4d& projection,
        const Camera* camera,
        const java::ArrayList<Light*>& lights,
        const RendererConfiguration* quality);
};

#endif
