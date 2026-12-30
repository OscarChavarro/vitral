#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingRenderer.h"

void OpenGL1DoomMapThingRenderer::draw(Camera* camera, DoomMapThingPainter* painter, DoomMapThingCategory category,
                                       double x, double y, double z, double angle)
{
    PointLight light(DoomMapThingPainter::getLightPosition(x, y, z), ColorRgb(1.0, 1.0, 1.0));
    ArrayList<Light *> lights;
    const SimpleMaterial material = DoomMapThingPainter::getMaterial(category);
    const Matrix4x4d place = DoomMapThingPainter::getModelMatrix(x, y, z, angle);

    lights.add(&light);
    OpenGL1GeometryRenderer::draw(painter->getSolid(category), camera, &lights, &material, &painter->getQuality(),
                                  NULL, NULL, place);
}

void OpenGL1DoomMapThingRenderer::release()
{
    OpenGL1GeometryRenderer::dispose();
}
