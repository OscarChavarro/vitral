#include "vsdk/toolkit/common/VSDK.h"
#include <math.h>
#include <stdio.h>

#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ArrowRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1CameraRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RendererConfigurationStateSelector.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1RayGizmoRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1SphereRenderer.h"

void OpenGL1RayGizmoRenderer::draw(RayGizmo* gizmo, Camera* camera, const ArrayList<Light*>& lights)
{
    if ( gizmo == 0 || camera == 0 || !gizmo->isVisible() ) {
        return;
    }
    PointLight headLight(camera->getPosition(), ColorRgb(1, 1, 1));
    ArrayList<Light*> activeLights =
        RayGizmo::selectLights(lights, camera, &headLight);
    RendererConfiguration quality = RayGizmo::createSurfaceQuality();
    Matrix4x4d projection = OpenGL1CameraRenderer::activate(camera);
    SimpleScene* scene = gizmo->buildScene(camera);

    ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    for ( long i = 0; i < bodies.size(); i++ ) {
        SimpleBody* body = bodies.get(i);
        if ( body == 0 || body->getGeometry() == 0 || body->getMaterial() == 0 ) {
            continue;
        }

        Geometry* geom = body->getGeometry();
        Matrix4x4d modelMatrix = body->getTransformationMatrix();
        SimpleMaterial* material = body->getMaterial();

        Arrow* arrow = (geom != NULL && geom->instanceOf(Arrow::CLASS) ? (Arrow*)geom : NULL);
        if ( arrow != 0 ) {
            OpenGL1ArrowRenderer::draw(arrow, modelMatrix, projection, camera, activeLights, material, &quality);
            continue;
        }

        Sphere* sphere = (geom != NULL && geom->instanceOf(Sphere::CLASS) ? (Sphere*)geom : NULL);
        if ( sphere != 0 ) {
            OpenGL1SphereRenderer::draw(
                sphere, camera, activeLights.get(0), material, &quality,
                0, 0, modelMatrix, 16, 12);
        }
    }

    if ( gizmo->isRollIndicatorEnabled() ) {
        drawIndicator(gizmo->getRollIndicatorTransformation(camera),
            projection, camera, activeLights, &quality);
    }
    delete scene;

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void OpenGL1RayGizmoRenderer::dispose()
{
    OpenGL1ArrowRenderer::dispose();
    OpenGL1SphereRenderer::dispose();

}

void OpenGL1RayGizmoRenderer::drawIndicator(
    const Matrix4x4d& indicatorModelMatrix,
    const Matrix4x4d& projection,
    const Camera* camera,
    const ArrayList<Light*>& lights,
    const RendererConfiguration* quality)
{
    SimpleMaterial material = RayGizmo::createRollIndicatorMaterial();
    RayGizmo::RollIndicatorMesh mesh = RayGizmo::buildRollIndicatorMesh();

    // Gouraud shaded, as the gouraudTexture GLSL program used by the
    // OpenGL 4 port
    RendererConfiguration gouraud(*quality);
    gouraud.setShadingType(RendererConfiguration::SHADING_TYPE_GOURAUD);
    OpenGL1RendererConfigurationStateSelector::activateState(
        camera, projection, indicatorModelMatrix, lights, material,
        &gouraud, 0);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glDisable(GL_CULL_FACE);

    glBegin(GL_TRIANGLES);
    for ( int i = 0; i < 3; i++ ) {
        glNormal3fv(&mesh.getNormals()[3*i]);
        glTexCoord2fv(&mesh.getUvs()[2*i]);
        glVertex3fv(&mesh.getPositions()[3*i]);
    }
    glEnd();

    OpenGL1RendererConfigurationStateSelector::deactivateState();
}
