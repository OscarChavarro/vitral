#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/CameraVolumePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1CameraRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"

Matrix4x4d OpenGL1CameraRenderer::activate(const Camera* cam)
{
    return cam->calculateProjectionMatrix();
}

Matrix4x4d OpenGL1CameraRenderer::activateCenter(const Camera* cam)
{
    Camera camera2(*cam);
    camera2.setPosition(Vector3Dd(0, 0, 0));
    camera2.setNearPlaneDistance(0.1);
    camera2.setFarPlaneDistance(10.0);
    return camera2.calculateProjectionMatrix();
}

void OpenGL1CameraRenderer::draw(const Camera* cam)
{
    Matrix4x4d projection = cam->calculateProjectionMatrix();
    draw(cam, projection);
}

void OpenGL1CameraRenderer::draw(const Camera* cam, const Matrix4x4d& projection)
{
    Matrix4x4d model = cam->getRotation().withTranslation(cam->getPosition());
    Matrix4x4d modelViewProjection = projection.multiply(model);
    drawVolume(cam, modelViewProjection);
}

/**
Draws the viewing volume of a camera (see `CameraVolumePainter`).
*/
void OpenGL1CameraRenderer::drawVolume(const Camera* cam, const Matrix4x4d& mvp)
{
    Gizmo3DDrawList lines;

    CameraVolumePainter::paint(&lines, cam);
    OpenGL1LineRenderer::drawLineList(mvp, lines);
}

void OpenGL1CameraRenderer::dispose()
{
    OpenGL1LineRenderer::release();
}
