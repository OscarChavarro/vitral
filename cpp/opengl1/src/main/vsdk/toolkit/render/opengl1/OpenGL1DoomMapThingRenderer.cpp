#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"
#include "vsdk/toolkit/render/opengl1/volume/polyhedralBoundedSolid/OpenGL1PolyhedralBoundedSolidRenderer.h"

void OpenGL1DoomMapThingRenderer::draw(Camera* camera, DoomMapThingPainter& painter, DoomMapThingCategory category,
                                       double x, double y, double z, double angle)
{
    PointLight light(DoomMapThingPainter::getLightPosition(x, y, z), ColorRgb(1.0, 1.0, 1.0));
    java::ArrayList<Light*> lights;
    const SimpleMaterial material = DoomMapThingPainter::getMaterial(category);

    lights.add(&light);
    OpenGL1PolyhedralBoundedSolidRenderer::draw(painter.getSolid(category), camera, &lights, &material,
        &painter.getQuality(), DoomMapThingPainter::getModelMatrix(x, y, z, angle));
}

void OpenGL1DoomMapThingRenderer::release()
{
}
