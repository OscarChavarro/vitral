#include "vsdk/toolkit/render/opengl4/OpenGL4DoomMapThingRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"
#include "vsdk/toolkit/render/opengl4/volume/polyhedralBoundedSolid/OpenGL4PolyhedralBoundedSolidRenderer.h"

void OpenGL4DoomMapThingRenderer::draw(Camera* camera, DoomMapThingPainter& painter, DoomMapThingCategory category,
                                       double x, double y, double z, double angle)
{
    PointLight light(DoomMapThingPainter::getLightPosition(x, y, z), ColorRgb(1.0, 1.0, 1.0));
    java::ArrayList<Light*> lights;
    const SimpleMaterial material = DoomMapThingPainter::getMaterial(category);

    lights.add(&light);
    OpenGL4PolyhedralBoundedSolidRenderer::draw(painter.getSolid(category), camera, &lights, &material,
        &painter.getQuality(), DoomMapThingPainter::getModelMatrix(x, y, z, angle));
}

void OpenGL4DoomMapThingRenderer::release()
{
    OpenGL4PolyhedralBoundedSolidRenderer::release();
}
