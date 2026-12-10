#include <glad/gl.h>
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/render/opengl4/volume/polyhedralBoundedSolid/OpenGL4PolyhedralBoundedSolidRenderer.h"
#include "viewer/PlayerArrow.h"

constexpr double PlayerArrow::LENGTH;
constexpr double PlayerArrow::SHAFT_WIDTH;
constexpr double PlayerArrow::HEAD_WIDTH;
constexpr double PlayerArrow::HEAD_LENGTH;
constexpr double PlayerArrow::THICKNESS;
constexpr double PlayerArrow::LIFT;
constexpr double PlayerArrow::LIGHT_DISTANCE;

PlayerArrow::PlayerArrow()
    : solid(createSolid()), material(createMaterial()), quality(createQuality())
{
}

PlayerArrow::~PlayerArrow()
{
    delete solid;
}

/**
The outline of the arrow, counterclockwise seen from +Z, is a lamina of one face (vertex 1 with `mvfs`, the next
ones with `smev` and the face closed with `smef`), whose face 1 is swept up to make the block
*/
PolyhedralBoundedSolid *PlayerArrow::createSolid()
{
    const double tail = -LENGTH / 2.0;
    const double tip = LENGTH / 2.0;
    const double headBase = tip - HEAD_LENGTH;
    java::ArrayList<Vector3Dd> outline;

    outline.add(Vector3Dd(tail, -SHAFT_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(headBase, -SHAFT_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(headBase, -HEAD_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(tip, 0.0, 0.0));
    outline.add(Vector3Dd(headBase, HEAD_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(headBase, SHAFT_WIDTH / 2.0, 0.0));
    outline.add(Vector3Dd(tail, SHAFT_WIDTH / 2.0, 0.0));

    const int count = static_cast<int>(outline.size());
    PolyhedralBoundedSolid *arrow = new PolyhedralBoundedSolid();

    PolyhedralBoundedSolidEulerOperators::mvfs(arrow, outline.get(0), 1, 1);
    for (int i = 1; i < count; i++)
    {
        PolyhedralBoundedSolidEulerOperators::smev(arrow, 1, i, i + 1, outline.get(i));
    }
    PolyhedralBoundedSolidEulerOperators::smef(arrow, 1, count, 1, 2);

    Matrix4x4d sweep;
    sweep = sweep.translation(0.0, 0.0, THICKNESS);
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(arrow, arrow->findFace(1), sweep);
    return arrow;
}

/**
Yellow: dark where the light does not reach, bright where it does
*/
SimpleMaterial PlayerArrow::createMaterial()
{
    const ColorRgb yellow(1.0, 0.85, 0.0);

    return SimpleMaterial("playerArrow", ColorRgb(0.45, 0.38, 0.0), yellow, ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0,
                          1.0, 1.0);
}

/**
Flat faces, each with one color, so that the top and the sides of the block look different
*/
RendererConfiguration PlayerArrow::createQuality()
{
    RendererConfiguration arrowQuality;

    arrowQuality.setShadingType(RendererConfiguration::SHADING_TYPE_FLAT);
    arrowQuality.setSurfaces(true);
    arrowQuality.setWires(false);
    arrowQuality.setTexture(false);
    return arrowQuality;
}

/**
The model matrix turns the arrow to the angle of the player (a turn is 2^32 units of `angle_t`) and moves it to its
feet. A white light over the arrow and to the south west of it, where the free camera looks from, lights the top
and the sides that face the camera; the others are darker
*/
void PlayerArrow::draw(Camera *camera, const DoomPlayerMotion &player)
{
    const DoomBody &body = player.getBody();
    const double unit = static_cast<double>(FixedPointDefs::FRACUNIT);
    const double angle = static_cast<double>(body.getAngle()) * 2.0 * std::acos(-1.0) / 4294967296.0;
    Matrix4x4d translation;
    Matrix4x4d rotation;

    translation = translation.translation(body.getX() / unit, body.getY() / unit, body.getZ() / unit + LIFT);
    rotation = rotation.axisRotation(angle, 0.0, 0.0, 1.0);
    PointLight light(Vector3Dd(body.getX() / unit - LIGHT_DISTANCE, body.getY() / unit - 2.0 * LIGHT_DISTANCE,
                               body.getZ() / unit + 4.0 * LIGHT_DISTANCE),
                     ColorRgb(1.0, 1.0, 1.0));
    java::ArrayList<Light *> lights;

    lights.add(&light);
    glClear(GL_DEPTH_BUFFER_BIT);
    OpenGL4PolyhedralBoundedSolidRenderer::draw(solid, camera, &lights, &material, &quality,
                                                translation.multiply(rotation));
}

void PlayerArrow::dispose()
{
    OpenGL4PolyhedralBoundedSolidRenderer::release();
}
